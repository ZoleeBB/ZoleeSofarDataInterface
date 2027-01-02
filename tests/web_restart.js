const assert=require('node:assert/strict'),vm=require('node:vm'),fs=require('node:fs');
const html=fs.readFileSync(require('node:path').join(__dirname,'../include/ui.h'),'utf8');
const scripts=Array.from(html.matchAll(/<script>([\s\S]*?)<\/script>/g),m=>m[1]);
assert.equal(scripts.length,2);
new vm.Script(scripts[0]);
const src=scripts[1];
const modes=['online','read','write','wifi','rtu','waiting','ota','setup','locked','uart','fault'];
for(const name of modes)assert.equal((html.match(new RegExp('<span class="led-dot" data-led="'+name+'"','g'))||[]).length,1);
for(const [name,period] of Object.entries({wifi:1000,rtu:1000,waiting:2000,setup:1600,locked:1400,uart:400,fault:400})){
 assert(html.includes('animation:led-'+name+' '+period+'ms steps(1,end) infinite'));
 assert(html.includes('@keyframes led-'+name+'{'));
}
assert(html.includes('prefers-reduced-motion:reduce'));
// The colour legend is public static HTML, separate from authenticated status.
const publicLegend=html.match(/<section class="wide" id="ledHelp">([\s\S]*?)<\/section>/);
assert(publicLegend&&publicLegend[1].includes('<details class="led-help" open>'));
assert.equal((publicLegend[1].match(/data-led="/g)||[]).length,modes.length);
assert(html.indexOf('id="ledHelp"')<html.indexOf('id="overview"'));
const firmware=fs.readFileSync(require('node:path').join(__dirname,'../src/main.cpp'),'utf8');
const rootRoute=firmware.match(/web\.on\("\/",HTTP_GET,[^\n]+/);
assert(rootRoute&&rootRoute[0].includes('send_P(200,"text/html",PAGE)')&&!rootRoute[0].includes('auth()'));

function app(){
 let now=0,reloads=0,els=new Map(),storage=new Map(),buttons=[{disabled:false},{disabled:true}];
 const messages=[];
 const get=id=>{if(!els.has(id))els.set(id,{get textContent(){return this._text||''},set textContent(v){this._text=v;if(id==='msg')messages.push(v)},value:'',hidden:true,disabled:false,elements:{},setAttribute(k,v){this[k]=v}});return els.get(id)};
 get('token').value='example-token';
 const context=vm.createContext({document:{getElementById:get,querySelectorAll:()=>buttons.filter(b=>!b.disabled)},
   sessionStorage:{getItem:k=>storage.get(k)||null,removeItem:k=>storage.delete(k),setItem:(k,v)=>storage.set(k,v)},
   location:{origin:'http://192.168.2.7:8095',hostname:'192.168.2.7',reload:()=>reloads++},
   setTimeout:(f,ms)=>{now+=ms;f();return 1},clearTimeout:()=>{},Date:{now:()=>now},console});
 vm.runInContext(src,context);vm.runInContext('beginRestartOperation()',context);
 return {context,get,storage,buttons,messages,time:()=>now,reloads:()=>reloads,run:expr=>vm.runInContext(expr,context)};
}
(async()=>{
 let a=app(),checks=0;
 assert(html.includes('id="resetReason"')&&html.includes('id="oledErrors"')&&html.includes('id="oledLastError"'));
 assert(html.includes('name="displayPageSeconds" type="number" min="3" max="60" step="1" value="10" required'));
 assert(src.includes("new FormData(e.target)"));
 assert(html.includes('name="displayEnabled" type="checkbox"'));
 assert(src.includes("form.set('displayEnabled',e.target.elements.displayEnabled.checked?'1':'0')"));
 assert.equal(a.run("oledStateText({display_status:'disabled',display_present:false})"),'Kikapcsolva');
 assert.equal(a.run("oledErrorLabel({})"),'–');
 assert.equal(a.run("oledErrorLabel({display_last_error:0,display_last_error_text:'Nincs hiba'})"),'0 – Nincs hiba');
 assert.equal(a.run("oledErrorLabel({display_last_error:5,display_last_error_text:'I2C kommunikációs időtúllépés'})"),'5 – I2C kommunikációs időtúllépés');
 assert.equal(a.run("oledErrorLabel({display_last_error:99,display_last_error_text:'Ismeretlen I2C hibakód'})"),'99 – Ismeretlen I2C hibakód');
 assert.equal(a.run("oledErrorLabel({display_last_error:2})"),'2 – Nincs elérhető magyarázat');
 assert(src.includes("$('oledLastError').textContent=oledErrorLabel(s)"));
 assert.match(a.run("resetReasonText('brownout')"),/tápfeszültség/);
 assert.equal(a.run("resetReasonText('software')"),'Szoftveres újraindítás');
 assert.match(a.run("oledStateText({display_status:'retry',display_present:false})"),/újrapróbálkozás/);
 assert.equal(a.run("oledStateText({display_status:'ready'})"),'Működik');
 assert.equal(a.run("oledStateText({display_present:true})"),'Csatlakoztatva');
 assert.match(a.run("modulePresentation({expected:3,active:3,total:3,result:'complete',last_round_ms:5300}).message"),/5.3 s/);
 assert(html.includes('id="packSocValue"')&&html.includes('id="packSocBar"'));
 assert.equal(a.run("modulePresentation({expected:3,pack_soc:48}).packSoc"),48);
 assert.equal(a.run("modulePresentation({expected:0,pack_soc:0}).packSoc"),0);
 assert.equal(a.run("modulePresentation({expected:3,warning:true,pack_soc:100}).packSoc"),100);
 assert.equal(a.run("modulePresentation({pack_soc:101}).packSoc"),null);
 assert.equal(a.run("modulePresentation(null).packSoc"),null);
 a.run("showModules({expected:0,pack_soc:48})");assert.equal(a.get('packSocValue').textContent,'48%');assert.equal(a.get('packSocBar').value,48);
 a.run("showModules({expected:0,pack_soc:0})");assert.equal(a.get('packSocValue').textContent,'0%');assert.equal(a.get('packSocBar').className,'');
 a.run("showModules(null)");assert.equal(a.get('packSocValue').textContent,'–');assert.equal(a.get('packSocBar').className,'unknown');
 assert.equal(a.run("modulePresentation({expected:3,active:3,total:3,soc:[0,48,null]}).rows.join(',')"),'0,48,');
 assert.equal(a.run("modulePresentation({expected:3,active:2,total:3,warning:true,soc:[80,90,100]}).rows.every(v=>v===null)"),true);
 assert.match(a.run("modulePresentation({expected:3,active:2,total:3,warning:true}).message"),/Figyelem/);
 assert.equal(a.run("modulePresentation({expected:0}).rows.length"),0);
 assert.equal(a.run("modulePresentation({expected:4,soc:[65535,-1,101,100]}).rows.join(',')"),',,,100');
 a.context.health=async()=>{assert(a.time()>=30000);return {version:'0.4.5-dev',boot_id:++checks===1?10:11}};
 await a.run("waitForRestart({boot_id:10,version:'0.4.5-dev'})");
 assert.equal(a.reloads(),1);assert.equal(checks,2);assert.equal(JSON.parse(a.storage.get('zsdi-restart-token')).token,'example-token');
 a=app();a.context.health=async()=>({version:'0.4.5-dev',boot_id:10});a.context.timedGet=async()=> 'Nincs ujabb verzio';
 await a.run("waitForRestart({boot_id:10,version:'0.4.5-dev'},{githubOTA:true})");
 assert.equal(a.reloads(),0);assert.match(a.get('msg').textContent,/Nincs újabb verzió.*nem indult újra/);assert.equal(a.buttons[0].disabled,false);assert.equal(a.buttons[1].disabled,true);assert.match(a.messages[0],/GitHub-frissítés állapotának ellenőrzése/);assert(!a.messages.some(m=>m.includes('Újraindulás ellenőrzése')));
 a=app();a.context.health=async()=>{throw Error('offline')};
 await a.run("waitForRestart({boot_id:10,version:'0.4.5-dev'})");assert.equal(a.reloads(),0);assert(a.time()>=150000);assert.match(a.get('msg').textContent,/nem sikerült igazolni/);
 a=app();a.context.health=async()=>{throw Error('must not probe a different IP')};
 await a.run("waitForRestart({boot_id:10,version:'0.4.5-dev'},{newIP:'192.168.2.8'})");assert.equal(a.reloads(),0);assert.match(a.get('msg').textContent,/192.168.2.8/);assert.equal(a.storage.size,0);
 a=app();await a.run("waitForRestart({boot_id:10,version:'0.4.5-dev'},{dhcpChange:true})");assert.match(a.get('msg').textContent,/DHCP/);
 a=app();a.context.health=async()=>({version:'0.4.4-dev'});await a.run("waitForRestart({boot_id:10,version:'0.4.5-dev'})");assert.equal(a.reloads(),1);assert.equal(a.storage.size,0);
 console.log('Restart UI logic: 6 simulated scenarios and RGB legend passed');
})().catch(e=>{console.error(e);process.exit(1)});
