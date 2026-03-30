#pragma once
#include <pgmspace.h>

const char INDEX_HTML[] PROGMEM = R"=====(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1">
<title>WiiMoteTV</title>
<style>
*{margin:0;padding:0;box-sizing:border-box}
:root{--bg:#000;--cyan:#0ff;--mag:#f0f;--card:rgba(0,20,20,.6);--dcyan:#0088aa;--dmag:#aa0088;--dim:rgba(0,255,255,.4)}
body{background:var(--bg);color:var(--cyan);font-family:'Courier New',monospace;letter-spacing:.05em;line-height:1.6;min-height:100vh;overflow-x:hidden}
body::after{content:'';position:fixed;top:0;left:0;width:100%;height:100%;background:repeating-linear-gradient(0deg,transparent,transparent 2px,rgba(0,255,255,.015) 2px,rgba(0,255,255,.015) 4px);pointer-events:none;z-index:999;animation:scan 8s linear infinite}
@keyframes scan{0%{transform:translateY(0)}100%{transform:translateY(4px)}}
@keyframes pulse{0%,100%{opacity:1}50%{opacity:.4}}
@keyframes glow{0%,100%{text-shadow:0 0 10px #f0f,0 0 20px #f0f}50%{text-shadow:0 0 5px #f0f,0 0 10px #f0f,0 0 40px #f0f}}
@keyframes glitch{0%,92%,100%{transform:none;opacity:1}93%{transform:translate(-2px,1px);opacity:.8}96%{transform:translate(2px,-1px);opacity:.9}98%{transform:translate(-1px,0);opacity:.85}}
@keyframes blink{0%,100%{opacity:1}50%{opacity:0}}
.wrap{max-width:600px;margin:0 auto;padding:12px}
header{text-align:center;padding:16px 0 8px}
h1{font-size:1.6em;color:var(--mag);text-shadow:0 0 10px #f0f,0 0 20px #f0f;animation:glitch 4s infinite,glow 3s ease-in-out infinite;letter-spacing:.12em}
.sub{font-size:.7em;color:var(--cyan);text-shadow:0 0 10px #0ff;margin-top:2px}
.panel{background:var(--card);border:1px solid var(--cyan);box-shadow:0 0 20px rgba(0,255,255,.3),inset 0 0 20px rgba(0,255,255,.05);border-radius:4px;padding:10px;margin:10px 0;backdrop-filter:blur(10px);-webkit-backdrop-filter:blur(10px)}
.panel-title{font-size:.75em;color:var(--mag);text-shadow:0 0 10px #f0f;margin-bottom:8px;letter-spacing:.1em}
.status-row{display:grid;grid-template-columns:1fr 1fr 1fr;gap:8px}
.status-card{text-align:center;padding:8px 4px;border:1px solid rgba(0,255,255,.3);border-radius:3px;background:rgba(0,0,0,.4)}
.status-card .label{font-size:.6em;color:var(--dim);letter-spacing:.15em}
.dot{width:8px;height:8px;border-radius:50%;margin:6px auto;background:#555;box-shadow:none;transition:all .3s}
.dot.green{background:#0f0;box-shadow:0 0 8px #0f0,0 0 16px #0f0;animation:pulse 2s infinite}
.dot.amber{background:#fa0;box-shadow:0 0 8px #fa0;animation:pulse 1s infinite}
.dot.red{background:#f00;box-shadow:0 0 6px #f00}
.status-text{font-size:.6em;margin-top:4px;letter-spacing:.08em}
.btn{display:block;width:100%;padding:10px;margin:10px 0;background:transparent;color:var(--cyan);border:1px solid var(--cyan);font-family:'Courier New',monospace;font-size:.8em;letter-spacing:.1em;cursor:pointer;text-transform:uppercase;transition:all .2s}
.btn:hover,.btn:active{background:rgba(255,0,255,.1);border-color:var(--mag);color:var(--mag);box-shadow:0 0 20px rgba(255,0,255,.3)}
#log{height:140px;overflow-y:auto;font-size:.65em;line-height:1.8;color:var(--cyan);scrollbar-width:thin;scrollbar-color:var(--dcyan) transparent}
#log::-webkit-scrollbar{width:4px}
#log::-webkit-scrollbar-thumb{background:var(--dcyan);border-radius:2px}
.log-entry{opacity:.85;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.cursor{animation:blink 1s step-end infinite}
.sys-grid{display:grid;grid-template-columns:1fr 1fr;gap:4px 12px;font-size:.65em}
.sys-grid .k{color:var(--dim)}
.sys-grid .v{color:#fff;text-align:right}
footer{text-align:center;padding:12px 0;font-size:.55em;color:var(--dim);letter-spacing:.1em}
.lost{color:#f00!important;text-shadow:0 0 10px #f00}
.wb{display:inline-block;padding:3px 7px;margin:2px;border:1px solid rgba(0,255,255,.15);border-radius:2px;color:rgba(0,255,255,.25);min-width:24px;font-size:.65em;transition:all .1s;text-align:center}
.wb.on{color:#fff;border-color:var(--cyan);box-shadow:0 0 8px rgba(0,255,255,.5);background:rgba(0,255,255,.15)}
.accel-row{display:flex;align-items:center;gap:6px;margin:3px 0;font-size:.6em}
.accel-row .k{width:12px;color:var(--dim)}
.accel-row .v{width:28px;text-align:right;color:#fff}
.bar-track{flex:1;height:10px;background:rgba(0,0,0,.4);border:1px solid rgba(0,255,255,.12);position:relative;overflow:hidden}
.bar-fill{height:100%;width:50%;background:var(--cyan);opacity:.5;transition:width 50ms linear}
.bar-center{position:absolute;left:50%;top:0;bottom:0;width:1px;background:rgba(255,255,255,.15)}
.tilt-box{width:68px;height:68px;border:1px solid rgba(0,255,255,.15);position:relative;flex-shrink:0}
.tilt-cross{position:absolute;background:rgba(0,255,255,.08)}
.tilt-h{width:100%;height:1px;top:50%;left:0}
.tilt-v{height:100%;width:1px;left:50%;top:0}
.tilt-dot{width:6px;height:6px;border-radius:50%;background:var(--mag);box-shadow:0 0 6px #f0f;position:absolute;left:50%;top:50%;transform:translate(-50%,-50%);transition:all 50ms linear}
@media(max-width:400px){.wrap{padding:8px}h1{font-size:1.3em}#log{height:120px}}
</style>
</head>
<body>
<div class="wrap">
<header>
<h1>WiiMoteTV</h1>
<div class="sub">Wii Remote &rarr; ESP32 &rarr; Apple TV</div>
</header>
<div class="panel">
<div class="status-row">
<div class="status-card"><div class="label">WIIMOTE</div><div class="dot" id="dw"></div><div class="status-text" id="sw">--</div></div>
<div class="status-card"><div class="label">APPLE TV</div><div class="dot" id="da"></div><div class="status-text" id="sa">--</div></div>
<div class="status-card"><div class="label">BRIDGE</div><div class="dot" id="db"></div><div class="status-text" id="sb">--</div></div>
</div>
</div>
<button class="btn" onclick="reconn()">[ RECONNECT WIIMOTE ]</button>
<div class="panel">
<div class="panel-title">&gt; WIIMOTE INPUT<span class="cursor">_</span></div>
<div style="text-align:center;margin-bottom:8px">
<span class="wb" id="bL">&larr;</span><span class="wb" id="bU">&uarr;</span><span class="wb" id="bD">&darr;</span><span class="wb" id="bR">&rarr;</span><span style="display:inline-block;width:6px"></span><span class="wb" id="bP">+</span><span class="wb" id="bH">H</span><span class="wb" id="bM">-</span><span style="display:inline-block;width:6px"></span><span class="wb" id="bA">A</span><span class="wb" id="bB">B</span><span class="wb" id="b1">1</span><span class="wb" id="b2">2</span>
</div>
<div style="display:flex;gap:8px;align-items:center">
<div style="flex:1">
<div class="accel-row"><span class="k">X</span><div class="bar-track"><div class="bar-fill" id="bax"></div><div class="bar-center"></div></div><span class="v" id="vax">--</span></div>
<div class="accel-row"><span class="k">Y</span><div class="bar-track"><div class="bar-fill" id="bay"></div><div class="bar-center"></div></div><span class="v" id="vay">--</span></div>
<div class="accel-row"><span class="k">Z</span><div class="bar-track"><div class="bar-fill" id="baz"></div><div class="bar-center"></div></div><span class="v" id="vaz">--</span></div>
</div>
<div class="tilt-box"><div class="tilt-cross tilt-h"></div><div class="tilt-cross tilt-v"></div><div class="tilt-dot" id="tdot"></div></div>
</div>
<div style="text-align:center;margin-top:6px;font-size:.55em;color:var(--dim)" id="lastbtn">LAST: --</div>
</div>
<div class="panel">
<div class="panel-title">&gt; ACTIVITY LOG<span class="cursor">_</span></div>
<div id="log"></div>
</div>
<div class="panel">
<div class="panel-title">&gt; WIFI<span class="cursor">_</span></div>
<div id="wifi-status" class="sys-grid" style="margin-bottom:8px">
<span class="k">NETWORK</span><span class="v" id="wn">--</span>
<span class="k">IP</span><span class="v" id="wi">--</span>
</div>
<button class="btn" onclick="wifiScan()" id="scan-btn">[ SCAN NETWORKS ]</button>
<div id="wifi-list" style="display:none;max-height:140px;overflow-y:auto;font-size:.65em;margin:6px 0"></div>
<div id="wifi-form" style="display:none;margin:6px 0">
<div style="font-size:.65em;color:var(--mag);margin-bottom:4px" id="wifi-ssid-label"></div>
<input type="password" id="wifi-pass" placeholder="Password" style="width:100%;padding:6px;background:rgba(0,0,0,.6);color:var(--cyan);border:1px solid var(--cyan);font-family:'Courier New',monospace;font-size:.7em;border-radius:2px">
<button class="btn" onclick="wifiJoin()" style="margin-top:6px">[ CONNECT ]</button>
</div>
<button class="btn" onclick="wifiForget()" id="forget-btn" style="display:none;border-color:#f55;color:#f55;font-size:.65em;padding:6px">[ FORGET NETWORK ]</button>
</div>
<div class="panel">
<div class="panel-title">&gt; SYSTEM<span class="cursor">_</span></div>
<div class="sys-grid">
<span class="k">FREE HEAP</span><span class="v" id="hp">--</span>
<span class="k">UPTIME</span><span class="v" id="up">--</span>
<span class="k">WIFI CLIENTS</span><span class="v" id="cl">--</span>
</div>
</div>
<footer>WiiMoteTV v1.0 | ESP32 Bridge</footer>
</div>
<script>
var ws,log=document.getElementById('log'),rc=0;
function conn(){
ws=new WebSocket('ws://'+location.hostname+'/ws');
ws.onopen=function(){rc=0;addLog('LINK','Connected')};
ws.onclose=function(){setSt('dw','da','db','red','red','red');
document.getElementById('sw').className='status-text lost';
document.getElementById('sw').textContent='LINK LOST';
document.getElementById('sa').textContent='--';
document.getElementById('sb').textContent='--';
addLog('LINK','Disconnected');setTimeout(conn,2000)};
ws.onmessage=function(e){try{var d=JSON.parse(e.data);
if(d.type==='status'){
var wc=d.wii==='connected',bc=d.ble==='connected';
setDot('dw',wc?'green':(d.wii==='scanning'?'amber':'red'));
document.getElementById('sw').textContent=wc?'CONNECTED':(d.wii==='scanning'?'SCANNING':'DISCONNECTED');
document.getElementById('sw').className='status-text';
setDot('da',bc?'green':'red');
document.getElementById('sa').textContent=bc?'CONNECTED':'DISCONNECTED';
setDot('db',(wc&&bc)?'green':'red');
document.getElementById('sb').textContent=(wc&&bc)?'ACTIVE':'INACTIVE';
if(d.heap)document.getElementById('hp').textContent=Math.round(d.heap/1024)+'KB';
if(d.uptime!=null)document.getElementById('up').textContent=fmtUp(d.uptime);
if(d.clients!=null)document.getElementById('cl').textContent=d.clients;
}else if(d.type==='button'){addLog(d.time,d.label);
document.getElementById('lastbtn').textContent='LAST: '+d.label;
}else if(d.type==='input'){
var bm=[['bL',1],['bR',2],['bD',4],['bU',8],['bP',16],['b2',256],['b1',512],['bB',1024],['bA',2048],['bM',4096],['bH',32768]];
for(var i=0;i<bm.length;i++){var el=document.getElementById(bm[i][0]);if(el){if(d.btn&bm[i][1])el.classList.add('on');else el.classList.remove('on')}}
var pct=function(v){return Math.round(v/255*100)+'%'};
document.getElementById('bax').style.width=pct(d.ax);document.getElementById('vax').textContent=d.ax;
document.getElementById('bay').style.width=pct(d.ay);document.getElementById('vay').textContent=d.ay;
document.getElementById('baz').style.width=pct(d.az);document.getElementById('vaz').textContent=d.az;
var dot=document.getElementById('tdot');dot.style.left=(d.ax/255*100)+'%';dot.style.top=(d.ay/255*100)+'%';
}
}catch(x){}}
}
function setDot(id,c){var el=document.getElementById(id);el.className='dot '+c}
function setSt(){for(var i=0;i<3;i++){setDot(arguments[i],arguments[i+3])}}
function addLog(t,m){var d=document.createElement('div');d.className='log-entry';
d.textContent='['+t+'] '+m;log.appendChild(d);
while(log.children.length>50)log.removeChild(log.firstChild);
log.scrollTop=log.scrollHeight}
function fmtUp(s){var h=Math.floor(s/3600),m=Math.floor((s%3600)/60),sc=s%60;
return(h<10?'0':'')+h+':'+(m<10?'0':'')+m+':'+(sc<10?'0':'')+sc}
function reconn(){fetch('/api/reconnect',{method:'POST'}).then(function(){
addLog('CMD','Reconnect sent')}).catch(function(){addLog('ERR','Request failed')})}
var selSSID='';
function wifiScan(){
document.getElementById('scan-btn').textContent='[ SCANNING... ]';
fetch('/api/wifi/scan').then(function(r){return r.json()}).then(function(d){
var el=document.getElementById('wifi-list');el.innerHTML='';el.style.display='block';
document.getElementById('scan-btn').textContent='[ SCAN NETWORKS ]';
d.networks.forEach(function(n){
var row=document.createElement('div');
row.style.cssText='padding:4px 6px;border-bottom:1px solid rgba(0,255,255,.15);cursor:pointer;display:flex;justify-content:space-between';
row.innerHTML='<span>'+n.ssid+'</span><span style="color:var(--dim)">'+(n.secure?'&#128274;':'')+' '+n.rssi+'dBm</span>';
row.onclick=function(){selSSID=n.ssid;document.getElementById('wifi-ssid-label').textContent='Join: '+n.ssid;
document.getElementById('wifi-form').style.display='block';document.getElementById('wifi-pass').value='';document.getElementById('wifi-pass').focus()};
el.appendChild(row)});
}).catch(function(){document.getElementById('scan-btn').textContent='[ SCAN FAILED ]'})}
function wifiJoin(){
var p=document.getElementById('wifi-pass').value;
fetch('/api/wifi/connect',{method:'POST',headers:{'Content-Type':'application/json'},
body:JSON.stringify({ssid:selSSID,pass:p})}).then(function(r){return r.json()}).then(function(d){
if(d.status==='connected'){addLog('WIFI','Connected to '+selSSID+' @ '+d.ip);
document.getElementById('wn').textContent=selSSID;document.getElementById('wi').textContent=d.ip;
document.getElementById('wifi-form').style.display='none';document.getElementById('wifi-list').style.display='none';
document.getElementById('forget-btn').style.display='block'}
else{addLog('WIFI','Connection failed')}}).catch(function(){addLog('ERR','WiFi request failed')})}
function wifiForget(){fetch('/api/wifi/disconnect',{method:'POST'}).then(function(){
addLog('WIFI','Network forgotten');document.getElementById('wn').textContent='--';
document.getElementById('wi').textContent='--';document.getElementById('forget-btn').style.display='none'})}
fetch('/api/status').then(function(r){return r.json()}).then(function(d){
if(d.wifi_connected){document.getElementById('wn').textContent=d.wifi_ssid;
document.getElementById('wi').textContent=d.wifi_ip;document.getElementById('forget-btn').style.display='block'}});
conn();
</script>
</body>
</html>)=====";
