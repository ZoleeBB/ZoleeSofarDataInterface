#pragma once
const char SETUP_PAGE[] PROGMEM=R"Z(<!doctype html><html lang="hu"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Zolee Sofar – beállítás</title><style>body{font:16px system-ui;background:#f0f4f3;color:#19352f;max-width:480px;margin:32px auto;padding:20px}main{background:white;border-radius:20px;padding:24px}label{display:block;margin:16px 0}input,button{box-sizing:border-box;width:100%;padding:12px;border:1px solid #aebdb9;border-radius:9px;font:inherit}button{background:#17664f;color:white;font-weight:bold}code{overflow-wrap:anywhere;display:block;background:#edf4f1;padding:10px}p{line-height:1.45}</style><main><h1>Zolee Sofar</h1><p>Wi-Fi első beállítása</p><p>A hálózat nyílt; csak biztonságos környezetben add meg a jelszót. Mentsd el az admin tokent, később ezzel léphetsz be.</p><code id="token">%%TOKEN%%</code><form id="f"><label>SSID<input name="ssid" required maxlength="32"></label><label>Wi-Fi jelszó<input name="pass" type="password" maxlength="64"></label><label>Statikus IPv4 (opcionális, /24)<input name="ip" placeholder="üres = DHCP"></label><label>Loxone / Modbus kliens IPv4 (opcionális)<input name="client" placeholder="192.168.2.10"></label><button>Mentés és csatlakozás</button></form><p id="status" role="status"></p></main><script>const f=document.querySelector('#f'),s=document.querySelector('#status');f.onsubmit=async e=>{e.preventDefault();try{let r=await fetch('/setup',{method:'POST',body:new URLSearchParams(new FormData(f))});s.textContent=await r.text();if(r.ok){let timer=setInterval(async()=>{try{let st=await fetch('/setup/status');s.textContent=await st.text();if(s.textContent.includes('Mentve')||s.textContent.includes('Nem sikerult')||s.textContent.includes('hiba'))clearInterval(timer)}catch(e){clearInterval(timer);s.textContent+=' – a Wi-Fi hálózat megszűnhetett.'}},1000)}}catch(e){s.textContent='Kapcsolati hiba'}};</script></html>)Z";
const char PAGE[] PROGMEM=R"Z(<!doctype html><html lang="hu"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Zolee Sofar Data Interface</title><style>
:root{color-scheme:light;--green:#17664f;--muted:#60766c}*{box-sizing:border-box}body{margin:0;background:#f1f5f3;color:#182b23;font:15px system-ui}header{background:#142f27;color:white;padding:22px max(20px,calc((100vw - 1060px)/2))}h1{font-size:25px;margin:0}header p{margin:8px 0 0;color:#becec6}main{max-width:1100px;margin:auto;padding:20px;display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,320px),1fr));gap:16px}section{background:white;border:1px solid #e1e9e5;border-radius:16px;padding:20px}h2{margin:0 0 14px;font-size:19px}label{display:block;margin:12px 0;color:#334a40}input:not([type=checkbox]),select{width:100%;border:1px solid #bbc9c1;border-radius:8px;padding:10px;font:inherit}input[type=checkbox]{accent-color:var(--green)}button{border:0;border-radius:8px;padding:11px 15px;background:var(--green);color:white;font-weight:650;font:inherit;cursor:pointer;margin:4px 4px 4px 0}button.secondary{color:var(--green);background:#e8f1ed}p,small{line-height:1.45;color:var(--muted)}pre{font:13px monospace;white-space:pre-wrap;overflow-wrap:anywhere;background:#f1f5f3;padding:13px;border-radius:8px}article{display:flex;justify-content:space-between;align-items:center;padding:8px 0;border-bottom:1px solid #e4ece8}output{font-weight:bold}.wide{grid-column:1/-1}.warn{background:#fff5da;padding:12px;border-radius:8px;color:#7e5400}progress{width:100%}#msg{white-space:pre-wrap;overflow-wrap:anywhere}#restartNotice{position:fixed;z-index:10;bottom:16px;left:16px;right:16px;max-width:680px;margin:auto;padding:16px;border:1px solid #bdd6ca;border-radius:12px;background:#e8f1ed;color:#173b2e;box-shadow:0 4px 16px #0002;white-space:pre-wrap}button:disabled{opacity:.55;cursor:default}</style><header><h1>Zolee Sofar Data Interface</h1><p>Helyi inverter-átjáró · 13031/TCP</p></header><div id="restartNotice" role="status" aria-live="polite" hidden></div><main><section class="wide"><h2>Adminisztráció</h2><label>Admin token<input id="token" type="password" autocomplete="off"></label><button onclick="refresh()">Csatlakozás / frissítés</button><p id="msg" role="status">Add meg az első beállításkor kapott tokent.</p></section>
<section><h2>Állapot</h2><article>Firmware <output id="version">–</output></article><article>Minimum SOC <output id="socNow">–</output></article><article>Kommunikáció <output id="rtu">–</output></article><article>UART profil <output id="uartProfile">–</output></article><article>Írás <output id="writeState">–</output></article><article>Uptime <output id="up">–</output></article><article>Sikeres olvasások <output id="successful">–</output></article><article>Hibák <output id="errors">–</output></article><article>Wi-Fi jelerősség <output id="wifiRssi">–</output></article><article>Wi-Fi csatorna <output id="wifiChannel">–</output></article><article>AP BSSID <output id="wifiBssid">–</output></article><article>TX limit <output id="wifiPower">–</output></article><article>Energiatakarékosság <output id="wifiSleep">–</output></article><article>Wi-Fi rádiós beállítás <output id="wifiConfig">–</output></article><article>Kapcsolatkiesések <output id="wifiDrops">–</output></article><article>NTP szerver <output id="ntpServer">–</output></article><article>NTP állapot <output id="ntpSync">–</output></article><article>Eszköz ideje <output id="deviceTime">–</output></article><article>Utolsó NTP szinkron <output id="ntpLast">–</output></article><button class="secondary" onclick="read('/api/status')">Passzív indítási UART napló / állapot</button><button id="probeBtn" onclick="probe()">Egyszeri CH343P próba: 0x0440 + 0x1044</button><button onclick="read('/api/inspect')">Akkuregiszterek (0x1044)</button><button class="secondary" onclick="read('/api/logs')">Napló</button><pre id="raw">–</pre></section>
<section><h2>Soros port (CH343P)</h2><form id="serialProfile"><label>Sebesség (baud)<select name="baud" required><option>4800</option><option>9600</option><option>19200</option><option>38400</option><option>57600</option><option selected>115200</option></select></label><label>Adatformátum<select name="stop" required><option value="10">8N1 – 1 stopbit</option><option value="15" selected>8N1.5 – 1,5 stopbit</option><option value="20">8N2 – 2 stopbit</option></select></label><button id="profileBtn" type="submit">UART profil alkalmazása</button></form><p>A módosítás azonnal életbe lép, újraindítás nélkül, és megmarad áramkimaradás után is. Új profilnál a korábbi olvasási engedély és próbaeredmény törlődik. Legalább 5 s után indíts új kézi próbát. Az inverter USB hostja állítja a CH343P-t; itt csak az ESP32 UART paramétereit változtatjuk.</p><p>115200 / 8N1.5: N16R8 + SOFAR HYD 10KTL-3PH esetén az éles olvasás igazolt. PC-s alternatíva: 9600 / 8N1. Más hardver vagy inverter esetén saját próba szükséges.</p></section>
<section><h2>Akkumulátorvezérlés</h2><label>Minimum SOC (%)<input id="soc" type="number" min="10" max="99"></label><button disabled onclick="if(confirm('Minimum SOC módosítása?'))call('/api/soc?value='+encodeURIComponent($('soc').value),'POST')">Küldés</button><p>A 202-es válasz csak sorba állítást jelent. Ne ismételd timeout esetén.</p><div id="trialPanel" hidden><div class="warn">Egyszeri N16R8 írási próba: csak az igazolt 50%-os minimum SOC / 90% EOD és változatlan akkublokk mellett; 55%-ra emeli a minimumot. Általános írás tiltva. Normál hálózati üzemben, legalább 55% tényleges akku-SOC és hibamentes állapot esetén használd. A változtatás az inverteren megmarad, nem áll vissza automatikusan.</div><button id="trialBtn" disabled onclick="startWriteTrial()">Egyszeri írási próba: 50 → 55%</button><p id="trialState" role="status">Állapotfrissítés szükséges.</p></div><button class="secondary" onclick="if(confirm('Az inverter kijelzőjén ellenőriztem az eredményt.'))call('/api/review/reconcile?confirmed=true','POST')">Zárolás felülvizsgálata</button></section>
<section class="wide"><h2>Hálózat és üzembe helyezés</h2><form id="settings"><label>Statikus IPv4 (üres = DHCP, /24)<input name="ip"></label><label>Modbus kliens 1<input name="client1"></label><label>Modbus kliens 2<input name="client2"></label><label>Modbus kliens 3<input name="client3"></label><label>OLED fényerő (0–255)<input name="brightness" type="number" min="0" max="255"></label><div class="warn">CH343P UART tesztverzió. Először a kétkéréses próbát futtasd, kizárólag ellenőrzött 3,3 V-os UART és megfelelő táp mellett. Mindkét sikeres próba után engedélyezhető a tartós Modbus TCP olvasás; a PC-s szimulátoros próba önmagában nem igazolja az invertert. Az általános SOC-írás tiltott; az N16R8 egyszeri írási próbája külön gombbal indítható.</div><label><input name="uart" type="checkbox" value="1"> Tartós Modbus TCP / UART olvasás engedélyezése</label><label><input name="hardware" type="checkbox" value="YES"> Igazoltam az inverter valódi válaszait, a 3,3 V-os UART bekötést és a tápellátást</label><label><input name="writes" type="checkbox" value="1" disabled> Általános SOC-írás engedélyezése (külön validálás után)</label><label><input name="profile" type="checkbox" value="YES" disabled> A G3, ID 0, regiszterprofil és biztonsági feltételek igazoltak</label><h2>Helyi frissítési forrás</h2><label>Frissítőszerver helyi IPv4<input name="host"></label><label>HTTP port<input name="port" type="number" min="1" max="65535"></label><label>Manifest HMAC kulcs (64 kisbetűs hex karakter; üres = változatlan)<input name="key" type="password" autocomplete="off"></label><label>Helyi NTP szerver IPv4<input name="ntp"></label><label><input name="auto" type="checkbox" value="1"> Éjféli automatikus frissítés (Budapest, 00:00–00:59)</label><button type="submit">Beállítás mentése és újraindítás</button></form><button class="secondary" onclick="resetWiFi()">Wi-Fi újrabeállítása</button></section>
<section><h2>Firmware-frissítés</h2><button onclick="checkOTA()">Azonnali ellenőrzés és telepítés</button><button class="secondary" onclick="read('/api/ota/status')">Frissítés állapota</button><p>Csak a helyi, hitelesített frissítési forrást használja. A státuszban látható board értékhez tartozó bináris szükséges. Más hardverprofilú vagy régi, profiljelölés nélküli képet elutasít.</p><label>Firmware .bin fájl<input type="file" id="file" accept=".bin"></label><label>SHA-256 (a megbízható kiadásból)<input id="hash" maxlength="64" placeholder="64 kisbetűs hex karakter"></label><button onclick="upload()">Fájl feltöltése és telepítése</button><progress id="progress" max="100" value="0"></progress><p>Frissítés alatt ne húzd ki az adatgyűjtőt. Függő akkumulátorírás esetén a frissítés tiltott.</p></section></main>
<script>const $=id=>document.getElementById(id);const headers=()=>({Authorization:'Bearer '+$('token').value});async function req(path,method='GET',body){let r=await fetch(path,{method,headers:headers(),body,cache:'no-store'});let t=await r.text();if(!r.ok)throw Error(r.status+' '+t);return t}
async function call(p,m,b){try{$('msg').textContent=await req(p,m,b)}catch(e){$('msg').textContent=e.message}}async function read(p){try{$('raw').textContent=await req(p)}catch(e){$('raw').textContent=e.message}}
async function probe(){if(!confirm('Ellenőrzött tápellátás és 3,3 V-os UART? Két FC03 olvasást küldünk.'))return;let b=$('probeBtn');b.disabled=true;$('profileBtn').disabled=true;$('raw').textContent='Próba folyamatban (kb. 12 s)...';try{$('raw').textContent=JSON.stringify(JSON.parse(await req('/api/uart/probe?confirmed=YES','POST')),null,2);await refresh()}catch(e){$('raw').textContent=e.message}finally{b.disabled=false;$('profileBtn').disabled=false}}
async function refresh(){try{let s=JSON.parse(await req('/api/status'));$('version').textContent=s.version;$('uartProfile').textContent=s.uart_baud+' / '+s.uart_format;$('serialProfile').elements.baud.value=s.uart_baud;$('serialProfile').elements.stop.value=s.uart_stop;$('socNow').textContent=s.soc==null?'–':s.soc+'%';$('rtu').textContent=!s.uart_ready?'UART hiba':!s.uart_confirmed?(s.probe_passed?'Próba sikeres – tiltva':'Csak kézi próba'):s.link_ok?'Aktív':'Nincs friss adat';$('writeState').textContent=s.locked?'Zárolva':s.pending?'Folyamatban':s.writes_enabled?'Engedélyezve':'Csak olvasás';$('up').textContent=s.uptime+' s';$('successful').textContent=s.ok;$('errors').textContent=s.errors;$('wifiRssi').textContent=s.wifi_rssi_dbm==null?'–':s.wifi_rssi_dbm+' dBm';$('wifiChannel').textContent=s.wifi_channel??'–';$('wifiBssid').textContent=s.wifi_bssid??'–';$('wifiPower').textContent=s.wifi_max_tx_power_dbm==null?'–':s.wifi_max_tx_power_dbm+' dBm';$('wifiSleep').textContent=s.wifi_power_save==null?'Ismeretlen':s.wifi_power_save?'Be':'Ki';$('wifiConfig').textContent=s.wifi_radio_config_ok==null?'–':s.wifi_radio_config_ok?'OK':'Hiba';$('wifiDrops').textContent=s.wifi_disconnects??'–';$('ntpServer').textContent=s.ntp_server||'Nincs megadva';$('ntpSync').textContent=s.ntp_synced?'Szinkronizálva':s.ntp_server?(s.ntp_started?'Várakozás':'Nem indult'):'Nincs beállítva';$('deviceTime').textContent=s.device_time??'–';$('ntpLast').textContent=s.ntp_last_sync??'–';showTrialState(s);let c=JSON.parse(await req('/api/settings'));loadedStaticIP=c.ip;for(let k of Object.keys(c)){let e=$('settings').elements[k];if(e){if(e.type==='checkbox')e.checked=!!c[k];else e.value=c[k]}}$('msg').textContent='Csatlakoztatva. HMAC kulcs: '+(c.key_set?'beállítva':'nincs')}catch(e){$('msg').textContent=e.message}}
$('serialProfile').onsubmit=async e=>{e.preventDefault();if(restartBusy||!confirm('UART profil alkalmazása? Profilváltáskor minden korábbi próba és olvasási engedély törlődik.'))return;let b=$('profileBtn');b.disabled=true;$('probeBtn').disabled=true;let message;try{let s=JSON.parse(await req('/api/uart/profile','POST',new URLSearchParams(new FormData(e.target))));$('raw').textContent=JSON.stringify(s,null,2);message='UART profil: '+s.uart_baud+' / '+s.uart_format+'. '+(s.uart_confirmed?'Engedélyezett, változatlan profil.':'Csak kézi próba; várj legalább 5 másodpercet.')}catch(e){message=e.message;$('raw').textContent=message}finally{await refresh();$('msg').textContent=message;b.disabled=false;$('probeBtn').disabled=false}};

let trialInProgress=false;
function showTrialState(s){
 $('trialPanel').hidden=!s.trial_supported;
 $('trialBtn').disabled=trialInProgress||restartBusy||!s.trial_available;
 $('trialState').textContent=s.locked?'Zárolva – ellenőrizd az inverteren és a naplóban.':s.pending?'Írási próba folyamatban: '+s.result:s.trial_used?'Az egyszeri próba lezárult: '+s.result:s.trial_available?'Próba indítható – csak kézzel.':'Próba nem indítható: friss, pontosan egyező kiinduló profil szükséges.';
}
async function startWriteTrial(){
 if(trialInProgress||restartBusy||$('trialBtn').disabled)return;
 if(!confirm('Igazolom: normál hálózati üzem, nincs inverterhiba, tényleges akku-SOC legalább 55%, más beállításmódosítás nincs. Egyszeri minimum SOC 50 → 55%? A módosítás megmarad, nem ismétlődik automatikusan.'))return;
 trialInProgress=true;$('trialBtn').disabled=true;
 $('trialState').textContent='Írási próba kérése…';
 try{
  const s=JSON.parse(await req('/api/soc/trial?confirmed=YES','POST'));
  showTrialState(s);$('raw').textContent=JSON.stringify(s,null,2)
 }catch(e){$('trialState').textContent='A kérés eredménye nem biztos: '+e.message+'. Ellenőrzés – nincs újraküldés.'}
 const end=Date.now()+180000;
 while(Date.now()<end){
  await delayMs(2500);
  try{
   const log=JSON.parse(await timedGet('/api/logs',true)),s=log.state;
   $('raw').textContent=JSON.stringify(log,null,2);showTrialState(s);
   if(!s.pending||s.locked){trialInProgress=false;await refresh();return}
  }catch(e){$('trialState').textContent='Az állapotlekérés átmenetileg nem sikerült. Nem küldünk új írást.'}
 }
 trialInProgress=false;$('trialState').textContent='Időtúllépés. Ellenőrizd az inverter kijelzőjét és a naplót; ne ismételd meg a próbát.';
}
let restartBusy=false,disabledButtons=[],loadedStaticIP=null;
const RESTART_WAIT_MS=30000,RESTART_LIMIT_MS=150000,RESTART_TOKEN_KEY='zsdi-restart-token';
const delayMs=ms=>new Promise(resolve=>setTimeout(resolve,ms));
function report(message){$('msg').textContent=message;$('restartNotice').textContent=message;$('restartNotice').hidden=false}
function beginRestartOperation(){
 if(restartBusy||trialInProgress)return false;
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
async function waitForRestart(before,{localOTA=false,newIP='',dhcpChange=false,ambiguous=false}={}){
 const begin=Date.now(),readyAt=begin+RESTART_WAIT_MS,deadline=begin+RESTART_LIMIT_MS;
 while(Date.now()<readyAt){
  report((ambiguous?'A művelet eredménye bizonytalan.':'A kérés elküldve.')+' Újraindulás ellenőrzése '+Math.ceil((readyAt-Date.now())/1000)+' s múlva…');
  await delayMs(Math.min(1000,Math.max(1,readyAt-Date.now())))
 }
 if(dhcpChange){finishRestartOperation('A beállítások mentése után DHCP-címet kér az adatgyűjtő. Ellenőrizd a router klienslistáját, és nyisd meg a kapott IP-címet.');return}
 if(newIP&&newIP!==location.hostname){
  finishRestartOperation('A beállítások mentése után az eszköz címe megváltozik. Nyisd meg az új címet: http://'+newIP+':8095/');return
 }
 while(Date.now()<deadline){
  report('Az adatgyűjtő újraindulásának ellenőrzése…');
  try{
   const h=await health();
   if(rebootDetected(before,h)){
    report('Az adatgyűjtő újraindult ('+h.version+'). Oldalfrissítés…');
    reloadWithToken(h);return
   }
   if(localOTA){
    const status=await timedGet('/api/ota/status',true);
    if(status!=='Ellenorzes sorban'&&status!=='Frissites telepitve, ujraindulas'){
     finishRestartOperation('Frissítés eredménye: '+status);return
    }
   }
  }catch(e){/* Device may be offline or busy during restart/OTA. No POST retry. */}
  await delayMs(3000)
 }
 finishRestartOperation('Az újraindulást nem sikerült igazolni. Ellenőrizd az IP-címet és a kapcsolatot, majd frissítsd az oldalt kézzel. Ne ismételd meg automatikusan a műveletet.')
}
$('settings').onsubmit=async e=>{
 e.preventDefault();if(restartBusy||!confirm('Beállítások mentése és újraindítás?'))return;
 const form=new URLSearchParams(new FormData(e.target)),newIP=form.get('ip')||'',dhcpChange=!newIP&&!!loadedStaticIP;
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
 if(!beginRestartOperation())return;
 let before;
 try{report('Helyi frissítés ellenőrzése…');before=await health()}
 catch(e){finishRestartOperation('A frissítés nem indult el: '+e.message);return}
 try{await req('/api/ota/check','POST')}
 catch(e){
  if(e instanceof TypeError){await waitForRestart(before,{localOTA:true,ambiguous:true});return}
  finishRestartOperation('Frissítési hiba: '+e.message);return
 }
 await waitForRestart(before,{localOTA:true})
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


