/* DigiFrame — local web dashboard + captive portal pages */
#pragma once

const char DASH_HTML[] PROGMEM = R"HTML(<!doctype html><html><head>
<meta name=viewport content="width=device-width,initial-scale=1"><title>DigiFrame</title>
<style>*{box-sizing:border-box}
body{font-family:system-ui;background:#141420;color:#eee;max-width:440px;margin:auto;padding:16px}
h1{color:#ffb3de;font-size:22px;margin:0 0 6px}fieldset{border:1px solid #333;border-radius:10px;margin:12px 0;padding:12px;background:#171725;min-width:0}
legend{color:#aab;padding:0 6px;font-weight:600;font-size:13px}button,input,select{border-radius:8px;border:1px solid #444;background:#222;color:#eee;padding:8px;margin:3px 2px}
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
#panban .g{flex:1;min-width:0}#panban button{padding:6px 10px;font-size:12px;white-space:nowrap}
@media(min-width:760px){
 body{max-width:1140px;padding:24px 28px}
 h1{font-size:26px}
 #strip{padding:9px 14px;font-size:13px}
 .tabs{justify-content:flex-start;gap:8px;border-bottom:1px solid #26263a;padding:6px 0 12px;margin:14px 0 18px}
 .tabs label{flex:0 0 auto;min-width:116px;padding:9px 18px;font-weight:600}
 #t1:checked~#p1,#t2:checked~#p2,#t3:checked~#p3,#t4:checked~#p4{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:16px;align-items:start}
 .pane fieldset{margin:0;padding:14px 16px}
 #p1>.row:first-child,#p1>fieldset:last-child,#p4>fieldset:last-child{grid-column:1/-1}
}
@media(min-width:1120px){
 #t4:checked~#p4{grid-template-columns:repeat(3,minmax(0,1fr))}
}</style>
</head><body><h1>&#9200; DigiFrame</h1>
<div id=strip>connecting&hellip;</div>
<div id=panban></div>
<input type=radio name=tab id=t1 checked><input type=radio name=tab id=t2><input type=radio name=tab id=t3><input type=radio name=tab id=t4>
<div class=tabs><label for=t1>Now</label><label for=t2>Fun</label>
<label for=t3>Content</label><label for=t4>Settings</label></div>
<div class=pane id=p1>
<div class=row><button onclick="api('stop')">&#9209; Back to clock</button>
<button onclick="api('celebrate')">&#127881; Celebration</button></div>
<fieldset><legend>Focus Timer</legend>
<div class=row><button onclick="api('timer','s=300')">5m</button>
<button onclick="api('timer','s=900')">15m</button>
<button onclick="api('timer','s=1500')">25m</button>
<button onclick="api('timer','loop=1&w=1500&b=300')">Pomodoro 25/5</button>
<button class=x onclick="api('timer','s=0')">Stop</button></div></fieldset>
<fieldset><legend>Send a message</legend>
<input id=m placeholder="Hello!" style="width:64%">
<button onclick="api('msg','t='+encodeURIComponent(m.value))">Send</button></fieldset>
<fieldset><legend>Brightness</legend>
<div class=row style="flex-wrap:nowrap"><input type=range min=1 max=255 value=100 id=b aria-label=brightness style="flex:1"
 oninput="bv.textContent=Math.round(this.value*100/255)+'%'"
 onchange="api('brightness','v='+b.value)"><span id=bv class=st style="min-width:36px;text-align:right;margin:0">39%</span></div></fieldset>
<fieldset><legend>Notifications <span id=ncnt class=st></span></legend>
<ul id=nl></ul>
<div class=row><input id=nid placeholder="contact id (e.g. alex)" style="width:42%">
<input id=ntxm placeholder="message" style="width:52%"></div>
<div class=row><button onclick="sendNotif()">Send Alert</button>
<label><input type=checkbox id=nbaro> Mini bar only</label>
<button class=x onclick="api('notifclear')">Clear All</button></div></fieldset>
</div>
<div class=pane id=p2>
<fieldset><legend>&#128250; Live Tab / YouTube Cast</legend>
<button onclick="openCast()" style="width:100%;font-weight:600">&#128250; Open YouTube / Tab Caster (HTTPS)</button>
<div class=st>Starts HTTPS Cast on port 443 alongside Wi-Fi and BLE for browser tab/screen capture</div></fieldset>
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
<button onclick="amb(7)">&#128191; Vinyl Spin</button>
<button onclick="amb(8)">&#127911; Radial Beat</button>
<button onclick="amb(9)">&#9889; Bass Matrix</button>
<button onclick="amb(10)">&#12336; Waveform</button>
<button onclick="api('stop')" class=x>&#9209; Clock</button>
</div></fieldset>
<fieldset><legend>&#128257; Playlist Carousel &amp; QR Codes</legend>
<div class=row><input id=plsp value="clk:45,amb7:20,wx:15,gif:20" style="flex:1">
<button onclick="api('playlist','on=1&spec='+encodeURIComponent(plsp.value))">&#9654; Start</button>
<button class=x onclick="api('playlist','on=0')">&#9209;</button></div>
<div class=st id=plst>tokens: clk:45, amb0..amb10:20, wx:15, gif:20, sticky:15, launch:15</div>
<div class=row style="margin-top:6px"><button type=button class=x onclick="api('qr','web=1')">Web QR</button>
<button type=button class=x onclick="api('qr','wifi=1')">WiFi Guest QR</button>
<input id=qrt placeholder="Custom URL or text" style="flex:1">
<button type=button onclick="api('qr','t='+encodeURIComponent(qrt.value))">Show QR</button></div></fieldset>
<fieldset><legend>&#128204; Sticky Note &amp; Habit Streak</legend>
<div class=row><input id=stkn placeholder="Daily note or reminder" style="flex:1">
<input id=stks type=number min=0 placeholder="days" style="width:62px">
<button onclick="api('sticky','t='+encodeURIComponent(stkn.value)+'&st='+(stks.value||0))">Pin</button>
<button type=button class=x onclick="api('sticky','t='+encodeURIComponent(stkn.value)+'&bump=1')">+1d</button>
<button type=button class=x onclick="api('sticky','clr=1')">Clr</button></div></fieldset>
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
<fieldset><legend>GIFs (c_* = character pack)</legend><ul id=l></ul>
<input type=file id=f accept=".gif,image/gif" aria-label="GIF file"><br>
<input id=n placeholder="name" style="width:100px">
<label><input type=checkbox id=p> <span>character pack</span></label>
<button onclick=up()>Upload</button>
<div class=st id=gst>.gif only &middot; max 512 KB &middot; 64&times;64 px recommended (up to 128&times;128 auto-scaled)</div>
<div class=st style="margin-top:6px">Find free 64&times;64 GIFs:
 <a href="https://www.pixilart.com/gallery" target=_blank style="color:#ffb3de">Pixilart</a> &middot;
 <a href="https://lospec.com/gallery" target=_blank style="color:#ffb3de">Lospec</a> &middot;
 <a href="https://opengameart.org" target=_blank style="color:#ffb3de">OpenGameArt</a> &middot;
 <a href="https://giphy.com/explore/pixel-art" target=_blank style="color:#ffb3de">GIPHY</a> &middot;
 <a href="https://github.com/hackwithdev/pixelartgifs" target=_blank style="color:#ffb3de">GitHub</a>
</div></fieldset>
<fieldset><legend>Random cameo every</legend>
<input id=iv type=number min=0 value=20 style="width:60px" aria-label="cameo interval"> <span>min (0 = off)</span>
<button onclick="api('interval','m='+iv.value)">Set</button></fieldset>
<fieldset><legend>Special days</legend><ul id=ev></ul>
<input id=ed placeholder="MM-DD" style="width:70px">
<select id=et aria-label="day type"><option value=custom>custom</option><option value=birthday>birthday</option></select>
<input id=em placeholder="message" style="width:98%">
<button onclick=addEv()>Add / update</button>
<div class=st>type drives the visual: custom = fireworks, birthday = cake</div></fieldset>
<fieldset><legend>Contact Badges (24&times;24 Alert Photos)</legend><ul id=bl></ul>
<div class=row><input id=bid placeholder="id (e.g. alex)" style="width:38%">
<input id=bnm placeholder="display name" style="width:42%">
<input id=bcol type=color value="#ff5078" style="padding:2px;height:34px;width:44px"></div>
<div class=row><input type=file id=bimg accept="image/*" style="flex:1" onchange="prevBadge()">
<canvas id=bcv width=24 height=24 style="width:36px;height:36px;border:1px solid #444;border-radius:4px;image-rendering:pixelated;background:#000"></canvas></div>
<button onclick="saveBadge()">Save Contact Badge</button>
<div class=st id=bst>Photo is resized in-browser to 24&times;24 for alert cards &amp; 8&times;8 for the clock bar</div></fieldset>
</div>
<div class=pane id=p4>
<fieldset><legend>Time zone</legend>
<select id=tzr aria-label="time zone" onchange=tzShow() style="width:98%"></select>
<input id=tzc placeholder="CET-1CEST,M3.5.0,M10.5.0/3" aria-label="POSIX time-zone rule" style="width:94%;display:none">
<input id=tz type=number step=0.25 placeholder="UTC offset (hours)" style="width:55%;display:none">
<button onclick=saveTz()>Save</button>
<div class=st id=tzst></div>
<div class=st>pick your region and summer time switches by itself &mdash; clock updates right away</div></fieldset>
<fieldset><legend>Manual Date &amp; Time (Offline)</legend>
<div class=row>
<input id=md type=date style="flex:1">
<input id=mt type=time style="width:110px">
<button onclick="saveManTime()">Set</button>
</div>
<div class=st id=mtst>Use when running without WiFi / internet NTP</div></fieldset>
<fieldset><legend>Weather location</legend>
<div class=row><input id=cityq placeholder="Search city (e.g. Thunder Bay, Austin)" style="flex:1">
<button type=button onclick="findCity()">&#128269; Find City</button></div>
<ul id=cityr style="margin-bottom:6px"></ul>
<input id=la placeholder="latitude" style="width:28%">
<input id=lo placeholder="longitude" style="width:28%">
<button onclick="api('loc','la='+encodeURIComponent(la.value)+'&lo='+encodeURIComponent(lo.value))">Save</button>
<div class=row><button type=button class=x onclick="autoLoc()">&#128205; Auto-detect from WiFi</button>
<span class=st id=locst></span></div>
<div class=st id=citycur>type a city name above (great on mobile hotspots) or enter decimal lat/lon</div></fieldset>
<fieldset><legend>WiFi</legend>
<ul id=wl></ul>
<div class=row><button type=button class=x onclick="scanWifi()">&#128268; Scan 2.4 GHz networks</button>
<span class=st id=wscst></span></div>
<ul id=wscan style="margin-bottom:6px"></ul>
<input id=ws placeholder="network name (SSID)" style="width:94%"><br>
<input id=wp type=password placeholder="password" style="width:60%">
<button onclick="saveWifi()">Save &amp; connect</button>
<div class=st id=wst></div>
<div class=st>saved networks are tried strongest first whenever the frame
boots or loses its connection &mdash; tap a name to update its password</div></fieldset>
<fieldset><legend>Display</legend>
<div class=row><button class=rot onclick=rot(-1) aria-label="rotate left" title="rotate left">&#10226;</button>
<span id=oriv>0&deg;</span>
<button class=rot onclick=rot(1) aria-label="rotate right" title="rotate right">&#10227;</button></div>
<div class=st>rotates everything on the panel, for a frame hung on its side</div>
<div class=row style="margin-top:10px"><span>Temperature</span>
<button class=tu id=tuc onclick="setTU(0)">&deg;C</button><button class=tu id=tuf onclick="setTU(1)">&deg;F</button></div>
<div class=row><span>Clock</span>
<button class=tu id=ck12 onclick="setCK(0)">12h</button><button class=tu id=ck24 onclick="setCK(1)">24h</button></div>
<hr style="border:0;border-top:1px solid #2a2a3d;margin:10px 0">
<div class=row><label><input type=checkbox id=nd> Auto-dim at night</label>
<label><input type=checkbox id=nr> Red sleep clock</label></div>
<div class=row><label>From <input id=ns type=number min=0 max=23 style="width:48px">h</label>
<label>To <input id=ne type=number min=0 max=23 style="width:48px">h</label>
<label>Dim <input id=nb type=number min=1 max=255 style="width:54px"></label>
<button onclick="saveNight()">Save</button></div>
<div class=st id=nst>Dimming hours use 24h clock (0&ndash;23); brightness 1&ndash;255</div></fieldset>
<fieldset><legend>Clock Layout &amp; Colors</legend>
<div class=row><label>Style <select id=csel><option value=0>Classic</option><option value=1>Minimal</option><option value=2>Detailed</option><option value=3>Analog</option></select></label></div>
<div class=row><label>Time <input id=ctm type=color value="#ffffff" style="padding:2px;height:30px;width:42px"></label>
<label>Date <input id=cdt type=color value="#a8aaad" style="padding:2px;height:30px;width:42px"></label>
<label>Temp <input id=ctp type=color value="#ffe000" style="padding:2px;height:30px;width:42px"></label>
<label>Acc <input id=cac type=color value="#00ffff" style="padding:2px;height:30px;width:42px"></label></div>
<div class=row><label><input type=checkbox id=wsb checked> Sec bar</label>
<label><input type=checkbox id=wpt checked> Particles</label>
<label><input type=checkbox id=wsp checked> Sparkline</label>
<label><input type=checkbox id=waq checked> AQI/Gust</label></div>
<button onclick="saveLayout()">Save Layout</button> <span class=st id=lyst></span></fieldset>
<fieldset><legend>Notifications</legend>
<div class=row><label><input type=checkbox id=ntx checked> Show message text (uncheck for private &ldquo;NEW MESSAGE&rdquo;)</label></div>
<div class=row><label>Clock bar <select id=nbar><option value=0>Off</option><option value=1>Top</option><option value=2>Bottom</option></select></label>
<label>While casting <select id=ncast><option value=1>Mini bar</option><option value=2>Card &amp; resume</option><option value=0>Off</option></select></label>
<button onclick="saveNotifCfg()">Save</button> <span class=st id=ncst></span></div></fieldset>
<fieldset><legend>Feeds (Twitch / YouTube / RSS)</legend>
<input id=ftw placeholder="Twitch: user or user:gifname.gif (comma-sep)" style="width:94%"><br>
<input id=fyt placeholder="YouTube Channel ID (UC...)" style="width:94%"><br>
<input id=frs placeholder="RSS Feed URL" style="width:94%"><br>
<button onclick="saveFeeds()">Save Feeds</button> <span class=st id=fdst></span>
<div class=st>For Twitch GIF popups, use <b>user:name.gif</b> or upload <b>tw_user.gif</b> / <b>twitch.gif</b> in Content</div></fieldset>
<fieldset><legend>Telegram</legend>
<input id=tt placeholder="bot token (from @BotFather)" style="width:94%"><br>
<input id=tc placeholder="allowed chat id" style="width:60%">
<button onclick="api('tgconfig','t='+encodeURIComponent(tt.value)+'&c='+encodeURIComponent(tc.value))">Save</button>
<div class=st id=tst></div>
<button onclick="api('tgtest')">Test Telegram send</button></fieldset>
<fieldset><legend>Home Assistant (MQTT)</legend>
<label><input type=checkbox id=mqe> <span>enable</span></label><br>
<input id=mqh placeholder="broker host/IP" style="width:60%">
<input id=mqp type=number placeholder="1883" style="width:70px"><br>
<input id=mqu placeholder="username (optional)" style="width:45%">
<input id=mqw type=password placeholder="password" style="width:45%">
<button onclick=saveMqtt()>Save</button>
<div class=st>the clock announces itself to Home Assistant via MQTT discovery</div></fieldset>
<fieldset><legend>Panel display &amp; wiring</legend>
<div class=row><label>Refresh <select id=pref>
<option value=180>Smooth color (~229 Hz / 287 Hz)</option>
<option value=400>Low flicker (~411 Hz / 514 Hz)</option>
<option value=600>Ultra low flicker (~651 Hz / 813 Hz)</option>
<option value=800>Max (~868 Hz, coarse shadows)</option></select></label></div>
<div class=row><label><input type=checkbox id=p20m> <span>20 MHz clock (+25% Hz)</span></label>
<button onclick=panTry()>Apply &amp; reboot</button></div>
<div class=st>Higher refresh cuts peripheral scan lines (uses 10m Keep/Revert trial).</div>
<details style="margin-top:8px"><summary class=st style=cursor:pointer>change the HUB75 pins and driver</summary>
<div class=st>for matrix boards whose HUB75 pins are fixed by the PCB. Needs an ESP32-S3 with
16 MB flash and octal PSRAM. New settings are tried for one boot: confirm them, or the frame goes back to
the old wiring after 10 minutes or a power cycle.</div>
<div id=pgrid></div>
<div class=row><label><span>driver chip</span> <select id=pdrv onchange=panMark()></select></label></div>
<div class=row><label><input type=checkbox id=pclk> <span>invert clock phase</span></label>
<label><span>latch blanking</span> <input id=plat type=number min=1 max=4 style="width:44px"></label></div>
<div class=row><button class=x onclick="panFill(PAN.defaults)">DigiFrame default</button>
<button onclick=panTry()>Test these settings</button></div>
</details><div class=st id=pst></div></fieldset>
<fieldset><legend>Automations &amp; Gift Greeting</legend>
<div class=row><label><input type=checkbox id=dnde> Do Not Disturb (quiet notif cards)</label></div>
<div class=row><label>From <input id=dnds type=number min=0 max=23 style="width:46px">h</label>
<label>To <input id=dnde2 type=number min=0 max=23 style="width:46px">h</label></div>
<div class=row><label>Evening Scene <select id=eves>
<option value=-1>Off</option><option value=0>Matrix</option><option value=1>Starfield</option>
<option value=2>Plasma</option><option value=3>Fire</option><option value=4>Lava Lamp</option>
<option value=5>Equalizer</option><option value=6>Aurora</option></select></label>
<label>at <input id=eveh type=number min=0 max=23 style="width:46px">h</label></div>
<div class=row><label><input type=checkbox id=mbfe> Morning weather card at</label>
<input id=mbfh type=number min=0 max=23 style="width:46px">h</div>
<div class=row><input id=gw placeholder="First-boot welcome greeting (optional)" style="width:72%">
<button onclick="saveSched(true)">Save</button></div>
<div class=row style="margin-top:6px"><label><input type=checkbox id=rcka> Rocket launch alert</label>
<label><input type=checkbox id=flta> Flight overhead alert (5nm)</label>
<button type=button class=x onclick="api('space','rocket='+(rcka.checked?1:0)+'&flight='+(flta.checked?1:0))">Save Trackers</button></div>
<div class=st id=lnchst></div>
<div class=st id=schst></div></fieldset>
<fieldset><legend>Firmware, Backup &amp; Reset</legend>
<div class=st><span>running</span> <b id=fwv>&hellip;</b></div>
<div style="margin-top:8px">
<input type=file id=fw accept=.bin aria-label="firmware image"><br>
<button onclick=ota()>&#9889; Upload &amp; flash</button>
<div class=st id=ost>DigiFrame.ino.bin (app image) &mdash; frame reboots when done</div>
</div>
<hr style="border:0;border-top:1px solid #2a2a3d;margin:10px 0">
<div class=row><button type=button class=x onclick="dlBackup()">&#128190; Export Backup JSON</button>
<input type=file id=bkf accept=".json,application/json" style="flex:1">
<button type=button class=x onclick="upBackup()">Restore</button></div>
<div class=row style="margin-top:6px"><button type=button onclick="factoryReset()" style="background:#8a1f32">Factory Reset Frame</button>
<span class=st id=frst>Wipes WiFi, GIFs, badges &amp; settings back to QR setup</span></div></fieldset>
<fieldset><legend>Logs (live)</legend>
<pre id=log style="background:#0a0a12;padding:8px;border-radius:6px;max-height:220px;overflow:auto;font-size:11px;white-space:pre-wrap;margin:0"></pre>
<button onclick="loadLogs()">&#8635; Refresh</button></fieldset>
</div>
<script>
let CFG={};
const MODES=['setup','clock','message','GIF','celebration','test','wiring test','cast','card','arcade','ambient','QR code'];
function esc(s){return String(s==null?'':s).replace(/[<>&"]/g,c=>({'<':'&lt;','>':'&gt;','&':'&amp;','"':'&quot;'}[c]))}
async function api(ep,body){await fetch('/api/'+ep,{method:'POST',
 headers:{'Content-Type':'application/x-www-form-urlencoded'},body:body||''});load();loadLogs();loadCfg();loadEv();loadNets()}
function amb(s){api('ambient','s='+s+'&c='+(aclk.checked?'1':'0'))}
function openCast(){
 const w=window.open('','_blank');
 if(w)w.document.write('<body style="background:#141420;color:#eee;font-family:system-ui;text-align:center;padding:40px">Starting HTTPS Cast server...</body>');
 fetch('/api/caststart',{method:'POST'}).then(r=>{
  if(!r.ok)throw new Error('HTTP '+r.status);
  const u='https://'+location.hostname+'/cast';
  if(w)w.location.replace(u);else location.href=u;
 }).catch(e=>{if(w)w.close();alert('Cast start failed: '+e)});
}
function arc(g){api('arcade','g='+g)}
function pad(a){fetch('/api/pad',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'a='+encodeURIComponent(a)})}
function sendCard(){api('card','t='+encodeURIComponent(ct.value)+'&s='+encodeURIComponent(cs.value)+'&i='+encodeURIComponent(ci.value)+'&c='+encodeURIComponent(cc.value))}
async function autoLoc(){
 locst.textContent='Detecting from WiFi...';
 try{
  const r=await fetch('/api/autoloc',{method:'POST'});
  if(!r.ok)throw new Error('HTTP '+r.status);
  setTimeout(()=>{loadCfg();loadLogs();locst.textContent='Updated from WiFi'},1800);
 }catch(e){locst.textContent='Auto-detect failed'}
}
async function findCity(){
 const q=cityq.value.trim();if(!q){locst.textContent='Type a city name first';return}
 locst.textContent='Searching '+q+'...';cityr.innerHTML='';
 try{
  const r=await fetch('/api/city?q='+encodeURIComponent(q));
  const j=await r.json();
  cityr.innerHTML=j.length?j.map(c=>`<li class=sp style="cursor:pointer" onclick="pickCity('${c.lat}','${c.lon}',this.dataset.n)" data-n="${esc(c.label)}"><span class=g>${esc(c.label)}</span><span class=st>${c.lat}, ${c.lon}</span></li>`).join(''):'<li class=st>No matching city found</li>';
  locst.textContent=j.length?'Tap a city to save location':'No match';
 }catch(e){locst.textContent='City lookup failed (needs internet)'}
}
async function pickCity(laV,loV,nm){
 la.value=laV;lo.value=loV;cityr.innerHTML='';
 await api('loc','la='+encodeURIComponent(laV)+'&lo='+encodeURIComponent(loV)+'&city='+encodeURIComponent(nm));
 locst.textContent='Saved: '+nm;
}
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
 wl.innerHTML=j.length?j.map(n=>`<li class=sp data-s="${esc(n.ssid)}"><span class=g title="update password" onclick="ws.value=this.parentNode.dataset.s;wp.focus()">${esc(n.ssid)}</span>`
  +(n.cur?'<span class=on>&#9679; connected</span>':'')+`<button class=x onclick="api('wifidel','s='+encodeURIComponent(this.parentNode.dataset.s))" aria-label="forget" title="forget">&#10005;</button></li>`).join('')
  :'<li class="sp st">no saved networks yet</li>'}catch(e){}}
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
function ota(){const file=fw.files&&fw.files.item(0);if(!file){ost.textContent='pick a .bin first';return}
 if(!confirm('Flash '+file.name+' and reboot?'))return;
 let x=new XMLHttpRequest();x.open('POST','/api/ota');
 x.upload.onprogress=e=>{if(e.lengthComputable)ost.textContent='uploading '+Math.round(100*e.loaded/e.total)+'% ...'};
 x.onload=()=>{ost.textContent=x.responseText};
 x.onerror=()=>{ost.textContent='upload failed (connection lost)'};
 let fd=new FormData();fd.append('file',file);x.send(fd);
 ost.textContent='uploading...'}
function saveNight(){
 api('night','en='+(nd.checked?'1':'0')+'&s='+(ns.value||0)+'&e='+(ne.value||7)+'&b='+(nb.value||3)+'&red='+(nr.checked?'1':'0'));
 nst.textContent='Night settings saved';
}
function saveLayout(){
 api('layout','st='+csel.value+'&sec='+(wsb.checked?1:0)+'&pt='+(wpt.checked?1:0)+'&sp='+(wsp.checked?1:0)+'&aq='+(waq.checked?1:0)
  +'&ct='+encodeURIComponent(ctm.value)+'&cd='+encodeURIComponent(cdt.value)+'&ctp='+encodeURIComponent(ctp.value)+'&ca='+encodeURIComponent(cac.value));
 lyst.textContent='Layout saved';
}
function saveNotifCfg(){
 api('notifcfg','txt='+(ntx.checked?1:0)+'&bar='+nbar.value+'&cast='+ncast.value);
 ncst.textContent='Saved';
}
function saveFeeds(){
 api('feeds','tw='+encodeURIComponent(ftw.value)+'&yt='+encodeURIComponent(fyt.value)+'&rss='+encodeURIComponent(frs.value));
 fdst.textContent='Feeds saved';
}
function saveSched(resGift){
 api('schedule','dnd='+(dnde.checked?1:0)+'&ds='+(dnds.value||23)+'&de='+(dnde2.value||7)
  +'&es='+eves.value+'&eh='+(eveh.value||20)+'&mb='+(mbfe.checked?1:0)+'&mh='+(mbfh.value||8)
  +'&gw='+encodeURIComponent(gw.value)+'&gr='+(resGift&&gw.value.trim()?1:0));
 schst.textContent='Schedule saved';
}
function dlBackup(){location.href='/api/backup'}
async function upBackup(){
 const file=bkf.files&&bkf.files.item(0);if(!file){frst.textContent='Pick a .json backup first';return}
 const txt=await file.text();
 const r=await fetch('/api/restore',{method:'POST',headers:{'Content-Type':'application/json'},body:txt});
 frst.textContent=r.ok?'Backup restored':'Restore failed';loadCfg();loadEv();
}
async function factoryReset(){
 if(!confirm('Factory Reset DigiFrame? This erases WiFi, GIFs, badges, events, and all settings, then reboots to the QR setup screen.'))return;
 frst.textContent='Resetting...';
 await fetch('/api/factoryreset',{method:'POST'});
 frst.textContent='Resetting frame — look for the QR setup screen';
}
async function sendNotif(){
 if(!nid.value.trim()&&!ntxm.value.trim())return;
 await api('notif','id='+encodeURIComponent(nid.value)+'&s='+encodeURIComponent(nid.value)+'&t='+encodeURIComponent(ntxm.value)+'&bar='+(nbaro.checked?1:0));
 ntxm.value='';loadNotifs();
}
async function loadNotifs(){try{const j=await (await fetch('/api/notifs')).json();
 nl.innerHTML=j.length?j.map(n=>`<li class=sp><span class=g><b>${esc(n.sender)}</b>${n.cnt>1?' ('+n.cnt+')':''}: ${esc(n.text)}</span><button class=x onclick="api('notifclear','id='+encodeURIComponent('${esc(n.id)}'));loadNotifs()">&#10005;</button></li>`).join(''):'<li class=st>no active notifications</li>';
}catch(e){}}
let badgeBuf=null;
function prevBadge(){
 const file=bimg.files&&bimg.files.item(0);if(!file){badgeBuf=null;return}
 const img=new Image();
 img.onload=()=>{
  const c=bcv.getContext('2d',{willReadFrequently:true});
  c.fillStyle='#000';c.fillRect(0,0,24,24);c.drawImage(img,0,0,24,24);
  const d=c.getImageData(0,0,24,24).data,u=new Uint16Array(576);
  for(let i=0,p=0;i<576;i++,p+=4)u[i]=((d[p]&0xF8)<<8)|((d[p+1]&0xFC)<<3)|(d[p+2]>>3);
  badgeBuf=u.buffer;URL.revokeObjectURL(img.src);
 };
 img.src=URL.createObjectURL(file);
}
async function saveBadge(){
 if(!bid.value.trim()){bst.textContent='Enter a contact id';return}
 const q='id='+encodeURIComponent(bid.value)+'&name='+encodeURIComponent(bnm.value)+'&col='+encodeURIComponent(bcol.value);
 const r=await fetch('/api/badge?'+q,{method:'POST',body:badgeBuf||new ArrayBuffer(0)});
 bst.textContent=r.ok?'Badge saved!':'Save failed';
 bid.value='';bnm.value='';bimg.value='';badgeBuf=null;loadBadges();
}
async function loadBadges(){try{const j=await (await fetch('/api/badges')).json();
 bl.innerHTML=j.length?j.map(b=>`<li class=sp><span class=g style="color:${esc(b.hex)}">&#9679; <b>${esc(b.name)}</b> (${esc(b.id)})${b.img?' &#128247;':''}</span><button class=x onclick="api('badgedel','id='+encodeURIComponent('${esc(b.id)}'));loadBadges()">&#128465;</button></li>`).join(''):'<li class=st>no contact badges yet</li>';
}catch(e){}}
async function loadCfg(){try{let r=await fetch('/api/config'),j=await r.json();
 ws.placeholder=j.ssid?'SSID: '+j.ssid:'network name (SSID)';
 tc.placeholder=j.chat?'chat id: '+j.chat:'allowed chat id';
 tt.placeholder=j.token?'token: '+j.token:'bot token (from @BotFather)';
 la.placeholder='latitude: '+j.lat;lo.placeholder='longitude: '+j.lon;
 if(j.bright!=null&&document.activeElement!==b){b.value=j.bright;bv.textContent=Math.round(j.bright*100/255)+'%'}
 if(j.nightDim!=null&&document.activeElement!==nd)nd.checked=!!j.nightDim;
 if(j.nightRed!=null&&document.activeElement!==nr)nr.checked=!!j.nightRed;
 if(j.nightStart!=null&&document.activeElement!==ns)ns.value=j.nightStart;
 if(j.nightEnd!=null&&document.activeElement!==ne)ne.value=j.nightEnd;
 if(j.nightBright!=null&&document.activeElement!==nb)nb.value=j.nightBright;
 if(j.clkStyle!=null&&document.activeElement!==csel)csel.value=j.clkStyle;
 if(j.showSec!=null&&document.activeElement!==wsb)wsb.checked=!!j.showSec;
 if(j.showPart!=null&&document.activeElement!==wpt)wpt.checked=!!j.showPart;
 if(j.showSpk!=null&&document.activeElement!==wsp)wsp.checked=!!j.showSpk;
 if(j.showAqi!=null&&document.activeElement!==waq)waq.checked=!!j.showAqi;
 if(j.cTime&&document.activeElement!==ctm)ctm.value=j.cTime;
 if(j.cDate&&document.activeElement!==cdt)cdt.value=j.cDate;
 if(j.cTemp&&document.activeElement!==ctp)ctp.value=j.cTemp;
 if(j.cAcc&&document.activeElement!==cac)cac.value=j.cAcc;
 if(j.notifTxt!=null&&document.activeElement!==ntx)ntx.checked=!!j.notifTxt;
 if(j.notifBar!=null&&document.activeElement!==nbar)nbar.value=j.notifBar;
 if(j.castNotif!=null&&document.activeElement!==ncast)ncast.value=j.castNotif;
 if(j.twitch!=null&&document.activeElement!==ftw)ftw.value=j.twitch;
 if(j.yt!=null&&document.activeElement!==fyt)fyt.value=j.yt;
 if(j.rss!=null&&document.activeElement!==frs)frs.value=j.rss;
 if(j.dndEn!=null&&document.activeElement!==dnde)dnde.checked=!!j.dndEn;
 if(j.dndSt!=null&&document.activeElement!==dnds)dnds.value=j.dndSt;
 if(j.dndEnd!=null&&document.activeElement!==dnde2)dnde2.value=j.dndEnd;
 if(j.eveScene!=null&&document.activeElement!==eves)eves.value=j.eveScene;
 if(j.eveHr!=null&&document.activeElement!==eveh)eveh.value=j.eveHr;
 if(j.mornEn!=null&&document.activeElement!==mbfe)mbfe.checked=!!j.mornEn;
 if(j.mornHr!=null&&document.activeElement!==mbfh)mbfh.value=j.mornHr;
 if(j.giftMsg!=null&&document.activeElement!==gw)gw.value=j.giftMsg;
 if(j.city)citycur.textContent='Saved city: '+j.city+' ('+j.lat+', '+j.lon+')';
 if(j.plSpec&&document.activeElement!==plsp)plsp.value=j.plSpec;
 plst.textContent=j.plOn?'Playlist running':'Playlist idle (tokens: clk:45, amb7:20, wx:15, gif:20)';
 if(j.sticky!=null&&document.activeElement!==stkn)stkn.value=j.sticky;
 if(j.streak!=null&&document.activeElement!==stks)stks.value=j.streak;
 if(j.rocket!=null&&document.activeElement!==rcka)rcka.checked=!!j.rocket;
 if(j.flight!=null&&document.activeElement!==flta)flta.checked=!!j.flight;
 lnchst.textContent=j.launch?'Next launch: '+j.launch:'';
 ncnt.textContent=j.notifCnt?'('+j.notifCnt+' active)':'';
 j.wifiTxt=wifiTxt(j);
 wst.textContent='WiFi: '+j.wifiTxt;ORI=j.orient||0;showOri();showTU(j.tempF);showCK(j.h24);
 tst.textContent='';fwv.textContent='v'+j.fw;
 mqe.checked=!!j.mqttEn;mqh.placeholder=j.mqttHost||'broker host/IP';mqp.placeholder=j.mqttPort||1883;mqu.placeholder=j.mqttUser||'username (optional)';
 CFG=j;drawStrip(j);panBanner(j);
 tz.placeholder='UTC'+(j.tz>=0?'+':'')+(j.tz/3600)+'h';tzLoad(j)}catch(e){strip.textContent='frame unreachable'}}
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
 if(j.utcNow!=null)tzst.textContent='currently UTC'+tzOff(j.utcNow);
 if(TZI)return;TZI=true;
 tzr.innerHTML=TZP.map(p=>`<option value="${esc(p.at(1))}">${esc(p.at(0))}</option>`).join('')
  +`<option value="">Fixed UTC offset (no summer time)</option><option value="*">Custom POSIX rule...</option>`;
 const r=j.tzRule||'';
 if(!r)tzr.value='';else if(TZP.some(p=>p.at(1)==r))tzr.value=r;else{tzr.value='*';tzc.value=r}
 tzShow()}
function wifiTxt(j){return j.wifiSt=='up'?'connected, IP '+j.ip:j.wifiSt=='ap'?'hotspot mode — enter your WiFi above'
 :j.wifiSt=='down'?'disconnected':j.wifi}
function drawStrip(j){
 let what='<b>'+esc(MODES[j.mode|0]||'clock')+'</b>';
 strip.innerHTML=what+' &middot; '+esc(j.wifiTxt||j.wifi)+' &middot; '+j.heap+'KB'}
async function loadEv(){try{let r=await fetch('/api/events'),j=await r.json();
 ev.innerHTML=j.length?j.map(e=>`<li>${e.date} [${e.type}] ${e.message} <button onclick="delEv('${e.date}')">&#128465;</button></li>`).join(''):'<li class=st>none yet</li>'}catch(e){}}
async function addEv(){if(!ed.value)return;await fetch('/api/events',{method:'POST',
 headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'d='+encodeURIComponent(ed.value)+'&t='+et.value+'&m='+encodeURIComponent(em.value)});em.value='';loadEv()}
async function delEv(d){await fetch('/api/eventdel',{method:'POST',
 headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'d='+encodeURIComponent(d)});loadEv()}
async function saveMqtt(){await api('mqtt','en='+(mqe.checked?'1':'0')+'&h='+encodeURIComponent(mqh.value)+'&p='+(mqp.value||1883)+'&u='+encodeURIComponent(mqu.value)+'&w='+encodeURIComponent(mqw.value))}
async function saveTz(){let b;
 if(tzr.value==''){const h=tz.value===''?(CFG.tz||0)/3600:parseFloat(tz.value);if(isNaN(h))return;b='s='+Math.round(h*3600)}
 else b='r='+encodeURIComponent(tzr.value=='*'?tzc.value.trim():tzr.value);
 const r=await fetch('/api/tz',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:b});
 if(!r.ok){tzst.textContent='not a valid POSIX time-zone rule';return}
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
 pdrv.value=c.drv;pclk.checked=!!c.clkph;plat.value=c.latblk;
 pref.value=String(c.minRef||400);p20m.checked=!!c.clk20m;panMark()}
function panRead(){return {pins:PAN.names.map((_,i)=>parseInt(document.getElementById('pp'+i).value,10)),
 drv:pdrv.value|0,clkph:pclk.checked,latblk:plat.value|0,
 minRef:parseInt(pref.value,10)||400,clk20m:p20m.checked}}
function panMark(){if(!PAN)return false;const c=panRead();let bad='';
 c.pins.forEach((p,i)=>{const b=!PAN.gpios.includes(p)||c.pins.indexOf(p)!=i;
  document.getElementById('pp'+i).style.outline=b?'2px solid #ff5078':'';if(b&&!bad)bad=PAN.names.at(i)});
 pst.textContent=bad?bad+': this GPIO is not allowed or is used twice':'';return !bad}
async function panTry(){if(!panMark()||!confirm('The frame reboots and tries this wiring. The panel shows red, green, blue and white bars - press Keep on this page if they look right. If you do not, the old wiring comes back after 10 minutes or a power cycle.'))return;
 const r=await fetch('/api/panel',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(panRead())});
 const t=await r.text();if(!r.ok){pst.textContent=t;return}
 pst.textContent='rebooting - this page reloads in a few seconds';setTimeout(()=>location.reload(),15000)}
function panBanner(j){if(!j.panelTrial){panban.style.display='none';panban.dataset.on='';return}
 if(!panban.dataset.on){panban.dataset.on=1;
  panban.innerHTML=`<div class=g>Testing new panel wiring - do you see red, green, blue and white bars? <b id=panleft></b></div>`
   +`<button onclick=panKeep()>Keep</button>`
   +`<button class=x onclick=panRevert()>Revert</button>`}
 const s=j.panelTrialLeft|0;
 panleft.textContent='(reverts in '+Math.floor(s/60)+':'+String(s%60).padStart(2,'0')+')';
 panban.style.display='flex'}
async function panKeep(){await fetch('/api/panelkeep',{method:'POST'});panban.dataset.on='';loadCfg();loadPanel()}
async function panRevert(){if(!confirm('Go back to the previous wiring? The frame reboots.'))return;
 await fetch('/api/panelrevert',{method:'POST'});
 panban.innerHTML='<div class=g>rebooting - this page reloads in a few seconds</div>';setTimeout(()=>location.reload(),15000)}
async function boot(){await loadCfg();
 load();loadLogs();loadEv();loadNets();loadPanel();loadNotifs();loadBadges()}
boot();
setInterval(loadLogs,2000);
setInterval(loadCfg,5000);
</script></body></html>)HTML";

const char CAST_HTML[] PROGMEM = R"HTML(<!doctype html><html><head><meta charset=utf-8>
<meta name=viewport content="width=device-width,initial-scale=1"><title>DigiFrame Cast</title>
<style>*{box-sizing:border-box}body{font-family:system-ui;background:#141420;color:#eee;max-width:440px;margin:24px auto;text-align:center;padding:12px}
button{border-radius:8px;border:0;background:#ff5078;color:#fff;padding:10px 14px;margin:6px;cursor:pointer;font-weight:600}
.seg{display:inline-flex;flex-wrap:wrap;justify-content:center;background:#222336;border-radius:8px;padding:3px;gap:3px;margin:6px 4px}
.seg button{background:transparent;color:#aab;padding:6px 10px;margin:0;font-size:12px;border-radius:6px}
.seg button.on{background:#ff5078;color:#fff}
canvas{border:2px solid #333;border-radius:8px;width:192px;height:192px;image-rendering:pixelated;margin:12px auto;display:block}
.note{font-size:12px;color:#9aa;margin-top:12px;line-height:1.4}
@media(min-width:760px){body{max-width:720px;padding:24px}canvas{width:256px;height:256px}}
</style></head><body>
<h2>&#128250; DigiFrame YouTube / Tab Cast</h2>
<button onclick="go()">&#9654; Pick Tab / Window &amp; Cast</button>
<button onclick="halt()" style="background:#333">&#9209; Stop</button><br>
<div class=seg id=fseg>
<button type=button onclick="setFit('fit')">Keep aspect (fit)</button>
<button type=button onclick="setFit('crop')">Keep aspect (crop)</button>
<button type=button onclick="setFit('stretch')">Stretch 64&times;64</button></div>
<div class=seg id=nseg style="margin-top:6px">
<button type=button onclick="setCN(1)">Notifs: Mini bar</button>
<button type=button onclick="setCN(2)">Notifs: Card &amp; resume</button>
<button type=button onclick="setCN(0)">Notifs: Off</button></div>
<canvas id=cv width=64 height=64></canvas>
<div id=st style="font-size:13px;color:#aab">Ready</div>
<div class=note>Use <b>Chrome</b> or <b>Edge</b> to pick an individual browser tab. <b>Firefox</b> only exposes Windows and Screens in its picker (pop YouTube into its own window to cast just that window).</div>
<video id=vid autoplay playsinline style="display:none"></video>
<script>
let s=null,tm=null,busy=false,fc=0,fpsAt=0,fit=localStorage.getItem('dfCastFit')||'fit',cn=1;
const ctx=cv.getContext('2d',{willReadFrequently:true}),b=new Uint16Array(4096);
function setFit(m){fit=m;localStorage.setItem('dfCastFit',m);
 [...fseg.children].forEach((x,i)=>x.classList.toggle('on',['fit','crop','stretch'][i]===m))}
function drawCN(){[...nseg.children].forEach((x,i)=>x.classList.toggle('on',[1,2,0][i]===cn))}
async function setCN(m){cn=m;drawCN();try{await fetch('/api/castnotif?v='+m,{method:'POST'})}catch(e){}}
fetch('/api/castnotif').then(r=>r.text()).then(t=>{const v=parseInt(t,10);if(!isNaN(v)){cn=v;drawCN()}}).catch(()=>{});
setFit(fit);drawCN();
async function go(){
 try{
  s=await navigator.mediaDevices.getDisplayMedia({video:{displaySurface:'browser',frameRate:{ideal:30,max:60}},audio:false});
  vid.srcObject=s;
  const tracks=s.getVideoTracks();
  if(tracks&&tracks.length)tracks.at(0).onended=halt;
  fc=0;fpsAt=performance.now();
  st.textContent='Casting live...';
  if(tm)clearTimeout(tm);
  tick();
 }catch(e){st.textContent='Error: '+e.message}
}
function halt(){
 if(tm){clearTimeout(tm);tm=null}
 if(s){s.getTracks().forEach(t=>t.stop());s=null}
 fetch('/api/stop',{method:'POST'}).catch(()=>{});st.textContent='Stopped';
}
async function tick(){
 if(!s)return;
 const t0=performance.now();
 if(!busy&&vid.videoWidth){
  busy=true;
  try{
   const vw=vid.videoWidth,vh=vid.videoHeight;
   ctx.fillStyle='#000';ctx.fillRect(0,0,64,64);
   if(fit==='stretch'){ctx.drawImage(vid,0,0,64,64)}
   else{const sc=fit==='crop'?Math.max(64/vw,64/vh):Math.min(64/vw,64/vh),dw=vw*sc,dh=vh*sc;
    ctx.drawImage(vid,(64-dw)/2,(64-dh)/2,dw,dh)}
   const d=ctx.getImageData(0,0,64,64).data;
   for(let i=0,p=0;i<4096;i++,p+=4)b[i]=((d[p]&0xF8)<<8)|((d[p+1]&0xFC)<<3)|(d[p+2]>>3);
   await fetch('/api/cast',{method:'POST',body:b.buffer});
   fc++;
   const now=performance.now();
   if(now-fpsAt>=1000){st.textContent='Casting live · '+Math.round(fc*1000/(now-fpsAt))+' fps';fc=0;fpsAt=now}
  }catch(e){}
  busy=false;
 }
 if(s)tm=setTimeout(tick,0);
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
      otaScreen("done!");
      logLine("OTA OK (" + String(up.totalSize / 1024) + " KB) - rebooting");
    } else otaFail(Update.errorString());
  } else if (up.status == UPLOAD_FILE_ABORTED) {
    if (otaBegun) otaFail("upload aborted");
  }
}
void setupWeb() {
  web.on("/", HTTP_GET, []() { web.send_P(200, "text/html", DASH_HTML); });
  web.on("/cast", HTTP_GET, []() { web.send_P(200, "text/html", CAST_HTML); });
  web.on("/api/caststart", HTTP_POST, []() {
    startCast();
#ifndef CONCURRENT_BLE_HTTPS
    stopBle();
#endif
    httpsStart();
    if (!httpsRunning()) {
#ifndef CONCURRENT_BLE_HTTPS
      setupBle();
#endif
      ctlStop();
      web.send(500, "text/plain", "HTTPS start failed");
      return;
    }
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/cast", HTTP_POST, []() {
    String raw = web.arg("plain");
    web.client().setNoDelay(true);
    if (raw.length() >= PANEL_W * PANEL_H * 2) {
      if (web.hasArg("t")) {
        castTicker = web.arg("t");
        castTickerEndsAt = millis() + 300000UL;
      }
      if (web.hasArg("p")) castMediaProg = (uint8_t)constrain(web.arg("p").toInt(), 0, 100);
      castSetFrame565((const uint8_t *)raw.c_str(), raw.length(), false);
      web.send(200, "text/plain", "ok");
    } else {
      web.send(400, "text/plain", "need 8192 bytes RGB565");
    }
  });
  web.on("/api/media", HTTP_POST, []() {
    String title = web.arg("t"), sub = web.arg("s");
    int prog = web.hasArg("p") ? constrain(web.arg("p").toInt(), 0, 100) : 0;
    if (mode == MODE_CAST && title.length()) {
      castTicker = sub.length() ? (sub + " - " + title) : title;
      castTickerEndsAt = millis() + 300000UL;
      castMediaProg = (uint8_t)prog;
      castDirty = true;
    } else if (title.length()) {
      startCard(title, sub, web.hasArg("i") ? web.arg("i") : "star",
                web.hasArg("c") ? web.arg("c") : "#1db954", 18);
    }
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/qr", HTTP_POST, []() {
    String txt = web.arg("t");
    if (web.arg("wifi") == "1") {
      String ssid = numKnownNets ? String(knownNets[0].ssid) : String(AP_SSID);
      String pass = numKnownNets ? String(knownNets[0].pass) : String(AP_PASS);
      txt = "WIFI:T:WPA;S:" + qrEscape(ssid) + ";P:" + qrEscape(pass) + ";;";
    } else if (web.arg("web") == "1" || !txt.length()) {
      txt = (WiFi.status() == WL_CONNECTED)
          ? ("http://" + WiFi.localIP().toString())
          : String("http://192.168.4.1");
    }
    startCustomQr(txt);
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/playlist", HTTP_POST, []() {
    ctlStartPlaylist(web.arg("on") != "0", web.arg("spec"));
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/sticky", HTTP_POST, []() {
    bool clr = web.arg("clr") == "1";
    bool bump = web.arg("bump") == "1";
    int st = web.hasArg("st") ? web.arg("st").toInt() : -1;
    ctlSetSticky(web.arg("t"), st, bump, clr);
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/space", HTTP_POST, []() {
    ctlSetSpace(web.arg("rocket") != "0", web.arg("flight") == "1");
    web.send(200, "text/plain", "ok");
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
  web.on("/api/timer", HTTP_POST, []() {
    if (web.arg("loop") == "1") {
      int w = web.hasArg("w") ? web.arg("w").toInt() : 1500;
      int b = web.hasArg("b") ? web.arg("b").toInt() : 300;
      ctlStartPomodoro(w, b, true);
    } else {
      int sec = web.hasArg("s") ? web.arg("s").toInt() : (web.arg("m").toInt() * 60);
      ctlStartTimer(sec);
    }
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
  web.on("/api/night", HTTP_POST, []() {
    ctlSetNight(web.arg("en") == "1", web.arg("s").toInt(), web.arg("e").toInt(),
                web.arg("b").toInt(), web.arg("red") == "1");
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/layout", HTTP_POST, []() {
    ctlSetLayout(web.arg("st").toInt(), web.arg("sec") == "1", web.arg("pt") == "1",
                 web.arg("sp") == "1", web.arg("aq") == "1",
                 web.arg("ct"), web.arg("cd"), web.arg("ctp"), web.arg("ca"));
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/feeds", HTTP_POST, []() {
    ctlSetFeeds(cfgNightRed, web.arg("tw"), web.arg("yt"), web.arg("rss"));
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/schedule", HTTP_POST, []() {
    ctlSetSchedule(web.arg("dnd") == "1",
                   web.hasArg("ds") ? web.arg("ds").toInt() : 23,
                   web.hasArg("de") ? web.arg("de").toInt() : 7,
                   web.hasArg("es") ? web.arg("es").toInt() : -1,
                   web.hasArg("eh") ? web.arg("eh").toInt() : 20,
                   web.arg("mb") == "1",
                   web.hasArg("mh") ? web.arg("mh").toInt() : 8,
                   web.arg("gw"),
                   web.arg("gr") == "1");
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/backup", HTTP_GET, []() {
    web.sendHeader("Content-Disposition", "attachment; filename=digiframe_backup.json");
    web.send(200, "application/json", ctlBackupJson());
  });
  web.on("/api/restore", HTTP_POST, []() {
    bool ok = ctlRestoreJson(web.arg("plain"));
    web.send(ok ? 200 : 400, "text/plain", ok ? "ok" : "bad backup json");
  });
  web.on("/api/factoryreset", HTTP_POST, []() {
    web.send(200, "text/plain", "resetting");
    tgEnqueue(TGC_FACTORY_RESET);
  });
  web.on("/api/notifcfg", HTTP_POST, []() {
    ctlSetNotifCfg(web.arg("txt") == "1", web.arg("bar").toInt(),
                   web.hasArg("cast") ? web.arg("cast").toInt() : -1);
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/notifs", HTTP_GET, []() { web.send(200, "application/json", notifListJson()); });
  web.on("/api/notif", HTTP_POST, []() {
    bool barOnly = (web.arg("bar") == "1" || web.arg("silent") == "1");
    int cnt = web.hasArg("cnt") ? web.arg("cnt").toInt() : -1;
    notifPush(web.arg("id"), web.arg("s"), web.arg("t"), barOnly, cnt);
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/notifclear", HTTP_POST, []() {
    notifClear(web.arg("id"));
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/badges", HTTP_GET, []() { web.send(200, "application/json", notifBadgesJson()); });
  web.on("/api/badge", HTTP_POST, []() {
    String raw = web.arg("plain");
    const uint8_t *ptr = (raw.length() == BADGE_BYTES) ? (const uint8_t *)raw.c_str() : nullptr;
    bool ok = notifSaveBadge(web.arg("id"), web.arg("name"), web.arg("col"), ptr, raw.length());
    web.send(ok ? 200 : 400, "text/plain", ok ? "ok" : "bad badge");
  });
  web.on("/api/badgedel", HTTP_POST, []() {
    bool ok = notifDelBadge(web.arg("id"));
    web.send(ok ? 200 : 404, "text/plain", ok ? "ok" : "not found");
  });
  web.on("/api/loc", HTTP_POST, []() {
    if (web.hasArg("tzSec") && web.arg("tzSec").length()) {
      tzOffsetSec = web.arg("tzSec").toInt();
      cfgTzRule[0] = '\0';
      applyTimezone();
    }
    if (!ctlSetLoc(web.arg("la"), web.arg("lo"), false, web.arg("city"))) {
      web.send(400, "text/plain", "bad lat/lon");
      return;
    }
    web.send(200, "text/plain", "ok");
  });
  web.on("/api/city", HTTP_GET, []() {
    String q = web.arg("q"); q.trim();
    if (!q.length()) { web.send(400, "application/json", "[]"); return; }
    String enc = "";
    for (size_t i = 0; i < q.length(); i++) {
      char c = q[i];
      if (isalnum((unsigned char)c) || c == '-' || c == '_') enc += c;
      else if (c == ' ') enc += '+';
      else { char h[4]; snprintf(h, sizeof(h), "%%%02X", (unsigned char)c); enc += h; }
    }
    WiFiClient plain;
    HTTPClient http;
    http.setTimeout(5000);
    String url = "http://geocoding-api.open-meteo.com/v1/search?name=" + enc + "&count=5&language=en&format=json";
    String out = "[]";
    if (http.begin(plain, url) && http.GET() == 200) {
      JsonDocument doc(&psramJsonAlloc);
      if (deserializeJson(doc, http.getString()) == DeserializationError::Ok) {
        JsonDocument res(&psramJsonAlloc);
        JsonArray arr = res.to<JsonArray>();
        for (JsonObject it : doc["results"].as<JsonArray>()) {
          JsonObject o = arr.add<JsonObject>();
          String lbl = String((const char *)(it["name"] | ""));
          const char *ad = it["admin1"] | "";
          const char *cc = it["country_code"] | "";
          if (*ad) lbl += ", " + String(ad);
          if (*cc) lbl += " (" + String(cc) + ")";
          o["label"] = lbl;
          o["lat"] = String(it["latitude"].as<float>(), 4);
          o["lon"] = String(it["longitude"].as<float>(), 4);
        }
        serializeJson(res, out);
      }
    }
    http.end();
    web.send(200, "application/json", out);
  });
  web.on("/api/autoloc", HTTP_POST, []() {
    cfgAutoLoc = true;
    autoLocNow = true;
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
