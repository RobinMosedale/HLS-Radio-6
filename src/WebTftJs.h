#pragma once
#include <Arduino.h>

const char WEB_TFT_JS[] PROGMEM = R"rawliteral(
<script>
let tftDrag=false;
function toggleTftDrawer(id){
  ['tftFavDrawer','tftSetDrawer'].forEach(d=>{
    const el=document.getElementById(d);
    el.style.display=(d===id && el.style.display!=='block')?'block':'none';
  });
}
function tftCmd(cmd,val){
  fetch('/api/tft',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'cmd='+encodeURIComponent(cmd)+'&val='+encodeURIComponent(val)}).then(()=>pollTft());
}
function startWebCal(){
  alert('Touch each of the 4 corner targets on the radio TFT screen to complete calibration.');
  tftCmd('cal',0);
}
function pollTft(){
  const pane=document.getElementById('tabTft');
  if(!pane || !pane.classList.contains('active')) return;
  const now=new Date();
  document.getElementById('tftClk').textContent=String(now.getHours()).padStart(2,'0')+':'+String(now.getMinutes()).padStart(2,'0');
  fetch('/api/tft').then(r=>r.json()).then(d=>{
    document.getElementById('tftNet').textContent=d.ip+' ('+d.rssi+' dBm)';
    const card=document.getElementById('tftCard');
    card.className=d.prev?'tft-card prev':'tft-card';
    document.getElementById('tftBadge').textContent=d.prev?'PREVIEW':('FAV '+d.slot+' / '+d.max);
    document.getElementById('tftTz').textContent=d.tz;
    document.getElementById('tftTzBtn').textContent=d.tz;
    document.getElementById('tftTitle').textContent=d.title;
    document.getElementById('tftMeta').textContent=d.meta;
    if(!tftDrag){
      document.getElementById('tftVol').value=d.vol;
      document.getElementById('tftVolVal').textContent=d.vol;
      document.getElementById('tftBrt').value=d.brt;
      document.getElementById('tftBrtVal').textContent=d.brt+'%';
    }
    document.getElementById('vuL').style.height=Math.max(4,Math.round(d.vuL*100/255))+'%';
    document.getElementById('vuR').style.height=Math.max(4,Math.round(d.vuR*100/255))+'%';
    const grid=document.getElementById('tftFavGrid');
    grid.innerHTML=d.favs.map((n,i)=>`<button class="tft-slot ${(!d.prev && i+1===d.slot)?'act':''}" onclick="tftCmd('fav',${i})">${i+1}. ${n||'---'}</button>`).join('');
  }).catch(()=>{});
}
['tftVol','tftBrt'].forEach(id=>{
  const el=document.getElementById(id);
  if(el){el.addEventListener('pointerdown',()=>tftDrag=true);el.addEventListener('pointerup',()=>tftDrag=false);}
});
setInterval(pollTft,400);
</script>
)rawliteral";
