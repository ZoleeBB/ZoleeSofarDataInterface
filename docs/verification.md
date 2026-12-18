> Historikus 0.4.x fejlesztési és üzembehelyezési napló. A sikeres 2026-12-18-i olvasás/SOC írás után a v1.0.0 aktuális használata a [README](../README.md) és [N16R8](n16r8.md) szerint történik.

# Ellenőrzési jegyzék – v0.1.0-dev

## Helyi ellenőrzések
- Natív C++17: Modbus CRC ismert minta, MBAP tranzakció, tiltott funkciók, hibás unit, hossz/érték, CRC-hiba.
- SOC: változatlan eredmény, 19-regiszteres célblokk, rossz ID/tartomány, sikertelen előolvasás, két eltérő előolvasás, mentési hiba, ACK, elveszett ACK, hibás ACK és csak olvasásos review, nem alkalmazott írás, ismételt írás tiltása, reboot tartós függő állapottal, idegen regiszter változás, lezárási hiba.
- 3D: OpenSCAD render; minden mesh élei pontosan 2 orientált felülethez tartoznak, egy összefüggő test, pozitív térfogat; 3MF ZIP/XML érvényes, 5 tálca, minden darab a 256×256 tálcán belül.
- Firmware-dependenciák: a helyi PlatformIO telepítés PyPI letöltési timeoutba ütközött. GitHub Actions konfigurálva, az ESP32 build státuszát a repó Actions felületén kell ellenőrizni. Fizikai teszt NEM történt.

## Kötelező asztali és helyszíni validáció
1. PC-ről táplált XIAO, OLED és Wi-Fi, AP nincs, LAN-only, WAN tiltás ellenőrzés routeren; újracsatlakozás, hibás Wi-Fi beállítás; három kliens, fragmentált/pipelined MBAP, hibás keret, RTU timeout; logikai szimulátorral.
2. USB/WiFi port pontos villamos azonosítása és tápbudget, hardvercsatlakozó ellenőrzése. A forgalmat és a jelszinteket a csatlakozó funkciójának igazolása nélkül nem szabad találgatni.
3. Inverter csak olvasás; több kliens és meglévő Loxone RS485 kapcsolat együtt; UID, címzés, firmware-verzió és teljes 19 regiszteres blokk. Biztonságos leválasztási és visszaállási terv.
4. SOC írás engedélyezése külön döntés, első szándékos írás a helyi kijelző előtt, két teljes visszaolvasás; megszakadt kommunikáció és áramkimaradás szimulált tesztje NEM üzemelő inverteren. A régi Synology folyamatot állítsd le az új írás engedélyezése előtt.
5. Nyak, gallér, panel és üveg száraz próba; a ház tömítési/UV/hőtesztje elektronika nélkül, utána teljes készülék hő- és tápterhelés. A 3MF-et Bambu Studio-ban nyisd meg, ellenőrizd a tálcaszámot és a szeletelt pályát.

## v0.2 tesztjelölt
- Vizsgálandó fizikai eszközön: AP első indítás és csak egy kliens, jelszóhiba, sikeres csatlakozás, megszűnő AP, áramkimaradás, későbbi router-kieséskor nincs AP, admin és Modbus engedélylista.
- OTA: jó és hibás hash, lejárt/hamis HMAC, régebbi verzió, túlméretes kép, megszakadt feltöltés, Wi-Fi kiesés, más alhálózati forrás tiltása, éjfél egyszer/időzóna, függő SOC blokkolja az OTA-t. USB helyreállítás; nincs automatikus rollback garancia.
- Kétanyagú tálca: ellenőrizd a csoportosított két rész extruderét, fúvókatisztítást, szeletelő előnézetet és ablak minőségét. A geometriai mesh teszt nem tapadási vagy vízzárási teszt.

## 2026-12-14 USB vizsgálat
- Gyári LSW3 Windows enumeráció: USB-Enhanced-SERIAL CH343, VID 1A86/PID 55D3, COM4.
- 9600 8N1 passzív logger-forgalom: `01 03 04 40 00 1D 85 27` és `01 03 10 44 00 13 40 D2` – CRC mindkettőn helyes; egység 1, FC03. Az inverter nem volt csatlakoztatva, így az inverter válaszait nem teszteltük. Az egybájtos sorok nem igazoltak.
- Natív USB CDC adatút elkészült a v0.3.0-dev-ben. PC-s inverter-szimulátor és tényleges inverter USB host kompatibilitásteszt még hátravan. A MAX3232-es terv ennél az inverternél elavult.

## v0.3.0-dev
- Natív tesztek: két rögzített kérés pontos CRC-je, USB-n fragmentált 255 bájtos válasz, többletbájt, hibás egység/funkció/bájtszám/CRC, Modbus kivétel. Írás fordításkor tiltva.
- Fizikai próbán vizsgálandó: USB enumeráció, DTR, ismert két kérés, érvényes válasz, leválás és újracsatlakozás, timeout, Wi-Fi/Modbus TCP híd. Az USB válasz hosszából állapítjuk meg a keret végét, nem UART 6 ms rés alapján.
- Kiadási Action összeállítja a factory első telepítő ZIP-et és az OTA binárist, SHA-256 ellenőrzőösszegekkel. Kész release nem bizonyít hardverkompatibilitást.

## 2026-12-14 – D1 mini fizikai PC-s asztali próba

- Kiadás: `d1-test-v0.1.0`, ESP8266EX D1 mini v3.0.0, CH340 USB–UART, 9600 8N1. A Windows CH340 3.9.2024.9 meghajtóval a port megnyitása hibás volt; driverkezelés után az esptool chip_id és a firmware-telepítés sikeres. A tényleges működő driver verzióját nem dokumentáltuk.
- Sikeres Wi-Fi beállítás és a webes próba engedélyezése után a PC-s szimulátor mindkét korábban a gyári loggeren rögzített kérést bájtpontosan fogadta: `01 03 04 40 00 1D 85 27`, `01 03 10 44 00 13 40 D2`.
- A felhasználó által bemutatott `bench.py tcp` futás eredménye: `0x0440: OK, 29 registers`, `0x1044: OK, 19 registers`, `Modbus TCP -> UART -> PC simulator -> TCP: OK`. A 13031/TCP két végpont közötti kérés/válasz, a szintetikus regiszterértékek és az RTU CRC ellenőrzése sikeres fizikai D1 mini panellel.
- A próba nem igazolja a XIAO ESP32-S3 natív CDC kompatibilitását vagy a SOFAR inverter válaszait, és nem tesztelt SOC írást. Az inverter nem volt a D1 minihez csatlakoztatva. Következő: a XIAO PC-s szimulációja, majd biztonságos, kizárólag olvasási inverterpróba.

## 2026-12-14 – D1 mini inverter USB host próba

- Kiadás: `d1-test-v0.2.0`, a két pontosan ismert FC03 olvasást kézzel végrehajtó build; TCP átjáró/automatikus polling/Modbus írás kikapcsolva. A felhasználó a D1 mini CH340C USB-portját közvetlenül az inverter adatgyűjtő USB portjára csatlakoztatta. PC leválasztva. A D1 webfelülete elérhető maradt; 89 s és 131 s uptime, RSSI -49/-51 dBm. Ez a működés tényét igazolja, nem a tápbiztonságot vagy a megengedett terhelést.
- Az inverter kijelzőjén a gyári loggerrel megjelenő USB ikon a D1-nél nem jelent meg.
- Egyetlen kézi teszt, két kérés, mindkettőnél sent=true (ESP8266 UART TX, **nem** USB host fogadásigazolás). `01 03 04 40 00 1D 85 27`: No reply, RX üres, timeout 3051 ms. `01 03 10 44 00 13 40 D2`: No reply, RX üres, timeout 3048 ms. Sikeres olvasás: 0, hiba: 2, eldobott RX-bájt: 0, armed=false. CRC-hibás vagy Modbus kivétel válasz sem volt.
- Következtetés: a CH340C-vel az adott inverteren nem igazolt a kapcsolat. A hiányzó ikon és teljes RX-csend erős USB host/illesztőprogram-kompatibilitási gyanú, de host enumeráció nem mérhető a D1-ről, így pontos ok nem bizonyított. Nem szükséges további ismételt Modbus teszt ugyanebben a felállásban. Helyezzük vissza a gyári loggert a gyártói eljárással. Következő: a XIAO saját natív CDC interfésze PC-n, majd csak jóváhagyott villamos feltételek mellett ugyanaz a két olvasás; ha a natív CDC-t is elutasítja a host, mérlegeljük az eredeti chipcsaládnak megfelelő, valódi CH343 USB–UART illesztőt 3,3 V logikai oldallal.

### Helyreállítás és ID145

- A D1 mini próba alatt a felhasználó **ID145 USBFault** hibát észlelt. A SOFAR HYD 5–20KTL-3PH kézikönyve ezt USB hibaként azonosítja (gyári dokumentum: https://downloads.sofarsolar.eu/wp-content/uploads/sofar/Manuals/EN/_Achive/HYD%205-20KTL-3PH_User%20Manual_2023-11-03_V10.0_en-EU.pdf#page=110).
- A gyári LSW3 visszahelyezése után az ID145 eltűnt, a Wi-Fi ikon újra megjelent, a logger működik (felhasználói visszaigazolás). Ez a teljes helyreállás megfigyelése, nem fizikai USB diagnózis. A CH340C próbát nem ismételjük meg.
- A felhasználó megrendelte a HESTORE CH343P-TYPE-C modult (100.478.53). A következő USB host próba előtt PC-n összevetjük a gyári LSW3 1A86:55D3 azonosítóját és a CH343P tényleges VID/PID/class értékeit, valamint a modul UART 3,3 V logikai szintjét és tápellátását. A XIAO natív CDC marad PC-n tesztelhető; az ID145 miatt további helyszíni próba csak alapos előzetes kompatibilitási és villamos ellenőrzés után javasolt.

## v0.4.0-dev – CH343P + UART1

- A gyári logger USB chipcsaládjához közelebb álló külső CH343P modul, 9600 8N1 hardveres UART1 D0/GPIO1 TX és D1/GPIO2 RX. A XIAO USB-C szervizport elkülönül. A CH343P USB host állapota a két UART vezetéken nem megfigyelhető.
- Első próba: csak kézzel, hitelesített POST; két rögzített FC03 kérés, egyszer-egyszer, 4 s szünet. A teljes CRC-ellenőrzött válasz és külön beüzemelési jóváhagyás szükséges az általános olvasáshoz. A korábbi engedély migrációkor törlődik. Minden írás fordításkor tiltott.
- Natív link-policy tesztek és PC-s szintetikus válasz teszt; a XIAO fordítást a CI ellenőrzi. A szimulátor nem az inverter; az EEPROM, VID/PID, leírók, 3,3 V VIO, tápáram, valós USB host/Modbus válaszok és a kész CH343P modul mechanikai illeszkedése még nem validált.
- USBPcap felvétel a gyári logger és az új CH343P PC-s csatlakozásáról az összehasonlításhoz. Az inverter-specifikus vezérlőkérésekhez külön buszanalizátor kell.

## 2026-12-14 – Gyári LSW3 USB leíró és Windows USBPcap mérés

- USB Device Tree Viewer: VID/PID 1A86:55D3, bcdUSB 0x0110 Full-Speed (12 Mbit/s), bcdDevice 0x8445, eszközosztály 02/00/00, EP0 8 bájt, iManufacturer=0, iProduct=2 ("USB Single Serial"), iSerialNumber=3 (egyedi érték nincs publikálva). Egy konfiguráció, 67 bájt, 2 interfész: CDC ACM 02/02/01 + CDC Data 0A/00/00. EP 0x83 interrupt IN 16 bájt, 1 ms; EP 0x02 bulk OUT és 0x82 bulk IN, 64 bájt. Bus-powered, bMaxPower=0x45 (138 mA deklarált, **nem mért** fogyasztás).
- Első USBPcap felvétel: 16 csomag; a második, már csatlakozott eszközre szűrt kísérlet üres. A teljes megismételt felvétel (új csatlakozó eszköz + 9600 8N1 passzív COM olvasás): 68 csomag, 74,33 s, 3273 bájt, érvényes PCAP linktype 249; minden csomag a logger eszközcímén vagy a címkiosztás előtti 255 címen.
- Windows WCH driver: vendor control IN `c0 5f 00 00 00 00 07 00` → `45 08` kétszer. Vendor OUT `40 a1 9c c3 02 d9 00 00`, a COM beállítása során `40 a1 9c c3 02 b2 00 00`; `40 a4 ff 00 00 00 00 00`, továbbá DF és 9F wValue alacsony bájt. A [WCH driver](https://github.com/WCHSoftGroup/ch343ser_linux/blob/main/driver/ch343.c) és [definíciói](https://github.com/WCHSoftGroup/ch343ser_linux/blob/main/driver/ch343.h) alapján 0x5F chipverzió/típus, 0xA1 soros paraméterezés, 0xA4 modemvezérlés. A 0x83 interrupt IN státuszüzenet: `08 ff ff 97 00 80 0f` (háromszor); részletes bitek jelentése nem igazolt.
- A 0x82 bulk IN végponton négyszer a `01 03 04 40 00 1D 85 27` RTU olvasási kérés (egyszer két USB csomagra bontva), páronként kb. 4 s különbséggel; további egybájtos E0/F0/F0/C8, jelentésük nem igazolt. Nincs bulk OUT alkalmazásadat a rögzítésben. A PC a logger USB hostja volt, az inverter nem csatlakozott; inverteres enumeráció/handshake nem bizonyított. Az új CH343P összehasonlítása után döntünk; nem módosítjuk a gyári EEPROM-ot, nem szükséges firmware változtatás a mostani PC-s eredmény alapján.

## 2026-12-14 – Inverter USB host statikus elemzése

### Vizsgálati alap

A felhasználó által telepített `ESHV_ARM.bin` (467968 bájt, SHA-256 `71a34724dd18dc0f6175c824ac4dd7a92b3d550404abec79e0d3a77eaf9f2bc9`) olvasható Cortex-M Thumb gépi kód. A virtuális címek a 0x8000 képbázissal értendők; LLVM Thumb disassemblerrel ellenőrizve. Csak helyi, statikus vizsgálat történt, az eredeti gyári firmware-ek módosítása vagy telepítése nélkül. A gyári binárisokat, visszafejtett programkódot és egyedi eszközazonosítókat nem publikáljuk; az alábbiak saját interoperabilitási megfigyeléseink.

### USB eszközfelismerés

- A firmware-ben tömegtároló (MSC) és CDC soros USB interfész kezelése is megtalálható, valamint az USBFault hibaszöveg.
- A 0x37EA8 felismerési rutin interfész-leírók 5/6. bájtját összehasonlítja 02/02-vel (CDC kommunikáció/ACM), külön 5/6/7. bájtját 0A/00/00-val (CDC Data); mindkét interfészt megköveteli. A kommunikációs interfész protokollbájtját ez a rutin nem ellenőrzi. Ez megfelel a gyári logger PC-n látott leíróinak.
- A 0x38C2C lekérdező rutin 10-es választója a device descriptor 10–11. bájtjából képezi a PID-et (a 11-es választó a 8–9. bájtból a VID-et). A 0x37F54–0x37F90 rész explicit PID 0x1410 és 0x55D3 összehasonlítást végez; 0x1410 másik inicializálási módot választ, 0x55D3 ugyanazt az 1-es módot, mint az egyéb PID-ek az itt vizsgált CDC útvonalon. Ez **nem** kizárólagos VID/PID engedélylista. Más kódrészekből további feltétel nem zárható ki. A CH340C sikertelenségére erős magyarázat a szokásos vendor-specific interfész és a CDC interfészpár hiánya (a D1 konkrét leíróját nem rögzítettük).

### CDC soros inicializálás

- A 0x38666–0x38784 inicializálás a 0x55D3-hoz is kiválasztott 1-es útvonalon hétbájtos line coding adatot állít be: 115200 baud, bCharFormat=1, bParityType=0, bDataBits=8; 0x382FC–0x38318 a 0x21/0x20 SET_LINE_CODING kérést készíti elő. A CDC szabvány szerinti értelmezés 8N1.5; a tényleges CH343 UART stop bit és baud viselkedését még mérni kell. Az eltérő (2-es) mód gyártóspecifikus vezérlést használ. Ez statikusan azonosított inicializálás, nem élő inverteres USBPcap vagy logikai analizátoros mérés.
- A PC-re csatlakoztatott gyári loggerből 9600 8N1 mellett CRC-helyes RTU kérések jöttek, ez más host/beállítás. A CH343 adatlapja opcionális automatikus baudrate-illesztést is leír 115200-ig, de a gyári logger és a vásárolt modul aktuális beállítása ismeretlen. Forrás: [CH343 adatlap](https://www.wch-ic.com/downloads/CH343DS1_PDF.html) és a [CDC line coding mezők](https://ww1.microchip.com/downloads/en/AppNotes/01164a.pdf). Nem feltételezhető automatikusan, hogy a kész inverter–CH343P–XIAO UART kapcsolat 9600-as lesz.

### Egybájtos adatok és a kézfogás kérdése

A bulk IN egybájtos E0/F0/C8/E9/E8 sorozat kézfogásként **nem igazolt**. A PC-s naplóban az inverter nem volt jelen, nincs ismert host válasz. Lehetséges eltérő baudrate-et próbáló logger vagy más protokoll; a pontos jelentés ismeretlen. Nem küldünk az inverternek találomra ilyen bájtokat. A Windows WCH driver vezérlőkéréseit sem azonosítjuk az inverter saját hostkéréseivel.

### Következő validációs terv

1. A megérkező CH343P USB-leíróinak összehasonlítása PC-n a gyári loggerrel.
2. 3,3 V VIO és táplálás ellenőrzése; PC-s szimuláció 9600 és 115200 mellett.
3. Firmware-ben kézzel választható UART profil (115200, 8N1.5 / igazolt modulformátum, és 9600, 8N1) és passzív diagnosztika.
4. Az inverteren ellenőrzött csatlakozás, ikon/ID145 megfigyelése, kizárólag a két korábban igazolt FC03 olvasás. Nincs automatikus próbasorozat, ismeretlen handshake vagy regiszterírás. Hibánál visszaállás a gyári loggerre.
5. Csak érvényes, CRC-ellenőrzött válasz és sikeres helyszíni próba után lehet a megfelelő profilt véglegesíteni.

A firmware működési paramétereit ebben a dokumentációs változtatásban nem módosítottuk. A részletes saját vizsgálati megfigyelések repóban való mentését a felhasználó külön engedélyezte.


## v0.4.1-dev – Választható UART1 profil

- Kezdő profil 115200 / 8N1.5 a statikus USB host vizsgálat alapján; 4800–115200 megadott baudrate-ek, 8N1/8N1.5/8N2 választható. Az ESP-IDF UART stopbit beállítása és visszaolvasása, baudrate visszaolvasás (±2%) ellenőrzött a kódban; sikertelen indulásnál nincs olvasás. Ez nem igazolja a CH343P fizikai UART formátumát.
- Hitelesített külön POST /api/uart/profile; profilváltás előtti adatkérés tiltás, TCP kapcsolatok megszakítása, NVS mentés és visszaolvasás, UART újrainicializálás újraindítás nélkül. Próba, cache, passzív napló és régi üzembehelyezési engedély törlése. Új profil után legalább 5 s stabilizálódás + kézi kétkéréses próba; nincs automatikus keresés vagy írás. Változatlan működő profil megőrzi az engedélyt; hiba esetén tiltott UART és kézi újrapróbálás.
- Régi v2/v3/v4 NVS rekord migrációja új rekordba (legacy méret 336 bájt); hálózat és admin token megmarad, jóváhagyás törlődik. Natív C++17 tesztek: megengedett baud/stop párok, érvénytelen értékek, profilváltási engedély-visszavonás, régi magic értékek és migráció. A Modbus/SOC regressziós tesztek és PC-s szintetikus keretek tesztjei sikeresek; a webes JS szintaktikai ellenőrzése sikeres.
- Fizikai validáció hátravan: PC-s 115200 8N1 és 9600 8N1 próba, visszaváltás és áramtalanítás utáni mentett profil, újrapróbálás nélküli TCP tiltás, hibás NVS mentés, UART konfiguráció visszaolvasása, majd inverter USB ikon/ID145 és érvényes válasz. 8N1.5 PC driver támogatás külön ellenőrzendő. Nem módosítjuk a gyári logger vagy a CH343 EEPROM beállításait. Minden inverterírás továbbra is fordításkor tiltott.
