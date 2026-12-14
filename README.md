# Zolee Sofar Data Interface
**v0.3.0-dev · natív USB CDC, kizárólag olvasási tesztjelölt**

Felhőmentes, saját USB-alakú csatlakozós adatgyűjtő a SOFAR HYD 10KTL-3PH (G3) inverterhez. Cél: a Solarman LSW3 kiváltása, helyi Modbus TCP és közvetlen Loxone-integráció Synology nélkül. Magyar nyelvű webes diagnosztika, opcionális fehér OLED, saját Bambu P1S-sel nyomtatható ház.

![Tervezett natív USB kapcsolás – még nem validált](docs/images/wiring-native-usb.svg)

## Állapot / fontos biztonsági kapu

**2026-12-14 – hardvervizsgálat:** a gyári USB-s LSW3 PC-n valóban USB soros eszközként jelentkezik (WCH CH343, VID 1A86, PID 55D3, COM4). A PC-ről passzívan olvasott COM4 forgalomban szabályos Modbus RTU kérések jelentek meg 9600 8N1 beállítással. Ez megerősíti a USB-s adatkapcsolat és a Modbus RTU keretezés használatát. A natív XIAO USB CDC és az inverter USB host kompatibilitása még nincs igazolva.

| Rögzített kérés (hex) | Jelentés |
|---|---|
| `01 03 04 40 00 1D 85 27` | Unit 1, FC03, 0x0440 (1088), 29 regiszter; CRC helyes. |
| `01 03 10 44 00 13 40 D2` | Unit 1, FC03, 0x1044 (4164), 19 regiszter; CRC helyes. A korábbi SOC vezérlésünk által használt blokk olvasása; nem írás. |

Az első kérés két példánya kb. 4 s különbséggel, majd a mintázat kb. 28 s-onként ismétlődött. A 19 regiszteres kérést is ismételte, kb. 8 s különbséggel. Az egybájtos vagy töredékes sorok jelentése nem igazolt. A PC helyettesítette az inverter USB hostját, ezért ez a napló az inverter felé irányuló kéréseket igazolja, nem az inverter válaszait vagy a teljes oda-vissza kommunikációt.

- **A korábbi RS232/MAX3232 koncepció elavult ennél az inverternél. Ne kösd a MAX3232-t a valódi USB adatvonalakra.** Az elsődleges új terv natív USB CDC (ESP32-S3 USB Device). Ha az inverter a generikus CDC eszközt nem fogadja el, tartalék a valódi CH343 USB–UART illesztő 3,3 V-os UART oldallal.
- A v0.3.0-dev natív USB CDC Device adatútja a XIAO saját USB-azonosítóját használja, nem emulálja a CH343 VID/PID-jét. Az inverter USB host kompatibilitása még nem igazolt. Az első kiadásban az inverterírás fordításkor tiltott; az olvasás külön engedélyezhető. 
- Első teszt PC-ről, az inverterhez fizikailag nem csatlakoztatva. Invertercsatlakozóhoz csak a gyártó előírása szerinti leállítás és a táp/polaritás/terhelhetőség ellenőrzése után nyúlj. Ne nyisd fel az invertert. Két tápegységet (PC USB-C és inverter USB-A) egyszerre ne csatlakoztass.
- Az eredeti LSW3 működő példányát őrizd meg. Csak az ezt fizikailag kiváltó logger kaphatja a korábbi IP-címet. A port nyitottsága nem jelent igazolt inverterkommunikációt.

## Funkciók

| Funkció | v0.3.0-dev |
|---|---|
| Modbus TCP → RTU átjáró | FC03 / FC04, unit 1, 9600 8N1, 13031/TCP, max. 3 helyi kliens; natív USB CDC Device, alapból tiltott olvasás |
| Modbus írás | Nyers FC06/FC16 és minden egyéb író funkció elutasítva |
| SOC határ | A Synology eljárásból újraírt biztonságos 19-regiszteres eljárás, a régi biztonsági logika megmaradt, írás ebben a buildben fordításkor tiltott |
| Közvetlen Loxone | Helyi Modbus TCP olvasás, külön NAS nélkül; HTTP SOC írás csak későbbi validált kiadásban |
| OLED | Wi-Fi, RTU, minimum SOC, írás/zárolás, hibaszámláló, uptime; I2C jelenlétellenőrzés, fordításkor engedélyezhető |
| Web | 8095/TCP magyar admin: állapot, regiszterek, SOC, hálózat, helyi OTA |
| Inverter óra | Nyers RTC-regiszterek olvasása; automatikus és kézi óraírás még nincs portolva |
| Internet / AP | Első konfigurációkor nyílt, egy klienses captive portal; mentés után STA; helyi NTP és helyi hitelesített OTA, nincs WAN-kliens |
| Későbbi | Teljes naplógyűrű, inverter RTC-írás, energiaértékek OLED lapjai |

A webes konfigurációban választható DHCP vagy statikus /24 IPv4 (statikus esetben nincs átjáró vagy DNS). DHCP esetén a router adhat átjárót; a firmware csak a helyi /24 hálózatban kijelölt numerikus IPv4 címre kezdeményez NTP/OTA kapcsolatot. A routeren tiltsd a logger minden WAN/IPv6 kijáratát és port forward hozzáférését. Az HTTP és a Modbus TCP nem titkosított – csak megbízható elkülönített LAN-on használd. Wi-Fi-jelszó és admin token NVS-ben tárolódik, nincs flash-titkosítás. A nyílt beállító AP csak első használatkor, vagy hitelesített kézi Wi-Fi-reset után indul, sikertelen STA újracsatlakozáskor nem.

## Hardver

| Alkatrész | Típus | HESTORE |
|---|---|---|
| MCU | Seeed XIAO ESP32-S3 (normál, külső antennával) | [10051042](https://www.hestore.hu/prod_10051042.html) |
| Kijelző | D096-12864-I2C-GV-WH SSD1306; 27,3×27,8×3,7 mm | [10048304](https://www.hestore.hu/prod_10048304.html) |
| Soros lezáróellenállás | 2 × 22 Ω, közvetlen USB tesztponti bekötéshez | Meglévő készlet |
| Tartalék illesztő (csak ha szükséges) | CH343 USB–UART, 3,3 V-os logikai szint | natív USB próba után döntünk |
| HW-027/MAX3232 | Korábban megrendelve; ezen USB porthoz **nem használható** | [10042118](https://www.hestore.hu/prod_10042118.html) |
| Csatlakozó | USB-A-EXP-M; 15×30×6 mm teljes méret | [10048084](https://www.hestore.hu/prod_10048084.html) |

A saját logger tervezetten az inverter adatgyűjtő-portjának ellenőrzött 5 V táplálását használja; 3,3 V az XIAO szabályozójáról a kijelzőnek. Az áramfelvétel, inrush, stabilitás és hőmérséklet még mérendő. Végleges hardverhez megfelelő túláram-, túlfeszültség- és ESD-védelem, mechanikai tehermentesítés kell. Az USB-A panel jelöléseit fizikai pin-számozás helyett használd és ellenőrizd a polaritást.

### XIAO ESP32-S3 – elöl- és hátulnézet

![XIAO ESP32-S3 elölnézet, lábkiosztás](docs/images/xiao-esp32s3-front.webp)

![XIAO ESP32-S3 hátulnézet, D+ és D− tesztpontok](docs/images/xiao-esp32s3-back.webp)

Forrás: a felhasználó által mellékelt HESTORE/Seeed Studio pinout-ábrák; eredeti képek változatlanul. A konkrét panelrevízióhoz a [Seeed Studio dokumentációja](https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/) az irányadó.

### Tervezett natív USB bekötés – véglegesítés teszt után

![USB-A és OLED bekötése](docs/images/wiring-native-usb.svg)

| USB-A | XIAO ESP32-S3 | Megjegyzés |
|---|---|---|
| VBUS (5 V) | 5V oldalsó pad | Ellenőrzött 5 V táp |
| GND | GND | Közös GND |
| D+ | Hátoldali D+ / TP8 (GPIO20) | Egy 22 Ω soros ellenállás a közvetlen processzoroldali tesztponthoz |
| D− | Hátoldali D− / TP7 (GPIO19) | Egy 22 Ω soros ellenállás a közvetlen processzoroldali tesztponthoz |

| OLED | XIAO ESP32-S3 |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SDA | D4 / GPIO5 |
| SCL | D5 / GPIO6 |

A Seeed V1.3 kapcsolási rajzon ellenőrzött TP7/TP8 a gyári 22 Ω ellenállások processzor felőli oldalán található. A fenti két további ellenállás **csak a processzor felőli tesztpontokra történő közvetlen bekötéshez** kell; szabványos USB-A–USB-C adatkábeles próbánál nem. A panelváltozatot és a tesztpontokat forrasztás előtt áramtalanítva folytonosságméréssel ellenőrizni kell. Az adatvezetékek legyenek rövidek, együtt vezetve és tehermentesítve; a csatlakozó és a vezetékek ne terheljék a tesztpontokat. Az USB-C és a direkt USB-A nem használható egyszerre; először a gyári USB-C csatlakozóval, adatkábel segítségével PC-n tesztelünk, és csak kompatibilitás igazolása után készül a végleges forrasztás.

A korábbi [UART/MAX3232 diagram](docs/wiring.svg) történeti referencia, **nem az USB port bekötési rajza; ehhez az inverterhez ne használd**.

## Fordítás és asztali üzembe helyezés

1. PlatformIO (VS Code vagy CLI). XIAO ESP32-S3 a PC-re USB-C-n, az inverterről leválasztva. `pio run -e xiao_esp32s3 -t upload`. Új két OTA-slotot tartalmazó 8 MB-os partíciós tábla: a v0.1-ről **első alkalommal USB-vel** telepítsd (ne OTA-val). A CI a firmware-t és a bootloader/partíció fájlokat csomagolja. A működő SOC-journal NVS törlése tilos.
2. A kijelzőn / Wi-Fi listában megjelenik a `Zolee-Sofar-...` nyílt hálózat. Csatlakozz, a captive portal felugorhat; ha nem, nyisd meg a `http://192.168.4.1/` címet. Mentsd el az ott generált 64 karakteres tokent. A nyílt AP-on nincs titkosítás, idegenek közelében ne konfigurálj.
3. SSID, jelszó, opcionális statikus IP (/24) és első Modbus kliens. Mentéskor az AP rövid ideig nyitva marad; csak sikeres csatlakozás és mentés után újraindul STA módban. Hibás jelszó esetén a varázslóban újrapróbálható. Normál Wi-Fi kieséskor nincs automatikus AP. Ha a később mentett hálózat már nem elérhető, USB szerviz szükséges; a teljes NVS törlése a SOC-journal miatt nem elfogadható. Webes Wi-Fi reset előzetes megerősítéssel, csak elérhető és nem zárolt készüléken.
4. Böngésző: `http://LOGGER-IP:8095/`, admin tokennel (a Loxone API Bearer tokenként ugyanazt használja). A weben konfigurálható három Modbus kliens, OLED fényerő, helyi OTA és USB CDC olvasás. Alapból az olvasás tiltott; az írás ebben a kiadásban nem engedélyezhető. A kijelző 5 másodpercenként Wi-Fi (SSID/IP/RSSI), USB/RTU/SOC és firmware/uptime/frissítés nézet között vált.
5. PC-s USB-szimulátorral ellenőrizd a kérés/válasz forgalmat (COM port megnyitása 9600 8N1, DTR aktív). A weben a *USB teszt (0x0440)* gomb a gyári logger megfigyelt kérését, az *Akkuregiszterek (0x1044)* a második kérését küldi el. USB enumeráció, nyitott CDC kapcsolat, sikeres CRC-ellenőrzött válasz külön állapot. Csak ezután jöhet a helyszíni, kizárólag olvasási teszt. Ha a host nem fogadja el a generikus CDC eszközt, a valódi CH343-alapú illesztő a következő út. A v0.2.0-dev UART engedélyét migrációkor töröljük, Wi-Fi konfiguráció megmarad.

## Helyi OTA

- Web: válaszd ki a saját megbízható `firmware.bin` fájlt és add meg a kiadásból ellenőrzött SHA-256 értéket. Windows: `Get-FileHash .\firmware.bin -Algorithm SHA256`. A készülék az inaktív app partícióra ír, a teljes méret és SHA-256, valamint az ESP image ellenőrzése után jelöli ki az új boot partíciót. A feltöltéshez admin token kell. Nincs általános automatikus visszagörgetési garancia, az USB szerviz útvonalát őrizd meg.
- Azonnali és automatikus frissítéshez állíts be **azonos /24 LAN-on** egy HTTP szervert (IPv4 és port), külön 64 kisbetűs hex HMAC kulcsot, valamint az éjféli automatikához helyi NTP-szervert (IPv4). A kód nem fér hozzá a GitHubhoz. A Budapest időzóna szerint 00:00–00:59 között naponta egyszer ellenőriz (érvényes helyi idő, hálózat, nincs függő/zárolt SOC). Ha újabb hitelesített build van, letölti és telepíti.
- A helyi frissítési kiszolgáló könyvtárának előállítása: a `FW_BUILD` értékkel azonos számot add meg (v0.3.0-dev: 300). Állítsd be a `ZSDI_OTA_KEY` környezeti változót a készüléken megadott kulcsra. `python tools/publish_update.py firmware.bin ota --build 300`; majd például `python -m http.server 8080 --bind 192.168.2.20 --directory ota` (a saját kiszolgáló LAN-IP-jével). A manifest HMAC-SHA256-tal védi a buildszámot, méretet és bináris hash-t. A kulcsot ne tedd repóba. A fájlos OTA kézzel hitelesített hash-t használ; nincs digitális gyártói aláírás / secure boot. Csak általad tesztelt binárist publikálj. Nincs redirect és nincs automatikus downgrade. A manuális telepítésnél a kompatibilitás és verzió a felhasználó felelőssége.
- A frissítés alatt az RTU/Modbus műveletek szünetelnek. Függő SOC-tranzakció és zárolás esetén nem frissít. A firmware letöltése szinkron, ezért rövid ideig a web is nem elérhető.

### Loxone – közvetlenül

Modbus TCP szerver: IP = logger, port **13031**, unit **1**, címzés **0-alapú**; FC03/FC04 támogatott. A Loxone konfigurációban a tényleges protokollcímeket add meg, ne 40001-offsetet. A telepített inverter adattáblája az elsődleges. A 502 portot ebben a változatban nem nyitjuk meg.

Virtuális HTTP kimenet (analóg, egész %):
- Cím: `http://LOGGER-IP:8095`
- Útvonal: `/api/soc?value=<v>`
- Method: POST; header: `Authorization: Bearer YOUR_LOCAL_TOKEN`.
- 202 = sorba állított kérés, NEM visszaigazolt inverterírás. Külön státusz visszajelzést és hibajelzést használj, ne ismételd timeout miatt. GET `/api/status` (Bearer token) vagy az inverter DOD olvasása `0x104D` alapján 100−DOD a beállított minimum SOC.
- Azonos, már érvényes beállítás nem küld új FC16-ot; a normál Modbus porton az írás tiltott.

| API | Eredmény |
|---|---|
| GET /healthz | szolgáltatás elérhetősége |
| GET /api/status | cache-elt állapot, freshness, minimum SOC, zárolás, uptime |
| GET /api/inspect | teljes 19 regiszter, on-demand olvasás (busy alatt 409) |
| GET /api/clock | RTC 6 nyers regiszter (csak olvasás) |
| GET /api/logs | függő eredeti/cél blokk, utolsó lezárt művelet, aktuális állapot |
| POST /api/soc?value=30 | aszinkron, csak engedélyezve és 10..99 egész százalék |
| POST /api/review/reconcile?confirmed=true | fizikai ellenőrzés megerősítése után, csak olvasás |

A régi Synology szoftver minden végpontja és az óraautomatika nem került teljesen át; a query-alapú SOC parancs kompatibilis. A beállítás 10–99% tartománya a régi programból örökölt technikai korlát, nem általános energiatárolási ajánlás.

### SOC tranzakció

A saját, igazolt korábbi konfigurációban a 19 regiszteres FC16 blokk a 0x1044 címtől indul; DOD 0x104D, EOD 0x104E, apply/status 0x1053. A teljes blokk kétszeri változatlanság-ellenőrzése után kizárólag a DOD és a pillanatnyi apply bit változik. A tartós NVS-journal (checksum, eredeti + kívánt blokk) írása és azonos visszaolvasása megelőzi a tranzakciót. Nem ismétlünk FC16-ot, akkor sem, ha nincs válasz. Két egymást követő, teljes, pontos célblokk (control=0) szükséges. A hibás/részleges nyugta inkább zárolást okoz; nincs automatikus feloldás. A felülvizsgálat csak az eredeti vagy a teljes célállapot két egyező olvasásával old. Törölt NVS vagy új hardware nem örökli a régi NAS zárolását: manuális ellenőrzés kell. Az időzítés a korábbi Synology megoldást követi, de az RTU nyugtázás szabványos CRC-vel történik; a régi LSW3 TCP padding sajátosságát itt nem fogadjuk el.

## 3D nyomtatás

[Egytálcás, kétanyagú Bambu 3MF](mechanical/ZoleeSofarDataInterface_one_plate.3mf) · [Paraméterezhető OpenSCAD forrás](mechanical/enclosure.scad) · [Szerelési útmutató](docs/mechanical.md)

A ház még a korábbi hardverelrendezés prototípusa; a MAX3232 helyének elhagyása és a közvetlen USB bekötés után pontosítjuk. Nem IP-minősített. Három hollandi méret; test, nyak és a kétanyagú előlap ugyanazon a tálcán. A 0,8 mm-es ablak az előlap kétanyagú résztesteként, a helyén nyomtatandó. A panelekhez bepattintható tartófülek; a záróhéjak négy csavarral szerelhetők, tömítőcsatornával. Azonos anyagcsaládú (pl. opaque PETG + clear PETG) filamentet használj. Az optikai tisztaság és vízzárás nem igazolt. A korábbi külön ablakos 3MF a repóban marad.

## Fejlesztői teszt
```sh
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -Iinclude tests/native.cpp -o /tmp/native
/tmp/native
pio run -e xiao_esp32s3
```
A CI minden push/PR esetén ellenőrzi a kódot. A kiadási Action a main ágon az include/version.h módosításakor vagy kézi indítással fordít, natív teszteket futtat, csomagol és új verziószám esetén GitHub Release-t publikál. A már meglévő release-t nem írja felül. Lásd [tesztjegyzék](docs/verification.md).

### Letölthető kiadások

A [Releases](https://github.com/ZoleeBB/ZoleeSofarDataInterface/releases) oldalon a verzióhoz tartozó -ota.bin (webes frissítéshez), -first-flash.zip (első telepítéshez bootloader, partíciók, boot_app0, firmware, FLASH.txt útmutató), SHA256SUMS.txt és build-info.txt található. A -dev verziók előzetes kiadások. Első telepítéskor az inverter legyen leválasztva, a XIAO USB-C-n kapjon tápot, és szükség esetén BOOT+RESET segítségével lépj ROM letöltési módba. A fájlos OTA-hoz csak a -ota.bin használható. A kiadási folyamat internetet használ a GitHub runneren; a logger nem csatlakozik a GitHubhoz, helyi OTA marad.

Az OLED VCC alapértelmezésben a XIAO 3V3 kivezetése: a modul 3,3–5 V táptartományt támogat, de 5 V-os tápnál ellenőrizni kell, nem húzza-e fel 5 V-ra az I²C SDA/SCL vonalakat. A XIAO 3,3 V logikáját ne tedd ki 5 V-nak.

## Hivatkozások / források

- [LSW5-ESP32](https://github.com/mwdmwd/lsw5-esp32) – ESP32-S3 cserepanel, soros interfész, példa ESPHome: tervezési referencia, nem azonos a mi USB-s LSW3-mal.
- [SofarSolar ESP RS485 Logger](https://github.com/pawelka/sofarsolar_esp_rs485_logger) – Sofar Modbus RTU megközelítés, más invertercsalád.
- [SOFAR HYD 5–20KTL-3PH, gyári kézikönyv](https://www.sofarsolar.com/upload/file/20230927/1695796807552068864.pdf) – USB/WiFi és COM interfész.
- [SOFAR Modbus User Guide 2023](https://www.photovoltaikforum.com/core/attachment/452254-sofar-modbus-user-guide-2023-07-23-pdf/) és [G3 protokoll 2021](https://community.jeedom.com/uploads/short-url/h2ifBNaahtgfHSUtD5b6y63ftq5.pdf) – blokkprofilok, nem csereszabatosak.
- [XIAO ESP32-S3 pinout](https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/) – lábkiosztás.
- [Seeed XIAO ESP32-S3 V1.3 kapcsolási rajz](https://files.seeedstudio.com/wiki/SeeedStudio-XIAO-ESP32S3/res/XIAO_ESP32S3_V1.3_SCH_260115.pdf) – USB soros 22 Ω ellenállások és adatpontok.
- [WCH CH343 Linux driver](https://github.com/WCHSoftGroup/ch343ser_linux) – gyári USB–UART illesztő, CDC-ACM kompatibilitás.
- Saját Zolee Sofar Battery Control v0.1.8: a helyi forrás és korábbi igazolt próbák, különösen a V120005 G3 + ID 0 profil. Nem másoltunk külső projekt forráskódját; a firmware saját megvalósítás. Harmadik fél függőségei saját licenceiket megtartják. A projekt végleges licencét a tulajdonos választja ki.

## Ideiglenes D1 mini asztali teszt

A [D1 mini v3.0.0 próbaverzió](d1-test/README.md) külön ESP8266 projekt: CH340C USB–UART, csak PC-s olvasási próba és helyi Modbus TCP. Nem telepíthető a XIAO-ra vagy a SOFAR inverterre. Kész külön GitHub előzetes kiadása a [Releases](https://github.com/ZoleeBB/ZoleeSofarDataInterface/releases) oldalon kereshető; a végleges XIAO firmware változatlan.
