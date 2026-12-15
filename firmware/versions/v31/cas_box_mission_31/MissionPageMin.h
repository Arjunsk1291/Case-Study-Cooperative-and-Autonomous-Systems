#pragma once
// [v20_A12] MissionPageMin - minimal phone dashboard (default, CAS_FULL_DASH 0). Source only, NOT compiled:
// MissionPageMinGz.h is generated from it (deliverables/HANDOVER/v20_tests/A12/gz_min.py). Full page: MissionPage.h.
// Kept: start, stop, finish, resume, take over, mission questions (turn/on1m only in the ask state = auto turn off,
// I->K->H, l4look), manual pad [v21_C8: /*FULL{*/../*}FULL*/ and <!--FULL{-->..<!--}FULL--> parts are stripped by C8/gz_min_c8.py unless CAS_FULL_DASH=1 is passed], tap status + Cancel, logs, status chips, driven/ahead numbers.
static const char kMissionPageMin[] PROGMEM = R"rawpage(<!DOCTYPE html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1">
<title>Mission v31</title><style>
*{box-sizing:border-box}body{margin:0;font-family:system-ui,sans-serif;background:#0f1419;color:#e6e6e6;padding-bottom:110px}
.wrap{max-width:560px;margin:0 auto;padding:10px}h1{font-size:20px;margin:6px 0 8px}
.chips span{display:inline-block;padding:3px 9px;border-radius:12px;margin:2px;font-size:13px;background:#2a2f36}
.ok{background:#1f5f3a!important}.bad{background:#7a2525!important}.rec{background:#a33!important}
.card{background:#1a2027;border-radius:12px;padding:12px;margin:10px 0}
.big{font-size:23px;font-weight:700}.small{font-size:13px;color:#9aa4ad}
.q{background:#24324a;border:2px solid #4ea1ff;border-radius:10px;padding:10px;margin-top:10px;font-size:17px}
.nums{display:grid;grid-template-columns:1fr 1fr;gap:8px;margin-top:10px}.nums div{background:#141a20;border-radius:8px;padding:8px}
.nums b{display:block;font-size:24px}
button,.pad,.chips,summary{-webkit-user-select:none;user-select:none;-webkit-touch-callout:none;-webkit-tap-highlight-color:transparent}
button{font-size:17px;padding:13px;border-radius:10px;border:0;background:#2f6fd0;color:#fff;width:100%;margin:5px 0}
button.g{background:#2a8a4a}button.o{background:#3a4656}button:disabled{background:#3a3f46;color:#888}
#stop{position:fixed;left:10px;right:10px;bottom:10px;max-width:540px;margin:0 auto;background:#c62828;font-size:24px;padding:20px;font-weight:700}
details{background:#1a2027;border-radius:12px;padding:10px 12px;margin:10px 0}summary{font-size:17px;font-weight:600}
.pad{display:grid;grid-template-columns:1fr 1fr 1fr;gap:8px;margin-top:8px}.pad button{padding:24px 0;font-size:26px;background:#3a4656;touch-action:none;user-select:none}
table{width:100%;font-size:13px;border-collapse:collapse}td{padding:4px;border-bottom:1px solid #2a2f36}
</style></head><body><div class="wrap">
<h1>Mission v31</h1>
<div id="snB" style="display:none;background:#ff7a00;color:#111;font-weight:800;font-size:22px;text-align:center;border-radius:10px;padding:10px;margin:6px 0">SNOW FALLBACK ACTIVE</div>
<div id="dials" style="display:flex;gap:4px;flex-wrap:wrap;justify-content:center"></div><div class="small" id="wh">wheels: -</div><div class="small"><button onclick="imuCal()">Calibrate IMU (rover still, flat)</button> <span id="imuS"></span></div>
<script>function imuCal(){fetch('/setup?j=1&level=1',{cache:'no-store'}).then(r=>r.json()).then(j=>{document.getElementById('imuS').textContent=j.msg})}
const DL=['Left wheel','Right wheel','Overall'];
function dP(a,r){a*=Math.PI/180;return[70+r*Math.cos(a),70-r*Math.sin(a)]}
function dA(v){return 210-240*(Math.max(-0.2,Math.min(0.5,v))+0.2)/0.7}
function dArc(a1,a2,r){const p=dP(a1,r),q=dP(a2,r);return 'M'+p[0].toFixed(1)+' '+p[1].toFixed(1)+' A'+r+' '+r+' 0 '+((a1-a2)>180?1:0)+' 1 '+q[0].toFixed(1)+' '+q[1].toFixed(1)}
function dialsInit(){let h='';for(let i=0;i<3;i++){let t='';for(let k=-4;k<=10;k++){const v=k*0.05,a=dA(v),mj=k%2==0,p=dP(a,53),q=dP(a,mj?43:47);
 t+='<line x1="'+p[0].toFixed(1)+'" y1="'+p[1].toFixed(1)+'" x2="'+q[0].toFixed(1)+'" y2="'+q[1].toFixed(1)+'" stroke="'+(v<-0.001?'#e5484d':'#c8d0d8')+'" stroke-width="'+(mj?2:1)+'"/>';
 if(mj){const l=dP(a,34);t+='<text x="'+l[0].toFixed(1)+'" y="'+(l[1]+3).toFixed(1)+'" font-size="8" fill="'+(v<-0.001?'#e5484d':'#9aa4ad')+'" text-anchor="middle">'+v.toFixed(1)+'</text>'}}
 h+='<svg viewBox="0 0 140 124" width="150" height="133" aria-label="'+DL[i]+' speed dial"><path d="'+dArc(210,-30,58)+'" fill="none" stroke="#2a2f36" stroke-width="7"/><path d="'+dArc(210,dA(0),58)+'" fill="none" stroke="#5a2326" stroke-width="7"/><path id="dA'+i+'" d="" fill="none" stroke="#4cd07d" stroke-width="7"/>'+t
 +'<line id="dN'+i+'" x1="70" y1="70" x2="70" y2="24" stroke="#f2f2f2" stroke-width="3" stroke-linecap="round"/><circle cx="70" cy="70" r="5" fill="#f2f2f2"/><text id="dV'+i+'" x="70" y="101" font-size="15" font-weight="bold" fill="#f2f2f2" text-anchor="middle">-</text><text x="70" y="110" font-size="7" fill="#9aa4ad" text-anchor="middle">m/s</text><text x="70" y="121" font-size="10" fill="#c8d0d8" text-anchor="middle">'+DL[i]+'</text></svg>'}
 document.getElementById('dials').innerHTML=h}
function dialSet(i,v){const a=dA(v),q=dP(a,48),n=document.getElementById('dN'+i),r=v<-0.005,c=r?'#e5484d':'#f2f2f2';n.setAttribute('x2',q[0].toFixed(1));n.setAttribute('y2',q[1].toFixed(1));n.setAttribute('stroke',c);
 document.getElementById('dA'+i).setAttribute('d',v>0.005?dArc(dA(0),a,58):'');const t=document.getElementById('dV'+i);t.textContent=v.toFixed(2);t.setAttribute('fill',c)}
dialsInit();
function whUpd(){try{const w=M.w||[0,0,0,0],k=1.03;dialSet(0,w[2]*k);dialSet(1,w[3]*k);dialSet(2,(w[2]+w[3])/2*k);
 document.getElementById('wh').textContent='cmd L '+w[0].toFixed(2)+' R '+w[1].toFixed(2)+(M.gc!==undefined?' | gyro cal '+M.gc+'/3':'')+' | Snow: '+(M.snow?'Auto':'Off');
 document.getElementById('snB').style.display=M.sna?'block':'none'}catch(e){}}
setInterval(whUpd,250);setInterval(()=>{if(document.getElementById('imuS').textContent)fetch('/setup?j=1',{cache:'no-store'}).then(r=>r.json()).then(j=>{document.getElementById('imuS').textContent=j.msg+' gyro '+j.cal[1]+'/3 pitch '+j.pitch.toFixed(1)+' roll '+j.roll.toFixed(1)})},2000)</script>
<div class="small">Box number <b id="boxNo">?</b> &middot; <a href="/setup">change box number (setup)</a></div><script>fetch('/setup?j=1',{cache:'no-store'}).then(r=>r.json()).then(j=>{document.getElementById('boxNo').textContent=j.no;});</script>
<div class="chips"><span id="cR">Rover</span><span id="cI">IMU</span><span id="cL">LiDAR</span><span id="cB">Battery</span><span id="cG">GPS</span><span id="cLog">Log</span><span id="cN">Page</span><span id="cT">Tap start: off</span><button id="tapX" style="display:none;padding:4px 12px;margin:2px">Cancel</button></div>
<div class="card"><div class="big" id="state">-</div><div class="small" id="msg"></div>
<div class="q" id="qbox" style="display:none"><div id="qtext"></div><div id="qbtn"></div></div>
<div id="actions"></div>
<!--FULL{--><div class="nums"><div><span class="small">driven</span><b id="dist">-</b></div><div><span class="small">ahead (LiDAR)</span><b id="front">-</b></div></div><!--}FULL--></div>
<div class="card"><b>Speed</b> <span class="small">(commanded + ramped, no encoders)</span><div style="display:flex;align-items:center;gap:10px"><svg viewBox="0 0 120 70" width="130" height="76"><path d="M10 62 A50 50 0 0 1 110 62" fill="none" stroke="#2a2f36" stroke-width="10"/><path id="spArc" d="M10 62 A50 50 0 0 1 110 62" fill="none" stroke="#4cd07d" stroke-width="10" stroke-dasharray="0 158"/><line id="spNeedle" x1="60" y1="62" x2="60" y2="18" stroke="#e6e6e6" stroke-width="3" stroke-linecap="round"/><text x="10" y="70" fill="#9aa4ad" font-size="8">0</text><text x="98" y="70" fill="#9aa4ad" font-size="8">0.5</text></svg>
<div><b id="spNow" style="font-size:26px">-</b> <span class="small">m/s</span><div class="small" id="spW">-</div></div></div></div>
<details id="manBox"><summary>Manual drive (hold a button) - always logged</summary>
<div class="small">Speed <select id="mSpd"><option>0.15</option><option selected>0.20</option><option>0.25</option><option>0.30</option></select> m/s. &#8630;/&#8631; = curved arc (never on the spot). RAMP: 0 &rarr; speed in 3 s. Release = ramped stop.</div>
<div class="pad"><span></span><button data-l="1" data-r="1">&#9650;</button><span></span>
<button data-l="0.4" data-r="1">&#8630;</button><button id="rampB" style="background:#2a6a8a;font-size:16px">RAMP 3 s</button><button data-l="1" data-r="0.4">&#8631;</button>
<button data-l="-0.3" data-r="-0.75">&#8601;</button><button data-l="-0.75" data-r="-0.75">&#9660;</button><button data-l="-0.75" data-r="-0.3">&#8600;</button></div></details>
<div id="tmBig" style="display:none;font-size:34px;font-weight:700;text-align:center;background:#2a8a4a;border-radius:12px;padding:12px;margin:10px 0"></div>
<div class="card"><b>Driving mode: <span id="dm">-</span></b> <span class="small" id="dmMsg"></span>
<div style="display:flex;gap:6px"><button class="o" onclick="dmSet(1)">Snow: Auto</button><button class="o" onclick="dmSet(0)">Snow: Off</button></div></div>
<div class="card"><b>Clock &amp; timer start</b> <span class="small" id="tmClock">-</span><div class="small" id="tmInfo"></div>
<div style="display:flex;gap:6px;margin-top:6px"><input id="tmMin" type="number" min="0" placeholder="min" style="width:70px;font-size:18px"><input id="tmSec" type="number" min="0" placeholder="s" style="width:70px;font-size:18px"><button class="g" onclick="tmIn()">Start in</button></div>
<div style="display:flex;gap:6px;margin-top:6px"><input id="tmHm" type="time" style="font-size:18px"><button class="g" onclick="tmAt()">Start at (Europe time)</button></div>
<button class="o" id="tmOff" style="background:#7a2525;display:none" onclick="tmOff()">Abort countdown</button></div>
<div class="card"><b>Log</b> <span class="small" id="lgInfo"></span>
<!--FULL{--><div style="display:flex;gap:8px"><button class="o" id="lgStart">Start log</button><button class="o" id="lgStop">Stop log</button><button class="o" id="lgMark">Mark</button></div><!--}FULL-->
<table id="files"></table><!--FULL{--><button class="o" id="lgClr" style="background:#7a2525">Delete all logs</button><!--}FULL--></div>
</div>
<button id="stop">&#9632; STOP</button>
<script>
const $=id=>document.getElementById(id);let M=null,G=null,T=null;
const tmq=q=>{$('tmInfo').textContent='sending to the box ...';fetch('/tmr/set?'+q+'&now='+Math.floor(Date.now()/1000),{cache:'no-store'}).then(()=>setTimeout(poll,300)).catch(()=>{$('tmInfo').textContent='not sent: no connection to the box';});};
function tmIn(){const s=(+$('tmMin').value||0)*60+(+$('tmSec').value||0);if(s>=5)tmq('in='+s);else alert('at least 5 s');}
function tmAt(){const v=$('tmHm').value;if(v)tmq('hm='+v);}
function dmSet(v){fetch('/mode?snow='+v,{cache:'no-store'}).then(r=>r.json()).then(j=>{$('dmMsg').textContent=j.msg;poll();}).catch(()=>{$('dmMsg').textContent='not sent';});}
function tmOff(){fetch('/tmr/off',{cache:'no-store'}).then(poll);}
function tmRender(){if(!T)return;const src=['no clock','phone clock','GPS'][T.src]||'';$('tmClock').textContent=T.src?(T.loc+' '+T.zone+' ('+src+(T.src==2?', '+T.sats+' sat':'')+')'):'no clock yet (no GPS fix, phone not sent)';const l=T.left,f=x=>String(x).padStart(2,'0');$('tmInfo').textContent=(T.on?('start at '+T.atl+' '+T.zone+' - in '+f(Math.floor(l/3600))+':'+f(Math.floor(l/60)%60)+':'+f(l%60)+(T.rdy?'':' (not ready: '+T.why+')')):'')+(T.msg?(T.on?' | ':'')+T.msg:'');$('tmOff').style.display=T.on?'':'none';const b=$('tmBig');b.style.display=T.on?'':'none';if(T.on)b.textContent=l>0?('START IN '+(l>=3600?f(Math.floor(l/3600))+':':'')+f(Math.floor(l/60)%60)+':'+f(l%60)):(T.rdy?'STARTING':'NOT READY: '+T.why);}
const PID=Math.floor(Math.random()*1e9);let seq=0,holdT=null;
function chip(id,ok,t,cls){const e=$(id);e.textContent=t;e.className=cls||(ok?'ok':'bad');}
const cmd=c=>fetch('/mis/cmd?c='+c,{cache:'no-store'}).then(poll);
function btn(t,c,cl){return "<button class='"+(cl||'')+"' onclick=\"cmd('"+c+"')\">"+t+"</button>";}
async function dl(n){try{const b=await (await fetch('/log/file?name='+n,{cache:'no-store'})).blob();const a=document.createElement('a');a.href=URL.createObjectURL(b);a.download=n;document.body.appendChild(a);a.click();a.remove();}catch(e){alert('download failed');}}
function gauge(){const v=Math.max(0,Math.min(0.5,Math.abs(M.outV||0)*1.03)),f=v/0.5,a=Math.PI*(1-f);$('spArc').setAttribute('stroke-dasharray',(157*f).toFixed(1)+' 158');$('spNeedle').setAttribute('x2',(60+44*Math.cos(a)).toFixed(1));$('spNeedle').setAttribute('y2',(62-44*Math.sin(a)).toFixed(1));$('spNow').textContent=v.toFixed(2);if(M.w)$('spW').textContent='L '+M.w[2].toFixed(2)+'  R '+M.w[3].toFixed(2)+' (cmd '+M.w[0].toFixed(2)+' / '+M.w[1].toFixed(2)+')';}
function render(){try{gauge();}catch(e){}if(!M||!G)return;const st=M.st;
 chip('cR',M.rover,'Rover '+(M.rover?'OK':'--'));chip('cI',M.imu,'IMU '+(M.imu?'OK':'--'));chip('cL',M.lidar,'LiDAR '+(M.lidar?'OK':'--'));
 chip('cB',M.batt>11.3,'Battery '+(M.batt>0?M.batt.toFixed(1)+' V':'?'));
 {const t=M.tap||[0,0,0];chip('cT',t[0]>0,t[0]==2?'3 taps - starting in '+t[2]+' s':(t[0]?'Tap start: taps '+t[1]+'/3'+(t[4]?' (last '+t[4]+')':''):'Tap start: off'),t[0]==2?'rec':(t[0]?'ok':''));$('tapX').style.display=t[0]==2?'':'none';}
 chip('cG',M.gps,'GPS '+M.sats+' sat');chip('cLog',G.active,G.active?('REC '+G.file):'Log off',G.active?'rec':(G.err?'bad':''));
 $('dm').textContent=M.snow?(M.sna?'Auto - SNOW FALLBACK ACTIVE':'Auto (Normal, snow fallback ready)'):'Off (Normal only)';$('dm').style.color=M.sna?'#ff7a00':'';
 $('state').textContent=M.state;$('state').style.color=[1,3,7,8,14,15,16,19].includes(st)?'#4cd07d':([2,6,10].includes(st)?'#4ea1ff':([9,12].includes(st)?'#e0b030':''));
 $('msg').textContent=(M.msg||'')+(M.leg==2&&M.cp!=null?' | Open Sea checkpoint: '+['start (board / wall behind)','store front on the left','past the store front (building / end wall)'][M.cp||0]+(M.sb?' - board close right, easing left':'')+(M.ke!=null?' | snow e '+M.ke+' m, sigma '+M.ks:''):'');
 const q=M.q;$('qbox').style.display=q?'block':'none';$('qtext').textContent=q;
 let qb='';/*FULL{*/if(st==2)qb=btn('Turn RIGHT here','turn','g')+btn('Drive on 1 m','on1m')+btn('Manual','manual','o');/*}FULL*/
 if(st==10&&M.msg.startsWith('PARKED at H'))qb=btn('Finish (save log)','finish','g');/*FULL{*/if(st==10)qb=(M.l4q=='1'?btn('Yes - drive on slowly, look for the I wall','l4look','g'):'')+btn('Finish (save log)','finish','g')+btn('Manual','manual','o');/*}FULL*/
 /*FULL{*/if(M.ihask=='1'&&st==9)qb=btn('Continue I -> K -> H','ihgo','g')+btn('Manual','manual','o');/*}FULL*/$('qbtn').innerHTML=qb;
 let a='';if(st==0||st==13||st==19)a=btn('Start mission (leg 1)','start','g');/*FULL{*/if(st==0||st==13||st==19)a+=btn('Manual drive + log','manual','o');/*}FULL*/
 /*FULL{*/if([1,3,4,7,8,9,14,15,16].includes(st))a=btn('Take over manually','manual','o');/*}FULL*/
 /*FULL{*/if(M.ihask=='1'&&(st==11||st==12))a=btn('Start I -> K -> H here (manual)','ihgo','g');/*}FULL*/if(st==12)a+=btn('Resume','resume','g');/*FULL{*/if(st==12)a+=btn('Manual','manual','o')+btn('Finish (save log)','finish','o');/*}FULL*/
 if(st==11)a=btn('Resume autonomous ('+M.prev+')','resume','g');/*FULL{*/if(st==11)a+=btn('Finish (save log)','finish','o');/*}FULL*/
 $('actions').innerHTML=a;
 /*FULL{*/$('dist').textContent=(M.leg==2?M.dist2:M.dist).toFixed(1)+' m';$('front').textContent=M.front>=9.9?'> 9 m':M.front.toFixed(2)+' m';/*}FULL*/
 $('lgInfo').textContent=(G.active?'recording '+G.file+', '+G.recs+' records ('+Math.round(G.recs/4)+' s)':'not recording')+' | '+G.usedKB+'/'+G.totalKB+' kB'+(G.err?' | '+G.err:'');
 let t='';G.files.forEach(f=>{t+='<tr><td>'+f[0]+'</td><td>'+f[1]+' kB</td><td>'+((G.active&&f[0]==G.file)?'(recording)':"<button class='o' style='padding:6px;margin:0' onclick=\"dl('"+f[0]+"')\">download</button>")+'</td></tr>';});$('files').innerHTML=t;
 }
async function poll(){fetch('/tmr/status',{cache:'no-store'}).then(r=>r.json()).then(j=>{T=j;try{tmRender();}catch(e){$('tmInfo').textContent='timer page error: '+e.message;}}).catch(()=>{$('tmInfo').textContent='timer: no answer from the box';});
try{[M,G]=await Promise.all(['/mis/status','/log/status'].map(u=>fetch(u,{cache:'no-store'}).then(r=>r.json())));chip('cN',1,'Page OK');try{render();}catch(e){$('msg').textContent='page error: '+e.message;}
}catch(e){chip('cN',0,'Page: no box');}}
setInterval(poll,500);poll();
setInterval(()=>{if(M&&M.st!=0&&M.st!=13&&!document.hidden)fetch('/mis/alive',{cache:'no-store'}).catch(()=>{});},250);
$('stop').onclick=()=>cmd('stop');$('tapX').onclick=()=>fetch('/mis/tapoff',{cache:'no-store'}).then(poll);
/*FULL{*/$('lgStart').onclick=()=>fetch('/log/start').then(poll);$('lgStop').onclick=()=>fetch('/log/stop').then(poll);$('lgMark').onclick=()=>fetch('/log/mark').then(poll);
$('lgClr').onclick=()=>{if(confirm('Delete ALL logs on the box? Download them first!'))fetch('/log/clear').then(poll);};
/*}FULL*/
function drv(l,r){seq++;fetch('/drive?l='+l+'&r='+r+'&id='+PID+'&n='+seq,{cache:'no-store'}).catch(()=>{});}
const mSp=()=>+$('mSpd').value;
document.querySelectorAll('.pad button[data-l]').forEach(b=>{const kl=+b.dataset.l,kr=+b.dataset.r;const go=()=>drv((kl*mSp()).toFixed(2),(kr*mSp()).toFixed(2));
 const start=e=>{e.preventDefault();clearInterval(holdT);go();holdT=setInterval(go,150);};
 const end=e=>{if(holdT){clearInterval(holdT);holdT=null;drv(0,0);}};
 b.addEventListener('contextmenu',e=>e.preventDefault());b.addEventListener('pointerdown',start);['pointerup','pointerleave','pointercancel'].forEach(ev=>b.addEventListener(ev,end));});
{const rb=$('rampB'),rp=()=>fetch('/mis/ramp?v='+mSp(),{cache:'no-store'}).catch(()=>{});
 rb.addEventListener('contextmenu',e=>e.preventDefault());rb.addEventListener('pointerdown',e=>{e.preventDefault();clearInterval(holdT);rp();holdT=setInterval(rp,150);});
 ['pointerup','pointerleave','pointercancel'].forEach(ev=>rb.addEventListener(ev,()=>{if(holdT){clearInterval(holdT);holdT=null;}}));}
document.addEventListener('visibilitychange',()=>{if(document.hidden&&holdT){clearInterval(holdT);holdT=null;drv(0,0);}});
/*FULL{*//*}FULL*/
</script></body></html>)rawpage";
