# Zolee Sofar Data Interface
**v0.2.0-dev · helyszíni tesztjelölt – ellenőrzött portkiosztás kötelező**

Felhőmentes, saját USB-alakú csatlakozós adatgyűjtő a SOFAR HYD 10KTL-3PH (G3) inverterhez. Cél: a Solarman LSW3 kiváltása, helyi Modbus TCP és közvetlen Loxone-integráció Synology nélkül. Magyar nyelvű webes diagnosztika, opcionális fehér OLED, saját Bambu P1S-sel nyomtatható ház.

![Tervezett kapcsolás](docs/wiring.svg)

## Állapot / fontos biztonsági kapu

- A firmware és a ház **első fejlesztői változat**. A konkrét inverter USB/WiFi loggerportjának adatjelszintje, TX/RX iránya és protokollja **nem igazolt**. A gyári kézikönyv USB D+/D− és 5 V/1 A tápot nevez meg; más LSW5-csereprojekt RS232 illesztőt használ. Ez nem igazolja az LSW3 USB-alakú csatlakozó RS232 bekötését.
- A MAX3232-t vagy az ESP32 adatpinjeit **ne kösd az inverter D+/D− érintkezőire** dokumentált vagy biztonságosan igazolt kiosztás nélkül. Ha szabványos USB, USB-eszköz implementáció/azonosítás kell, a MAX3232 nem használható. Ha RS485, más illesztő kell. A firmware UART adatútja alapból letiltott.
- Első teszt PC-ről, az inverterhez fizikailag nem csatlakoztatva. Inverter csatlakozóhoz csak a gyártó előírása szerinti leállítás és az adott csatlakozó, feszültség, jelszint, polaritás és terhelhetőség ellenőrzése után nyúlj. Ne nyisd fel az invertert. Két tápegységet (PC USB-C és inverter USB-A) egyszerre ne csatlakoztass.
- Az eredeti LSW3 működő példányát őrizd meg. Csak az ezt fizikailag kiváltó logger kaphatja a korábbi IP-címet. A port nyitottsága nem jelent igazolt inverterkommunikációt.

## Funkciók

| Funkció | v0.2.0-dev |
|---|---|
| Modbus TCP → RTU átjáró | FC03 / FC04, unit 1, 9600 8N1, 13031/TCP, max. 3 helyi kliens; alapból transport tiltott |
| Modbus írás | Nyers FC06/FC16 és minden egyéb író funkció elutasítva |
| SOC határ | A Synology eljárásból újraírt biztonságos 19-regiszteres eljárás, alapból tiltott; csak hitelesített HTTP POST |
| Közvetlen Loxone | Helyi Modbus TCP olvasás + tokenes HTTP író parancs, külön NAS nélkül |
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
| Illesztő (feltételes) | HW-027/MAX3232 3,3 V | [10042118](https://www.hestore.hu/prod_10042118.html) |
| Csatlakozó | USB-A-EXP-M; 15×30×6 mm teljes méret | [10048084](https://www.hestore.hu/prod_10048084.html) |

A saját logger kizárólag az inverter adatgyűjtő-portjának **ellenőrzött** 5 V táplálását használja; 3,3 V az XIAO szabályozójáról a kijelzőnek és az opcionális illesztőnek. Az áramfelvétel, inrush, stabilitás és hőmérséklet még mérendő. Végleges hardverhez megfelelő túláram-, túlfeszültség- és ESD-védelem, mechanikai tehermentesítés kell. A USB-A panel jelöléseit fizikai pin-számozás helyett használd és ellenőrizd a polaritást.

### Bekötés (asztali próba; inverteroldal NEM bekötendő)

| XIAO | OLED | MAX3232 (ha RS232 igazolt) |
|---|---|---|
| 3V3 | VCC | VCC (3.3V) |
| GND | GND | GND |
| D4 / GPIO5 | SDA | — |
| D5 / GPIO6 | SCL | — |
| D0 / GPIO1 | — | TTL-bemenet (T1IN, MCU TX) |
| D1 / GPIO2 | — | TTL-kimenet (R1OUT, MCU RX) |

A D0/D1 az UART1 lábai ebben a firmware-ben, szándékosan nem az UART0 boot-konzolos D6/D7. A MAX3232 modul feliratainak jelentését a panel adatlapja alapján ellenőrizd; egyes modulok RX/TX jelölése nézőpontfüggő. A MAX3232 RS232-oldalára **nem adunk meg USB-A D+/D− bekötést**, amíg nincs azonos eszközre hiteles forrás. A XIAO USB-C programozó aljzata nem az inverteroldali USB-A.

## Fordítás és asztali üzembe helyezés

1. PlatformIO (VS Code vagy CLI). XIAO ESP32-S3 a PC-re USB-C-n, az inverterről leválasztva. `pio run -e xiao_esp32s3 -t upload`. Új két OTA-slotot tartalmazó 8 MB-os partíciós tábla: a v0.1-ről **első alkalommal USB-vel** telepítsd (ne OTA-val). A CI a firmware-t és a bootloader/partíció fájlokat csomagolja. A működő SOC-journal NVS törlése tilos.
2. A kijelzőn / Wi-Fi listában megjelenik a `Zolee-Sofar-...` nyílt hálózat. Csatlakozz, a captive portal felugorhat; ha nem, nyisd meg a `http://192.168.4.1/` címet. Mentsd el az ott generált 64 karakteres tokent. A nyílt AP-on nincs titkosítás, idegenek közelében ne konfigurálj.
3. SSID, jelszó, opcionális statikus IP (/24) és első Modbus kliens. Mentéskor az AP rövid ideig nyitva marad; csak sikeres csatlakozás és mentés után újraindul STA módban. Hibás jelszó esetén a varázslóban újrapróbálható. Normál Wi-Fi kieséskor nincs automatikus AP. Ha a később mentett hálózat már nem elérhető, USB szerviz szükséges; a teljes NVS törlése a SOC-journal miatt nem elfogadható. Webes Wi-Fi reset előzetes megerősítéssel, csak elérhető és nem zárolt készüléken.
4. Böngésző: `http://LOGGER-IP:8095/`, admin tokennel (a Loxone API Bearer tokenként ugyanazt használja). A weben konfigurálható három Modbus kliens, OLED fényerő, helyi OTA, UART és SOC írás. Alapból UART és írás tiltott. A kijelző 5 másodpercenként Wi-Fi (SSID/IP/RSSI), RTU/SOC és firmware/uptime/frissítés nézet között vált.
5. Csak az inverter fizikai portkiosztásának és jelszintjének igazolása után engedélyezd az UART-t, először csak olvasás. SOC-írás külön igazolással engedélyezhető, a korábbi Synology vezérlés leállítása és az inverter profiljának ellenőrzése után.

## Helyi OTA

- Web: válaszd ki a saját megbízható `firmware.bin` fájlt és add meg a kiadásból ellenőrzött SHA-256 értéket. Windows: `Get-FileHash .\firmware.bin -Algorithm SHA256`. A készülék az inaktív app partícióra ír, a teljes méret és SHA-256, valamint az ESP image ellenőrzése után jelöli ki az új boot partíciót. A feltöltéshez admin token kell. Nincs általános automatikus visszagörgetési garancia, az USB szerviz útvonalát őrizd meg.
- Azonnali és automatikus frissítéshez állíts be **azonos /24 LAN-on** egy HTTP szervert (IPv4 és port), külön 64 kisbetűs hex HMAC kulcsot, valamint az éjféli automatikához helyi NTP-szervert (IPv4). A kód nem fér hozzá a GitHubhoz. A Budapest időzóna szerint 00:00–00:59 között naponta egyszer ellenőriz (érvényes helyi idő, hálózat, nincs függő/zárolt SOC). Ha újabb hitelesített build van, letölti és telepíti.
- A helyi frissítési kiszolgáló könyvtárának előállítása: a `FW_BUILD` értékkel azonos számot add meg (v0.2.0-dev: 200). Állítsd be a `ZSDI_OTA_KEY` környezeti változót a készüléken megadott kulcsra. `python tools/publish_update.py firmware.bin ota --build 200`; majd például `python -m http.server 8080 --bind 192.168.2.20 --directory ota` (a saját kiszolgáló LAN-IP-jével). A manifest HMAC-SHA256-tal védi a buildszámot, méretet és bináris hash-t. A kulcsot ne tedd repóba. A fájlos OTA kézzel hitelesített hash-t használ; nincs digitális gyártói aláírás / secure boot. Csak általad tesztelt binárist publikálj. Nincs redirect és nincs automatikus downgrade. A manuális telepítésnél a kompatibilitás és verzió a felhasználó felelőssége.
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

A ház prototípus, nem IP-minősített. Három hollandi méret; test, nyak és a kétanyagú előlap ugyanazon a tálcán. A 0,8 mm-es ablak az előlap kétanyagú résztesteként, a helyén nyomtatandó. A panelekhez bepattintható tartófülek; a záróhéjak négy csavarral szerelhetők, tömítőcsatornával. Azonos anyagcsaládú (pl. opaque PETG + clear PETG) filamentet használj. Az optikai tisztaság és vízzárás nem igazolt. A korábbi külön ablakos 3MF a repóban marad.

## Fejlesztői teszt
```sh
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -Iinclude tests/native.cpp -o /tmp/native
/tmp/native
pio run -e xiao_esp32s3
```
A CI fejlesztői, alapból UART- és írástiltott firmware-t készít; nem éles kiadás. Lásd [tesztjegyzék](docs/verification.md).

## Hivatkozások / források

- [LSW5-ESP32](https://github.com/mwdmwd/lsw5-esp32) – ESP32-S3 cserepanel, soros interfész, példa ESPHome: tervezési referencia, nem azonos a mi USB-s LSW3-mal.
- [SofarSolar ESP RS485 Logger](https://github.com/pawelka/sofarsolar_esp_rs485_logger) – Sofar Modbus RTU megközelítés, más invertercsalád.
- [SOFAR HYD 5–20KTL-3PH, gyári kézikönyv](https://www.sofarsolar.com/upload/file/20230927/1695796807552068864.pdf) – USB/WiFi és COM interfész.
- [SOFAR Modbus User Guide 2023](https://www.photovoltaikforum.com/core/attachment/452254-sofar-modbus-user-guide-2023-07-23-pdf/) és [G3 protokoll 2021](https://community.jeedom.com/uploads/short-url/h2ifBNaahtgfHSUtD5b6y63ftq5.pdf) – blokkprofilok, nem csereszabatosak.
- [XIAO ESP32-S3 pinout](https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/) – lábkiosztás.
- Saját Zolee Sofar Battery Control v0.1.8: a helyi forrás és korábbi igazolt próbák, különösen a V120005 G3 + ID 0 profil. Nem másoltunk külső projekt forráskódját; a firmware saját megvalósítás. Harmadik fél függőségei saját licenceiket megtartják. A projekt végleges licencét a tulajdonos választja ki.
