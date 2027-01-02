#pragma once
const char SETUP_PAGE[] PROGMEM=R"Z(<!doctype html><html lang="hu"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Zolee Sofar – beállítás</title><style>body{font:16px system-ui;background:#f0f4f3;color:#19352f;max-width:480px;margin:32px auto;padding:20px}main{background:white;border-radius:20px;padding:24px}label{display:block;margin:16px 0}input,button{box-sizing:border-box;width:100%;padding:12px;border:1px solid #aebdb9;border-radius:9px;font:inherit}button{background:#17664f;color:white;font-weight:bold}code{overflow-wrap:anywhere;display:block;background:#edf4f1;padding:10px}p{line-height:1.45}</style><main><h1>Zolee Sofar</h1><p>Wi-Fi első beállítása</p><p>A hálózat nyílt; csak biztonságos környezetben add meg a jelszót. Mentsd el az admin tokent, később ezzel léphetsz be.</p><code id="token">%%TOKEN%%</code><form id="f"><label>SSID<input name="ssid" required maxlength="32"></label><label>Wi-Fi jelszó<input name="pass" type="password" maxlength="64"></label><label>Statikus IPv4 (üres = DHCP)<input name="ip" placeholder="üres = DHCP" maxlength="15"></label><label>Alhálózati maszk<input name="netmask" value="255.255.255.0" maxlength="15"></label><label>Alapértelmezett átjáró<input name="gateway" maxlength="15"></label><label>DNS-szerver<input name="dns" maxlength="15"></label><p>DHCP esetén a router adja a maszkot, átjárót és DNS-t. Fix IP-nél a GitHub-frissítéshez mindkét cím szükséges.</p><label>Helyi NTP szerver IPv4 (opcionális)<input name="ntp" maxlength="15"></label><label>Loxone / Modbus kliens IPv4 (opcionális)<input name="client" placeholder="192.168.2.10"></label><button>Mentés és csatlakozás</button></form><p id="status" role="status"></p></main><script>const f=document.querySelector('#f'),s=document.querySelector('#status');f.onsubmit=async e=>{e.preventDefault();try{let r=await fetch('/setup',{method:'POST',body:new URLSearchParams(new FormData(f))});s.textContent=await r.text();if(r.ok){let timer=setInterval(async()=>{try{let st=await fetch('/setup/status');s.textContent=await st.text();if(s.textContent.includes('Mentve')||s.textContent.includes('Nem sikerult')||s.textContent.includes('hiba'))clearInterval(timer)}catch(e){clearInterval(timer);s.textContent+=' – a Wi-Fi hálózat megszűnhetett.'}},1000)}}catch(e){s.textContent='Kapcsolati hiba'}};</script></html>)Z";
const char PAGE[] PROGMEM=R"Z(<!doctype html><html lang="hu"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Zolee Sofar Data Interface</title><style>
:root{color-scheme:light;--green:#146a55;--ink:#172e29;--muted:#60756e;--line:#dce7e2;--bg:#f4f7f5}*{box-sizing:border-box}body{margin:0;color:var(--ink);background:var(--bg);font:15px system-ui,sans-serif}header{background:#123a30;color:white;padding:25px max(20px,calc((100vw - 1140px)/2));display:flex;align-items:center;justify-content:space-between;gap:12px;flex-wrap:wrap}h1{font-size:23px;margin:0}header p{margin:5px 0;color:#b9d1c7}nav{background:white;border-bottom:1px solid var(--line);display:flex;gap:24px;padding:12px max(20px,calc((100vw - 1140px)/2));overflow:auto}nav a{white-space:nowrap;color:var(--green);font-weight:600;text-decoration:none}main{max-width:1180px;margin:auto;padding:20px;display:grid;grid-template-columns:repeat(12,minmax(0,1fr));gap:16px}section{grid-column:span 6;background:white;border:1px solid var(--line);border-radius:16px;padding:22px;min-width:0;box-shadow:0 2px 6px #143b2e08;scroll-margin-top:12px}.wide{grid-column:1/-1}.third{grid-column:span 4}h2{font-size:18px;margin:0 0 16px}h3{font-size:14px;color:var(--muted);margin:18px 0 8px}p,small{line-height:1.55;color:var(--muted)}p{margin:10px 0}label{display:block;color:#344b43;margin:12px 0}input:not([type=checkbox]),select{width:100%;padding:11px 12px;border:1px solid #b8c9c1;border-radius:8px;font:inherit;color:var(--ink);background:white}input[type=checkbox]{accent-color:var(--green);width:18px;height:18px;vertical-align:middle;margin-right:8px}button{border:0;border-radius:9px;padding:12px 16px;background:var(--green);color:white;font:600 14px system-ui;cursor:pointer;margin:4px 5px 4px 0}button.secondary{color:var(--green);background:#e8f2ed}button:disabled{opacity:.5;cursor:default}article{display:flex;justify-content:space-between;align-items:center;gap:12px;padding:9px 0;border-bottom:1px solid #edf2ef}output{font-weight:650;text-align:right;overflow-wrap:anywhere;min-width:0}pre{font:12px/1.5 monospace;white-space:pre-wrap;overflow-wrap:anywhere;max-height:420px;overflow:auto;background:#edf3ef;padding:14px;border-radius:9px}.metrics{display:grid;grid-template-columns:repeat(4,1fr);gap:12px}.metric{border:1px solid var(--line);background:#f8fbf9;border-radius:13px;padding:15px}.metric span{display:block;color:var(--muted);font-size:13px}.metric strong{display:block;font-size:26px;margin-top:8px;font-variant-numeric:tabular-nums}.row{display:flex;gap:12px;align-items:end;flex-wrap:wrap}.row label{flex:1;min-width:130px}.row button{margin-bottom:12px}.grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:0 20px}.pill{font-weight:650;background:#e4f2e9;color:#215b44;padding:7px 12px;border-radius:999px}.pill.bad{background:#ffe5cb;color:#8e4518}.warn{background:#fff5e3;color:#7a4c10;padding:11px;border-radius:8px}details{margin-top:10px}summary{cursor:pointer;color:var(--green);font-weight:600}.events{overflow:auto}table{width:100%;border-collapse:collapse;font-size:13px}th,td{text-align:left;padding:9px;border-bottom:1px solid var(--line);white-space:nowrap}progress{width:100%;accent-color:var(--green)}#msg,#operationResult{overflow-wrap:anywhere}#restartNotice{position:fixed;z-index:10;bottom:16px;left:16px;right:16px;max-width:680px;margin:auto;padding:16px;border:1px solid #bdd6ca;border-radius:12px;background:#e8f1ed;color:#173b2e;box-shadow:0 4px 16px #0002;white-space:pre-wrap}[hidden]{display:none!important}@media(max-width:780px){section,.third{grid-column:1/-1}.metrics{grid-template-columns:repeat(2,1fr)}.grid{grid-template-columns:1fr}main{padding:12px}section{padding:16px}}

.module-status{margin:12px 0;padding:10px 12px;border-radius:8px;background:#e8f2ed;color:var(--ink)}.module-status.warning{background:#fff0d6;color:#81510b}.module-bars{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,245px),1fr));gap:10px 24px;margin-top:12px}.module-row{display:grid;grid-template-columns:auto 1fr 48px;align-items:center;gap:12px}.module-row strong{text-align:right;font-variant-numeric:tabular-nums}.pack-soc progress{display:block;margin-top:8px}.module-row progress,.pack-soc progress{appearance:none;width:100%;height:13px;border:0;border-radius:8px;background:#e2ebe6;overflow:hidden}.module-row progress::-webkit-progress-bar,.pack-soc progress::-webkit-progress-bar{background:#e2ebe6;border-radius:8px}.module-row progress::-webkit-progress-value,.pack-soc progress::-webkit-progress-value{background:var(--green);border-radius:8px}.module-row progress::-moz-progress-bar,.pack-soc progress::-moz-progress-bar{background:var(--green);border-radius:8px}.module-row progress.unknown,.pack-soc progress.unknown{opacity:.45}
/* LED samples mirror led_status.h. Display colours are normalized for visibility;
   the actual WS2812 uses intentionally low brightness. Patterns are illustrative. */
.led-legend{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,235px),1fr));gap:7px 18px;list-style:none;padding:0;margin:12px 0 0}
.led-legend li{display:flex;align-items:center;gap:10px;min-height:32px;padding:4px 0}
.led-legend li span:last-child{line-height:1.35}.led-legend small{display:block;font-size:12px}
.led-dot{display:inline-block;width:15px;height:15px;flex:0 0 15px;border-radius:50%;border:1px solid #54645d;background:var(--led,#e2e8e5)}
.led-dot[data-led="online"]{--led:#00ff00}
.led-dot[data-led="read"]{--led:#0000ff}
.led-dot[data-led="write"]{--led:#d100ff}
.led-dot[data-led="ota"]{--led:#fff}
.led-dot[data-led="wifi"]{--led:#ff0000;animation:led-wifi 1000ms steps(1,end) infinite}
.led-dot[data-led="fault"]{--led:linear-gradient(90deg,#ff0000 50%,#fff 50%);animation:led-fault 400ms steps(1,end) infinite}
.led-dot[data-led="locked"]{--led:linear-gradient(90deg,#ff0000 50%,#ff6600 50%);animation:led-locked 1400ms steps(1,end) infinite}
.led-dot[data-led="uart"]{--led:#ff0000;animation:led-uart 400ms steps(1,end) infinite}
.led-dot[data-led="rtu"]{--led:#ff6600;animation:led-rtu 1000ms steps(1,end) infinite}
.led-dot[data-led="waiting"]{--led:#ff6600;animation:led-waiting 2000ms steps(1,end) infinite}
.led-dot[data-led="setup"]{--led:#00ffff;animation:led-setup 1600ms steps(1,end) infinite}
@keyframes led-wifi{0%,35%{background:#ff0000}18%,53%,100%{background:#e2e8e5}}
@keyframes led-fault{0%{background:#ff0000}50%,100%{background:#fff}}
@keyframes led-locked{0%{background:#ff0000}50%,100%{background:#ff6600}}
@keyframes led-uart{0%{background:#ff0000}50%,100%{background:#e2e8e5}}
@keyframes led-rtu{0%{background:#ff6600}50%,100%{background:#e2e8e5}}
@keyframes led-waiting{0%{background:#ff6600}11%,100%{background:#e2e8e5}}
@keyframes led-setup{0%{background:#00ffff}50%,100%{background:#e2e8e5}}
@media(prefers-reduced-motion:reduce){.led-dot{animation:none!important}}
</style></head><body><header><div><h1>Zolee Sofar Data Interface</h1><p>Inverter-átjáró · ESP32-S3 N16R8</p></div><div><span class="pill bad" id="link">Nincs bejelentkezve</span> <span id="version"></span></div></header>
<nav><a href="#overview">Áttekintés</a><a href="#ledHelp">LED-jelzések</a><a href="#battery">Akkumulátor</a><a href="#modules">Modulok</a><a href="#clock">Idő</a><a href="#network">Beállítások</a><a href="#logs">Napló</a><a href="#firmware">Firmware</a></nav>
<div id="restartNotice" role="status" aria-live="polite" hidden></div><main>
<section class="wide" id="login"><div class="row"><label>Admin token<input id="token" type="password" autocomplete="off"></label><button onclick="refresh()">Csatlakozás / frissítés</button></div><p id="msg" role="status">Add meg a telepítéskor kapott tokent.</p></section>
<section class="wide" id="ledHelp"><details class="led-help" open><summary>RGB LED – jelmagyarázat</summary><ul class="led-legend" aria-label="A panel RGB LED jelzései">
<li><span class="led-dot" data-led="online" aria-hidden="true"></span><span><strong>Online</strong><small>Folyamatos zöld</small></span></li>
<li><span class="led-dot" data-led="read" aria-hidden="true"></span><span><strong>Inverter olvasása</strong><small>Kék felvillanás</small></span></li>
<li><span class="led-dot" data-led="write" aria-hidden="true"></span><span><strong>Inverter írása</strong><small>Lila felvillanás</small></span></li>
<li><span class="led-dot" data-led="wifi" aria-hidden="true"></span><span><strong>Wi-Fi nem kapcsolódik</strong><small>Piros dupla villanás</small></span></li>
<li><span class="led-dot" data-led="rtu" aria-hidden="true"></span><span><strong>Inverterkommunikációs hiba</strong><small>Narancssárga villogás</small></span></li>
<li><span class="led-dot" data-led="waiting" aria-hidden="true"></span><span><strong>Várakozás inverteradatra</strong><small>Ritka, rövid narancssárga villanás</small></span></li>
<li><span class="led-dot" data-led="ota" aria-hidden="true"></span><span><strong>Firmware-frissítés / újraindítás</strong><small>Folyamatos fehér</small></span></li>
<li><span class="led-dot" data-led="setup" aria-hidden="true"></span><span><strong>Wi-Fi beállítási mód</strong><small>Cián villogás</small></span></li>
<li><span class="led-dot" data-led="locked" aria-hidden="true"></span><span><strong>Írási vagy óraszinkron zárolás/ellenőrzés</strong><small>Váltakozó piros–narancssárga</small></span></li>
<li><span class="led-dot" data-led="uart" aria-hidden="true"></span><span><strong>UART nem üzemkész</strong><small>Gyors piros villogás</small></span></li>
<li><span class="led-dot" data-led="fault" aria-hidden="true"></span><span><strong>Konfigurációs / tárhelyhiba</strong><small>Gyors váltakozó piros–fehér</small></span></li>
</ul></details></section>
<section class="wide" id="overview"><h2>Áttekintés</h2><div class="metrics"><div class="metric"><span>Minimum SOC</span><strong id="socNow">–</strong></div><div class="metric"><span>DOD / kisütési mélység</span><strong id="dodNow">–</strong></div><div class="metric"><span>Wi-Fi jelerősség</span><strong id="wifiRssi">–</strong></div><div class="metric"><span>Kommunikációs hibák</span><strong id="errors">–</strong></div></div><div class="grid"><article>Uptime<output id="up">–</output></article><article>Utolsó indulás oka<output id="resetReason">–</output></article><article>Sikeres tranzakciók<output id="successful">–</output></article><article>UART<output id="uartProfile">–</output></article><article>Írás<output id="writeState">–</output></article><article>Eszköz ideje<output id="deviceTime">–</output></article><article>NTP<output id="ntpSync">–</output></article></div><details><summary>Kapcsolati részletek</summary><div class="grid"><article>Wi-Fi csatorna<output id="wifiChannel">–</output></article><article>AP BSSID<output id="wifiBssid">–</output></article><article>TX limit<output id="wifiPower">–</output></article><article>Energiatakarékosság<output id="wifiSleep">–</output></article><article>Rádiós beállítás<output id="wifiConfig">–</output></article><article>Kapcsolatkiesések<output id="wifiDrops">–</output></article><article>Alhálózati maszk<output id="activeMask">–</output></article><article>Átjáró<output id="activeGateway">–</output></article><article>DNS<output id="activeDNS">–</output></article><article>NTP szerver<output id="ntpServer">–</output></article><article>Utolsó NTP szinkron<output id="ntpLast">–</output></article></div></details></section>
<section id="battery"><h2>Akkumulátorvezérlés</h2><article>Minimum töltöttségi határ<output id="socDetail">–</output></article><article>Vészüzemi EOD (változatlan)<output id="eod">–</output></article><div class="row"><label>Új minimum SOC (%)<input id="soc" type="number" min="10" max="99" step="1" placeholder="10–99"></label><button id="socBtn" disabled onclick="sendSOC()">Alkalmazás</button></div><p>A minimum SOC nem a tényleges töltöttség. Az EOD által megengedett tartományon belül állítható.</p><p id="operationResult" role="status">–</p><button class="secondary" id="reviewBtn" disabled onclick="job('/api/review/reconcile?confirmed=true',false,'Ellenőrizted az inverter kijelzőjét? A felülvizsgálat csak olvasást végez.')">Zárolás felülvizsgálata</button><button class="secondary" onclick="read('/api/inspect')">Akkuregiszterek</button></section>
<section id="clock"><h2>Inverter órája</h2><article>Inverter ideje<output id="rtc">–</output></article><article>Eltérés<output id="drift">–</output></article><article>Szinkron állapot<output id="clockStatus">–</output></article><button class="secondary" onclick="readClock()">Óra kiolvasása</button><button id="clockBtn" disabled onclick="job('/api/clock/sync?confirmed=true',true,'Az inverter órájának átállítása befolyásolhatja az időzített töltést. Szinkronizáljam?')">Szinkronizálás most</button><button id="clockReview" disabled class="secondary" onclick="job('/api/clock/review?confirmed=true',true,'Az inverter óráját ellenőrizted? Csak olvasásos felülvizsgálat.')">Felülvizsgálat</button><p>A napi szinkron (04:15) külön engedélyezhető; az első igazolt kézi szinkron után indul.</p></section>
<section class="wide" id="modules"><h2>Akkumulátormodulok</h2><div class="metrics"><div class="metric"><span>Elvárt modulok</span><strong id="modulesExpected">–</strong></div><div class="metric"><span>Aktív modulok</span><strong id="modulesActive">–</strong></div><div class="metric"><span>Összes modul</span><strong id="modulesTotal">–</strong></div><div class="metric pack-soc"><span>Akkumulátor töltöttsége</span><strong id="packSocValue">–</strong><progress id="packSocBar" max="100" value="0" class="unknown" aria-label="Akkumulátor töltöttsége: nincs friss adat"></progress></div></div><div class="module-status" id="moduleStatus" role="status">Csatlakozás szükséges.</div><div id="moduleBars" class="module-bars"></div><small>Akkumulátor és modulok tényleges töltöttsége, nem a minimum SOC. Frissítés 2 percenként; modulválasztás visszaellenőrzéssel és 1 másodperces várakozásokkal.</small></section>
<section class="wide" id="network"><h2>Beállítások</h2><form id="settings"><div class="grid"><div><h3>Hálózat és Modbus TCP · 13031</h3><label>Statikus IPv4 (üres = DHCP)<input name="ip" maxlength="15"></label><label>Alhálózati maszk<input name="netmask" maxlength="15" value="255.255.255.0"></label><label>Alapértelmezett átjáró<input name="gateway" maxlength="15"></label><label>DNS-szerver<input name="dns" maxlength="15"></label><small>DHCP esetén automatikus. Fix IP mellett átjáró és DNS nélkül csak helyi hálózat érhető el.</small><label>Modbus kliens 1<input name="client1"></label><label>Modbus kliens 2<input name="client2"></label><label>Modbus kliens 3<input name="client3"></label><label>Modbus nyers írásra jogosult kliens<select name="rawClient"><option value="0">Tiltva (alapértelmezett)</option><option value="1">Kliens 1</option><option value="2">Kliens 2</option><option value="3">Kliens 3</option></select></label><p class="warn">A nyers FC06/FC16 módosíthat inverterbeállításokat; kizárólag megbízható eszközre engedélyezd. Nincs automatikus visszaírás vagy ismétlés.</p><label><input name="writes" type="checkbox" value="1"> Inverterírás engedélyezve</label></div><div><h3>Akkumulátormodulok</h3><label>Elvárt aktív modulszám (0–16)<input name="expectedModules" type="number" min="0" max="16" step="1" value="0" required></label><small>0 = kikapcsolva. Engedélyezés előtt állítsd le a Loxone modulválasztó programját. A mérés inverterírást igényel, a 36896-os kiválasztó regiszter külső írása ilyenkor tiltott.</small><h3>Kijelző és idő</h3><label><input name="displayEnabled" type="checkbox" value="1" checked> OLED kijelző engedélyezése</label><small>Kikapcsolva mentés után nincs kijelző-inicializálás vagy I²C újrapróbálkozás.</small><article>OLED<output id="oledState">–</output></article><article>OLED indítási próbák / hibák<output id="oledErrors">–</output></article><article>OLED utolsó hibakód<output id="oledLastError">–</output></article><label>OLED fényerő (0–255)<input name="brightness" type="number" min="0" max="255" required></label><label>OLED oldalváltás (mp, 3–60)<input name="displayPageSeconds" type="number" min="3" max="60" step="1" value="10" required></label><small>Alapérték: 10 mp. Az adatfrissítés ettől független.</small><label><input name="flip" type="checkbox" value="1"> Kijelző elforgatása 180°-kal</label><label>Helyi NTP szerver IPv4<input name="ntp"></label><label><input name="clockAuto" type="checkbox" value="1"> Napi inverteróraszinkron (04:15)</label><h3>GitHub automatikus frissítés</h3><p>Forrás: <a href="https://github.com/ZoleeBB/ZoleeSofarDataInterface/releases" target="_blank" rel="noopener noreferrer">GitHub Releases</a>. Kizárólag újabb stabil, ellenőrzött N16R8 kiadás; internet és szinkronizált NTP szükséges.</p><label><input name="auto" type="checkbox" value="1"> Éjféli automatikus frissítés</label></div></div><button id="saveBtn" disabled type="submit">Mentés és újraindítás</button></form><details><summary>Soros port — haladó beállítások</summary><form id="serialProfile"><div class="row"><label>Sebesség<select name="baud"><option>4800</option><option>9600</option><option>19200</option><option>38400</option><option>57600</option><option selected>115200</option></select></label><label>Adatformátum<select name="stop"><option value="10">8N1</option><option value="15" selected>8N1.5</option><option value="20">8N2</option></select></label><button id="profileBtn" disabled>Alkalmazás</button></div></form><p>Az igazolt inverterprofil: 115200 / 8N1.5. A CH343P USB oldalát az inverter állítja.</p></details><button class="secondary" onclick="resetWiFi()">Wi-Fi újrabeállítása</button></section>
<section class="wide" id="logs"><h2>Napló és diagnosztika</h2><button onclick="read('/api/logs')">Napló frissítése</button><button class="secondary" onclick="copyLog()">Napló másolása</button><div class="events"><table><thead><tr><th>Időpont</th><th>Művelet</th><th>Célérték / cím</th><th>Eredmény</th></tr></thead><tbody id="events"></tbody></table></div><details id="rawDetails"><summary>Nyers JSON</summary><pre id="raw">–</pre></details></section>
<section class="wide" id="firmware"><h2>Firmware-frissítés</h2><div class="row"><label>N16R8 OTA .bin<input type="file" id="file" accept=".bin"></label><label>SHA-256<input id="hash" maxlength="64" placeholder="64 karakter"></label></div><button onclick="upload()">Fájl feltöltése és telepítése</button><button class="secondary" onclick="checkOTA()">GitHub-frissítés keresése és telepítése</button><button class="secondary" onclick="read('/api/ota/status')">Állapot</button><p id="otaState" role="status">–</p><progress id="progress" max="100" value="0"></progress><p>Ha elérhető újabb stabil GitHub-kiadás, letölti és telepíti. A Modbus-kapcsolat a letöltés alatt rövid időre megszakadhat. Az oldal 30 másodperc után ellenőrzi az eszköz visszatérését.</p></section>
</main><script>
const $=id=>document.getElementById(id);
const headers=()=>({Authorization:'Bearer '+$('token').value});
async function req(path,method='GET',body){let r=await fetch(path,{method,headers:headers(),body,cache:'no-store'});let t=await r.text();if(!r.ok){let e=Error(r.status+' '+t);e.status=r.status;throw e}return t}
let operationInProgress=false, authenticated=false, refreshing=false, lastState=null;
const percent=v=>v==null?'–':v+'%';
const localTime=v=>v?v.replace('T',' '):'–';
const labels={idle:'Nincs művelet',precheck:'Előellenőrzés',verifying:'Visszaellenőrzés',verified:'Sikeresen ellenőrizve',unchanged:'Már beállított érték',missing_ack:'Hiányzó nyugta – ellenőrzés',verified_after_review:'Felülvizsgálat sikeres',not_applied:'Nem alkalmazva',profile_mismatch:'Érvénytelen akkublokk vagy SOC/EOD határ',not_verified:'Nem igazolt',configuration_changed:'Közben változott a konfiguráció',precheck_timeout:'Kommunikációs hiba',invalid_ack:'Bizonytalan nyugta',pending_after_reboot:'Függő művelet újraindítás után'};
const resultText=v=>labels[v]||v||'–';
function modulePresentation(m){
 const expected=Number.isInteger(m?.expected)&&m.expected>=0&&m.expected<=16?m.expected:0;
 const known=v=>Number.isInteger(v)&&v>=0;
 let warning=!!m?.warning;
 let message=!m?'Csatlakozás szükséges.':!expected?'Modulfigyelés kikapcsolva.':warning?'Figyelem: eltérő vagy érvénytelen modulszám!':!known(m.active)||!known(m.total)?'Várakozás a modulszámokra.':m.result==='selector_disabled'?'A modulválasztáshoz inverterírás szükséges.':m.scanning?'Modulok beolvasása…':m.result==='complete'?'Mérési kör befejezve'+(known(m.last_round_ms)?' ('+(m.last_round_ms/1000).toFixed(1)+' s).':'.'):m.result==='partial'?'Hiányos mérés – sikertelen modulválasztás vagy SOC-olvasás.':'Várakozás a következő mérésre.';
 const validSoc=v=>Number.isInteger(v)&&v>=0&&v<=100;
 const rows=Array.from({length:expected},(_,i)=>validSoc(m?.soc?.[i])&&!warning?m.soc[i]:null);
 const packSoc=validSoc(m?.pack_soc)?m.pack_soc:null;
 if(expected&&m?.result==='count_read_failed')message='A modulszámok olvasása sikertelen.';
 if(expected&&m?.result==='offline')message='Inverterkapcsolat nem elérhető.';
 return {expected,active:known(m?.active)?m.active:null,total:known(m?.total)?m.total:null,warning,message,rows,packSoc};
}
function showModules(m){
 const v=modulePresentation(m);
 $('modulesExpected').textContent=m?v.expected:'–';$('modulesActive').textContent=v.active??'–';$('modulesTotal').textContent=v.total??'–';
 $('packSocValue').textContent=percent(v.packSoc);
 const packBar=$('packSocBar');packBar.value=v.packSoc??0;packBar.className=v.packSoc===null?'unknown':'';
 packBar.setAttribute('aria-label','Akkumulátor töltöttsége: '+(v.packSoc===null?'nincs friss adat':v.packSoc+'%'));
 $('moduleStatus').textContent=v.message;$('moduleStatus').className='module-status'+(v.warning?' warning':'');
 const bars=$('moduleBars');bars.textContent='';
 v.rows.forEach((value,i)=>{
  const row=document.createElement('div'),name=document.createElement('span'),bar=document.createElement('progress'),pct=document.createElement('strong');
  row.className='module-row';name.textContent='Modul '+(i+1);bar.max=100;bar.value=value??0;bar.className=value===null?'unknown':'';
  bar.setAttribute('aria-label','Modul '+(i+1)+': '+(value===null?'nincs friss adat':value+'%'));
  pct.textContent=value===null?'–':value+'%';row.append(name,bar,pct);bars.appendChild(row);
 });
}
function resetReasonText(reason){
 return ({power_on:'Tápfeszültség bekapcsolása',external:'Külső reset',software:'Szoftveres újraindítás',brownout:'Alacsony tápfeszültség (brownout)',panic:'Programhiba',interrupt_watchdog:'Megszakítás-watchdog',task_watchdog:'Feladat-watchdog',watchdog:'Watchdog',deep_sleep:'Ébredés',sdio:'SDIO',unknown:'Ismeretlen'})[reason]||'–';
}
function oledStateText(s){
 return ({ready:'Működik',starting:'Inicializálás',retry:'Nem elérhető – újrapróbálkozás',disabled:'Kikapcsolva'})[s.display_status]||(s.display_present?'Csatlakoztatva':'Nincs érzékelve');
}
function oledErrorLabel(s){
 const code=s.display_last_error;
 if(code==null)return '–';
 return String(code)+' – '+(s.display_last_error_text||(code===0?'Nincs hiba':'Nincs elérhető magyarázat'));
}
function showState(s){
 lastState=s;showModules(s.modules);
 $('version').textContent='v'+s.version;
 $('link').textContent=s.link_ok?'Inverter online':'Nincs friss inverteradat';$('link').className='pill'+(s.link_ok?'':' bad');
 $('socNow').textContent=$('socDetail').textContent=percent(s.soc);$('dodNow').textContent=percent(s.dod);$('eod').textContent=percent(s.eod);
 $('uartProfile').textContent=s.uart_baud+' / '+s.uart_format;
 $('writeState').textContent=s.locked?'Zárolva':s.pending?'Folyamatban':s.writes_enabled?'Engedélyezve':'Csak olvasás';
 $('up').textContent=s.uptime+' s';$('successful').textContent=s.ok;$('errors').textContent=s.errors;
 $('wifiRssi').textContent=s.wifi_rssi_dbm==null?'–':s.wifi_rssi_dbm+' dBm';$('wifiChannel').textContent=s.wifi_channel??'–';$('wifiBssid').textContent=s.wifi_bssid??'–';$('wifiPower').textContent=s.wifi_max_tx_power_dbm==null?'–':s.wifi_max_tx_power_dbm+' dBm';$('wifiSleep').textContent=s.wifi_power_save==null?'–':s.wifi_power_save?'Be':'Ki';$('wifiConfig').textContent=s.wifi_radio_config_ok?'OK':'Hiba';$('wifiDrops').textContent=s.wifi_disconnects??'–';
 $('activeMask').textContent=s.netmask||'–';$('activeGateway').textContent=s.gateway||'–';$('activeDNS').textContent=s.dns||'–';
 $('ntpServer').textContent=s.ntp_server||'Nincs megadva';$('ntpSync').textContent=s.ntp_synced?'Szinkronizálva':s.ntp_started?'Várakozás':'Nincs beállítva';$('deviceTime').textContent=localTime(s.device_time);$('ntpLast').textContent=localTime(s.ntp_last_sync);
 $('otaState').textContent=s.ota_result||'–';
 $('oledState').textContent=oledStateText(s);
 $('resetReason').textContent=resetReasonText(s.reset_reason);
 $('oledErrors').textContent=(s.display_init_attempts??'–')+' / '+(s.display_errors??'–');
 $('oledLastError').textContent=oledErrorLabel(s);
 $('operationResult').textContent=resultText(s.result);$('clockStatus').textContent=resultText(s.clock?.result);
 const busy=restartBusy||operationInProgress||(s.pending&&!s.locked)||(s.clock?.pending&&!s.clock?.locked);
 $('socBtn').disabled=busy||!s.writes_enabled||!s.fresh;$('reviewBtn').disabled=busy||!s.locked;$('clockBtn').disabled=busy||!s.clock?.can_sync;$('clockReview').disabled=busy||!s.clock?.locked;
 $('saveBtn').disabled=$('profileBtn').disabled=busy||s.locked||s.clock?.locked;
}
async function statusOnly(){if(refreshing||restartBusy||operationInProgress||!authenticated)return;refreshing=true;try{showState(JSON.parse(await timedGet('/api/status',true)))}catch(e){$('link').textContent='Állapot nem elérhető';$('link').className='pill bad';showModules(null);$('socBtn').disabled=$('clockBtn').disabled=true}finally{refreshing=false}}
async function refresh(){if(restartBusy||operationInProgress||refreshing)return;refreshing=true;authenticated=false;try{
 const s=JSON.parse(await req('/api/status')),c=JSON.parse(await req('/api/settings'));loadedStaticIP=c.ip;
 for(const k of Object.keys(c)){let e=$('settings').elements[k];if(e){if(e.type==='checkbox')e.checked=!!c[k];else e.value=c[k]}}
 $('serialProfile').elements.baud.value=s.uart_baud;$('serialProfile').elements.stop.value=s.uart_stop;
 authenticated=true;showState(s);$('msg').textContent='Csatlakoztatva';
 }catch(e){$('msg').textContent=e.message;$('socBtn').disabled=$('clockBtn').disabled=$('saveBtn').disabled=$('profileBtn').disabled=true}finally{refreshing=false}}
async function read(p){$('rawDetails').open=true;try{let t=await req(p);try{const log=JSON.parse(t);$('raw').textContent=JSON.stringify(log,null,2);if(log.events){const body=$('events');body.textContent='';for(const e of log.events){let tr=document.createElement('tr');for(const v of [localTime(e.time),e.type,e.type==='clock'?'–':e.target,resultText(e.result)]){let td=document.createElement('td');td.textContent=v;tr.appendChild(td)}body.appendChild(tr)}}}catch(e){$('raw').textContent=t}}catch(e){$('raw').textContent=e.message}}
async function copyLog(){$('rawDetails').open=true;try{await navigator.clipboard.writeText($('raw').textContent);$('msg').textContent='Napló másolva'}catch(e){let r=document.createRange();r.selectNodeContents($('raw'));let s=window.getSelection();s.removeAllRanges();s.addRange(r);$('msg').textContent='A napló kijelölve, másolás Ctrl+C-vel.'}}
async function readClock(){try{let c=JSON.parse(await req('/api/clock'));$('rtc').textContent=localTime(c.inverter_time);$('drift').textContent=c.drift_seconds==null?'–':c.drift_seconds+' s';$('clockStatus').textContent=resultText(c.result)}catch(e){$('clockStatus').textContent=e.message}}
async function sendSOC(){let v=Number($('soc').value);if(!Number.isInteger(v)||v<10||v>99){$('operationResult').textContent='Adj meg 10 és 99 közötti egész százalékot.';return}await job('/api/soc?value='+v,false,'Minimum SOC módosítása '+v+'%-ra?')}
async function job(path,clock,question){
 if(!authenticated||restartBusy||operationInProgress||!confirm(question))return;
 operationInProgress=true;if(lastState)showState(lastState);const target=clock?'clockStatus':'operationResult';$(target).textContent='Kérés küldése…';
 try{await req(path,'POST')}catch(e){if(e.status>=400&&e.status<500){operationInProgress=false;if(lastState)showState(lastState);$(target).textContent='Kérés elutasítva: '+e.message;return}$(target).textContent='Kérés eredménye: '+e.message+'; nincs automatikus újraküldés.'}
 const end=Date.now()+180000;
 while(Date.now()<end){await delayMs(2500);try{let s=JSON.parse(await timedGet('/api/status',true));showState(s);let o=clock?s.clock:s;if(!o.pending||o.locked){operationInProgress=false;showState(s);await read('/api/logs');if(clock)await readClock();return}}catch(e){$(target).textContent='Várakozás a visszaellenőrzésre…'}}
 operationInProgress=false;$(target).textContent='Időtúllépés. Ellenőrizd a naplót, ne ismételd meg automatikusan.';await statusOnly()
}
$('serialProfile').onsubmit=async e=>{e.preventDefault();if(!authenticated||restartBusy||operationInProgress||!confirm('UART profil alkalmazása?'))return;
 try{const s=JSON.parse(await req('/api/uart/profile','POST',new URLSearchParams(new FormData(e.target))));showState(s);$('msg').textContent='UART profil mentve.'}catch(e){$('msg').textContent=e.message}};
if(typeof setInterval==='function')setInterval(statusOnly,5000);
let restartBusy=false,disabledButtons=[],loadedStaticIP=null;
const RESTART_WAIT_MS=30000,RESTART_LIMIT_MS=180000,RESTART_TOKEN_KEY='zsdi-restart-token';
const delayMs=ms=>new Promise(resolve=>setTimeout(resolve,ms));
function report(message){$('msg').textContent=message;$('restartNotice').textContent=message;$('restartNotice').hidden=false}
function beginRestartOperation(){
 if(restartBusy||operationInProgress)return false;
 restartBusy=true;disabledButtons=Array.from(document.querySelectorAll('button:not(:disabled)'));
 disabledButtons.forEach(b=>b.disabled=true);return true
}
function finishRestartOperation(message){
 report(message);restartBusy=false;disabledButtons.forEach(b=>b.disabled=false);disabledButtons=[];
 setTimeout(()=>{if(!restartBusy)$('restartNotice').hidden=true},12000)
}
async function timedGet(path,authenticated=false){
 const controller=new AbortController(),timer=setTimeout(()=>controller.abort(),4000);
 try{
  const r=await fetch(path,{headers:authenticated?headers():{},cache:'no-store',signal:controller.signal});
  if(!r.ok)throw Error(r.status+' '+await r.text());
  return await r.text()
 }finally{clearTimeout(timer)}
}
async function health(){
 const h=JSON.parse(await timedGet('/healthz'));
 if(typeof h.version!=='string')throw Error('Érvénytelen állapotválasz');
 return h
}
function rebootDetected(before,after){
 if(before.boot_id!=null&&after.boot_id!=null)return before.boot_id!==after.boot_id;
 return before.version!==after.version
}
function reloadWithToken(next){
 // Only for this origin and this immediate reload; never include the token in the URL.
 try{if(next.boot_id!=null)sessionStorage.setItem(RESTART_TOKEN_KEY,JSON.stringify({token:$('token').value,origin:location.origin,expires:Date.now()+60000}))}catch(e){}
 location.reload()
}
async function waitForRestart(before,{githubOTA=false,newIP='',dhcpChange=false,ambiguous=false}={}){
 const begin=Date.now(),readyAt=begin+RESTART_WAIT_MS,deadline=begin+RESTART_LIMIT_MS;
 while(Date.now()<readyAt){
  report((ambiguous?'A művelet eredménye bizonytalan.':'A kérés elküldve.')+(githubOTA?' GitHub-frissítés állapotának ellenőrzése ':' Újraindulás ellenőrzése ')+Math.ceil((readyAt-Date.now())/1000)+' s múlva…');
  await delayMs(Math.min(1000,Math.max(1,readyAt-Date.now())))
 }
 if(dhcpChange){finishRestartOperation('A beállítások mentése után DHCP-címet kér az adatgyűjtő. Ellenőrizd a router klienslistáját, és nyisd meg a kapott IP-címet.');return}
 if(newIP&&newIP!==location.hostname){
  finishRestartOperation('A beállítások mentése után az eszköz címe megváltozik. Nyisd meg az új címet: http://'+newIP+':8095/');return
 }
 while(Date.now()<deadline){
  report(githubOTA?'GitHub-frissítés eredményének ellenőrzése…':'Az adatgyűjtő újraindulásának ellenőrzése…');
  try{
   const h=await health();
   if(rebootDetected(before,h)){
    report('Az adatgyűjtő újraindult ('+h.version+'). Oldalfrissítés…');
    reloadWithToken(h);return
   }
   if(githubOTA){
    const status=await timedGet('/api/ota/status',true);
    if(status!=='Ellenorzes sorban'&&status!=='Frissites telepitve, ujraindulas'){
     finishRestartOperation(status==='Nincs ujabb verzio'?'Nincs újabb verzió. Az adatgyűjtő nem indult újra.':'Frissítés eredménye: '+status);return
    }
   }
  }catch(e){/* Device may be offline or busy during restart/OTA. No POST retry. */}
  await delayMs(3000)
 }
 finishRestartOperation((githubOTA?'A GitHub-frissítés eredményét nem sikerült igazolni.':'Az újraindulást nem sikerült igazolni.')+' Ellenőrizd az IP-címet és a kapcsolatot, majd frissítsd az oldalt kézzel. Ne ismételd meg automatikusan a műveletet.')
}
$('settings').onsubmit=async e=>{
 e.preventDefault();if(!authenticated||restartBusy||!confirm('Beállítások mentése és újraindítás?'))return;
 if(e.target.elements.rawClient.value!=='0'&&!confirm('A kijelölt Modbus kliens tetszőleges írható inverterregisztert módosíthat. Biztosan engedélyezed?'))return;
 const form=new URLSearchParams(new FormData(e.target)),newIP=form.get('ip')||'',dhcpChange=!newIP&&!!loadedStaticIP;
 form.set('displayEnabled',e.target.elements.displayEnabled.checked?'1':'0');
 if(!beginRestartOperation())return;
 let before;
 try{report('Ellenőrzés és beállítások mentése…');before=await health()}
 catch(e){finishRestartOperation('A mentés nem indult el: '+e.message);return}
 try{await req('/api/settings','POST',form)}
 catch(e){
  if(e instanceof TypeError){await waitForRestart(before,{newIP,dhcpChange,ambiguous:true});return}
  finishRestartOperation('Mentési hiba: '+e.message);return
 }
 await waitForRestart(before,{newIP,dhcpChange})
};
async function checkOTA(){
 if(!authenticated||!confirm('Újabb stabil GitHub-kiadás keresése és automatikus telepítése?')||!beginRestartOperation())return;
 let before;
 try{report('GitHub-frissítés keresése…');before=await health()}
 catch(e){finishRestartOperation('A frissítés nem indult el: '+e.message);return}
 try{await req('/api/ota/check','POST')}
 catch(e){
  if(e instanceof TypeError){await waitForRestart(before,{githubOTA:true,ambiguous:true});return}
  finishRestartOperation('Frissítési hiba: '+e.message);return
 }
 await waitForRestart(before,{githubOTA:true})
}
async function resetWiFi(){
 if(restartBusy||!confirm('A Wi-Fi konfiguráció törlődik, nyílt beállító AP indul újra. Biztonságos környezetben?'))return;
 if(!beginRestartOperation())return;
 try{report('Wi-Fi újrabeállítás…');await req('/api/wifi/reset?confirm=YES','POST');
  finishRestartOperation('Az adatgyűjtő újraindul beállítási AP módban. Csatlakozz a Zolee-Sofar hálózathoz, majd nyisd meg a http://192.168.4.1/ címet.')
 }catch(e){finishRestartOperation('Wi-Fi reset eredménye: '+e.message+'. Kapcsolatvesztés esetén keresd a beállítási AP-t; ne ismételd automatikusan.')}
}
async function upload(){
 let f=$('file').files[0],hash=$('hash').value.trim().toLowerCase();
 if(restartBusy)return;
 if(!f||!/^[0-9a-f]{64}$/.test(hash)){$('msg').textContent='Válassz .bin fájlt és add meg a SHA-256 értéket.';return}
 if(!confirm('Firmware telepítése és újraindítás?')||!beginRestartOperation())return;
 let before;
 try{report('Firmware feltöltés előkészítése…');before=await health()}
 catch(e){finishRestartOperation('A feltöltés nem indult el: '+e.message);return}
 let body=new FormData();body.append('firmware',f);let x=new XMLHttpRequest();
 x.open('POST','/api/ota/upload?size='+f.size+'&sha256='+hash);
 x.setRequestHeader('Authorization','Bearer '+$('token').value);
 $('progress').value=0;
 x.upload.onprogress=e=>{if(e.lengthComputable){$('progress').value=100*e.loaded/e.total;report('Firmware feltöltése: '+Math.round($('progress').value)+'%')}};
 x.onload=()=>{if(x.status>=200&&x.status<300){$('progress').value=100;waitForRestart(before)}
  else finishRestartOperation('OTA hiba: '+x.status+' '+x.responseText)};
 x.onerror=()=>waitForRestart(before,{ambiguous:true});
 report('Firmware feltöltése…');x.send(body)
}
try{
 const saved=sessionStorage.getItem(RESTART_TOKEN_KEY);sessionStorage.removeItem(RESTART_TOKEN_KEY);
 if(saved){const v=JSON.parse(saved);if(v.origin===location.origin&&v.expires>Date.now()&&typeof v.token==='string'){$('token').value=v.token;refresh()}}
}catch(e){}
</script></html>)Z";


