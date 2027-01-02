#pragma once
#include <Arduino.h>

// DATA STRUCTURE: WEB_TFT_PANE_HTML
// Purpose: Responsive PROGMEM HTML/CSS/JS replica of the TFT UI with BBC Rewind & 6h Catch-Up picker.
const char WEB_TFT_PANE_HTML[] PROGMEM = R"rawliteral(
<style>
.tft-deck{width:100%;max-width:820px;margin:0 auto;background:#080c14;border:2px solid #2b3a55;border-radius:14px;padding:clamp(10px,2.5vw,22px);color:#fff;box-sizing:border-box}
.tft-top{display:flex;justify-content:space-between;align-items:center;gap:8px;background:#000;padding:10px 12px;border-radius:10px;border-bottom:1px solid #2b3a55;margin-bottom:12px}
.tft-clk{font-size:clamp(24px,5vw,38px);font-weight:700;color:#00e5ff;letter-spacing:1px}
.tft-ip{font-size:clamp(11px,2.8vw,15px);color:#b0bec5;text-align:right}
.tft-card{background:#101828;border:1px solid #00aaff;border-radius:12px;padding:clamp(12px,2.5vw,18px);margin-bottom:12px;min-width:0}
.tft-card.prev{border-color:#ff9800}
.tft-meta-row{display:flex;justify-content:space-between;font-size:clamp(12px,2.8vw,15px);font-weight:700;color:#ffd54f}
.tft-title{font-size:clamp(20px,4.5vw,32px);font-weight:700;margin:8px 0;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.tft-sub{font-size:clamp(13px,3vw,16px);color:#29b6f6;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.tft-rw-stat{font-size:13px;color:#ffab00;margin-top:6px;font-weight:700;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.tft-ctrls{display:flex;flex-direction:column;gap:10px}
.tft-sldr{background:#101828;border:1px solid #2b3a55;border-radius:10px;padding:10px 12px;display:flex;align-items:center;gap:8px;font-size:clamp(12px,3vw,15px);font-weight:700}
.tft-sldr input{flex:1;min-width:0;height:28px;cursor:pointer;accent-color:#00e676}
.tft-sldr.brt input{accent-color:#ffab00}
.tft-btns{display:grid;grid-template-columns:repeat(4,1fr);gap:6px}
.tft-btn{background:#1e2636;color:#fff;border:1px solid #00aaff;border-radius:10px;min-height:46px;padding:10px 4px;font-weight:700;font-size:clamp(12px,2.8vw,15px);cursor:pointer;min-width:0}
.tft-btn.fav{border-color:#ff9800}.tft-btn.set{border-color:#00e676}.tft-btn.rw{border-color:#ffd54f;color:#ffd54f}
.tft-cu{display:none;background:#101828;border:1px solid #2b3a55;border-radius:10px;padding:10px 12px;gap:8px;align-items:center;flex-wrap:wrap}
.tft-cu select{flex:1 1 200px;min-width:0;margin:0;padding:10px;background:#1e2636;color:#fff;border:1px solid #00aaff;border-radius:8px;font-size:13px}
.tft-cu .tft-btn{flex:0 0 auto;padding:10px 16px;min-height:42px;border-color:#ffd54f;color:#ffd54f}
.tft-drawer{margin-top:12px;background:#101828;border:1px solid #2b3a55;border-radius:10px;padding:12px;display:none}
.tft-grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,140px),1fr));gap:8px}
.tft-slot{background:#1e2636;border:1px solid #2b3a55;color:#fff;border-radius:8px;min-height:42px;padding:8px 10px;text-align:left;font-size:13px;cursor:pointer;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.tft-slot.act{background:#00aaff;color:#000;font-weight:700}
</style>
<div id="tabTft" class="pane active">
  <div class="tft-deck">
    <div class="tft-top"><div id="tftClk" class="tft-clk">--:--</div><div id="tftNet" class="tft-ip">Syncing...</div></div>
    <div id="tftCard" class="tft-card">
      <div class="tft-meta-row"><span id="tftBadge">FAV 1 / 15</span><span id="tftTz">GMT/BST</span></div>
      <div id="tftTitle" class="tft-title">Connecting...</div>
      <div id="tftMeta" class="tft-sub">Waiting for /api/tft...</div>
      <div id="tftRwStat" class="tft-rw-stat">LIVE</div>
    </div>
    <div class="tft-ctrls">
      <div class="tft-sldr"><span>VOL</span><input id="tftVol" type="range" min="0" max="21" onchange="tftCmd('vol',this.value)" oninput="tftVolVal.textContent=this.value"><span id="tftVolVal" style="color:#ffd54f;min-width:24px;text-align:right">12</span></div>
      <div class="tft-sldr brt"><span>BRT</span><input id="tftBrt" type="range" min="10" max="100" onchange="tftCmd('brt',this.value)" oninput="tftBrtVal.textContent=this.value+'%'"><span id="tftBrtVal" style="color:#ffab00;min-width:38px;text-align:right">85%</span></div>
      <div class="tft-btns">
        <button class="tft-btn" onclick="tftCmd('prev',0)">PREV</button>
        <button class="tft-btn" onclick="tftCmd('next',0)">NEXT</button>
        <button class="tft-btn fav" onclick="toggleTftDrawer('tftFavDrawer')">FAVS</button>
        <button class="tft-btn set" onclick="toggleTftDrawer('tftSetDrawer')">SETUP</button>
      </div>
      <div id="tftRwBar" class="tft-btns">
        <button class="tft-btn rw" onclick="tftCmd('rw_prog',0)">RESTART</button>
        <button class="tft-btn" onclick="tftCmd('rw_nudge',30)">-30s</button>
        <button class="tft-btn" onclick="tftCmd('rw_nudge',-30)">+30s</button>
        <button class="tft-btn set" onclick="tftCmd('rw_live',0)">LIVE</button>
      </div>
      <div id="tftCuBar" class="tft-cu">
        <select id="tftCuSel"><option value="">Catch-Up (Past 6h) &mdash; Select...</option></select>
        <button class="tft-btn" onclick="playCatchUp()">PLAY</button>
      </div>
    </div>
    <div id="tftFavDrawer" class="tft-drawer"><div style="font-size:13px;color:#ffd54f;font-weight:700;margin-bottom:8px">TAP PRESET TO TUNE (1&ndash;15)</div><div id="tftFavGrid" class="tft-grid"></div></div>
    <div id="tftSetDrawer" class="tft-drawer">
      <button class="btn btn-slate" style="margin-bottom:8px" onclick="tftCmd('tz',0)">Cycle Timezone (<span id="tftTzBtn">GMT/BST</span>)</button>
      <button class="btn" style="margin-bottom:8px;border:1px solid #00e5ff" onclick="alert('Tap the 4 corner targets on the radio screen.');tftCmd('cal',0)">Calibrate TFT Touch</button>
      <button class="btn btn-orange" onclick="if(confirm('Reset Wi-Fi and launch setup beacon?'))tftCmd('beacon',0)">Launch Wi-Fi Beacon</button>
    </div>
  </div>
</div>
<script>
let tftDrag=false,lastCuSig='';
function renderCatchUp(list){
  const sel=document.getElementById('tftCuSel');
  if(!sel)return;
  const sig=JSON.stringify(list||[]);
  if(sig===lastCuSig)return;
  lastCuSig=sig;
  if(!list||!list.length){sel.innerHTML='<option value="">No past 6h programmes cached</option>';return;}
  sel.innerHTML='<option value="">Catch-Up (Past 6h) &mdash; Select...</option>'+list.map(p=>{
    const d=new Date(p.st*1000),hh=String(d.getHours()).padStart(2,'0'),mm=String(d.getMinutes()).padStart(2,'0');
    return`<option value="${p.st}">${hh}:${mm} &ndash; ${escHtml(p.tit)}</option>`;
  }).join('');
}
function playCatchUp(){
  const sel=document.getElementById('tftCuSel');
  const st=parseInt(sel&&sel.value||'0',10);
  if(!st)return;
  const off=Math.max(0,Math.min(21300,Math.floor(Date.now()/1000)-st));
  tftCmd('rw_sec',off);
}
function toggleTftDrawer(id){['tftFavDrawer','tftSetDrawer'].forEach(d=>{const e=document.getElementById(d);if(e)e.style.display=(d===id&&e.style.display!=='block')?'block':'none';});}
function tftCmd(c,v){fetch('/api/tft',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'cmd='+c+'&val='+v}).then(()=>setTimeout(()=>pollTft(true),450));}
function pollTft(force){
  const p=document.getElementById('tabTft');
  if(!force&&(document.hidden||!p||!p.classList.contains('active')))return;
  const d0=new Date(),clk=document.getElementById('tftClk');
  if(clk)clk.textContent=String(d0.getHours()).padStart(2,'0')+':'+String(d0.getMinutes()).padStart(2,'0');
  fetch('/api/tft').then(r=>{if(!r.ok)throw new Error('HTTP '+r.status);return r.json();}).then(d=>{
    document.getElementById('tftNet').textContent=d.ip+' ('+d.rssi+' dBm)';
    document.getElementById('tftCard').className=d.prev?'tft-card prev':'tft-card';
    document.getElementById('tftBadge').textContent=d.prev?'PREVIEW':('FAV '+d.slot+' / '+d.max);
    document.getElementById('tftTz').textContent=d.tz;document.getElementById('tftTzBtn').textContent=d.tz;
    document.getElementById('tftTitle').textContent=d.title;document.getElementById('tftMeta').textContent=d.meta;
    document.getElementById('tftRwBar').style.display=d.rwAvail?'grid':'none';
    document.getElementById('tftCuBar').style.display=d.rwAvail?'flex':'none';
    const rs=document.getElementById('tftRwStat');rs.style.display=d.rwAvail?'block':'none';
    rs.textContent=d.rwAct?('TIMESHIFT: -'+Math.floor(d.rwSec/60)+'m '+String(d.rwSec%60).padStart(2,'0')+'s'+(d.rwTit?' | '+d.rwTit:'')):'LIVE';
    if(d.rwAvail)renderCatchUp(d.cu);else lastCuSig='';
    if(!tftDrag){document.getElementById('tftVol').value=d.vol;document.getElementById('tftVolVal').textContent=d.vol;document.getElementById('tftBrt').value=d.brt;document.getElementById('tftBrtVal').textContent=d.brt+'%';}
    document.getElementById('tftFavGrid').innerHTML=d.favs.map((n,i)=>`<button class="tft-slot ${(!d.prev&&i+1===d.slot)?'act':''}" onclick="tftCmd('fav',${i})">${i+1}. ${n||'---'}</button>`).join('');
  }).catch(()=>{});
}
['tftVol','tftBrt'].forEach(id=>{const e=document.getElementById(id);if(e){e.onpointerdown=()=>tftDrag=true;e.onpointerup=()=>tftDrag=false;}});
pollTft(true);setInterval(()=>pollTft(false),3000);
</script>
)rawliteral";
// END OF FILE