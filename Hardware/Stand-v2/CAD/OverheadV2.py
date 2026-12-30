#!/usr/bin/env python3
"""Overhead | desk fixture for the M5Stack Dial.
Use python3 OverheadV2.py --out build  (standard library only).
mm. Edit the parameters below, or use --bore on the command line.
STL / 3MF are oriented for printing. STEP is in desk coordinates.
No slicer settings or printer instructions are embedded.
"""
import math as m
import struct, zipfile, argparse
from pathlib import Path
from collections import defaultdict, Counter

# Panel mount drawing https://docs.m5stack.com/en/core/Dial_v1.1
BORE = 45.10             # device spec 45 +/- 0.20, aim for 45.00 as printed
PANEL = 2.80             # axial thickness at the nut
HALF = 29.0              # head radius and half of stand width
AXIS = 86.0              # distance along face from theoretical front toe
ANGLE = 60.0             # from desk, so a 30 degree recline
DEPTH = 106.0            # rear edge relative to theoretical toe
FOOT = 8.4               # base thickness
LEAD = .30               # bore entry compensation for the first layers
BEVEL = .60              # perimeter bevel
QUARTER = 72             # arcs per 90 deg in the mesh only
ANGLE_R=m.radians(ANGLE)
C,S=m.cos(ANGLE_R),m.sin(ANGLE_R)
def add(a,b):return tuple(i+j for i,j in zip(a,b))
def sub(a,b):return tuple(i-j for i,j in zip(a,b))
def mul(a,c):return tuple(i*c for i in a)
def dot(a,b):return sum(i*j for i,j in zip(a,b))
def cross(a,b):return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def norm(a):return m.sqrt(dot(a,a))
def unit(a):return mul(a,1/norm(a))
def vkey(a):return tuple(round(x,8) for x in a)
def use(p):   # printed front is z=0, U runs up the face, V behind it
    x,u,v=p
    return -x, C*u+S*v, S*u-C*v
def yz(y,z):return (y*C+z*S,y*S-z*C)
def xyz(x,y,z):return (x,)+yz(y,z)
def line(a,b): return (a,b,None)
def reverse(e):return e[1],e[0],e[2]
def flip(edges):return [reverse(e) for e in reversed(edges)]
def polygon(points):return [line(p,q) for p,q in zip(points,points[1:]+points[:1])]
def ekey(e):
    a,b,o=e
    return tuple(sorted((vkey(a),vkey(b))))+(None if o is None else vkey(o),)
def fillet(a,b,c,r):
    p,q=unit(sub(a,b)),unit(sub(c,b))
    f=m.acos(dot(p,q))/2
    t=r/m.tan(f)
    assert t<min(norm(sub(a,b)),norm(sub(c,b)))
    return (add(b,mul(p,t)),add(b,mul(q,t)),add(b,mul(unit(add(p,q)),r/m.sin(f))))
def arcpoints(e):
    p,q,o=e
    if o is None:return [p,q]
    a,b=sub(p,o),sub(q,o)
    assert abs(norm(a)-norm(b))<1e-7
    ang=m.acos(min(1,max(-1,dot(unit(a),unit(b)))))
    n=max(2,int(round(ang*2*(20 if norm(a)<3 else QUARTER)/m.pi)))
    y=cross(unit(cross(a,b)),a)
    return [p]+[add(o,add(mul(a,m.cos(i*ang/n)),mul(y,m.sin(i*ang/n)))) for i in range(1,n)]+[q]
def sample(edges):
    return [p for e in edges for p in arcpoints(e)[:-1]]
def strip(a,b):
    assert len(a)==len(b)
    return [t for i in range(len(a)-1) for t in [(a[i],a[i+1],b[i+1]),(b[i+1],b[i],a[i])]]
def triangulate(P):
    # Ear clipping for the planar side walls and simple quadrilaterals.
    N=unit(tuple(sum(z) for z in zip(*(cross(a,b) for a,b in zip(P,P[1:]+P[:1])))))
    def area(a,b,c):return dot(N,cross(sub(b,a),sub(c,a)))
    P=P[:]; res=[]
    while len(P)>3:
        for i in range(len(P)):
            a,b,c=P[i-2],P[i-1],P[i]
            if area(a,b,c)<=1e-9:continue
            if any(min(area(a,b,p),area(b,c,p),area(c,a,p))>=-1e-9
                   for p in P if p!=a and p!=b and p!=c):continue
            res.append((a,b,c));P.pop((i-1)%len(P));break
        else:raise ValueError('check profile intersections')
    assert area(*P)>1e-10
    return res+[tuple(P)]

class Solid:
    def __init__(self): self.faces=[]
    def face(self,loop,hole=None,mesh=None,ruled=None):
        for path in (loop,hole):
            if path:
                assert all(vkey(e[1])==vkey(f[0]) for e,f in zip(path,path[1:]+path[:1]))
        self.faces.append(([loop]+([hole] if hole else []),mesh if mesh else triangulate(sample(loop)),ruled))
    def flat(self,*pts):self.face(polygon(list(pts)))
    def span(self,e,f):
        # Corresponding lines or concentric arcs, with parallel section planes.
        loop=[e,line(e[1],f[1]),reverse(f),line(f[0],e[0])]
        self.face(loop,mesh=strip(arcpoints(e),arcpoints(f)),ruled=None if e[2] is None else (e,f))
    def match(self,a,b):
        assert len(a)==len(b)
        for e,f in zip(a,b):self.span(e,f)
    def finish(self,euler=0):
        # Verify analytic topology. Orient all faces coherently and outward.
        table=defaultdict(list)
        for i,(loops,tris,kind) in enumerate(self.faces):
            for loop in loops:
                for e in loop:table[ekey(e)].append((i,1 if vkey(e[0])<vkey(e[1]) else -1))
        bad=[k for k,v in table.items() if len(v)!=2]
        if bad:raise ValueError(('open edges',bad[:4]))
        links=defaultdict(list)
        for (i,a),(j,b) in table.values():
            links[i].append((j,-a*b));links[j].append((i,-a*b))
        signs={0:1};todo=[0]
        while todo:
            i=todo.pop()
            for j,s in links[i]:
                val=s*signs[i]
                if j in signs:assert signs[j]==val
                else:signs[j]=val;todo.append(j)
        assert len(signs)==len(self.faces)
        vol=sum(signs[i]*dot(a,cross(b,c))/6 for i,(_,ts,_) in enumerate(self.faces) for a,b,c in ts)
        self.oriented=[]
        for i,(loops,tris,kind) in enumerate(self.faces):
            if signs[i]*vol<0:
                loops=[flip(loop) for loop in loops];tris=[(a,c,b) for a,b,c in tris]
            self.oriented.append((loops,tris,kind))
        mesh=[tuple(vkey(p) for p in tri) for _,ts,_ in self.oriented for tri in ts]
        verts=list(dict.fromkeys(p for t in mesh for p in t)); IDs={p:k for k,p in enumerate(verts)}
        ids=[tuple(IDs[p] for p in tri) for tri in mesh]
        Check=Counter((a,b) for t in ids for a,b in zip(t,t[1:]+t[:1]))
        assert all(a!=b and v==1 and Check[b,a]==1 for (a,b),v in Check.items())
        assert len(verts)-len(Check)//2+len(mesh)==euler
        assert min(p[2] for p in verts)==0
        assert all(norm(cross(sub(b,a),sub(c,a)))>1e-8 for a,b,c in mesh)
        self.verts,self.ids,self.mesh,self.vol=verts,ids,mesh,abs(vol)
        return self
    def save(self,path,step=False):
        name=path.name
        print(name,'mm3',round(self.vol,2),'facets',len(self.mesh),'faces',len(self.faces))
        with path.with_suffix('.stl').open('wb') as f:
            f.write(struct.pack('<80sI',('Overhead / '+name+' / mm / front down').encode(),len(self.mesh)))
            for a,b,c in self.mesh:
                n=unit(cross(sub(b,a),sub(c,a)))
                f.write(struct.pack('<12fH',*n,*a,*b,*c,0))
        save3mf(self,path.with_suffix('.3mf'))
        if step:saveSTEP(self,path.with_suffix('.step'))

def ring(r,v,u):
    pts=[(r,u,v),(0,u+r,v),(-r,u,v),(0,u-r,v)]
    return [(p,q,(0,u,v)) for p,q,_ in polygon(pts)]
def bore(obj,r,u):
    lo=ring(r+LEAD,0,u);mid=ring(r,LEAD,u);hi=ring(r,PANEL,u)
    obj.match(lo,mid);obj.match(mid,hi)
    return lo,hi
def coupon(d):
    obj=Solid()
    a,b=bore(obj,d/2,0)
    r=27.5
    p=ring(r-BEVEL,0,0);q=ring(r,BEVEL,0);t=ring(r,PANEL,0)
    obj.match(p,q);obj.match(q,t)
    for outer,inner in [(p,a),(t,b)]:
        obj.face(outer,flip(inner),strip(sample(outer)+[outer[0][0]],sample(inner)+[inner[0][0]]))
    return obj.finish()

# Recesses in the print bed plane. Each circular segment retains its exact
# center in the STEP model. No fonts, external packages or text objects.
CENTER=35.0
CUT=0.60
EXTRA=1.60
GAP=0.84
def glyphs():
    # (x,y,cx,cy) denotes an arc ending at x,y with center cx,cy.
    # Fine stencil breaks attach the O and P centers to the main first layer.
    a=GAP/2
    def crown(r):return 3.6+m.sqrt(r*r-a*a)
    return {
       'L':(3.70,[(0,0),(3.7,0),(3.7,1.10),(1.1,1.10),(1.1,6),(0,6)]),
       'O':(4.80,[(2.4-a,crown(2.4)),(0,3.6,2.4,3.6),(0,2.4),
                 (2.4,0,2.4,2.4),(4.8,2.4,2.4,2.4),(4.8,3.6),
                 (2.4+a,crown(2.4),2.4,3.6),(2.4+a,crown(1.3)),
                 (3.7,3.6,2.4,3.6),(3.7,2.4),(2.4,1.1,2.4,2.4),
                 (1.1,2.4,2.4,2.4),(1.1,3.6),(2.4-a,crown(1.3),2.4,3.6)]),
       'K':(4.65,[(0,0),(1.1,0),(1.1,1.93),(1.88,2.84),(3.33,0),(4.65,0),
                  (2.65,3.71),(4.60,6),(3.21,6),(1.1,3.46),(1.1,6),(0,6)]),
       'U':(4.80,[(0,6),(0,2.4),(2.4,0,2.4,2.4),(4.8,2.4,2.4,2.4),
                  (4.8,6),(3.7,6),(3.7,2.4),(2.4,1.1,2.4,2.4),
                  (1.1,2.4,2.4,2.4),(1.1,6)]),
       'P':(4.25,[(0,0),(1.1,0),(1.1,4.9),(2.3,4.9),
                 (3.15,4.05,2.3,4.05),(2.3,3.2,2.3,4.05),
                 (1.1+GAP,3.2),(1.1+GAP,2.1),(2.3,2.1),(4.25,4.05,2.3,4.05),
                 (2.3,6,2.3,4.05),(0,6)])}

def planar_loop(data,x,z):
    # Viewed from the desk, right is negative print X. Positive U is up.
    def pt(p): return (-(x+p[0]),CENTER-3.+p[1],z)
    path=[]
    for p,q in zip(data,data[1:]+data[:1]):
        if pt(p)!=pt(q):path.append((pt(p),pt(q),pt(q[2:]) if len(q)==4 else None))
    signed=sum(dot(cross(a,b),(0,0,1)) for a,b,_ in path)
    return path if signed>0 else flip(path)

def with_hole(boundary,hole):
    # Bridge the loops solely for tessellation. B-rep loops stay independent.
    a,b=sample(boundary),sample(hole)
    k=min(range(len(b)),key=lambda i:(b[i][1],b[i][0]))
    v=b[k]
    j=min(range(len(a)),key=lambda i:dot(sub(a[i],v),sub(a[i],v)))
    return triangulate(a[:j+1]+b[k:]+b[:k+1]+a[j:])

def make_text(obj):
    chars=glyphs()
    xpos=0;spans=[]
    for i,s in enumerate('LOOKUP'):
        if i:xpos+=3.7 if i==4 else 1.27
        width,*paths=chars[s]; spans.append((xpos,xpos+width,paths));xpos+=width
    result=[]
    for a,b,paths in spans:
        x=a-xpos/2
        outer=planar_loop(paths[0],x,0)
        floor=planar_loop(paths[0],x,CUT)
        obj.match(outer,floor)
        obj.face(floor)
        result.append((xpos/2-b,xpos/2-a,flip(outer)))
    return result[::-1]

def write_panel(obj,loop,letters,ts):
    obj.face(loop,mesh=ts)
    obj.faces[-1][0].extend(w[2] for w in letters)

def inset(obj,letters,lo,hi,width):
    xs=[-width]+[(l[1]+r[0])/2 for l,r in zip(letters,letters[1:])]+[width]
    bottom=[(x,lo,0.) for x in xs];top=[(x,hi,0.) for x in xs]
    ts=[]
    for j,(_,_,h) in enumerate(letters):
        frame=[bottom[j],bottom[j+1],top[j+1],top[j]]
        ts+=with_hole(polygon(frame),h)
    return bottom,top,ts

def engraved_front(obj,loop,inner,outer,L,R):
    letters=make_text(obj)
    bot,top,mesh=inset(obj,letters,CENTER-7,CENTER+7,25.2)
    left,right=outer[-1][1],outer[0][0]
    LT,RT=top[0],top[-1]
    mesh+=strip(sample(outer)+[left],sample(inner[:2])+[inner[2][0]])
    for j,corner in [(2,LT),(3,RT)]:
        ps=arcpoints(inner[j])
        mesh.extend((ps[i+1],ps[i],corner) for i in range(len(ps)-1))
    mesh+= [(left,L,LT),(left,LT,inner[2][0]),(L,bot[0],LT),
            (R,right,RT),(RT,right,inner[0][0]),(R,RT,bot[-1]),(L,R,bot[-1])]
    for j in range(len(top)-1):
        mesh.append((top[j],top[j+1],inner[3][0]))
        mesh.append((L,bot[j+1],bot[j]))
    write_panel(obj,loop,letters,mesh)
    obj.faces[-1][0].insert(1,flip(inner))

def test_tile():
    # Same surface and material orientation as the large stand. Set on the
    # bed with the display side of the lettering facing the bed.
    obj=Solid();letters=make_text(obj);z=1.80
    bot,top,ts=inset(obj,letters,CENTER-6.5,CENTER+6.5,21.)
    border=bot+top[::-1]
    lo=polygon(border);upper=polygon([(x,y,z) for x,y,_ in border])
    write_panel(obj,lo,letters,ts)
    obj.match(lo,upper)
    obj.face(upper)
    return obj.finish(euler=2)


def stand(d,engraved=True):
    obj=Solid()
    assert 43<d<47 and 2<=PANEL<=4 and HALF>26.5 and 55<=ANGLE<=67 and FOOT>6
    r,h,t,cb=HALF,AXIS,PANEL,BEVEL
    a,b=bore(obj,d/2,h)
    # Front arch and thin rear clamping land.
    p=ring(r-cb,0,h)[:2];q=ring(r,cb,h)[:2];w=ring(r,t,h)[:2]
    obj.match(p,q);obj.match(q,w)
    F=4.2; shoulder=h-30.0
    for outer,inner,u in [(p,a,F),(w,b,shoulder)]:
        left=outer[-1][1];right=outer[0][0]
        L=(left[0],u,left[2]); R=(right[0],u,right[2])
        loop=outer+[line(left,L),line(L,R),line(R,right)]
        if engraved and outer is p:
            engraved_front(obj,loop,inner,outer,L,R)
            continue
        mesh=strip(sample(outer)+[left],sample(inner[:2])+[inner[2][0]])
        for j,corner in [(2,L),(3,R)]:
            ps=arcpoints(inner[j])
            mesh.extend((ps[i+1],ps[i],corner) for i in range(len(ps)-1))
        mesh.extend([(left,L,inner[2][0]),(R,right,inner[0][0])])
        mesh.append((L,R,inner[3][0]))
        obj.face(loop,flip(inner),mesh)
    # Projected toe, roll-under, rear corner and inside sweep.
    y0=F/(C+.60*S)
    nose=fillet((F,0),yz(y0,0),yz(DEPTH,0),2.6)
    start=(F-.60*cb,cb)
    assert nose[0][1]>cb
    heel=fillet(yz(y0,0),yz(DEPTH,0),yz(DEPTH,FOOT),1.5)
    # Tangent brace thickens the leg below the retaining ring.
    A=(shoulder,t)
    slope=(7.2-t)/(shoulder-(FOOT+C*7.2)/S)
    # Widen the sloping wall on the rear, leaving the original 2.8 mm nut
    # seat clear. The reinforced face is parallel to the old one below U=51.
    ramp=(shoulder-5,t+5*slope+EXTRA)
    j=(t+EXTRA+slope*(shoulder-FOOT/S))/(1+slope*C/S)
    J=((FOOT+C*j)/S,j)
    B=yz(DEPTH-2.4,FOOT);E=yz(DEPTH,FOOT-2.4)
    sweep=fillet(B,J,ramp,10.0)
    for k in [-1,1]:
        obj.flat((k*(r-cb),h,0),(k*(r-cb),F,0),(k*r,*start),(k*r,h,cb))
    obj.flat((cb-r,F,0),(r-cb,F,0),(r,*start),(-r,*start))
    def side(x):
        def P(u):return (x,*u)
        def seg(a,b):return line(P(a),P(b))
        def arc(e):return tuple(P(u) for u in e)
        return [seg((h,cb),start),seg(start,nose[0]),arc(nose),seg(nose[1],heel[0]),
                arc(heel),seg(heel[1],E),seg(E,B),seg(B,sweep[0]),arc(sweep),seg(sweep[1],ramp),seg(ramp,A),
                seg(A,(h,t)),seg((h,t),(h,cb))]
    left,right=side(-r),side(r)
    obj.face(left);obj.face(right)
    for j in [1,2,3,4,8,9,10]:obj.span(left[j],right[j])
    # Open trapezoidal lead rest. No threading a plug through a slot.
    # Also removes the need for a roof or a bridge in the cable path.
    H=FOOT;D=DEPTH;lo=H-3.60
    l,rgt=-1,1
    P={};Q={};U={};V={};M={}
    for k in [l,rgt]:
        P[k]=xyz(k*6.3,38,H);Q[k]=xyz(k*6.3,D-2.4,H)
        U[k]=xyz(k*2.7,45,lo);V[k]=xyz(k*2.7,D,lo)
        M[k]=xyz(k*3.9,D,H-2.4)
        obj.flat((k*r,*E),(k*r,*B),Q[k],M[k])
        obj.flat(P[k],Q[k],M[k],V[k],U[k])
    obj.flat(P[l],P[rgt],U[rgt],U[l])
    obj.flat(U[l],U[rgt],V[rgt],V[l])
    obj.flat((-r,*sweep[0]),(-r,*B),Q[l],P[l],P[rgt],Q[rgt],(r,*B),(r,*sweep[0]))
    obj.flat((-r,*heel[1]),(-r,*E),M[l],V[l],V[rgt],M[rgt],(r,*E),(r,*heel[1]))
    return obj.finish()


def save3mf(obj,path):
    # Single model with explicit mm units and placement on a 256 mm square bed.
    content='<?xml version="1.0" encoding="UTF-8"?><Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/><Default Extension="model" ContentType="application/vnd.ms-package.3dmanufacturing-3dmodel+xml"/></Types>'
    rel='<?xml version="1.0" encoding="UTF-8"?><Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships"><Relationship Target="/3D/3dmodel.model" Id="r1" Type="http://schemas.microsoft.com/3dmanufacturing/2013/01/3dmodel"/></Relationships>'
    model=['<?xml version="1.0" encoding="UTF-8"?>','<model unit="millimeter" xml:lang="en-US" xmlns="http://schemas.microsoft.com/3dmanufacturing/core/2015/02">',f'<metadata name="Title">{path.stem}</metadata><resources><object id="1" type="model" name="{path.stem}"><mesh><vertices>']
    model.extend(f'<vertex x="{a}" y="{b}" z="{c}"/>' for a,b,c in obj.verts)
    model.append('</vertices><triangles>')
    model.extend(f'<triangle v1="{a}" v2="{b}" v3="{c}"/>' for a,b,c in obj.ids)
    us=[x[1] for x in obj.verts]
    dy=128-(max(us)+min(us))/2
    model.append(f'</triangles></mesh></object></resources><build><item objectid="1" transform="1 0 0 0 1 0 0 0 1 128 {dy:.6f} 0"/></build></model>')
    with zipfile.ZipFile(path,'w',compression=zipfile.ZIP_DEFLATED) as z:
        for k,v in [('[Content_Types].xml',content),('_rels/.rels',rel),('3D/3dmodel.model','\n'.join(model))]:
            z.writestr(k,v)

def saveSTEP(obj,path):
    # AP214 solid. Keep circular boundaries, fillets and conical chamfers analytic.
    data=[]; points={}; verts={}; edges={}
    def ref(expr):
        rid='#'+str(len(data)+1)
        data.append(rid+' = '+expr+';')
        return rid
    def real(x):
        s=f'{x:.12f}'.rstrip('0')
        return '0.' if s=='-0.' else s
    def vec(p):return '('+','.join(real(x) for x in p)+')'
    def point(a):
        k=vkey(a)
        if k not in points:points[k]=ref("CARTESIAN_POINT('',"+vec(use(a))+")")
        return points[k]
    def vertex(p):
        k=vkey(p)
        if k not in verts:verts[k]=ref("VERTEX_POINT('',"+point(p)+")")
        return verts[k]
    def direction(d):return ref("DIRECTION('',"+vec(unit(use(d)))+")")
    def ax(o,n,x):
        return ref("AXIS2_PLACEMENT_3D('',"+point(o)+","+direction(n)+","+direction(x)+")")
    def logical(s):return '.T.' if s else '.F.'
    def edge(e):
        a,b,o=e;k=ekey(e)
        if k not in edges:
            if o is None:
                v=ref("VECTOR('',"+direction(sub(b,a))+",1.)")
                c=ref("LINE('',"+point(a)+","+v+")")
            else:
                x=sub(a,o)
                c=ref("CIRCLE('',"+ax(o,cross(x,sub(b,o)),x)+","+real(norm(x))+")")
            edges[k]=(ref("EDGE_CURVE('',"+vertex(a)+","+vertex(b)+","+c+",.T.)"),vkey(a))
        eid,start=edges[k]
        return ref("ORIENTED_EDGE('',*,*,"+eid+","+logical(start==vkey(a))+")")
    def bound(loop,k):
        loopref=ref("EDGE_LOOP('',("+','.join(edge(e) for e in loop)+"))")
        return ref(("FACE_BOUND" if k else "FACE_OUTER_BOUND")+"('',"+loopref+",.T.)")
    def surface(kind,ts):
        p,q,r=ts[0];n=unit(cross(sub(q,p),sub(r,p)))
        if kind is None:
            assert max(abs(dot(n,sub(a,p))) for t in ts for a in t)<1e-6
            return ref("PLANE('',"+ax(p,n,sub(q,p))+")"),True
        e,f=kind
        r1,r2=[norm(sub(z[0],z[2])) for z in kind]
        if r1>r2+1e-8:e,f,r1,r2=f,e,r2,r1
        v=sub(f[2],e[2]);x=sub(e[0],e[2])
        loc=ax(e[2],v,x)
        if abs(r2-r1)<1e-8:expr="CYLINDRICAL_SURFACE('',"+loc+","+real(r1)+")"
        else:expr="CONICAL_SURFACE('',"+loc+","+real(r1)+","+real(m.atan2(r2-r1,norm(v)))+")"
        return ref(expr),dot(x,n)>0
    app=ref("APPLICATION_CONTEXT('automotive design')")
    ref("APPLICATION_PROTOCOL_DEFINITION('international standard','automotive_design',2000,"+app+")")
    pc=ref("PRODUCT_CONTEXT('',"+app+",'mechanical')")
    prod=ref("PRODUCT('Overhead','Overhead stand','M5Stack Dial mount',("+pc+"))")
    pdf=ref("PRODUCT_DEFINITION_FORMATION('1','',"+prod+")")
    pdc=ref("PRODUCT_DEFINITION_CONTEXT('part definition',"+app+",'design')")
    pd=ref("PRODUCT_DEFINITION('design','',"+pdf+","+pdc+")")
    pds=ref("PRODUCT_DEFINITION_SHAPE('','',"+pd+")")
    mm=ref("(LENGTH_UNIT() NAMED_UNIT(*) SI_UNIT(.MILLI.,.METRE.))")
    rad=ref("(NAMED_UNIT(*) PLANE_ANGLE_UNIT() SI_UNIT($,.RADIAN.))")
    ster=ref("(NAMED_UNIT(*) SI_UNIT($,.STERADIAN.) SOLID_ANGLE_UNIT())")
    tol=ref("UNCERTAINTY_MEASURE_WITH_UNIT(LENGTH_MEASURE(1.E-6),"+mm+",'distance_accuracy_value','')")
    ctx=ref("(GEOMETRIC_REPRESENTATION_CONTEXT(3) GLOBAL_UNCERTAINTY_ASSIGNED_CONTEXT(("+tol+")) GLOBAL_UNIT_ASSIGNED_CONTEXT(("+mm+","+rad+","+ster+")) REPRESENTATION_CONTEXT('model','3D'))")
    faces=[]
    for loops,ts,kind in obj.oriented:
        bounds=','.join(bound(loop,k) for k,loop in enumerate(loops))
        surf,ok=surface(kind,ts)
        faces.append(ref("ADVANCED_FACE('',("+bounds+"),"+surf+","+logical(ok)+")"))
    shell=ref("CLOSED_SHELL('',("+','.join(faces)+"))")
    body=ref("MANIFOLD_SOLID_BREP('Overhead',"+shell+")")
    loc=ax((0,0,0),(0,S,-C),(-1,0,0))
    rep=ref("ADVANCED_BREP_SHAPE_REPRESENTATION('',("+loc+","+body+"),"+ctx+")")
    ref("SHAPE_DEFINITION_REPRESENTATION("+pds+","+rep+")")
    text="""ISO-10303-21;
HEADER;
FILE_DESCRIPTION(('M5Stack Dial stand / millimetres'),'2;1');
FILE_NAME('Overhead.step','2026-12-29T00:00:00',('Overhead'),(''),'Overhead CAD','Python','');
FILE_SCHEMA(('AUTOMOTIVE_DESIGN'));
ENDSEC;
DATA;
"""
    path.write_text(text+'\n'.join(data)+'\nENDSEC;\nEND-ISO-10303-21;\n',encoding='ascii')

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--out',type=Path,default=Path('build'))
    parser.add_argument('--bore',type=float,default=BORE)
    options=parser.parse_args()
    options.out.mkdir(exist_ok=True,parents=True)
    test_tile().save(options.out/'Look-Up-Test')
    stand(options.bore,False).save(options.out/'Overhead-Plain-v2',step=True)
    stand(options.bore,True).save(options.out/'Overhead-Look-Up-v2',step=True)
