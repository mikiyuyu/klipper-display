const SC={printing:'active',paused:'',complete:'',error:'',ready:'',standby:''};
let _popSlot=null,_dryAceIdx=null;
let _camTimers=[null,null],_panelIdx=0,_startX=null,_started=false;
let _lastFn='',_totalLayers=0,_estTime=0;
let _pendingSlots={}; // {ace_slot: 'load'|'unload'} — transient status tracking

function popAction(action){
if(!_popSlot)return;
let name,args='';
if(action=='load'){
name='ACE_LOAD_HEAD';
args='&HEAD='+_popSlot.head+'&ACE='+_popSlot.ace+'&SLOT='+_popSlot.slot;
}else{
name='ACE_UNLOAD_HEAD';
args='&HEAD='+_popSlot.head;
}
fetch('/macro?name='+encodeURIComponent(name)+args).catch(()=>{});
// Track pending status for UI feedback
let key=_popSlot.ace+'_'+_popSlot.slot;
_pendingSlots[key]=action;
document.getElementById('popup').classList.remove('show');
}

function toggleDryer(aceIdx){
_dryAceIdx=aceIdx;
document.getElementById('drytitle').textContent='烘干设置 - ACE '+(aceIdx+1);
document.getElementById('drytemp').value=50;
document.getElementById('drydur').value=2;
document.getElementById('drypopup').classList.add('show');
}
function startDryer(){
if(_dryAceIdx===null)return;
let temp=parseInt(document.getElementById('drytemp').value)||50;
let dur=parseInt(document.getElementById('drydur').value)||2;
fetch('/macro?name='+encodeURIComponent('ACED__Dry_Start_'+_dryAceIdx)+'&temp='+temp+'&dur='+dur).catch(()=>{});
document.getElementById('drypopup').classList.remove('show');
}
function stopDryer(){
fetch('/macro?name=ACED__Dry_Stop').catch(()=>{});
document.getElementById('drypopup').classList.remove('show');
}

const CAM_URLS=['http://192.168.1.6/webcam/snapshot.jpg','http://192.168.1.6/screen/snapshot'];
function startCam(idx){
if(_camTimers[idx])return;
document.getElementById('camOff'+idx).style.display='none';
document.getElementById('camOn'+idx).style.display='block';
document.getElementById('camErr'+idx).style.display='none';
let img=document.getElementById('camImg'+idx);
if(img)img.style.display='block';
refreshCam(idx);
_camTimers[idx]=setInterval(function(){refreshCam(idx)},2000);
}
function refreshCam(idx){
let img=document.getElementById('camImg'+idx);
if(img){img.src=CAM_URLS[idx]+'?_='+Date.now();img.onload=function(){img.style.display='block';document.getElementById('camErr'+idx).style.display='none';};}
}
function stopCam(idx){
if(_camTimers[idx]){clearInterval(_camTimers[idx]);_camTimers[idx]=null;}
document.getElementById('camOn'+idx).style.display='none';
document.getElementById('camOff'+idx).style.display='block';
}

function switchPanel(n){
_panelIdx=n;
document.getElementById('swipeTrack').style.transform='translateX(-'+(n*33.333)+'%)';
for(let i=0;i<3;i++)document.getElementById('dot'+i).className='swipe-dot'+(i===n?' active':'');
// Stop cameras when swiping away, but never auto-start
if(n!==1)stopCam(0);
if(n!==2)stopCam(1);
}

function fm(s){if(s<=0)return'--:--';let h=Math.floor(s/3600),m=Math.floor((s%3600)/60);return h>0?h+'h '+m+'m':m+'m'+Math.floor(s%60)+'s'}

function loadThumb(base,fn){
if(!fn||fn===_lastFn)return;
_lastFn=fn;_totalLayers=0;_estTime=0;
fetch(base+'/server/files/metadata?filename='+encodeURIComponent(fn)).then(r=>r.json()).then(m=>{
let r=m.result||{};
if(r.layer_count)_totalLayers=r.layer_count;
if(r.estimated_time)_estTime=r.estimated_time;
}).catch(()=>{});
fetch(base+'/server/files/gcodes/'+encodeURIComponent(fn)).then(r=>r.text()).then(t=>{
let best=null,cur=null,buf='';
let lines=t.substring(0,150000).split('\n');
for(let l of lines){
l=l.trim();
if(l.startsWith('; thumbnail begin')){
let m2=l.match(/thumbnail begin (\d+)x(\d+)/);
if(m2)cur={w:+m2[1],h:+m2[2],d:''};buf='';
}else if(l.startsWith('; thumbnail end')&&cur){
cur.d=buf;buf='';
if(!best||cur.w>best.w)best=cur;cur=null;
}else if(cur&&l.startsWith('; ')){buf+=l.substring(2).trim();}
}
if(best){
let img=document.getElementById('thumbImg');
img.src='data:image/png;base64,'+best.d;img.style.display='block';
document.getElementById('noImg').style.display='none';
}
}).catch(()=>{});
}

function showPopup(e,aceIdx,slotIdx,thIdx,mat,loaded){
e.stopPropagation();
_popSlot={ace:aceIdx,slot:slotIdx,head:thIdx};
document.getElementById('poptitle').textContent='T'+(thIdx+1)+' - '+(mat||'--');
document.getElementById('popload').className='pop-btn load'+(loaded?' done':'');
document.getElementById('popup').classList.add('show');
}

function renderAce(idx,ace,toolheads,targets){
document.getElementById('acetemp'+(idx+1)).textContent=(ace.temp||'--')+'°C';
document.getElementById('cavhum'+(idx+1)).textContent=(ace.humidity||'--')+'%';
let sun=document.getElementById('sun'+(idx+1));
let drying=ace.dryer&&ace.dryer.status!=='stop';
sun.className='sun-icon '+(drying?'on':'off');
let dryinfo=document.getElementById('dryinfo'+(idx+1));
if(drying&&ace.dryer){
let t=ace.dryer.target_temp||0,r=ace.dryer.remain_time||0;
let h=Math.floor(r/3600),m=Math.floor((r%3600)/60);
dryinfo.textContent=t+'°C '+h+'h'+('0'+m).slice(-2)+'m';dryinfo.style.display='inline';
}else{dryinfo.style.display='none';}
let slots='',ss=ace.slots||[];
for(let i=0;i<ss.length;i++){
let s=ss[i];
let mat=s.material||'';
let sub=s.subtype||'';
let fullMat=mat+(sub?' '+sub:'');
let hasFilament=!!mat;
let isLoaded=false,isActive=false,thIdx=i;
if(toolheads)for(let t of toolheads){
if(t.ace===idx&&t.slot===i){
thIdx=t.idx;
if(t.filament_at_extruder)isLoaded=true;
if(targets&&targets[t.idx]&&targets[t.idx]>0&&t.filament_at_extruder)isActive=true;
break;
}
}
let color=s.color||'#333';
let pkey=idx+'_'+i;
let pending=_pendingSlots[pkey];
// Gate: pending > active > loaded > closed
let gateCls;
if(pending==='load'||pending==='unload')gateCls='loading';
else if(isActive)gateCls='active';
else if(isLoaded)gateCls='open';
else gateCls='closed';
// Status: pending takes priority over active
let statusText='';
if(pending==='load'){
statusText='进料中';
if(isLoaded)delete _pendingSlots[pkey];
}else if(pending==='unload'){
statusText='退料中';
if(!isLoaded)delete _pendingSlots[pkey];
}else if(isActive){
statusText='打印中';
}
let escMat=(fullMat||'').replace(/'/g,"\\'");
slots+='<div class="ace-slot" onclick="showPopup(event,'+idx+','+i+','+thIdx+',\''+escMat+\'','+(isLoaded||isActive?'true':'false')+')" style="cursor:pointer">';
slots+='<span class="slot-num">'+(i+1)+'</span>';
slots+='<span class="slot-dot" style="background:'+color+'"></span>';
slots+='<span class="slot-type">'+(fullMat||'--')+'</span>';
if(statusText)slots+='<span class="slot-status">'+statusText+'</span>';
if(hasFilament)slots+='<span class="slot-gate '+gateCls+'"></span>';
slots+='</div>';
}
let target=document.getElementById('aceslots'+(idx+1));
if(target.getAttribute('data-hash')!==slots){
target.setAttribute('data-hash',slots);
target.innerHTML=slots||'<div style="font-size:10px;color:#444;text-align:center;grid-column:span 2">无耗材</div>';
}
}

function aceUpdate(d){
let ad=d&&d.ace?d.ace:null;
if(!ad||!ad.aces)return;
let aces=ad.aces||[];
let th=ad.toolheads||[];
for(let i=0;i<Math.min(2,aces.length);i++){
document.getElementById('acecard'+(i+1)).hidden=false;
renderAce(i,aces[i],th,d.nozzle_target||[]);
}
}

function u(){
fetch('/api').then(r=>r.json()).then(d=>{
if(!d.connected)return;
// Idle/complete: clear print info
if(d.state==='ready'||d.state==='standby'||d.state==='error'){
document.getElementById('pfill').style.width='0%';
document.getElementById('pfill').className='fill';
document.getElementById('pctlabel').textContent='--%';
document.getElementById('pctlabel').style.color='';
document.getElementById('filename').textContent='--';
document.getElementById('layerinfo').textContent='';
document.getElementById('elapsed').textContent='--:--';
document.getElementById('remain').textContent='--:--';
document.getElementById('complete').textContent='--';
_lastFn='';
}
// State
let stag=document.getElementById('stag');
let st=d.state||'';
stag.className='stag'+(SC[st]?' '+st:'');
document.getElementById('stxt').textContent=st==='printing'?'打印中':st==='paused'?'暂停中':st==='complete'?'已完成':st==='error'?'错误':'就绪';

// Top temps (t0-t3 for E1-E4)
for(let i=0;i<4;i++){
let el=document.getElementById('t'+i);
if(el){el.querySelector('.tt-val').textContent=d.nozzle_temp[i].toFixed(0)+'°';}
}
document.getElementById('btempv').textContent=d.bed_temp.toFixed(0)+'°';

// Active states on temp items
for(let i=0;i<4;i++){
let el=document.getElementById('t'+i);
if(el)el.className='tt-item'+(d.nozzle_target[i]>0?' active':'');
}

// Progress
let pct=d.progress*100;
document.getElementById('pfill').style.width=pct+'%';
document.getElementById('pfill').className='fill'+(d.state==='printing'?' active':'')+(pct>=100?' done':'');
let pctEl=document.getElementById('pctlabel');pctEl.textContent=pct.toFixed(0)+'%';pctEl.style.color=pct>=100?'#52b534':'#a0a0a6';

// File info
let fname=d.filename||'';
if(fname){
let wrap=document.getElementById('filename');
wrap.textContent=fname;
if(fname.length>22){wrap.classList.add('scroll');}else{wrap.classList.remove('scroll');}
}

// Layers
let cl=d.current_layer||0,tl=d.total_layer||_totalLayers;
if(_estTime>0&&tl===0)tl=Math.round(_estTime/10)||0;
let layerEl=document.getElementById('layerinfo');
if(tl>0||cl>0){
let layerHtml='<b>'+cl+'</b> / '+tl+' 层';
if(layerEl.getAttribute('data-layer')!==layerHtml){
layerEl.setAttribute('data-layer',layerHtml);layerEl.innerHTML=layerHtml;
}
}else{layerEl.textContent='';layerEl.removeAttribute('data-layer');}

// Times
document.getElementById('elapsed').textContent=fm(d.print_time||0);
let remain=0;
if(d.progress<0.999){
if(_estTime>0&&d.print_time>0)remain=Math.max(0,Math.round(_estTime-d.print_time));
if(remain<=0&&d.state==='printing'&&d.progress>0.001&&d.print_time>0)remain=Math.round(d.print_time/d.progress-d.print_time);
}
document.getElementById('remain').textContent=remain>0?fm(remain):'--';
if(remain>0){let n=new Date();n.setSeconds(n.getSeconds()+remain);document.getElementById('complete').textContent=String(n.getHours()).padStart(2,'0')+':'+String(n.getMinutes()).padStart(2,'0');}else{document.getElementById('complete').textContent='--';}

aceUpdate(d);
if(fname)loadThumb('http://192.168.1.6',fname);
}).catch(()=>{});
}

let _mainTimer=null;
function startTimers(){u();_mainTimer=setInterval(u,1000);}
function stopTimers(){if(_mainTimer){clearInterval(_mainTimer);_mainTimer=null;}}
startTimers();
document.addEventListener('visibilitychange',function(){
if(document.hidden){stopTimers();stopCam(0);stopCam(1);}else{startTimers();}
});

// Swipe
let track=document.getElementById('swipeTrack');
if(track){
track.addEventListener('touchstart',function(e){_startX=e.touches[0].clientX;_started=true;},{passive:true});
track.addEventListener('touchend',function(e){
if(!_started)return;
let dx=e.changedTouches[0].clientX-_startX;
if(Math.abs(dx)>50){
if(dx<0&&_panelIdx<2)switchPanel(_panelIdx+1);
else if(dx>0&&_panelIdx>0)switchPanel(_panelIdx-1);
}
_started=false;
});
}
