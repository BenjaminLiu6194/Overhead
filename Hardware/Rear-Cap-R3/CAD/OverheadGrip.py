"""Rear cap R3 for Overhead / M5 Dial. Units mm. Run with CadQuery 2.8.
The test part is a full cap with only the central disc cut out.
"""
from pathlib import Path
from math import cos, sin, radians
import cadquery as cq
OUT=Path('out')
BACK=1.6
DEPTH=10.4
H=BACK+DEPTH
OUTER=26.0
BORE=22.2
WINDOW=25.02
USB=16.0
WIDTH=1.70
ARC=45.0
PAD=20.2             # 40.4 mm free diameter at the raised ribs
DROP=1.18            # inward curve makes room for the arm to move
TIP=4.55
PITCH=2.60           # axial spacing of two short contact ribs
CLOCK=(50.,130.)
def polar(r,t):
    a=radians(t)
    return (r*sin(a),r*cos(a))
def sector(r0,r1,start,stop,z0,z1):
    p=lambda r,a:polar(r,a)
    mid=(start+stop)/2
    return (cq.Workplane('XY',origin=(0,0,z0)).moveTo(*p(r0,start))
        .threePointArc(p(r0,mid),p(r0,stop)).lineTo(*p(r1,stop))
        .threePointArc(p(r1,mid),p(r1,start)).close().extrude(z1-z0))
def opening(location):
    # This pocket goes right through the rear face and follows the spring.
    return sector(19.60,WINDOW,location-ARC,location+TIP+3.5,-1,H+1).edges('|Z').fillet(.48)
def revolve(pts):
    return (cq.Workplane('XZ').polyline(pts).close().revolve(360,(0,0),(0,1))
            .rotate((0,0,0),(0,0,1),90))
def beam(location):
    # Curved, full-height flexure. Root flares gradually into the rim.
    angles = [-1.35,0,1,2.25,4,6,8.25,11,14,17,20,23,26,29,32,35,38,41,44,47,ARC+TIP-.65]
    def curve(q,out):
        t=max(0,q/ARC)
        f=t*t*(3-t)/2 if t<1 else 1+1.5*(t-1)
        r=BORE-DROP*f
        if out: r+=WIDTH+.43*max(0,1-max(q,0)/7)**2
        return polar(r,location-ARC+q)
    a=[curve(q,False) for q in angles]
    b=[curve(q,True) for q in reversed(angles)]
    # Planar bevels leave a clean free end, including on the first layer.
    tipin=BORE-DROP*(1+1.5*TIP/ARC)
    return (cq.Workplane('XY').moveTo(*a[0]).spline(a[1:],includeCurrent=True)
        .lineTo(*polar(tipin+.27,location+TIP))
        .lineTo(*polar(tipin+WIDTH-.24,location+TIP))
        .lineTo(*b[0]).spline(b[1:],includeCurrent=True).close().extrude(H))
def ribs(location):
    # Two narrow rounded-edge lands separated by a relief, with an entry ramp.
    # All Z stations below are distances into the cup from its open end.
    pad_base=PAD+.35
    d=2.10
    z=[(.65,21.65),(d-.20,PAD),(d+.20,PAD),(d+.60,pad_base),
       (d+PITCH-.60,pad_base),(d+PITCH-.20,PAD),(d+PITCH+.20,PAD),
       (d+PITCH+1.88,21.65)]
    # Back of pad intersects the spring throughout this short arc.
    w=(cq.Workplane('XZ').polyline([(r,H-h) for h,r in z]).close()
         .revolve(6.8,(0,0),(0,1)))
    return w.rotate((0,0,0),(0,0,1),90-location-3.4)
def body():
    p=[(0,0),(OUTER-.2,0),(OUTER,.2),(OUTER,H-.25),
       (OUTER-.25,H),(BORE,H),(BORE,BACK),(0,BACK)]
    w=revolve(p)
    notch=(cq.Workplane('XY').box(USB,22,H+2,centered=(True,True,False))
          .translate((0,-26,BACK)).edges('|Y and <Z').fillet(1.4))
    w=w.cut(notch)
    ramp=revolve([(0,H-1.95),(PAD,H-1.95),(22.0,H),(22.0,H+1),(0,H+1)])
    for loc in CLOCK:
        hole=opening(loc)
        w=w.cut(hole).cut(hole.mirror('YZ'))
        bar=beam(loc).union(ribs(loc)).cut(ramp)
        assert len(bar.solids().vals())==1 and bar.val().isValid()
        w=w.union(bar).union(bar.mirror('YZ'))
    return w.clean()


def jet(w):
    # A shallow, single-colour, nose-up aircraft deboss on the bed face.
    side = [(0,7.4),(.39,7.1),(.7,6.32),(.78,5.28),(.78,2.16),
            (6.94,-.95),(6.94,-2.1),(.75,.34),(.57,-4.65),
            (2.74,-5.98),(2.74,-6.89),(.52,-6.36),(.34,-7.08)]
    pts = side + [(-x,y) for x,y in reversed(side[1:])]
    cutter = cq.Workplane('XY',origin=(0,0,-1)).polyline(pts).close().extrude(1.4)
    return w.cut(cutter).clean()

def save(w, name, step=True):
    solids = w.solids().vals()
    assert len(solids)==1 and solids[0].isValid(), name
    s = solids[0]
    print(name,round(s.Volume(),2),'mm^3',len(s.Faces()),'faces',flush=True)
    s.exportStl(str(OUT/(name+'.stl')), tolerance=.008,angularTolerance=.045,relative=False)
    if step: s.exportStep(str(OUT/(name+'.step')))


if __name__=='__main__':
    OUT.mkdir(exist_ok=True)
    base=body()
    save(base,'Grip-R3-Plain',False)
    cap=jet(base)
    save(cap,'Grip-R3-Cap')
    ring=cap.cut(cq.Workplane('XY',origin=(0,0,-1)).circle(18.75).extrude(H+2))
    save(ring,'Grip-R3-Test',False)
