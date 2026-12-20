#pragma once
static const char PAGE[] PROGMEM = R"HTML(<!doctype html><html lang="en">
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Cove | SD Pro</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#101617;color:#eff5f3;font:16px/1.45 system-ui,sans-serif}main{max-width:550px;padding:30px 20px 50px;margin:auto}header{display:flex;align-items:baseline;justify-content:space-between}h1{font-size:34px;margin:0;letter-spacing:-1.4px}h2,summary{font-size:19px;font-weight:600;margin:0;cursor:pointer}small,p{color:#acbfbc}p{margin:7px 0 14px}form,details{padding:20px 0;border-top:1px solid #354343}details form{padding:0;border:0}label{display:block;margin-top:12px}button,input,select{color:inherit;background:#202d2e;font:inherit;border:1px solid #405453;border-radius:9px;display:block;width:100%;padding:10px 12px;margin-top:5px}input[type=range]{padding:5px 0;accent-color:#75e2cc}button{cursor:pointer;margin-top:16px;background:#75e2cc;color:#112822;font-weight:650;border:0}button:disabled{opacity:.45}progress{width:100%;accent-color:#75e2cc}#note{position:sticky;top:0;background:#101617;padding:14px 0;color:#82ddc9;z-index:1}#note.bad{color:#ffb190}#restore button{color:#311f12;background:#f5bd8d}details p{margin-top:14px}[hidden]{display:none!important}
</style>
<main><header><h1>Cove</h1><small>SD Pro &nbsp; / &nbsp; 1.1.0</small></header>
<div role="status" id="note">Local settings</div>
<form id="login"><p>Use the key shown during setup. Rescue uses the same device key. Save it before connecting to home Wi-Fi.</p>
<label>Device key<input id="key" type="password" required minlength="12" maxlength="12" autocomplete="current-password"></label><button>Unlock</button></form>
<div id="controls" hidden>
<form id="face"><h2>Display</h2>
<label>Screen<select name="face"><option value="0">Clock and status</option><option value="1">Home Assistant message</option></select></label>
<label>Time zone<select name="zone"><option value="0">Pacific</option><option value="1">Mountain</option><option value="2">Central</option><option value="3">Eastern</option><option value="4">UTC</option></select></label>
<label>Hours<select name="hours"><option value="0">12-hour</option><option value="1">24-hour</option></select></label>
<label>Brightness <output id="level"></output><input type="range" name="brightness" min="1" max="100"></label>
<button>Save display</button></form>
<form id="wifi"><h2>Wi-Fi</h2><p>Connect to a 2.4 GHz network. The clock will restart and display its address.</p>
<label>Network name<input name="ssid" maxlength="32" required autocapitalize="off" autocomplete="off"></label>
<label>Network password<input name="password" type="password" autocomplete="new-password" minlength="8" maxlength="63" required></label><button>Save and restart</button></form>
<details><summary>Home Assistant</summary><form id="mqtt">
<p>Use your local MQTT broker. Leave its address empty to turn off discovery. Enter credentials again each time you save this section.</p>
<label>Broker IPv4 address<input name="broker" placeholder="192.168.1.10" inputmode="decimal" maxlength="15"></label>
<label>Port<input name="port" type="number" min="1" max="65535" required></label>
<label>Username<input name="user" autocomplete="off" maxlength="40"></label><label>Password<input type="password" name="secret" autocomplete="new-password" maxlength="64"></label>
<button>Save and restart</button></form></details>
<details><summary>Firmware and recovery</summary>
<form id="update"><p>Install a compatible Cove .bin file. Keep power connected through the reboot.</p>
<input type="file" accept=".bin" aria-label="Cove firmware" required><button>Install Cove update</button></form>
<form id="restore"><p>Choose the original SDPro_V1.0.6_20260525_174828.bin from the vendor repository. Restore checks the exact vendor image and removes Cove settings. The clock will reboot into SD Pro.</p>
<input type="file" accept=".bin" aria-label="Original SD Pro firmware" required><button>Restore stock V1.0.6</button></form>
<button id="restart">Restart normally</button></details>
</div><progress id="progress" hidden max="100"></progress></main>
<script>
const $=id=>document.getElementById(id),msg=(s,b=false)=>{$('note').textContent=s;$('note').className=b?'bad':''};
let token='',busy=false;
async function call(path,body){
 const r=await fetch('/'+path,{method:body?'POST':'GET',body,headers:{'X-Cove-Key':token},cache:'no-store'});
 const s=await r.text();if(!r.ok)throw Error(s);return s;
}
async function unlock(e){
 e.preventDefault();token=$('key').value.trim().toUpperCase();
 try{let d=JSON.parse(await call('status'));$('login').hidden=true;$('controls').hidden=false;
 for(let k of ['face','zone','hours','brightness','broker','port','user','ssid']){
 let f=document.querySelector('[name="'+k+'"]');f.value=d[k]}
 $('level').value=d.brightness+'%';msg(d.device+' · '+d.mode+' · '+d.ip)
 }catch(err){msg(err.message,true)}
}
$('login').onsubmit=unlock;$('face').elements.brightness.oninput=e=>$('level').value=e.target.value+'%';
function lock(on){busy=on;document.querySelectorAll('button').forEach(b=>b.disabled=on)}
function action(id,body){if(busy)return;lock(true);call(id,body).then(t=>{msg(t);if(id==='face')lock(false)}).catch(e=>{msg(e.message,true);lock(false)})}
for(let id of ['face','wifi','mqtt'])$(id).onsubmit=e=>{e.preventDefault();action(id,new URLSearchParams(new FormData($(id))))};
$('restart').onclick=()=>action('restart',new URLSearchParams({action:'restart'}));
for(let id of ['update','restore'])$(id).onsubmit=e=>{
 e.preventDefault();if(busy)return;
 const file=$(id).querySelector('input').files[0],stock=id==='restore';
 if(stock?file.size!==488304:file.size>491520||file.size<8192)return msg('Wrong file size. Check the selected image.',true);
 if(!confirm(stock?'Replace Cove with SD Pro V1.0.6 and remove Cove settings?':'Install this firmware and restart?'))return;
 lock(true);let data=new FormData(),x=new XMLHttpRequest();data.append('image',file);x.open('POST','/'+id);
 x.setRequestHeader('X-Cove-Key',token);x.setRequestHeader('X-Image-Bytes',String(file.size));
 x.upload.onprogress=e=>{if(e.lengthComputable){$('progress').hidden=false;$('progress').value=e.loaded/e.total*100;msg('Keep power connected · '+Math.round($('progress').value)+'%')}};
 x.upload.onload=()=>msg('Checking image on flash. Keep power connected.');
 x.onload=()=>{msg(x.responseText,x.status!==200);if(x.status!==200)lock(false)};
 x.onerror=()=>msg('Connection lost. Keep power connected and check the clock before retrying.',true);x.send(data)
};
</script></html>)HTML";
