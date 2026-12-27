#pragma once
#include <pgmspace.h>
const char PAGE[] PROGMEM = R"HTML(<!DOCTYPE html><html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>ElectroBuild ThermoSmart</title>
<style>
:root{--bg:#0a1c33;--line:#1f3d63;--copper:#e8946a;--cyan:#22e6f0;--text:#eef5ff;--mute:#9bb3d1}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--text);font-family:system-ui,sans-serif;text-align:center}
main{max-width:380px;margin:auto;padding:16px}
.em{width:132px;border-radius:50%;border:2px solid var(--copper)}
.wm{display:block;width:78%;margin:10px auto 2px}
h1{font-size:17px;font-weight:500;color:var(--mute);margin:0 0 14px}
#t{font-size:68px;font-weight:700;line-height:1}
#heat{margin:8px 0 18px;color:var(--mute);font-size:18px}#heat.on{color:var(--copper);font-weight:700}
.row{display:flex;justify-content:space-between;align-items:center;padding:14px 0;border-top:1px solid var(--line)}
input[type=number]{width:90px;font-size:22px;padding:6px;text-align:center;background:transparent;color:var(--text);border:1px solid var(--line);border-radius:8px}
input.tx{width:100%;font-size:17px;padding:10px;margin-bottom:8px;background:var(--bg);color:var(--text);border:1px solid var(--line);border-radius:8px}
h2{font-size:18px;border-top:1px solid var(--line);padding-top:18px;margin:8px 0}
#net{color:var(--mute);word-break:break-word}#net a{color:var(--cyan);font-size:22px;font-weight:700}
input[type=checkbox]{appearance:none;-webkit-appearance:none;width:64px;height:34px;border-radius:17px;background:var(--line);position:relative;cursor:pointer}
input[type=checkbox]:after{content:"";position:absolute;width:28px;height:28px;border-radius:50%;background:#fff;top:3px;left:3px;transition:left .2s}
input[type=checkbox]:checked{background:var(--cyan)}input[type=checkbox]:checked:after{left:33px}
button{width:100%;padding:13px;font-size:17px;font-weight:700;border:0;border-radius:8px;background:var(--copper);color:var(--bg);cursor:pointer}
#msg{min-height:22px;color:var(--cyan)}
</style></head><body><main>
<img class="em" src="/emblem.jpg" alt=""><img class="wm" src="/word.png" alt="ElectroBuild">
<h1>ThermoSmart heater controller</h1>
<div id="t">--°C</div><div id="hum">Humidity --%</div><div id="heat">Connecting…</div>
<label class="row"><span>System</span><input type="checkbox" id="en"></label>
<label class="row"><span>Heater on at or below (°C)</span><input type="number" id="on" min="0" max="49" step="1"></label>
<label class="row"><span>Heater off at or above (°C)</span><input type="number" id="off" min="1" max="50" step="1"></label>
<button id="save">Save temperatures</button><p id="msg"></p>
<h2>Home Wi-Fi</h2><p id="net">Not set up</p>
<div id="wf"><button id="scan" style="margin-bottom:8px">Scan Wi-Fi</button>
<select class="tx" id="list" hidden></select><input class="tx" id="ssid" placeholder="Wi-Fi name (2.4 GHz)" maxlength="32">
<input class="tx" id="pw" type="password" placeholder="Wi-Fi password" maxlength="63">
<button id="join">Connect to home Wi-Fi</button></div>
</main><script>
const $=i=>document.getElementById(i);let first=true;
async function load(){try{const d=await(await fetch('/api/status',{cache:'no-store'})).json();
$('t').textContent=(d.ok?d.t.toFixed(1):'--')+'°C';$('hum').textContent='Humidity '+(d.ok?Math.round(d.h):'--')+'%';
$('heat').textContent=!d.ok?'Sensor error, heater is off':!d.en?'System is off':d.heat?'Heater is on':'Heater is off';
$('heat').className=d.heat?'on':'';$('en').checked=d.en;
const n=$('net');$('wf').hidden=!d.ap;n.textContent='';
if(d.ip){n.append('Connected to '+d.ssid+'. Open this address on any device on that Wi-Fi:',document.createElement('br'));
const a=document.createElement('a');a.href=a.textContent='http://'+d.ip;n.append(a);if(d.ap)n.append(document.createElement('br'),'Note this address. The device hotspot turns off 1 minute after connecting.')}
else n.textContent=d.ssid?'Not connected to '+d.ssid+' yet. Check the name and password.':'Not set up';
if(first){$('on').value=d.on;$('off').value=d.off;first=false}}
catch(e){$('heat').textContent='No connection to device';$('heat').className=''}}
async function send(q,ok){try{const r=await fetch('/api/set?'+q,{method:'POST'});$('msg').textContent=r.ok?ok:await r.text()}
catch(e){$('msg').textContent='Not saved. Check the Wi-Fi connection.'}load()}
$('en').onchange=()=>send('en='+($('en').checked?1:0),$('en').checked?'System turned on':'System turned off');
$('save').onclick=()=>send('on='+$('on').value+'&off='+$('off').value,'Temperatures saved');
$('join').onclick=async()=>{try{const r=await fetch('/api/wifi',{method:'POST',body:new URLSearchParams({ssid:$('ssid').value,pass:$('pw').value})});
$('msg').textContent=r.ok?'Connecting. The address will appear below in about 20 seconds.':await r.text()}catch(e){$('msg').textContent='Not sent. Check the Wi-Fi connection.'}};
$('scan').onclick=async()=>{const b=$('scan'),l=$('list');b.disabled=true;b.textContent='Scanning…';
try{let d=await(await fetch('/api/scan?start=1')).json();
for(let i=0;i<20&&!d.done;i++){await new Promise(r=>setTimeout(r,1000));try{d=await(await fetch('/api/scan')).json()}catch(e){}}
if(!d.done)throw 0;const best=new Map();d.list.forEach(n=>{if(n.s&&(!best.has(n.s)||best.get(n.s).r<n.r))best.set(n.s,n)});
l.replaceChildren(new Option(best.size?'Choose a network ('+best.size+' found)':'No network found',''));
[...best.values()].sort((a,c)=>c.r-a.r).forEach(n=>l.add(new Option(n.s+(n.l?' 🔒':'')+'  '+(n.r>-60?'Strong':n.r>-75?'Good':'Weak'),n.s)));
l.hidden=false;$('msg').textContent=''}catch(e){$('msg').textContent='Scan failed. Try again.'}
b.disabled=false;b.textContent='Scan Wi-Fi'};
$('list').onchange=()=>{if($('list').value){$('ssid').value=$('list').value;$('pw').value='';$('pw').focus()}};
load();setInterval(load,2500);
</script></body></html>)HTML";
