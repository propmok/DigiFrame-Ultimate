/* DigiFrame — local web dashboard + captive portal pages */
#pragma once

const char DASH_HTML[] PROGMEM = R"HTML(<!doctype html><html><head>
<meta name=viewport content="width=device-width,initial-scale=1"><title>DigiFrame</title>
<style>body{font-family:system-ui;background:#141420;color:#eee;max-width:420px;margin:auto;padding:16px}
h1{color:#ffb3de;font-size:22px;margin:0 0 2px}fieldset{border:1px solid #333;border-radius:10px;margin:12px 0;padding:12px}
legend{color:#aab}button,input,select{border-radius:8px;border:1px solid #444;background:#222;color:#eee;padding:8px;margin:3px 2px}
button{cursor:pointer;background:#ff5078;border:0}li{margin:6px 0;list-style:none}ul{padding:0;margin:6px 0}
.st{font-size:12px;color:#aab;margin-top:4px}
.row{display:flex;gap:6px;align-items:center;flex-wrap:wrap;margin:6px 0}
.row>label{font-size:12px;color:#aab}
input[name=tab]{display:none}
.tabs{display:flex;gap:4px;margin:10px 0;position:sticky;top:0;background:#141420;padding:6px 0;z-index:5}
.tabs label{flex:1;text-align:center;padding:9px 2px;border-radius:8px;background:#1c1c2b;
 font-size:13px;cursor:pointer;user-select:none}
.pane{display:none}
#t1:checked~#p1,#t2:checked~#p2,#t3:checked~#p3,#t4:checked~#p4{display:block}
#t1:checked~.tabs [for=t1],#t2:checked~.tabs [for=t2],#t3:checked~.tabs [for=t3],#t4:checked~.tabs [for=t4]{background:#ff5078;color:#fff}
#strip{font-size:12px;color:#aab;border:1px solid #2a2a3d;border-radius:8px;padding:7px 9px}
#strip b{color:#eee;font-weight:600}
.sp{display:flex;align-items:center;gap:8px;font-size:13px;padding:5px 2px}
.sp .g{flex:1}
button.x{background:#2a2a3d;color:#9aa;padding:4px 8px;font-size:12px;line-height:1}
button.x:hover{background:#4a2634;color:#ffb0c4}
#wl,#wscan{border-radius:8px;background:#0e0e18}
#wl .sp,#wscan .sp{padding:7px 8px;border-bottom:1px solid #23233a}#wl .sp:last-child,#wscan .sp:last-child{border:0}
#wl .g,#wscan .g{cursor:pointer;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}#wl .g:hover,#wscan .g:hover{color:#ffb3de}
#wl .on{font-size:11px;color:#ff9ab8}
.grid2{display:grid;grid-template-columns:1fr 1fr;gap:6px}
.dpad{display:grid;grid-template-columns:repeat(3,54px);grid-template-rows:repeat(3,48px);gap:5px;justify-content:center;margin:10px auto}
.dpad button{font-size:18px;padding:0;background:#26263a;border:1px solid #445}
.dpad button:active{background:#ff5078}
.abtn{display:flex;justify-content:center;gap:12px;margin-top:6px}
.abtn button{min-width:72px;font-weight:600}
button.rot{font-size:20px;line-height:1;padding:6px 12px}
#oriv{min-width:56px;text-align:center;font-size:14px}
button.tu{min-width:48px;margin-left:6px}button.tu.off{background:#23233a;color:#8a8aa8}
#pgrid{display:grid;grid-template-columns:repeat(4,1fr);gap:4px;margin:6px 0}
#pgrid label{font-size:11px;color:#aab;display:flex;flex-direction:column}
#pgrid input{margin:2px 0;min-width:0}
#panban{display:none;align-items:center;gap:9px;margin:8px 0;padding:9px 10px;font-size:13px;
 border-radius:8px;background:#2b2614;border:1px solid #6b5a2f;color:#f0e6c8}
#panban .g{flex:1;min-width:0}#panban button{padding:6px 10px;font-size:12px;white-space:nowrap}</style>
</head><body><h1>&#9200; DigiFrame</h1>
<div id=strip data-t=web.strip.connecting>connecting&hellip;</div>
<div id=panban></div>
<input type=radio name=tab id=t1 checked><input type=radio name=tab id=t2><input type=radio name=tab id=t3><input type=radio name=tab id=t4>
<div class=tabs><label for=t1 data-t=web.tab.now>Now</label><label for=t2>Fun</label>
<label for=t3 data-t=web.tab.content>Content</label><label for=t4 data-t=web.tab.settings>Settings</label></div>
<div class=pane id=p1>
<div class=row><button onclick="api('stop')" data-t=web.now.back>&#9209; Back to clock</button>
<button onclick="api('celebrate')" data-t=web.now.celebrate>&#127881; Celebration</button></div>
<fieldset><legend data-t=web.msg.legend>Send a message</legend>
<input id=m placeholder="Hello!" data-tp=web.msg.ph style="width:64%">
<button onclick="api('msg','t='+encodeURIComponent(m.value))" data-t=web.msg.send>Send</button></fieldset>
<fieldset><legend data-t=web.bright.legend>Brightness</legend>
<div class=row style="flex-wrap:nowrap"><input type=range min=1 max=255 value=100 id=b aria-label=brightness style="flex:1"
 oninput="bv.textContent=Math.round(this.value*100/255)+'%'"
 onchange="api('brightness','v='+b.value)"><span id=bv class=st style="min-width:36px;text-align:right;margin:0">39%</span></div></fieldset>
</div>
<div class=pane id=p2>
<fieldset><legend>&#128250; Live Tab / YouTube Cast</legend>
<button onclick="window.open('/cast','_blank')" style="width:100%;font-weight:600">&#128250; Open YouTube / Tab Caster</button>
<div class=st>Streams any Firefox tab or window live onto the 64&times;64 display</div></fieldset>
<fieldset><legend>&#10024; Ambient Animations</legend>
<div class=row><label><input type=checkbox id=aclk checked> Show clock overlay</label></div>
<div class=grid2>
<button onclick="amb(0)">&#128187; Matrix</button>
<button onclick="amb(1)">&#127775; Starfield</button>
<button onclick="amb(2)">&#127752; Plasma</button>
<button onclick="amb(3)">&#128293; Fire</button>
<button onclick="amb(4)">&#129514; Lava Lamp</button>
<button onclick="amb(5)">&#127925; Equalizer</button>
<button onclick="amb(6)">&#127756; Aurora</button>
<button onclick="api('stop')" class=x>&#9209; Clock</button>
</div></fieldset>
<fieldset><legend>&#127918; Arcade Games &amp; Controller</legend>
<div class=grid2>
<button onclick="arc(0)">&#128013; Snake</button>
<button onclick="arc(1)">&#127955; Pong</button>
<button onclick="arc(2)">&#129521; Breakout</button>
<button onclick="arc(3)">&#129513; Tetris</button>
<button onclick="arc(4)">&#128038; Flappy</button>
<button onclick="arc(5)">&#128126; Invaders</button>
<button onclick="arc(6)">&#129430; Dino Run</button>
<button onclick="arc(7)">&#129516; Game of Life</button>
</div>
<div class=dpad>
<div></div><button onpointerdown="pad('up')" onpointerup="pad('stop')">&#9650;</button><div></div>
<button onpointerdown="pad('left')" onpointerup="pad('stop')">&#9664;</button>
<button onclick="pad('reset')" style="font-size:11px">RST</button>
<button onpointerdown="pad('right')" onpointerup="pad('stop')">&#9654;</button>
<div></div><button onpointerdown="pad('down')" onpointerup="pad('stop')">&#9660;</button><div></div>
</div>
<div class=abtn>
<button onclick="pad('a')">A / Jump / Rot</button>
<button onclick="pad('b')" class=x>B</button>
</div></fieldset>
<fieldset><legend>&#127991; Status Card</legend>
<input id=ct placeholder="Title" style="width:45%">
<input id=cs placeholder="Subtitle" style="width:45%"><br>
<select id=ci><option value=star>Star</option><option value=heart>Heart</option><option value=bolt>Bolt</option><option value=sun>Sun</option><option value=moon>Moon</option><option value=check>Check</option></select>
<input id=cc type=color value="#64dcff" style="padding:2px;height:34px;width:48px">
<button onclick="sendCard()">Show Card</button></fieldset>
</div>
<div class=pane id=p3>
<fieldset><legend data-t=web.gif.legend>GIFs (c_* = character pack)</legend><ul id=l></ul>
<input type=file id=f accept=".gif,image/gif" aria-label="GIF file"><br>
<input id=n placeholder="name" data-tp=web.gif.name style="width:100px">
<label><input type=checkbox id=p> <span data-t=web.gif.pack>character pack</span></label>
<button onclick=up() data-t=web.gif.upload>Upload</button>
<div class=st id=gst>.gif only &middot; max 512 KB &middot; 64&times;64 px recommended (up to 128&times;128 auto-scaled)</div></fieldset>
<fieldset><legend data-t=web.cameo.legend>Random cameo every</legend>
<input id=iv type=number min=0 value=20 style="width:60px" aria-label="cameo interval"> <span data-t=web.cameo.unit>min (0 = off)</span>
<button onclick="api('interval','m='+iv.value)" data-t=web.set>Set</button></fieldset>
<fieldset><legend data-t=web.ev.legend>Special days</legend><ul id=ev></ul>
<input id=ed placeholder="MM-DD" style="width:70px">
<select id=et aria-label="day type"><option value=custom data-t=web.ev.custom>custom</option><option value=birthday data-t=web.ev.birthday>birthday</option></select>
<input id=em placeholder="message" data-tp=web.ev.msg style="width:98%">
<button onclick=addEv() data-t=web.ev.add>Add / update</button>
<div class=st data-t=web.ev.hint>type drives the visual: custom = fireworks, birthday = cake</div></fieldset>
</div>
<div class=pane id=p4>
<fieldset><legend data-t=web.tz.legend>Time zone</legend>
<select id=tzr aria-label="time zone" onchange=tzShow() style="width:98%"></select>
<input id=tzc placeholder="CET-1CEST,M3.5.0,M10.5.0/3" aria-label="POSIX time-zone rule" style="width:94%;display:none">
<input id=tz type=number step=0.25 placeholder="UTC offset (hours)" data-tp=web.tz.ph style="width:55%;display:none">
<button onclick=saveTz() data-t=web.save>Save</button>
<div class=st id=tzst></div>
<div class=st data-t=web.tz.hint>pick your region and summer time switches by itself &mdash; clock updates right away</div></fieldset>
<fieldset><legend>Manual Date &amp; Time (Offline)</legend>
<div class=row>
<input id=md type=date style="flex:1">
<input id=mt type=time style="width:110px">
<button onclick="saveManTime()">Set</button>
</div>
<div class=st id=mtst>Use when running without WiFi / internet NTP</div></fieldset>
<fieldset><legend data-t=web.loc.legend>Weather location</legend>
<input id=la placeholder="latitude" style="width:28%">
<input id=lo placeholder="longitude" style="width:28%">
<button onclick="api('loc','la='+encodeURIComponent(la.value)+'&lo='+encodeURIComponent(lo.value))" data-t=web.save>Save</button>
<div class=st data-t=web.loc.hint>decimal degrees, e.g. 12.97 / 77.59 &mdash; weather refreshes right away</div></fieldset>
<fieldset><legend data-t=web.wifi.legend>WiFi</legend>
<ul id=wl></ul>
<div class=row><button type=button class=x onclick="scanWifi()">&#128268; Scan 2.4 GHz networks</button>
<span class=st id=wscst></span></div>
<ul id=wscan style="margin-bottom:6px"></ul>
<input id=ws placeholder="network name (SSID)" style="width:94%"><br>
<input id=wp type=password placeholder="password" data-tp=web.wifi.pass style="width:60%">
<button onclick="saveWifi()" data-t=web.wifi.save>Save &amp; connect</button>
<div class=st id=wst></div>
<div class=st data-t=web.wifi.hint>saved networks are tried strongest first whenever the frame
boots or loses its connection &mdash; tap a name to update its password</div></fieldset>
<fieldset><legend data-t=web.disp.legend>Display</legend>
<div class=row><button class=rot onclick=rot(-1) aria-label="rotate left" title="rotate left">&#10226;</button>
<span id=oriv>0&deg;</span>
<button class=rot onclick=rot(1) aria-label="rotate right" title="rotate right">&#10227;</button></div>
<div class=st data-t=web.disp.rot.hint>rotates everything on the panel, for a frame hung on its side</div>
<div class=row style="margin-top:10px"><span data-t=web.disp.temp>Temperature</span>
<button class=tu id=tuc onclick="setTU(0)">&deg;C</button><button class=tu id=tuf onclick="setTU(1)">&deg;F</button></div>
<div class=row><span data-t=web.disp.clock>Clock</span>
<button class=tu id=ck12 onclick="setCK(0)">12h</button><button class=tu id=ck24 onclick="setCK(1)">24h</button></div>
<div class=row><span data-t=web.disp.lang>Language</span>
<select id=lng aria-label=language onchange=setLang(this.value)></select></div></fieldset>
<fieldset><legend>Telegram</legend>
<input id=tt placeholder="bot token (from @BotFather)" style="width:94%"><br>
<input id=tc placeholder="allowed chat id" style="width:60%">
<button onclick="api('tgconfig','t='+encodeURIComponent(tt.value)+'&c='+encodeURIComponent(tc.value))" data-t=web.save>Save</button>
<div class=st id=tst></div>
<button onclick="api('tgtest')" data-t=web.tg.test>Test Telegram send</button></fieldset>
<fieldset><legend>Home Assistant (MQTT)</legend>
<label><input type=checkbox id=mqe> <span data-t=web.mqtt.enable>enable</span></label><br>
<input id=mqh placeholder="broker host/IP" style="width:60%">
<input id=mqp type=number placeholder="1883" style="width:70px"><br>
<input id=mqu placeholder="username (optional)" style="width:45%">
<input id=mqw type=password placeholder="password" data-tp=web.wifi.pass style="width:45%">
<button onclick=saveMqtt() data-t=web.save>Save</button>
<div class=st data-t=web.mqtt.hint>the clock announces itself to Home Assistant via MQTT discovery</div></fieldset>
<fieldset><legend data-t=web.pan.legend>Panel wiring</legend>
<details><summary class=st style=cursor:pointer data-t=web.pan.open>change the HUB75 pins and driver</summary>
<div class=st data-t=web.pan.hint>for matrix boards whose HUB75 pins are fixed by the PCB. Needs an ESP32-S3 with
16 MB flash and octal PSRAM. New settings are tried for one boot: confirm them, or the frame goes back to
the old wiring after 10 minutes or a power cycle.</div>
<div id=pgrid></div>
<div class=row><label><span data-t=web.pan.drv>driver chip</span> <select id=pdrv onchange=panMark()></select></label></div>
<div class=row><label><input type=checkbox id=pclk> <span data-t=web.pan.clk>invert clock phase</span></label>
<label><span data-t=web.pan.lat>latch blanking</span> <input id=plat type=number min=1 max=4 style="width:44px"></label></div>
<div class=row><button class=x onclick="panFill(PAN.defaults)" data-t=web.pan.defaults>DigiFrame default</button>
<button onclick=panTry() data-t=web.pan.try>Test these settings</button></div>
<div class=st id=pst></div></details></fieldset>
<fieldset><legend data-t=web.fw.legend>Firmware</legend>
<div class=st><span data-t=web.fw.running>running</span> <b id=fwv>&hellip;</b></div>
<div style="margin-top:8px">
<input type=file id=fw accept=.bin aria-label="firmware image"><br>
<button onclick=ota() data-t=web.fw.flash>&#9889; Upload &amp; flash</button>
<div class=st id=ost data-t=web.fw.binhint>DigiFrame.ino.bin (app image) &mdash; frame reboots when done</div>
</div></fieldset>
<fieldset><legend data-t=web.log.legend>Logs (live)</legend>
<pre id=log style="background:#0a0a12;padding:8px;border-radius:6px;max-height:220px;overflow:auto;font-size:11px;white-space:pre-wrap;margin:0"></pre>
<button onclick="loadLogs()" data-t=web.log.refresh>&#8635; Refresh</button></fieldset>
</div>
<script>
let L={},CFG={};
function T(k){return L[k]!=null?L[k]:k}
function F(k,...a){return T(k).replace(/\{(\d+)\}/g,(m,i)=>a[i]!=null?a[i]:'')}
function esc(s){return String(s==null?'':s).replace(/[<>&"]/g,c=>({'<':'&lt;','>':'&gt;','&':'&amp;','"':'&quot;'}[c]))}
async function loadLang(){try{L=await (await fetch('/api/i18n',{cache:'no-store'})).json();
 document.documentElement.lang=L.lang||'en';
 document.querySelectorAll('[data-t]').forEach(e=>{if(L[e.dataset.t]!=null)e.textContent=L[e.dataset.t]});
 document.querySelectorAll('[data-tp]').forEach(e=>{if(L[e.dataset.tp]!=null)e.placeholder=L[e.dataset.tp]})}
 catch(e){}}
async function setLang(c){await fetch('/api/lang',{method:'POST',
 headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'v='+encodeURIComponent(c)});
 location.reload()}
async function api(ep,body){await fetch('/api/'+ep,{method:'POST',
 headers:{'Content-Type':'application/x-www-form-urlencoded'},body:body||''});load();loadLogs();loadCfg();loadEv();loadNets()}
function amb(s){api('ambient','s='+s+'&c='+(aclk.checked?'1':'0'))}
function arc(g){api('arcade','g='+g)}
function pad(a){fetch('/api/pad',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'a='+encodeURIComponent(a)})}
function sendCard(){api('card','t='+encodeURIComponent(ct.value)+'&s='+encodeURIComponent(cs.value)+'&i='+encodeURIComponent(ci.value)+'&c='+encodeURIComponent(cc.value))}
async function scanWifi(){
 wscst.textContent='Scanning...';
 for(let i=0;i<8;i++){
  try{
   const r=await fetch('/api/wifiscan');
   if(r.status===200){
    const j=await r.json();
    const seen=new Set();
    const list=j.filter(x=>!seen.has(x.ssid)&&seen.add(x.ssid)).sort((a,b)=>b.rssi-a.rssi);
    wscst.textContent=list.length?list.length+' networks found (tap to select)':'No 2.4 GHz networks found';
    wscan.innerHTML=list.map(n=>`<li class=sp style="cursor:pointer" onclick="ws.value=this.dataset.s;wp.focus()" data-s="${esc(n.ssid)}"><span class=g>${esc(n.ssid)}</span><span class=st>${n.rssi} dBm &middot; ch ${n.ch}</span></li>`).join('');
    return;
   }
  }catch(e){}
  await new Promise(res=>setTimeout(res,800));
 }
 wscst.textContent='Scan busy — try again';
}
async function saveWifi(){
 if(!ws.value.trim()){wst.textContent='Enter a WiFi network name (SSID)';return}
 wst.textContent='Saving & connecting to '+ws.value+'...';
 try{const r=await fetch('/api/wifi',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},
  body:'s='+encodeURIComponent(ws.value)+'&p='+encodeURIComponent(wp.value)});
  wst.textContent=await r.text();loadNets();loadLogs()}
 catch(e){wst.textContent='Saved — check panel or http://digiframe.local'}}
async function loadNets(){try{let j=await (await fetch('/api/wifinets')).json();
 wl.innerHTML=j.length?j.map(n=>`<li class=sp data-s="${esc(n.ssid)}"><span class=g title="${T('web.wifi.update')}" onclick="ws.value=this.parentNode.dataset.s;wp.focus()">${esc(n.ssid)}</span>`
  +(n.cur?'<span class=on>'+esc(T('web.wifi.cur'))+'</span>':'')+`<button class=x onclick="api('wifidel','s='+encodeURIComponent(this.parentNode.dataset.s))" aria-label="${T('web.wifi.forget')}" title="${T('web.wifi.forget')}">&#10005;</button></li>`).join('')
  :'<li class="sp st">'+esc(T('web.wifi.none'))+'</li>'}catch(e){}}
let ORI=0;
function showOri(){oriv.textContent=ORI*90+String.fromCharCode(176)}
function rot(d){ORI=(ORI+d+4)%4;showOri();api('orient','v='+ORI)}
function showTU(f){tuc.classList.toggle('off',!!f);tuf.classList.toggle('off',!f)}
function setTU(f){showTU(f);api('tempunit','v='+(f?'f':'c'))}
function showCK(h){ck12.classList.toggle('off',!!h);ck24.classList.toggle('off',!h)}
function setCK(h){showCK(h);api('clock','v='+(h?24:12))}
async function load(){try{let r=await fetch('/api/list'),j=await r.json();
 l.innerHTML=j.map(g=>{const nm=typeof g==='string'?g:g.name;const kb=g.size?' ('+Math.max(1,Math.round(g.size/1024))+' KB)':'';
 return `<li class=sp><span class=g>${esc(nm)}<span class=st>${kb}</span></span><button onclick="api('play','g='+encodeURIComponent('${esc(nm)}'))">&#9654;</button>
 <button class=x onclick="api('del','g='+encodeURIComponent('${esc(nm)}'))">&#128465;</button></li>`}).join('')}catch(e){}}
async function up(){
 const file=f.files&&f.files.item(0);if(!file){gst.textContent='Pick a .gif file first';return}
 if(!file.name.toLowerCase().endsWith('.gif')&&file.type!=='image/gif'){gst.textContent='Rejected: only .gif files are allowed';return}
 if(file.size>524288){gst.textContent='Rejected: max file size is 512 KB ('+Math.round(file.size/1024)+' KB selected)';return}
 gst.textContent='Uploading '+file.name+'...';
 let fd=new FormData();fd.append('file',file);
 const r=await fetch('/api/upload?name='+encodeURIComponent(n.value)+'&pack='+(p.checked?'1':'0'),{method:'POST',body:fd});
 gst.textContent=await r.text();f.value='';n.value='';load()}
async function loadLogs(){try{let r=await fetch('/api/logs');log.textContent=await r.text();
 log.scrollTop=log.scrollHeight}catch(e){}}
function ota(){const file=fw.files&&fw.files.item(0);if(!file){ost.textContent=T('web.fw.pick');return}
 if(!confirm(F('web.fw.confirm',file.name)))return;
 let x=new XMLHttpRequest();x.open('POST','/api/ota');
 x.upload.onprogress=e=>{if(e.lengthComputable)ost.textContent=F('web.fw.pct',Math.round(100*e.loaded/e.total))};
 x.onload=()=>{ost.textContent=x.responseText};
 x.onerror=()=>{ost.textContent=T('web.fw.lost')};
 let fd=new FormData();fd.append('file',file);x.send(fd);
 ost.textContent=T('web.fw.uploading')}
async function loadCfg(){try{let r=await fetch('/api/config'),j=await r.json();
 ws.placeholder=j.ssid?F('web.wifi.ssidis',j.ssid):T('web.wifi.ssid');
 tc.placeholder=j.chat?F('web.tg.chatis',j.chat):T('web.tg.chat');
 tt.placeholder=j.token?F('web.tg.tokenis',j.token):T('web.tg.token');
 la.placeholder=T('web.loc.lat')+': '+j.lat;lo.placeholder=T('web.loc.lon')+': '+j.lon;
 if(j.bright!=null&&document.activeElement!==b){b.value=j.bright;bv.textContent=Math.round(j.bright*100/255)+'%'}
 j.wifiTxt=wifiTxt(j);
 wst.textContent=F('web.wifi.status',j.wifiTxt);ORI=j.orient||0;showOri();showTU(j.tempF);showCK(j.h24);
 if(j.langs&&lng.options.length!=j.langs.length)
  lng.innerHTML=j.langs.map(x=>`<option value="${esc(x.c)}">${esc(x.n)}</option>`).join('');
 lng.value=j.lang;tst.textContent='';fwv.textContent='v'+j.fw;
 mqe.checked=!!j.mqttEn;mqh.placeholder=j.mqttHost||T('web.mqtt.host');mqp.placeholder=j.mqttPort||1883;mqu.placeholder=j.mqttUser||T('web.mqtt.user');
 CFG=j;drawStrip(j);panBanner(j);
 tz.placeholder='UTC'+(j.tz>=0?'+':'')+(j.tz/3600)+'h';tzLoad(j)}catch(e){strip.textContent=T('web.strip.unreachable')}}
const TZP=[['UTC','UTC0'],
 ['London, Dublin, Lisbon','GMT0BST,M3.5.0/1,M10.5.0'],
 ['Berlin, Paris, Rome, Vienna, Zurich','CET-1CEST,M3.5.0,M10.5.0/3'],
 ['Athens, Helsinki, Kyiv','EET-2EEST,M3.5.0/3,M10.5.0/4'],
 ['Istanbul, Moscow, Riyadh','<+03>-3'],['Dubai','<+04>-4'],
 ['India','IST-5:30'],['Nepal','<+0545>-5:45'],
 ['Singapore, Hong Kong, Perth','<+08>-8'],['Tokyo, Seoul','JST-9'],
 ['Sydney, Melbourne','AEST-10AEDT,M10.1.0,M4.1.0/3'],['Brisbane','AEST-10'],
 ['Auckland','NZST-12NZDT,M9.5.0,M4.1.0/3'],
 ['New York, Toronto','EST5EDT,M3.2.0,M11.1.0'],['Chicago, Dallas','CST6CDT,M3.2.0,M11.1.0'],
 ['Denver','MST7MDT,M3.2.0,M11.1.0'],['Phoenix','MST7'],
 ['Los Angeles, Vancouver','PST8PDT,M3.2.0,M11.1.0'],['São Paulo','<-03>3']];
let TZI=false;
function tzShow(){tzc.style.display=tzr.value=='*'?'':'none';tz.style.display=tzr.value==''?'':'none'}
function tzOff(s){const h=Math.floor(Math.abs(s)/3600),m=Math.round(Math.abs(s)%3600/60);
 return (s<0?'-':'+')+h+(m?':'+String(m).padStart(2,'0'):'')}
function tzLoad(j){
 if(j.utcNow!=null)tzst.textContent=F('web.tz.now',tzOff(j.utcNow));
 if(TZI)return;TZI=true;
 tzr.innerHTML=TZP.map(p=>`<option value="${esc(p.at(1))}">${esc(p.at(0))}</option>`).join('')
  +`<option value="">${esc(T('web.tz.fixed'))}</option><option value="*">${esc(T('web.tz.custom'))}</option>`;
 const r=j.tzRule||'';
 if(!r)tzr.value='';else if(TZP.some(p=>p.at(1)==r))tzr.value=r;else{tzr.value='*';tzc.value=r}
 tzShow()}
function wifiTxt(j){return j.wifiSt=='up'?F('web.wifi.up',j.ip):j.wifiSt=='ap'?T('web.wifi.ap')
 :j.wifiSt=='down'?T('web.wifi.down'):j.wifi}
function drawStrip(j){
 let what='<b>'+esc(T('web.mode.'+(j.mode|0)))+'</b>';
 strip.innerHTML=what+' &middot; '+esc(j.wifiTxt||j.wifi)+' &middot; '+j.heap+'KB'}
async function loadEv(){try{let r=await fetch('/api/events'),j=await r.json();
 ev.innerHTML=j.length?j.map(e=>`<li>${e.date} [${e.type}] ${e.message} <button onclick="delEv('${e.date}')">&#128465;</button></li>`).join(''):'<li class=st>'+esc(T('web.ev.none'))+'</li>'}catch(e){}}
async function addEv(){if(!ed.value)return;await fetch('/api/events',{method:'POST',
 headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'d='+encodeURIComponent(ed.value)+'&t='+et.value+'&m='+encodeURIComponent(em.value)});em.value='';loadEv()}
async function delEv(d){await fetch('/api/eventdel',{method:'POST',
 headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'d='+encodeURIComponent(d)});loadEv()}
async function saveMqtt(){await api('mqtt','en='+(mqe.checked?'1':'0')+'&h='+encodeURIComponent(mqh.value)+'&p='+(mqp.value||1883)+'&u='+encodeURIComponent(mqu.value)+'&w='+encodeURIComponent(mqw.value))}
async function saveTz(){let b;
 if(tzr.value==''){const h=tz.value===''?(CFG.tz||0)/3600:parseFloat(tz.value);if(isNaN(h))return;b='s='+Math.round(h*3600)}
 else b='r='+encodeURIComponent(tzr.value=='*'?tzc.value.trim():tzr.value);
 const r=await fetch('/api/tz',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:b});
 if(!r.ok){tzst.textContent=T('web.tz.bad');return}
 loadCfg();loadLogs()}
async function saveManTime(){
 if(!md.value||!mt.value){mtst.textContent='Pick both date and time';return}
 const r=await fetch('/api/time',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},
  body:'d='+encodeURIComponent(md.value)+'&t='+encodeURIComponent(mt.value)});
 mtst.textContent=r.ok?'Clock updated!':'Invalid date/time';
 if(r.ok){loadCfg();loadLogs()}}
let PAN=null;
async function loadPanel(){try{PAN=await (await fetch('/api/panel',{cache:'no-store'})).json();
 if(!pgrid.children.length){
  pgrid.innerHTML=PAN.names.map((n,i)=>`<label>${esc(n)}<input type=number id=pp${i} min=1 max=48></label>`).join('');
  pdrv.innerHTML=PAN.drivers.map((d,i)=>`<option value=${i}>${esc(d)}</option>`).join('');
  pgrid.querySelectorAll('input').forEach(e=>e.oninput=panMark)}
 panFill(PAN.active)}catch(e){}}
function panFill(c){if(!c)return;c.pins.forEach((p,i)=>{document.getElementById('pp'+i).value=p});
 pdrv.value=c.drv;pclk.checked=!!c.clkph;plat.value=c.latblk;panMark()}
function panRead(){return {pins:PAN.names.map((_,i)=>parseInt(document.getElementById('pp'+i).value,10)),
 drv:pdrv.value|0,clkph:pclk.checked,latblk:plat.value|0}}
function panMark(){if(!PAN)return false;const c=panRead();let bad='';
 c.pins.forEach((p,i)=>{const b=!PAN.gpios.includes(p)||c.pins.indexOf(p)!=i;
  document.getElementById('pp'+i).style.outline=b?'2px solid #ff5078':'';if(b&&!bad)bad=PAN.names.at(i)});
 pst.textContent=bad?F('web.pan.bad',bad):'';return !bad}
async function panTry(){if(!panMark()||!confirm(T('web.pan.confirm')))return;
 const r=await fetch('/api/panel',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(panRead())});
 const t=await r.text();if(!r.ok){pst.textContent=t;return}
 pst.textContent=T('web.pan.rebooting');setTimeout(()=>location.reload(),15000)}
function panBanner(j){if(!j.panelTrial){panban.style.display='none';panban.dataset.on='';return}
 if(!panban.dataset.on){panban.dataset.on=1;
  panban.innerHTML=`<div class=g>${esc(T('web.pan.trial'))} <b id=panleft></b></div>`
   +`<button onclick=panKeep()>${esc(T('web.pan.keep'))}</button>`
   +`<button class=x onclick=panRevert()>${esc(T('web.pan.revert'))}</button>`}
 const s=j.panelTrialLeft|0;
 panleft.textContent=F('web.pan.left',Math.floor(s/60)+':'+String(s%60).padStart(2,'0'));
 panban.style.display='flex'}
async function panKeep(){await fetch('/api/panelkeep',{method:'POST'});panban.dataset.on='';loadCfg();loadPanel()}
async function panRevert(){if(!confirm(T('web.pan.revertq')))return;
 await fetch('/api/panelrevert',{method:'POST'});
 panban.innerHTML='<div class=g>'+esc(T('web.pan.rebooting'))+'</div>';setTimeout(()=>location.reload(),15000)}
async function boot(){await loadLang();await loadCfg();
 load();loadLogs();loadEv();loadNets();loadPanel()}
boot();
setInterval(loadLogs,2000);
setInterval(loadCfg,5000);
</script></body></html>)HTML";

const char CAST_HTML[] PROGMEM = R"HTML(<!doctype html><html><head><meta charset=utf-8>
<meta name=viewport content="width=device-width,initial-scale=1"><title>DigiFrame Cast</title>
<style>body{font-family:system-ui;background:#141420;color:#eee;max-width:420px;margin:24px auto;text-align:center;padding:12px}
button{border-radius:8px;border:0;background:#ff5078;color:#fff;padding:10px 14px;margin:6px;cursor:pointer;font-weight:600}
canvas{border:2px solid #333;border-radius:8px;width:192px;height:192px;image-rendering:pixelated;margin:12px auto;display:block}
.note{font-size:12px;color:#9aa;margin-top:12px;line-height:1.4}
</style></head><body>
<h2>&#128250; DigiFrame YouTube / Tab Cast</h2>
<button onclick="go()">&#9654; Pick YouTube Tab &amp; Cast</button>
<button onclick="halt()" style="background:#333">&#9209; Stop</button>
<canvas id=cv width=64 height=64></canvas>
<div id=st style="font-size:13px;color:#aab">Ready</div>
<div class=note>Firefox tip: if capture is blocked on HTTP, open <b>about:config</b> once and set <b>media.getdisplaymedia.insecure.enabled</b> to <b>true</b>.</div>
<video id=vid autoplay playsinline style="display:none"></video>
<script>
let s=null,tm=null,busy=false;
const ctx=cv.getContext('2d',{willReadFrequently:true});
async function go(){
 try{
  s=await navigator.mediaDevices.getDisplayMedia({video:{frameRate:20},audio:false});
  vid.srcObject=s;
  const tracks=s.getVideoTracks();
  if(tracks&&tracks.length)tracks.at(0).onended=halt;
  st.textContent='Casting live...';tm=setInterval(tick,50);
 }catch(e){st.textContent='Error: '+e.message}
}
function halt(){
 clearInterval(tm);tm=null;
 if(s){s.getTracks().forEach(t=>t.stop());s=null}
 fetch('/api/stop',{method:'POST'}).catch(()=>{});st.textContent='Stopped';
}
async function tick(){
 if(busy||!vid.videoWidth)return;busy=true;
 try{
  ctx.drawImage(vid,0,0,64,64);
  const d=ctx.getImageData(0,0,64,64).data,b=new Uint16Array(4096);
  for(let i=0,p=0;i<4096;i++,p+=4)b[i]=((d[p]&0xF8)<<8)|((d[p+1]&0xFC)<<3)|(d[p+2]>>3);
  await fetch('/api/cast',{method:'POST',body:b.buffer});
 }catch(e){}
 busy=false;
}
</script></body></html>)HTML";
String uploadErr = "";
size_t uploadBytes = 0;

void handleUpload() {
  HTTPUpload &up = web.upload();
  if (up.status == UPLOAD_FILE_START) {
    uploadErr = "";
    uploadBytes = 0;
    String nm = web.arg("name");
    if (!nm.length()) nm = up.filename;
    int slash = nm.lastIndexOf('/');
    if (slash >= 0) nm = nm.substring(slash + 1);
    int bslash = nm.lastIndexOf('\\');
    if (bslash >= 0) nm = nm.substring(bslash + 1);
    nm.replace(" ", "_");
    String low = nm; low.toLowerCase();
    if (!low.endsWith(".gif")) {
      String fnLow = up.filename; fnLow.toLowerCase();
      if (!fnLow.endsWith(".gif")) { uploadErr = "only .gif files allowed"; return; }
      nm += ".gif";
    }
    if (web.arg("pack") == "1" && !nm.startsWith("c_")) nm = "c_" + nm;
    webUpload = LittleFS.open("/" + nm, "w");
    if (!webUpload) uploadErr = "flash write error";
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (uploadErr.length() || !webUpload) return;
    if (uploadBytes == 0 && up.currentSize >= 6) {
      if (memcmp(up.buf, "GIF87a", 6) != 0 && memcmp(up.buf, "GIF89a", 6) != 0) {
        uploadErr = "invalid GIF header";
        String badPath = webUpload.name();
        webUpload.close();
        LittleFS.remove(badPath);
        return;
      }
    }
    uploadBytes += up.currentSize;
    if (uploadBytes > 524288UL) {
      uploadErr = "exceeds 512 KB limit";
      String badPath = webUpload.name();
      webUpload.close();
      LittleFS.remove(badPath);
      return;
    }
    webUpload.write(up.buf, up.currentSize);
  } else if (up.status == UPLOAD_FILE_END) {
    if (webUpload) {
      String saved = webUpload.name();
      webUpload.close();
      if (!uploadErr.length()) logLine("GIF uploaded: " + saved + " (" + String(uploadBytes / 1024) + " KB)");
    }
  } else if (up.status == UPLOAD_FILE_ABORTED) {
    if (webUpload) { String p = webUpload.name(); webUpload.close(); LittleFS.remove(p); }
    uploadErr = "upload aborted";
  }
}

void handleOtaUpload() {
  HTTPUpload &up = web.upload();
  if (up.status == UPLOAD_FILE_START) {
    otaError     = "";
    otaLastShown = 0;
    logLine("OTA start: " + up.filename);
    otaQuiesce();
    otaScreen("0 KB");
    if (!Update.begin(UPDATE_SIZE_UNKNOWN)) { otaFail(Update.errorString()); return; }
    otaBegun = true;
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (!otaBegun) return;
    if (up.totalSize == 0 && !otaLooksLikeApp(up.buf, up.currentSize)) {
      otaFail("not an app image - upload DigiFrame.ino.bin");
      return;
    }
    if (Update.write(up.buf, up.currentSize) != up.currentSize) {
      otaFail(Update.errorString());
      return;
    }
    uint32_t done = up.totalSize + up.currentSize;
    if (done - otaLastShown > 131072) {
      otaLastShown = done;
      otaScreen(String(done / 1024) + " KB");
    }
  } else if (up.status == UPLOAD_FILE_END) {
    if (!otaBegun) return;
    otaBegun = false;
    if (Update.end(true)) {
      otaScreen(tr("panel.done"));
      logLine("OTA OK (" + String(up.totalSize / 1024) + " KB) - rebooting");
    } else otaFail(Update.errorString());
  } else if (up.status == UPLOAD_FILE_ABORTED) {
    if (otaBegun) otaFail("upload aborted");
  }
}
void setupWeb() {
  web.on("/", HTTP_GET, []() { web.send_P(200, "text/html", DASH_HTML); });
  web.on("/cast", HTTP_GET, []() { web.send_P(200, "text/html", CAST_HTML); });
  web.on("/api/cast", HTTP_POST, []() {
    String raw = web.arg("plain");
    if (raw.length() >= PANEL_W * PANEL_H * 2) {
      castSetFrame565((const uint8_t *)raw.c_str(), raw.length());
      web.send(200, "text/plain", "ok");
    } else {
      web.send(400, "text/plain", "need 8192 bytes RGB565");
    }
  });
  web.on("/api/logs", HTTP_GET, []() { web.send(200, "text/plain", ctlLogsText()); });
  web.on("/api/tgtest", HTTP_POST, []() { ctlTgTest(); web.send(200, "text/plain", "ok"); });
  web.on("/api/list", HTTP_GET, []() { web.send(200, "application/json", ctlListGifsJson()); });
  web.on("/api/msg", HTTP_POST, []() { ctlSendMsg(web.arg("t"), false); web.send(200, "text/plain", "ok"); });
  web.on("/api/brightness", HTTP_POST, []() { ctlSetBrightness(web.arg("v").toInt()); web.send(200, "text/plain", "ok"); });
  web.on("/api/play", HTTP_POST, []() {
    String g = web.arg("g");
    if (!g.startsWith("/")) g = "/" + g;
    bool ok = openGif(g, true);
    if (ok) { mode = MODE_GIF; logLine("GIF play: " + g); }
    web.send(ok ? 200 : 404, "text/plain", ok ? "ok" : "gif open failed");
  });
  web.on("/api/del", HTTP_POST, []() { ctlDelGif(web.arg("g")); web.send(200, "text/plain", "ok"); });
  web.on("/api/interval", HTTP_POST, []() { ctlSetInterval(web.arg("m").toInt()); web.send(200, "text/plain", "ok"); });
  web.on("/api/celebrate", HTTP_POST, []() { ctlCelebrate(); web.send(200, "text/plain", "ok"); });
  web.on("/api/ambient", HTTP_POST, []() {
    startAmbient(web.arg("s").toInt(), web.arg("c") != "0");
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/arcade", HTTP_POST, []() {
    startArcade(web.arg("g").toInt());
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/pad", HTTP_POST, []() {
    arcadeSetInput(web.arg("a"));
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/card", HTTP_POST, []() {
    startCard(web.arg("t"), web.arg("s"), web.arg("i"), web.arg("c"), 0);
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/events", HTTP_GET, []() { web.send(200, "application/json", ctlListEventsJson()); });
  web.on("/api/events", HTTP_POST, []() {
    bool ok = ctlAddEvent(web.arg("d"), web.arg("t"), web.arg("m"));
    web.send(ok ? 200 : 400, "text/plain", ok ? "ok" : "bad date or list full");
  });
  web.on("/api/eventdel", HTTP_POST, []() { ctlDelEvent(web.arg("d")); web.send(200, "text/plain", "ok"); });
  web.on("/api/mqtt", HTTP_POST, []() {
    ctlSetMqtt(web.arg("en") == "1", web.arg("h"), web.arg("p").toInt(), web.arg("u"), web.arg("w"));
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/stop", HTTP_POST, []() { ctlStop(); web.send(200, "text/plain", "ok"); });
  web.on("/api/upload", HTTP_POST, []() {
    bool ok = uploadErr.length() == 0;
    web.send(ok ? 200 : 400, "text/plain", ok ? "Uploaded OK" : ("Rejected: " + uploadErr));
  }, handleUpload);
  web.on("/api/ota", HTTP_POST, []() {
    bool ok = (otaError.length() == 0) && Update.isFinished();
    if (!ok && otaError.length() == 0) otaError = "no file received";
    web.sendHeader("Connection", "close");
    web.send(ok ? 200 : 500, "text/plain", ok ? "OK - flashed, rebooting..." : ("FAILED: " + otaError));
    if (ok) { delay(500); ESP.restart(); }
  }, handleOtaUpload);
  web.on("/api/config", HTTP_GET, []() { web.send(200, "application/json", ctlStatusJson()); });
  web.on("/api/wifi", HTTP_POST, []() {
    if (!ctlSetWifi(web.arg("s"), web.arg("p"))) { web.send(400, "text/plain", "SSID required"); return; }
    web.send(200, "text/plain", "ok — connecting to " + cfgWifiSsid);
  });
  web.on("/api/wifinets", HTTP_GET, []() { web.send(200, "application/json", ctlWifiNetsJson()); });
  web.on("/api/wifidel", HTTP_POST, []() {
    if (!ctlForgetWifi(web.arg("s"))) { web.send(404, "text/plain", "not saved"); return; }
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/wifiscan", HTTP_GET, []() {
    int n = WiFi.scanComplete();
    if (n < 0) {
      WiFi.scanDelete();
      n = WiFi.scanNetworks(false, false);
    }
    String json = "[";
    for (int i = 0; i < n; i++) {
      String s = WiFi.SSID(i);
      if (!s.length()) continue;
      s.replace("\\", "\\\\"); s.replace("\"", "\\\"");
      if (json.length() > 1) json += ",";
      json += "{\"ssid\":\"" + s + "\",\"rssi\":" + String(WiFi.RSSI(i)) + ",\"ch\":" + String(WiFi.channel(i)) + "}";
    }
    json += "]";
    WiFi.scanDelete();
    web.send(200, "application/json", json);
  });
  web.on("/api/orient", HTTP_POST, []() { ctlSetOrient(web.arg("v").toInt()); web.send(200, "text/plain", "ok"); });
  web.on("/api/tempunit", HTTP_POST, []() {
    String v = web.arg("v"); v.toLowerCase();
    if (v != "c" && v != "f") { web.send(400, "text/plain", "use v=c or v=f"); return; }
    ctlSetTempUnit(v == "f"); web.send(200, "text/plain", "ok");
  });
  web.on("/api/panel", HTTP_GET, []() { web.send(200, "application/json", ctlPanelJson()); });
  web.on("/api/panel", HTTP_POST, []() {
    String err = web.hasArg("defaults") ? ctlPanelDefaults() : ctlPanelApplyJson(web.arg("plain"));
    if (err.length()) { web.send(400, "text/plain", err); return; }
    web.send(200, "text/plain", "ok - rebooting to try it");
  });
  web.on("/api/panelkeep", HTTP_POST, []() {
    if (!ctlPanelKeep()) { web.send(409, "text/plain", "no wiring trial is running"); return; }
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/panelrevert", HTTP_POST, []() { ctlPanelRevert(); web.send(200, "text/plain", "ok - rebooting"); });
  web.on("/api/clock", HTTP_POST, []() {
    String v = web.arg("v");
    if (v != "12" && v != "24") { web.send(400, "text/plain", "use v=12 or v=24"); return; }
    ctlSet24h(v == "24"); web.send(200, "text/plain", "ok");
  });
  web.on("/api/lang", HTTP_POST, []() {
    if (!ctlSetLang(langIndex(web.arg("v")))) { web.send(400, "text/plain", "use v=" + langCodeList()); return; }
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/i18n", HTTP_GET, []() { web.send(200, "application/json; charset=utf-8", ctlI18nJson()); });
  web.on("/api/loc", HTTP_POST, []() {
    if (!ctlSetLoc(web.arg("la"), web.arg("lo"))) { web.send(400, "text/plain", "bad lat/lon"); return; }
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/tz", HTTP_POST, []() {
    if (web.hasArg("r") && web.arg("r").length()) {
      if (!ctlSetTzRule(web.arg("r"))) { web.send(400, "text/plain", "not a POSIX TZ rule"); return; }
    } else if (web.hasArg("s") && web.arg("s").length()) { ctlSetTz(web.arg("s").toInt()); }
    else if (web.hasArg("r")) { ctlSetTzRule(""); }
    else { web.send(400, "text/plain", "use r=<rule> or s=<seconds>"); return; }
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/time", HTTP_POST, []() {
    if (!ctlSetManualTime(web.arg("d"), web.arg("t"))) { web.send(400, "text/plain", "bad date/time"); return; }
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/tgconfig", HTTP_POST, []() { ctlSetTg(web.arg("t"), web.arg("c")); web.send(200, "text/plain", "ok"); });
  web.onNotFound([]() {
    if (portalActive) { web.sendHeader("Location", "http://192.168.4.1", true); web.send(302, "text/plain", ""); }
    else { web.send(404, "text/plain", "not found"); }
  });
  web.begin();
}
