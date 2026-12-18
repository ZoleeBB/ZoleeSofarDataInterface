# Zolee Sofar Data Interface
**v0.4.6-dev · közös ESP32-S3 firmware: HESTORE N16R8 / XIAO + CH343P, olvasás + korlátozott N16R8 írási tesztjelölt**

Felhőmentes, saját USB-alakú csatlakozós adatgyűjtő a SOFAR HYD 10KTL-3PH (G3) inverterhez. Cél: a Solarman LSW3 kiváltása, helyi Modbus TCP és közvetlen Loxone-integráció Synology nélkül. Magyar nyelvű webes diagnosztika, opcionális fehér OLED, saját Bambu P1S-sel nyomtatható ház.

![Tervezett CH343P–UART1 kapcsolás – még nem validált](docs/images/wiring-ch343p.svg)

## Új elsődleges N16R8 hardverprofil (2026-12-15)

Közös forráskód, két fordítási cél, külön bináris/OTA. **[N16R8 bekötési és LED útmutató](docs/n16r8.md)**, **[N16R8 3MF, egy tálca](mechanical/n16r8/ZoleeSofarDataInterface_N16R8_one_plate.3mf)**, [ház szerelési és mérési útmutató](mechanical/n16r8/README.md). Az N16R8 termékleírás és kapcsolási rajz eltérő USB chipet jelöl; a konkrét szállított panelt ellenőrizni kell. Az új terv az integrált CH343P UART0-ra és GPIO48 RGB-re készült; a XIAO + CH343P UART1 változat, bekötés és eredeti CAD/3MF változatlanul elérhető. Az alábbi korábbi XIAO-specifikus bekötési leírás a tartalék hardverhez tartozik.

## Állapot / fontos biztonsági kapu

**2026-12-14 – hardvervizsgálat:** a gyári USB-s LSW3 PC-n valóban USB soros eszközként jelentkezik (WCH CH343, VID 1A86, PID 55D3, COM4). A PC-ről passzívan olvasott COM4 forgalomban szabályos Modbus RTU kérések jelentek meg 9600 8N1 beállítással. Ez megerősíti a USB-s adatkapcsolat és a Modbus RTU keretezés használatát. A natív XIAO USB CDC és az inverter USB host kompatibilitása még nincs igazolva.

| Rögzített kérés (hex) | Jelentés |
|---|---|
| `01 03 04 40 00 1D 85 27` | Unit 1, FC03, 0x0440 (1088), 29 regiszter; CRC helyes. |
| `01 03 10 44 00 13 40 D2` | Unit 1, FC03, 0x1044 (4164), 19 regiszter; CRC helyes. A korábbi SOC vezérlésünk által használt blokk olvasása; nem írás. |

Az első kérés két példánya kb. 4 s különbséggel, majd a mintázat kb. 28 s-onként ismétlődött. A 19 regiszteres kérést is ismételte, kb. 8 s különbséggel. Az egybájtos vagy töredékes sorok jelentése nem igazolt. A PC helyettesítette az inverter USB hostját, ezért ez a napló az inverter felé irányuló kéréseket igazolja, nem az inverter válaszait vagy a teljes oda-vissza kommunikációt.

- **A korábbi RS232/MAX3232 koncepció elavult ennél az inverternél.** A D1 mini CH340C próbája ID145 USBFault hibát és két válasz nélküli olvasást eredményezett; a gyári logger visszahelyezése helyreállította a kapcsolatot. A natív CDC v0.3 kiadás archivált kísérlet, nem igazolt kompatibilitás. Az új elsődleges út a valódi CH343P USB–UART illesztő, 3,3 V UART1.
- Az első induláskor nincs automatikus inverterolvasás. A hitelesített webes próba pontosan a két rögzített FC03 olvasást kísérli meg egyszer, 4 s szünettel; a két teljes, CRC-helyes válasz után és külön hardveres megerősítéssel engedélyezhető a Modbus TCP és a polling. Általános írás fordításkor tiltott; az N16R8 v0.4.6-dev külön egyetlen írási próbát enged. A UART állapota nem igazolja az USB host enumerációját. A CH343P tényleges VID/PID és USB leírók még ellenőrizendők.
- Első teszt PC-ről, az inverterhez fizikailag nem csatlakoztatva. Invertercsatlakozóhoz csak a gyártó előírása szerinti leállítás és a táp/polaritás/terhelhetőség ellenőrzése után nyúlj. Ne nyisd fel az invertert. Két tápegységet (PC USB-C és inverter USB-A) egyszerre ne csatlakoztass.
- Az eredeti LSW3 működő példányát őrizd meg. Csak az ezt fizikailag kiváltó logger kaphatja a korábbi IP-címet. A port nyitottsága nem jelent igazolt inverterkommunikációt.

## Funkciók

| Funkció | v0.4.6-dev |
|---|---|
| Modbus TCP → RTU átjáró | FC03 / FC04, unit 1, választható UART profil, 13031/TCP, max. 3 helyi kliens; CH343P, N16R8 UART0 / XIAO UART1, alapból tiltott olvasás |
| Modbus írás | Nyers FC06/FC16 és minden egyéb író funkció elutasítva |
| SOC határ | A Synology eljárásból újraírt biztonságos 19-regiszteres eljárás, a régi biztonsági logika megmaradt, általános írás fordításkor tiltott, N16R8 egyszeri 50→55% próba |
| Közvetlen Loxone | Helyi Modbus TCP olvasás, külön NAS nélkül; általános HTTP SOC írás csak későbbi validált kiadásban |
| OLED | Wi-Fi, RTU, minimum SOC, írás/zárolás, hibaszámláló, uptime; I2C jelenlétellenőrzés, fordításkor engedélyezhető |
| Web | 8095/TCP magyar admin: állapot, regiszterek, SOC, hálózat, helyi OTA |
| Inverter óra | Nyers RTC-regiszterek olvasása; automatikus és kézi óraírás még nincs portolva |
| Internet / AP | Első konfigurációkor nyílt, egy klienses captive portal; mentés után STA; helyi NTP és helyi hitelesített OTA, nincs WAN-kliens |
| Későbbi | Teljes naplógyűrű, inverter RTC-írás, energiaértékek OLED lapjai |

A v0.4.3-dev mindkét hardverprofilon kikapcsolja a STA modem-sleep módot, és 20 dBm maximális adóteljesítményt kér a rádiótól (a PHY és szabályozási korlátok érvényben maradnak). A hitelesített státuszban látható az RSSI, csatorna, BSSID, a driver által visszaolvasott TX felső határ (nem a pillanatnyi kisugárzott teljesítmény), az energiatakarékosság és az észlelt kapcsolatkiesések száma. A v0.4.4-dev javítja a v0.4.3-dev téves rádiós hibajelzését: az Arduino Core 2.x változatlan sleep módnál is false értéket ad, ezért a driver eredményét és a ténylegesen visszaolvasott állapotot ellenőrizzük. A magasabb fogyasztás miatt az inverter USB tápkeretét a helyszíni próba előtt ellenőrizni kell. Az antenna helyzete/árnyékolása szoftverből nem javítható.

A v0.4.5-dev a mentés, fájlos OTA vagy kézzel indított helyi OTA után 30 másodperces visszaszámlálást mutat. A böngésző az azonos IP-n elérhető `/healthz` új boot-azonosítója (vagy régebbi célfirmware-nél megváltozott verziója) alapján ellenőrzi az újraindulást, legfeljebb 150 másodpercig; automatikusan csak GET kérést ismétel, műveletet nem. Sikeres újraindulásnál újratölti a felületet, az admin tokent kizárólag ugyanazon origin azonnali újratöltésére adja át a lap sessionStorage-ában, lejárattal és egyszeri kiolvasás utáni törléssel. IP-váltásnál és Wi-Fi resetnél kézi csatlakozás kell. A sikeres olvasások száma az állapotpanelen is látszik.

A v0.4.6-dev **egyetlen, külön megerősítéssel indítható N16R8 írási próbát** tesz lehetővé. A valós N16R8 / HYD 10KTL-3PH 115200/8N1.5 olvasás és a PC Modbus TCP 13031/FC03 olvasás igazolt. Az írás csak az aktuálisan megfigyelt teljes 19 regiszteres akkublokk pontos egyezésekor, ID 0, DOD 50 → 45 (minimum SOC 50 → 55%), EOD 90, normál hálózati üzemben, legalább 55% tényleges SOC esetén, kézi megerősítéssel. Két előolvasás, NVS journal ellenőrzés, egyetlen FC16, két pontos visszaolvasás; a többi érték nem módosítható. A tényleges SOC és üzemmód feltételeit a kezelő ellenőrzi, a firmware nem igazolja őket. Az írás eredménye kézzel ellenőrizendő az inverter menüjében. A tartós/generalizált SOC-írás, minden Modbus TCP-írás és a XIAO írási próbája tiltva marad; a próba egyszeri, a lezárt NVS bizonylat után nem indítható újra. Nincs automatikus visszaállítás vagy újraküldés.

A felület és a hitelesített státusz/napló mutatja a beállított helyi NTP-szervert, a SNTP szinkronizáció tényleges callback-jét (`ntp_synced`), az utolsó szinkron (`ntp_last_sync`) és az eszköz aktuális idejét (`device_time`, Budapest időzóna, UTC offsettel). Nincs igazolt szinkron az aktuális boot óta: az időbélyegek null értékűek. Automatikus OTA csak igazolt SNTP-szinkron után futhat. Az időbélyegek nem garantálják az NTP-forrás hitelességét, csak a szinkronizáció megtörténtét.

A webes konfigurációban választható DHCP vagy statikus /24 IPv4 (statikus esetben nincs átjáró vagy DNS). DHCP esetén a router adhat átjárót; a firmware csak a helyi /24 hálózatban kijelölt numerikus IPv4 címre kezdeményez NTP/OTA kapcsolatot. A routeren tiltsd a logger minden WAN/IPv6 kijáratát és port forward hozzáférését. Az HTTP és a Modbus TCP nem titkosított – csak megbízható elkülönített LAN-on használd. Wi-Fi-jelszó és admin token NVS-ben tárolódik, nincs flash-titkosítás. A nyílt beállító AP csak első használatkor, vagy hitelesített kézi Wi-Fi-reset után indul, sikertelen STA újracsatlakozáskor nem.

## Hardver

| Alkatrész | Típus | HESTORE |
|---|---|---|
| Elsődleges MCU | HESTORE ESP32-S3-DEV-N16R8-US, ellenőrizendő CH343P | [10048120](https://www.hestore.hu/prod_10048120.html) |
| Tartalék MCU | Seeed XIAO ESP32-S3 (normál, külső antennával) | [10051042](https://www.hestore.hu/prod_10051042.html) |
| Kijelző | D096-12864-I2C-GV-WH SSD1306; 27,3×27,8×3,7 mm | [10048304](https://www.hestore.hu/prod_10048304.html) |
| USB–UART illesztő | CH343P-TYPE-C, VIO = 3,3 V | [10047853](https://www.hestore.hu/prod_10047853.html) |
| HW-027/MAX3232 | Korábban megrendelve; ezen USB porthoz **nem használható** | [10042118](https://www.hestore.hu/prod_10042118.html) |
| Csatlakozó | USB-A-EXP-M; 15×30×6 mm teljes méret | [10048084](https://www.hestore.hu/prod_10048084.html) |

A saját logger tervezetten az inverter adatgyűjtő-portjának ellenőrzött 5 V táplálását használja; 3,3 V az XIAO szabályozójáról a kijelzőnek. Az áramfelvétel, inrush, stabilitás és hőmérséklet még mérendő. Végleges hardverhez megfelelő túláram-, túlfeszültség- és ESD-védelem, mechanikai tehermentesítés kell. Az USB-A panel jelöléseit fizikai pin-számozás helyett használd és ellenőrizd a polaritást.

### XIAO ESP32-S3 – elöl- és hátulnézet

![XIAO ESP32-S3 elölnézet, lábkiosztás](docs/images/xiao-esp32s3-front.webp)

![XIAO ESP32-S3 hátulnézet, D+ és D− tesztpontok](docs/images/xiao-esp32s3-back.webp)

Forrás: a felhasználó által mellékelt HESTORE/Seeed Studio pinout-ábrák; eredeti képek változatlanul. A konkrét panelrevízióhoz a [Seeed Studio dokumentációja](https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/) az irányadó.

### Tervezett CH343P bekötés – véglegesítés teszt után

![CH343P, XIAO és OLED bekötése](docs/images/wiring-ch343p.svg)

| CH343P | XIAO ESP32-S3 | Megjegyzés |
|---|---|---|
| TX | D1 / GPIO2 (UART1 RX) | Keresztben |
| RX | D0 / GPIO1 (UART1 TX) | Keresztben |
| GND | GND | Közös GND |
| VIO | — | A modul saját jumperével a 3,3 V-ra, feszültségmérés után |
| RTS, DTR | — | Nem bekötendő |
| 3V3 | — | Nem erről tápláljuk a XIAO-t |

| OLED | XIAO ESP32-S3 |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SDA | D4 / GPIO5 |
| SCL | D5 / GPIO6 |

Az inverter USB-A adatkapcsolata szabványos adatkábelen a CH343P USB-C portjára megy; a XIAO USB-C portja csak programozás/szerviz. A logger egyetlen ellenőrzött USB VBUS tápforrásból táplálható: a jóváhagyott 5 V leágazás soros Schottky diódán át a XIAO 5V padjára (anód a forrás, katód a XIAO felé), a GND közös. A modul 5 V kivezetésének terhelhetőségét és a VBUS/tápút feszültségét a konkrét panelen ellenőrizni kell; nem feltételezzük, hogy az inverter elbírja az összterhelést. PC és inverter, illetve külön XIAO USB-táp ne legyen együtt csatlakoztatva. A 22 Ω ellenállás csak a régi, közvetlen USB tesztpontos koncepcióhoz tartozott; ebben a bekötésben nem kell.

A [Seeed táp- és lábkiosztási útmutatója](https://wiki.seeedstudio.com/xiao_esp32s3_pin_multiplexing/) az irányadó. A [natív USB rajz](docs/images/wiring-native-usb.svg) archív referencia, nem az aktuális bekötés.

### USB-azonosítás – még az inverteres próba előtt

[**Részletes Windows útmutató: USBTreeView, Wireshark/USBPcap, passzív COM olvasás**](docs/usb-capture-hu.md)

1. A gyári logger PC-n (invertertől leválasztva): `Get-PnpDevice -Class Ports | Format-List FriendlyName,InstanceId,Status`. Korábban 1A86:55D3 volt a gyári eszköz.
2. Ugyanez a CH343P panelen, önmagában. Hasonlítsuk össze a VID/PID-t, az interfészosztályt és USB leírókat. Wireshark + [USBPcap](https://desowin.org/usbpcap/) segítségével a csatlakoztatás előtt indítsunk felvételt a megfelelő USB root hubon, majd csatlakoztassuk az eszközt; a két felvételt hasonlítsuk össze (eszköz-, konfiguráció-, interfész- és endpoint leírók, stringek, vezérlőkérések). Csak a cél-USB eszköz forgalmát osszuk meg; más USB eszközök adatait ne.
3. Ez a PC mint USB host viselkedését mutatja, nem az inverterét. Az inverter-specifikus USB inicializációhoz hardveres USB protokollanalizátor szükséges. Egyedi UART kézfogást még nem igazoltunk. Az új FW a kézi próba előtt passzívan gyűjti a beérkező UART bájtokat (első 256 bájt, teljes darabszám és időpontok az /api/status JSON-ban, startup_rx_* mezők). Ez a saját modulnak küldött UART adat, nem a gyári logger USB forgalma; az USB vezérlőkérések itt nem látszanak. A CH343P EEPROM beállítása konfigurálható, de sem a gyári logger, sem az új modul azonosítóit ne módosítsuk az összehasonlítás előtt.

## Fordítás és asztali üzembe helyezés

1. PlatformIO (VS Code vagy CLI). XIAO ESP32-S3 a PC-re USB-C-n, az inverterről leválasztva. `pio run -e xiao_esp32s3 -t upload`. Új két OTA-slotot tartalmazó 8 MB-os partíciós tábla: a v0.1-ről **első alkalommal USB-vel** telepítsd (ne OTA-val). A CI a firmware-t és a bootloader/partíció fájlokat csomagolja. A működő SOC-journal NVS törlése tilos.
2. A kijelzőn / Wi-Fi listában megjelenik a `Zolee-Sofar-...` nyílt hálózat. Csatlakozz, a captive portal felugorhat; ha nem, nyisd meg a `http://192.168.4.1/` címet. Mentsd el az ott generált 64 karakteres tokent. A nyílt AP-on nincs titkosítás, idegenek közelében ne konfigurálj.
3. SSID, jelszó, opcionális statikus IP (/24) és első Modbus kliens. Mentéskor az AP rövid ideig nyitva marad; csak sikeres csatlakozás és mentés után újraindul STA módban. Hibás jelszó esetén a varázslóban újrapróbálható. Normál Wi-Fi kieséskor nincs automatikus AP. Ha a később mentett hálózat már nem elérhető, USB szerviz szükséges; a teljes NVS törlése a SOC-journal miatt nem elfogadható. Webes Wi-Fi reset előzetes megerősítéssel, csak elérhető és nem zárolt készüléken.
4. Böngésző: `http://LOGGER-IP:8095/`, admin tokennel (a Loxone API Bearer tokenként ugyanazt használja). A weben konfigurálható három Modbus kliens, OLED fényerő, helyi OTA és CH343P UART1 olvasás; a Soros port kártyán külön alkalmazható a baudrate és a stopbit. Alapból az olvasás tiltott; az általános írás ebben a kiadásban nem engedélyezhető; a v0.4.6-dev egyszeri N16R8-próbája külön leírás szerint indítható. A kijelző 5 másodpercenként Wi-Fi (SSID/IP/RSSI), CH343/RTU/SOC és firmware/uptime/frissítés nézet között vált.
5. Első PC-s próba: az inverter teljesen leválasztva, a XIAO USB-C-n előzőleg felprogramozva, majd a szervizkábel eltávolítva. Az ellenőrzött, egyforrású bekötésben a CH343P USB-C kábelét a PC-hez csatlakoztatjuk; a XIAO az ellenőrzött VBUS ágon kap tápot. A Windows COM portot azonosítsuk. `python -m pip install pyserial`, majd `python .\ch343_probe.py simulate COMx --baud 115200 --stop 1` (a first-flash ZIP tartalmazza a szimulátort). 
6. Böngészőben a logger IP:8095, admin token; várj legalább 15 s boot után és 5 s stabil Wi-Fi után. Kattints a **Egyszeri CH343P próba: 0x0440 + 0x1044** gombra. A PC-s próba előtt ugyanazt a 115200 / 8N1 profilt állítsd be a logger webfelületén, majd várj legalább 5 s-ot. A PC szintetikus válaszokat küld; mindkét kéréshez CRC OK és 29/19 érték szükséges. A PC-s szimuláció NEM inverterteszt: a tartós adatkapcsolatot ekkor még ne engedélyezd, állítsd le a szimulátort.
7. A helyszíni próba csak USB azonosítás, 3,3 V UART, tápbudget és gyártói csatlakoztatási feltételek ellenőrzése után. Figyeld az inverter USB/Wi-Fi ikonját és az ID145 hibát; USB hiba esetén ne ismételd meg a próbát, a gyártói eljárással állítsd vissza a gyári loggert. Két sikeres, valódi válasz után a weben külön engedélyezhető a tartós CH343P olvasás, majd a 13031/TCP és a három kliens. A korábbi UART/CDC engedélyt a v0.4.1 migráció is törli, a Wi-Fi, admin token és egyéb hálózati beállítások megmaradnak.

### Soros port profil – v0.4.1-dev

A statikus invertervizsgálat 115200 baud CDC inicializálást (8 adatbit, nincs paritás, CDC stop formátum 1, azaz 8N1.5) talált. A PC-s gyári logger mérés 9600 8N1 mellett történt. Ezért a CH343P marad az elsődleges USB interfész; a XIAO natív CDC portja csak szerviz/PC, illetve tartalék fejlesztési irány. Egyik soros profil sem igazolt még a kész inverter–CH343P–XIAO összeállításon.

- Webes **Soros port (CH343P)**: 4800, 9600, 19200, 38400, 57600 vagy 115200 baud, 8N1 / 8N1.5 / 8N2. A kezdő profil 115200 / 8N1.5. A CH343 chip tényleges beállítását a host vezérli; ez a menü a kiválasztott ESP32 hardver UART-ját állítja, a CH343 EEPROM-ját nem.
- A profil azonnal alkalmazható hitelesített **POST /api/uart/profile** kéréssel (form mezők: `baud=115200&stop=15`; stop értékek: 10=1, 15=1.5, 20=2), újraindítás nélkül. Nem megengedett értékek elutasítva. A módosított profil mentése után a TCP kliensek leválnak, a próbaeredmény, passzív napló, SOC cache és olvasási/írási engedély törlődik. A változatlan, működő profil nem törli a jóváhagyást. A profil megmarad újraindítás után. A korábbi (v2–v4) NVS rekordból a beállítások migrálódnak, a régi üzembehelyezési engedély nem.
- `/api/status`: `uart_baud`, `uart_stop`, `uart_format`, `uart_ready`, a korábbi `probe_passed` és passzív naplómezők. Az UART inicializálási hiba tiltja az adatkéréseket. A változtatás függő/zárolt SOC művelet vagy OTA alatt tiltott.
- PC-s szimuláció: a logger és a COM port azonos formátumú legyen. Elsőként 115200 8N1 (`--baud 115200 --stop 1`), majd 9600 8N1 (`--baud 9600 --stop 1`). A PC/driver esetleg nem támogatja a 8 adatbit + 1,5 stopbit kombinációt; ilyenkor ne erőltesd, a két 8N1 asztali próba továbbra is használható. Ezek szintetikus válaszok, nem igazolják az inverteres profilt.
- Inverteren csak ellenőrzött villamos feltételek és USB felismerés után, először a 115200 / 8N1.5 profillal, kézzel indított két FC03 olvasás. Ha nincs válasz, az USB állapot és a passzív napló alapján döntünk a következő profilról, nem automatikus baudrate pásztázással. ID145 esetén visszaállítás a gyári loggerre.
- Régi firmware-re manuális visszatéréskor a kibővített NVS rekord nem olvasható a korábbi kiadásban; újrakonfigurálás / mentett konfiguráció helyreállítása szükséges lehet. Ne downgrade-elj éles inverteren.


## Helyi OTA

- Web: válaszd ki a saját megbízható `firmware.bin` fájlt és add meg a kiadásból ellenőrzött SHA-256 értéket. Windows: `Get-FileHash .\firmware.bin -Algorithm SHA256`. A készülék az inaktív app partícióra ír, a teljes méret és SHA-256, valamint az ESP image ellenőrzése után jelöli ki az új boot partíciót. A feltöltéshez admin token kell. Nincs általános automatikus visszagörgetési garancia, az USB szerviz útvonalát őrizd meg.
- Azonnali és automatikus frissítéshez állíts be **azonos /24 LAN-on** egy HTTP szervert (IPv4 és port), külön 64 kisbetűs hex HMAC kulcsot, valamint az éjféli automatikához helyi NTP-szervert (IPv4). A kód nem fér hozzá a GitHubhoz. A Budapest időzóna szerint 00:00–00:59 között naponta egyszer ellenőriz (érvényes helyi idő, hálózat, nincs függő/zárolt SOC). Ha újabb hitelesített build van, letölti és telepíti.
- A helyi frissítési kiszolgáló könyvtárának előállítása: a `FW_BUILD` értékkel azonos számot add meg (v0.4.6-dev: 406). Állítsd be a `ZSDI_OTA_KEY` környezeti változót a készüléken megadott kulcsra. `python tools/publish_update.py firmware.bin ota --build 406`; majd például `python -m http.server 8080 --bind 192.168.2.20 --directory ota` (a saját kiszolgáló LAN-IP-jével). A manifest HMAC-SHA256-tal védi a buildszámot, méretet és bináris hash-t. A kulcsot ne tedd repóba. A fájlos OTA kézzel hitelesített hash-t használ; nincs digitális gyártói aláírás / secure boot. Csak általad tesztelt binárist publikálj. Nincs redirect és nincs automatikus downgrade. A manuális telepítésnél a kompatibilitás és verzió a felhasználó felelőssége.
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

A ház még a korábbi hardverelrendezés prototípusa; a CH343P modul és kábel pontos fizikai mérete alapján át kell tervezni. Nem IP-minősített. Három hollandi méret; test, nyak és a kétanyagú előlap ugyanazon a tálcán. A 0,8 mm-es ablak az előlap kétanyagú résztesteként, a helyén nyomtatandó. A panelekhez bepattintható tartófülek; a záróhéjak négy csavarral szerelhetők, tömítőcsatornával. Azonos anyagcsaládú (pl. opaque PETG + clear PETG) filamentet használj. Az optikai tisztaság és vízzárás nem igazolt. A korábbi külön ablakos 3MF a repóban marad.

## Fejlesztői teszt
```sh
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -Iinclude tests/native.cpp -o /tmp/native
/tmp/native
python tools/ch343_probe.py self-test
pio run -e xiao_esp32s3
pio run -e hestore_n16r8
```
A CI minden push/PR esetén ellenőrzi a kódot. A kiadási Action a main ágon az include/version.h módosításakor vagy kézi indítással fordít, natív teszteket futtat, csomagol és új verziószám esetén GitHub Release-t publikál. A már meglévő release-t nem írja felül. Lásd [tesztjegyzék](docs/verification.md).

### Letölthető kiadások

Mindkét profilhoz külön binárist és first-flash csomagot készít a CI. A v0.4.2-dev OTA a profiljelölést is ellenőrzi; az N16R8 automatikus frissítési útvonala /n16r8. Lásd a fenti N16R8 útmutatót. A [Releases](https://github.com/ZoleeBB/ZoleeSofarDataInterface/releases) oldalon a verzióhoz tartozó -ota.bin (webes frissítéshez), -first-flash.zip (első telepítéshez bootloader, partíciók, boot_app0, firmware, FLASH.txt útmutató, CH343P PC-s szimulátor), SHA256SUMS.txt és build-info.txt található. A -dev verziók előzetes kiadások. Első telepítéskor az inverter legyen leválasztva, a XIAO USB-C-n kapjon tápot, és szükség esetén BOOT+RESET segítségével lépj ROM letöltési módba. A fájlos OTA-hoz csak a -ota.bin használható. A kiadási folyamat internetet használ a GitHub runneren; a logger nem csatlakozik a GitHubhoz, helyi OTA marad.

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


