// Original side-profile pixel artwork for Overhead. Rebuild with node Artwork/profiles.js.
// Each design uses an approximate length, body depth, tail height and engine
// diameter, scaled for recognition on a 240 px screen. These are illustrative.
const fs=require('fs'), path=require('path');
const W=172,H=48,S=4;
const catalog=[];
function family(maker,form,depth,tail,engine,variants){
 for(const entry of variants.split(' ')){
  const [code,model,length]=entry.split(':');
  catalog.push({code,name:(maker+' '+model).trim().replaceAll('_',' '),form,d:depth,h:tail,e:engine,L:+length});
 }
}
family('BOEING','b73',3.8,11,2.1,'B733:737-300:33.4 B734:737-400:36.5 B735:737-500:31 B736:737-600:31.2 B737:737-700:33.6 B738:737-800:39.5 B739:737-900:42.1');
family('BOEING','max',3.8,11.5,2.6,'B37M:737_MAX_7:35.6 B38M:737_MAX_8:39.5 B39M:737_MAX_9:42.2 B3XM:737_MAX_10:43.8');
family('BOEING','jumbo',6.5,18.3,3.1,'B741:747-100:70.6 B742:747-200:70.6 B743:747-300:70.6 B744:747-400:70.7 B748:747-8:76.3');
family('BOEING','757',3.8,12.5,2.5,'B752:757-200:47.3 B753:757-300:54.5');
family('BOEING','767',5.1,14.6,2.8,'B762:767-200:48.5 B763:767-300:54.9 B764:767-400ER:61.4');
family('BOEING','777',6.2,17.7,3.9,'B772:777-200:63.7 B77L:777-200LR/F:63.7 B773:777-300:73.9 B77W:777-300ER:73.9 B779:777-9:76.7');
family('BOEING','dream',5.9,15.6,3.5,'B788:787-8:56.7 B789:787-9:62.8 B78X:787-10:68.3');
family('AIRBUS','air',4,11.2,2.3,'A318:A318:31.4 A319:A319:33.8 A320:A320:37.6 A321:A321:44.5');
family('AIRBUS','neo',4,11.2,2.8,'A19N:A319NEO:33.8 A20N:A320NEO:37.6 A21N:A321NEO:44.5');
family('AIRBUS','air',5.6,15.8,2.9,'A306:A300-600:54.1 A310:A310:46.7 A332:A330-200:58.8 A333:A330-300:63.7');
family('AIRBUS','neo',5.6,16.4,3.5,'A338:A330-800:58.8 A339:A330-900:63.7');
family('AIRBUS','quad',5.6,16.4,2.7,'A342:A340-200:59.4 A343:A340-300:63.7 A345:A340-500:67.9 A346:A340-600:75.4');
family('AIRBUS','350',6,16.1,3.6,'A359:A350-900:66.8 A35K:A350-1000:73.8');
family('AIRBUS','super',8.3,23.5,3.9,'A388:A380-800:72.7');
family('AIRBUS','220',3.7,10.9,2.6,'BCS1:A220-100:35 BCS3:A220-300:38.7');
family('EMBRAER','embraer',3.1,9.9,1.95,'E170:170:29.9 E75L:175:31.7 E75S:175:31.7 E190:190:36.2 E195:195:38.7');
family('EMBRAER','neo',3.1,10.2,2.45,'E290:190-E2:36.2 E295:195-E2:41.5');
family('EMBRAER','rear',2.3,6.4,1.45,'E135:ERJ_135:26.3 E145:ERJ_145:29.9');
family('','rear',2.7,7.3,1.6,'CRJ1:CRJ-100:26.8 CRJ2:CRJ-200:26.8 CRJ7:CRJ-700:32.5 CRJ9:CRJ-900:36.4 CRJX:CRJ-1000:39.1');
family('','rear',3.35,8.6,1.9,'MD80:MD-80:45 MD82:MD-82:45 MD83:MD-83:45 MD88:MD-88:45 MD90:MD-90:46.5 B712:BOEING_717-200:37.8');
family('','tri',6,16.6,3.15,'DC10:DC-10:55.6 MD11:MD-11:61.2');
family('GULFSTREAM','biz',2.5,7.3,1.65,'GLF4:GIV:26.9 GLF5:GV:29.4 GLF6:G650:30.4 GA5C:G500:27.8 GA6C:G600:29.3 GA7C:G700:33.5');
family('BOMBARDIER','biz',2.55,7.3,1.55,'CL30:CHALLENGER_300:20.9 CL35:CHALLENGER_350:20.9 CL60:CHALLENGER_600:20.9 GLEX:GLOBAL_EXPRESS:30.3 GL7T:GLOBAL_7500:33.9');
family('CESSNA','biz',1.92,5.1,1.1,'C25A:CITATION_CJ2:14.5 C25B:CITATION_CJ3:15.6 C25C:CITATION_CJ4:16.3 C56X:CITATION_EXCEL:16 C680:CITATION_SOVEREIGN:19.4 C700:CITATION_LONGITUDE:22.3');
family('','prop',2.8,7.7,1.35,'DH8A:DASH_8_100:22.3 DH8C:DASH_8_300:25.7 DH8D:DASH_8_Q400:32.8 AT43:ATR_42-300:22.7 AT46:ATR_42-600:22.7 AT72:ATR_72:27.2 AT76:ATR_72-600:27.2');
family('','tprop',1.9,4.35,1.2,'BE20:KING_AIR_200:13.4 B350:KING_AIR_350:14.2');
family('','high',1.46,2.55,0,'C150:CESSNA_150:7.3 C152:CESSNA_152:7.3 C172:CESSNA_172:8.3 C182:CESSNA_182:8.8 C206:CESSNA_206:8.6 C208:CESSNA_CARAVAN:12.7');
family('','low',1.44,2.6,0,'SR20:CIRRUS_SR20:7.9 SR22:CIRRUS_SR22:7.9 P28A:PIPER_PA-28:7.3 P28R:PIPER_ARROW:7.6 DA40:DIAMOND_DA40:8.1');
family('','single',1.85,3.9,0,'PC12:PILATUS_PC-12:14.4 TBM7:TBM_700:10.6 TBM9:TBM_900:10.7');
family('','heli',2,3.25,0,'R44:ROBINSON_R44:9 AS50:AIRBUS_H125:10.9 EC35:AIRBUS_H135:10.2 B06:BELL_206:9.5 B407:BELL_407:10.6');
family('','generic',4,12,2,'?:UNIDENTIFIED:40');

function render({code,form:f,L,d,h,e}){
 const image=new Uint8Array(W*H*S*S);
 // Polygon rasterizer, working in physical screen coordinates at 4x.
 function poly(value, ...a){
  let ymin=H,ymax=0;
  for(let i=1;i<a.length;i+=2){ymin=Math.min(ymin,a[i]);ymax=Math.max(ymax,a[i]);}
  for(let row=Math.max(0,Math.floor(ymin*S));row<Math.min(H*S,Math.ceil(ymax*S));row++){
   let y=(row+.5)/S, cut=[];
   for(let i=0,j=a.length-2;i<a.length;j=i,i+=2){
    if((a[i+1]>y)!=(a[j+1]>y))cut.push(a[i]+(a[j]-a[i])*(y-a[i+1])/(a[j+1]-a[i+1]));
   }
   cut.sort((a,b)=>a-b);
   for(let i=0;i<cut.length;i+=2){
    let lo=Math.max(0,Math.round(cut[i]*S)),hi=Math.min(W*S,Math.round(cut[i+1]*S));
    if(hi>lo)image.fill(value,row*W*S+lo,row*W*S+hi);
   }
  }
 }
 const box=(v,x,y,w,h)=>poly(v,x,y,x+w,y,x+w,y+h,x,y+h);
 const oval=(v,x,y,a,b)=>poly(v,...Array.from({length:30},(_,i)=>[x+a*Math.cos(i*Math.PI/15),y+b*Math.sin(i*Math.PI/15)]).flat());
 const light=['low','high','single'].includes(f), heli=f==='heli',turbo=['prop','tprop'].includes(f);
 if(f==="super")h=20.1; // Compress the tall fin slightly to preserve both window rows at small scale.
 const size=Math.min(166,89+L*1.25,40*L/h);
 const x=t=>W/2+(t-.5)*size, D=d*size/L, E=e*size/L;
 const y=t=>24+t*D;
 const P=(v,...pts)=>poly(v,...pts.map((a,i)=>i%2?y(a):x(a)));
 if(f==='generic'){
  // Ambiguous contact, intentionally a radar symbol rather than a specific jet.
  for(let r of [19,12,5]) {oval(6,86,24,r,r);oval(0,86,24,r-1,r-1);}
  box(10,85.5,1,1,46);box(10,63,23.5,46,1);oval(15,86,24,3,3);
 } else if(heli){
  box(10,x(.32),6,2,11);box(15,x(-.09),5,size*.84,1.4);
  P(12,.26,-.35,.94,-.15,.97,-.03,.34,.21);P(14,.82,-.1,.91,-.68,.965,-.68,.925,-.07,.96,.32,.93,.32);
  oval(12,x(.91),22,7,7);oval(0,x(.91),22,5.8,5.8);box(13,x(.91)-.6,16,1.2,12);box(13,x(.91)-6,21.5,12,1);
  oval(15,x(.24),25,22,11);oval(13,x(.32),17,13,5);oval(3,x(.17),24,9,7);box(3,x(.28),18,7,10);
  box(11,x(.15),34,2,5);box(11,x(.35),34,2,5);box(15,x(.06),38,size*.4,1.6);
 } else if(light){
  const high=f==='high', t=f==='single', long=code==='C208';
  const c=t?.33:long?.24:.21, end=t||long?.62:.46;
  P(14,.04,-.1,c-.06,-.2,c,-.46,end-.06,-.46,end+.06,-.25,.94,-.17,.99,-.12,.97,-.04,.6,.18,end,.36,.12,.36,.04,.16);
  P(13,.72,-.11,.88,-.98,.934,-.98,.965,-.09);
  P(7,.79,-.43,.91,-.92,.94,-.59,.8,-.33);
  P(3,c-.04,-.2,c+.01,-.4,c+.08,-.4,c+.08,-.12,c-.04,-.12);
  for(let xx=c+.1;xx<end-.05;xx+=.068)box(3,x(xx),y(-.39),size*.05,D*.25);
  if(high){
    P(10,c-.09,-.46,end-.08,-.56,end+.06,-.41,c-.09,-.38);
    P(6,c+.04,.33,c+.2,-.42,c+.22,-.42,c+.055,.34);
    for(let xx of [.135,.44]){box(10,x(xx),y(.3),1.6,5);oval(13,x(xx),y(.3)+5,2.6,2.3);}
  } else P(6,.21,.2,.57,.08,.65,.16,.48,.3);
  let pos=code==='PC12'?-.92:-.13;
  P(9,.8,pos,.97,pos-.095,1.02,pos-.05,.88,pos+.05);
  oval(11,x(.034),24,1.15,Math.min(16,D*.76));oval(15,x(.035),24,4,2);
 } else {
  const rear=f==='rear'||f==='biz', big=f==='super', jumbo=f==='jumbo';
  const bodyY=24+h*size/L*.5-D*.57-E*.27;
  const top=bodyY-D/2,bottom=bodyY+D/2,fin=Math.max(2,bottom+E*.55-h*size/L);
  const ttail=rear||turbo;
  const wing=(f==='dream'||f==='350')?.74:turbo?.56:.69;
  const tip=top-(f==='dream'?D*.6:f==='350'?D*.45:0);
  // Fin, rudder accent, tailplane and swept far wing.
  const A=(v,...pts)=>poly(v,...pts.map((a,i)=>i%2?a:x(a)));
  A(13,.72,bodyY,.817,top+.5,.912,fin,.956,fin,.965,bodyY);
  A(7,.84,top,.928,fin+2,.953,fin+2,.86,top+1);
  A(15,.907,fin+1.3,.912,fin,.956,fin,.956,fin+1.3);
  if(ttail) A(11,.852,fin+1.5,.936,fin-1,1.015,fin-.6,.996,fin+1.7);
  if(f==='tri') {box(14,x(.805),top-E*.55,.112*size,E*.93);box(4,x(.805)+1,top-E*.51,1,E*.78);}
  const air=['air','neo','350','220','super'].includes(f);
  const nose=(air?1.24:1.48)*D/size;
  
  const N=x(0),b=bodyY;
  A(15,0,b+1,.012,b-.045*D,nose*.37,b-.18*D,nose*.59,top+D*.09,nose,top,.76,top,.88,top+D*.12,1,b-.08*D,1,b+.02*D,.91,b+.09*D,.805,b+.35*D,.74,bottom,nose,bottom,nose*.56,bottom-D*.04,nose*.19,b+.3*D,.005,b+.18*D);
  A(11,.03,b+D*.29,.16,b+D*.38,.75,b+D*.37,.93,b,.991,b-.02*D,.815,b+.36*D,.75,bottom,.10,bottom,.055,b+.43*D);
  if(jumbo) {
   const upper=['B741','B742'].includes(code)?.24:code==='B748'?.396:.357;
   A(15,.019,b-.02*D,.041,top-.18*D,.067,top-.38*D,.105,top-.46*D,upper-.07,top-.46*D,upper-.037,top-.35*D,upper,top-.04*D,upper+.025,top+.08*D,.09,b);
   for(let xx=x(.124);xx<x(upper-.055);xx+=3)box(3,xx,top-.27*D,1.45,1.6);
  }
  const cockpit=jumbo?top-.27*D:big?b-.15*D:top+.15*D;
  const cx=jumbo?x(.057):N+nose*size*.51;
  poly(2,cx,cockpit+2,cx+2.7,cockpit,cx+6.4,cockpit,cx+7.1,cockpit+2,cx+3,cockpit+1.7);
  box(12,cx+3.2,cockpit,.8,2);
  const row=big?b+.03*D:b-(jumbo?.04:.115)*D;
  const pitch=f==='biz'?5.8:2.9;
  for(let xx=cx+10;xx<x(rear?.695:.799);xx+=pitch) {
    if(Math.abs(xx-x(.46))>2)box(3,xx,row,f==='biz'?3.1:1.45,f==='biz'?2.6:1.65);
    if(big)box(4,xx,top+D*.218,1.5,1.65);
  }
  for(let xx of [cx+7.5,x(rear?.68:.806)])box(7,xx,row-.8,1.1,D*.35);
  if(!ttail) A(7,.833,b,.967,top-.7,1.01,top-.7,.918,b+.4);
  if(turbo){
    let a=f==='prop'?top+.6:bottom-1;
    A(7,.295,a,.47,a-2,.56,a,.44,a+2,.30,a+2);
    oval(12,x(.337),a+1,10,3);oval(15,x(.255),a+1,1,Math.min(D*.91,12));
  }else{
    const wy=rear?b+D*.24:b+D*.18;
    A(7,rear?.51:.345,wy,wing,tip,wing+.029,tip,.572,bottom-.8,.443,bottom+.45);
    if(['max','neo','b73','220','350'].includes(f)) A(9,wing-.01,tip+.5,wing+.022,tip-4,wing+.031,tip-4,wing+.024,tip+1);
    function jet(xpos,yy,scale){
      let xx=x(xpos),a=E*scale,w=a*(rear?2.0:1.57);
      if(!rear)poly(8,xx+3,yy,xx+w*.6,b+1,xx+w*1.43,b,xx+w*.76,yy+.3*a);
      box(7,xx+w*.62,yy-.32*a,w*.52,a*.64);
      poly(3,xx,yy-a*.5,xx+w*.55,yy-a*.55,xx+w,yy-a*.23,xx+w,yy+.23*a,xx+w*.59,yy+.52*a,xx,yy+.46*a);
      poly(15,xx+.6,yy-a*.4,xx+w*.57,yy-a*.44,xx+w*.88,yy-a*.21,xx+w*.88,yy+.23*a,xx+w*.57,yy+.42*a,xx+.6,yy+.42*a);
      box(6,xx+1.8,yy-.34*a,1,a*.64);
      box(10,xx+3,yy+.15*a,w*.48,1.4);
    }
    if(big||jumbo||f==='quad')jet(.533,bottom+E*.14,.9);
    jet(rear?.698:f==='max'?.284:.303,rear?b+.3:bottom+E*.19,1);
  }
 }
 const runs=[];
 for(let j=0;j<H;j++){
  let previous=0,start=0;
  for(let i=0;i<=W;i++){
   let sum=0;
   if(i<W)for(let dy=0;dy<S;dy++)for(let dx=0;dx<S;dx++)sum+=image[(j*S+dy)*W*S+i*S+dx];
   let c=Math.round(sum/S/S);
   if(c!==previous){ if(previous)runs.push(start,j,i-start,previous);previous=c;start=i; }
  }
 }
 return runs;
}
let output=['#pragma once','#include <stdint.h>','// Generated by Artwork/profiles.js. Each span stores x, y, width and mint intensity.','namespace airframes {','struct Profile { const char *code,*name; const uint8_t *spans; uint16_t count; };'];
let entries=[],unique=new Map(),bytes=0;
for(const spec of catalog){
 let data=render(spec),key=data.join(','),id=unique.get(key);
 if(!id){
  id='shape'+unique.size;unique.set(key,id);bytes+=data.length;
  output.push('static const uint8_t '+id+'[] = {');
  for(let i=0;i<data.length;i+=40)output.push(data.slice(i,i+40).join(',')+',');
  output.push('};');
 }
 entries.push('  {"'+spec.code+'","'+spec.name+'",'+id+','+data.length/4+'},');
}
output.push('static const Profile list[] = {',...entries,'};','} // namespace airframes','');
fs.writeFileSync(path.join(__dirname,'../Overhead/Profiles.h'),output.join('\n'));
console.log(catalog.length-1,'types,',unique.size-1,'distinct aircraft images,',bytes,'bytes');
