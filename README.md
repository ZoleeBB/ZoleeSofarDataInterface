# Zolee Sofar Data Interface
**v0.1.0-dev · fejlesztői prototípus – inverterre még nem csatlakoztatható**

Felhőmentes, saját USB-alakú csatlakozós adatgyűjtő a SOFAR HYD 10KTL-3PH (G3) inverterhez. Cél: a Solarman LSW3 kiváltása, helyi Modbus TCP és közvetlen Loxone-integráció Synology nélkül. Magyar nyelvű webes diagnosztika, opcionális fehér OLED, saját Bambu P1S-sel nyomtatható ház.

![Tervezett kapcsolás](docs/wiring.svg)

## Állapot / fontos biztonsági kapu

- A firmware és a ház **első fejlesztői változat**. A konkrét inverter USB/WiFi loggerportjának adatjelszintje, TX/RX iránya és protokollja **nem igazolt**. A gyári kézikönyv USB D+/D− és 5 V/1 A tápot nevez meg; más LSW5-csereprojekt RS232 illesztőt használ. Ez nem igazolja az LSW3 USB-alakú csatlakozó RS232 bekötését.
- A MAX3232-t vagy az ESP32 adatpinjeit **ne kösd az inverter D+/D− érintkezőire** dokumentált vagy biztonságosan igazolt kiosztás nélkül. Ha szabványos USB, USB-eszköz implementáció/azonosítás kell, a MAX3232 nem használható. Ha RS485, más illesztő kell. A firmware UART adatútja alapból letiltott.
- Első teszt PC-ről, az inverterhez fizikailag nem csatlakoztatva. Inverter csatlakozóhoz csak a gyártó előírása szerinti leállítás és az adott csatlakozó, feszültség, jelszint, polaritás és terhelhetőség ellenőrzése után nyúlj. Ne nyisd fel az invertert. Két tápegységet (PC USB-C és inverter USB-A) egyszerre ne csatlakoztass.
- Az eredeti LSW3 működő példányát őrizd meg. Csak az ezt fizikailag kiváltó logger kaphatja a korábbi IP-címet. A port nyitottsága nem jelent igazolt inverterkommunikációt.

## Funkciók

| Funkció | v0.1.0-dev |
|---|---|
| Modbus TCP → RTU átjáró | FC03 / FC04, unit 1, 9600 8N1, 13031/TCP, max. 3 helyi kliens; alapból transport tiltott |
| Modbus írás | Nyers FC06/FC16 és minden egyéb író funkció elutasítva |
| SOC határ | A Synology eljárásból újraírt biztonságos 19-regiszteres eljárás, alapból tiltott; csak hitelesített HTTP POST |
| Közvetlen Loxone | Helyi Modbus TCP olvasás + tokenes HTTP író parancs, külön NAS nélkül |
| OLED | Wi-Fi, RTU, minimum SOC, írás/zárolás, hibaszámláló, uptime; I2C jelenlétellenőrzés, fordításkor engedélyezhető |
| Web | 8095/TCP helyi felület; állapot, regiszterlista, függő/utolsó írás, manuális felülvizsgálat |
| Inverter óra | Nyers RTC-regiszterek olvasása; automatikus és kézi óraírás még nincs portolva |
| Internet / AP | Nincs WAN-kliens, DNS, NTP, MQTT, felhő, OTA letöltés vagy Wi-Fi AP |
| Későbbi | Helyi OTA, konfigurációs webadmin, naplógyűrű, helyi időforrásos óraszinkron, energiaértékek OLED lapjai |

Az üzembe helyezéskor a statikus IPv4 /24 hálózathoz nincs alapértelmezett átjáró és DNS konfigurálva. A firmware nem kezdeményez internetes kapcsolatot. A routeren is tiltsd a logger **minden WAN/IPv6 kijáratát**, a WAN→LAN és port forward hozzáférést; ezt a készüléken még nem teszteltük. Az HTTP és a Modbus TCP nem titkosított – csak megbízható elkülönített LAN-on használd. A Modbus TCP forrás-IP engedélylistája nem kriptográfiai hitelesítés. HTTP API erős helyi Bearer tokent igényel, a böngésző nem tárolja tartósan. Az AP soha nem indul automatikusan; konfiguráció USB-C-n, helyi builddel.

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

1. PlatformIO (VS Code vagy CLI). XIAO ESP32-S3 gyári USB-C csatlakozójával a PC-re, külön az inverterről. Ne csatlakoztasd a MAX3232 RS232 oldalt az inverterhez.
2. Másold az `include/local_config.example.h` fájlt `include/local_config.h` néven. Ez gitignore-ban van. Add meg a saját Wi-Fi-t, legalább 32 karakteres véletlen API tokent és egy még szabad IP-címet, továbbá a Modbus kliens(ek) helyi címeit. A GPIO és port beállítások a forrásban vannak. **Z_UART_CONFIRMED=0, Z_SOC_WRITES=0** marad.
3. `pio run -e xiao_esp32s3`, feltöltéshez csak az elkülönített ESP-re: `pio run -e xiao_esp32s3 -t upload`. OLED 0x3C (ha a panel más címet használ, csak az azonosított címet állítsd át). Kijelző nélkül is működik.
4. Böngésző: `http://LOGGER-IP:8095/`. Ellenőrizd az AP hiányát, a státuszt, a helyi kapcsolatot és a tűzfalat.
5. Csak a fizikai interfész és regiszterprofil igazolása után engedélyezhető az UART. **Először kizárólag olvasás.** A meglévő Loxone RTU kapcsolatot külön ellenőrizd, mert az inverter több interfészének egyidejű viselkedése nem igazolt.
6. A SOC írást csak a konkrét HYD G3 firmware, unit és ID pontos egyezése, helyi kijelző és teljes 19 regiszteres mentés ellenőrzése után szabad engedélyezni; a fordításkor beállított `Z_SOC_WRITES=1` külön döntés. Ne próbálj írást működő energiarendszeren a gyártói előírás és szakértői ellenőrzés nélkül.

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

[5 tálcás Bambu 3MF](mechanical/ZoleeSofarDataInterface_prototype.3mf) · [Paraméterezhető OpenSCAD forrás](mechanical/enclosure.scad) · [Szerelési útmutató](docs/mechanical.md)

A ház prototípus, nem IP-minősített. Három hollandi méret a próbatálcán; külön test, előlap, nyak és 0,8 mm-es ablak. A panelekhez bepattintható tartófülek; a záróhéjak négy csavarral szerelhetők, tömítőcsatornával. A transparent ablak külön nyomtatható vagy 0,8 mm-es valóban átlátszó lapból kivágható.

## Fejlesztői teszt
```sh
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -Iinclude tests/native.cpp -o /tmp/native
/tmp/native
pio run -e xiao_esp32s3
```
A CI csak fejlesztői, UART- és írástilott firmware-t készít; nem éles kiadás. Lásd [tesztjegyzék](docs/verification.md).

## Hivatkozások / források

- [LSW5-ESP32](https://github.com/mwdmwd/lsw5-esp32) – ESP32-S3 cserepanel, soros interfész, példa ESPHome: tervezési referencia, nem azonos a mi USB-s LSW3-mal.
- [SofarSolar ESP RS485 Logger](https://github.com/pawelka/sofarsolar_esp_rs485_logger) – Sofar Modbus RTU megközelítés, más invertercsalád.
- [SOFAR HYD 5–20KTL-3PH, gyári kézikönyv](https://www.sofarsolar.com/upload/file/20230927/1695796807552068864.pdf) – USB/WiFi és COM interfész.
- [SOFAR Modbus User Guide 2023](https://www.photovoltaikforum.com/core/attachment/452254-sofar-modbus-user-guide-2023-07-23-pdf/) és [G3 protokoll 2021](https://community.jeedom.com/uploads/short-url/h2ifBNaahtgfHSUtD5b6y63ftq5.pdf) – blokkprofilok, nem csereszabatosak.
- [XIAO ESP32-S3 pinout](https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/) – lábkiosztás.
- Saját Zolee Sofar Battery Control v0.1.8: a helyi forrás és korábbi igazolt próbák, különösen a V120005 G3 + ID 0 profil. Nem másoltunk külső projekt forráskódját; a firmware saját megvalósítás. Harmadik fél függőségei saját licenceiket megtartják. A projekt végleges licencét a tulajdonos választja ki.
