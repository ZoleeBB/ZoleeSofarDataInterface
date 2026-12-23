# N16R8 – igazolt kommunikáció és kiadási ellenőrzés

## USB interoperabilitás

A gyári LSW3 logger PC-n USB-Enhanced-SERIAL CH343 néven, VID/PID 1A86:55D3 azonosítóval jelent meg. A végleges N16R8 integrált CH343P-je ugyanezt a VID/PID-t adta. Az inverterrel közvetlenül a CH343P USB-C porton működik; a natív USB szervizport nem használatos az inverter felé.

A gyári logger mért USB-leírói: USB 1.1 Full-Speed, bcdDevice 0x8445, device class 02/00/00, EP0 8 bájt, iProduct „USB Single Serial”, két interfész (CDC ACM 02/02/01 + CDC Data 0A/00/00), 0x83 interrupt IN 16 bájt, 0x02 bulk OUT és 0x82 bulk IN 64 bájt. A deklarált bMaxPower=0x45 (138 mA), nem tényleges fogyasztásmérés. Az egyedi sorozatszámok nem publikáltak.

Windows USBPcap felvétel: 68 csomag, 74,33 s, 3273 bájt; Windows driver 0x5F chipverzió-, 0xA1 UART-paraméter- és 0xA4 modemvezérlő kérések ([WCH driver](https://github.com/WCHSoftGroup/ch343ser_linux/blob/main/driver/ch343.c)). PC-n 9600 / 8N1 mellett CRC-helyes RTU kérés volt látható. Az egybájtos E0/F0/C8/E9/E8 adatok nem bizonyított kézfogási elemek. A Windows USB-forgalom nem az inverter USB vezérlőkéréseinek felvétele. A működő N16R8 konfigurációban nincs szükség egyedi azonosítók másolására, EEPROM-átírásra vagy külön alkalmazásszintű handshake-re.

### Az inverterben használt UART profil

A helyi, statikus vizsgálat alapja a telepített ESHV_ARM.bin (467968 bájt, SHA-256 `71a34724dd18dc0f6175c824ac4dd7a92b3d550404abec79e0d3a77eaf9f2bc9`). Az eredeti firmware-t nem módosítottuk és nem publikáljuk.

- A CDC felismerés a 02/02 ACM és 0A/00/00 data interfészeket vizsgálja (0x37EA8 rutin, 0x8000 képbázis).
- A PID 0x55D3-at kezelő inicializálási mód (0x37F54–0x37F90) 115200 baud, bCharFormat=1, bParityType=0, bDataBits=8 line codingot állít be (0x38666–0x38784). A CDC szerint 8N1.5. Az éles 115200/8N1.5 kommunikáció ezt visszaigazolta.
- Ez nem teljes USB whitelist-vizsgálat; az ESP32 UART nem látja az inverter USB enumerációs csomagjait.

## 2026-12-18 – éles HYD 10KTL-3PH + BTS5K eredmények

| Funkció | Eredmény |
|---|---|
| N16R8 USB felismerés | Inverter Wi-Fi ikon megjelent, működő kommunikáció |
| FC03 0x0440, 29 regiszter | `01 03 04 40 00 1D 85 27`, CRC OK, 116 ms |
| FC03 0x1044, 19 regiszter | `01 03 10 44 00 13 40 D2`, CRC OK, 120 ms |
| Folyamatos olvasás | 262 s alatt 26 OK, hibák 0 |
| TCP FC03 0x104D | `00 01 00 00 00 05 01 03 02 00 32` (DOD 50) |
| Kézi minimum SOC 50 → 55 | FC16 CRC OK, kétszer ellenőrzött blokk, inverter kijelzőjén visszaigazolva |
| NTP és Wi-Fi | Szinkronizálva, RSSI –58 dBm, rádiós konfiguráció OK, 0 kiesés |

SOC írás (20:10:42 +0100):

```text
TX 01 10 10 44 00 13 26 00 00 00 01 00 0B 13 88 00 00 00 00 01 A4 0D AC 0D AC 00 2D 00 5A 01 2C 11 94 00 00 00 05 00 01 00 02 00 03 00 20 E0 E5
RX 01 10 10 44 00 13 C5 11
before   [0,1,11,5000,0,0,420,3500,3500,50,90,300,4500,0,5,0,2,3,32]
expected [0,1,11,5000,0,0,420,3500,3500,45,90,300,4500,0,5,0,2,3,32]
result=verified, last_applied=true, pending=false, locked=false
```

DOD 0x104D: 50 → 45; minimum SOC = 100−DOD, tehát 55%. EOD 0x104E = 90, az átmeneti control 0x1053 visszaállt 0-ra, minden más regiszter változatlan. Az N16R8 üzembe helyezése olvasásra és SOC-írásra sikeres.

## Kiadási ellenőrzés v1.0.0

A natív tesztek az RTU keretezést, CRC-t, FC03/04/06/16 méret- és címtartományt, az akku-írási állapotgépet (ismételt cél, hiányzó nyugta, hibás válasz, időtúllépés, változott konfiguráció, NVS journal/recovery), NVS migrációt, RTC dátumellenőrzést és órakeretet, LED és OTA profiljelölést vizsgálják. A JavaScript próbák az újraindítás ellenőrzését, az OTA és az IP-váltás viselkedését szimulálják. A CI a tényleges N16R8 fordítást ellenőrzi.

Éles v1.0.0 ellenőrzés (2026-12-18): webes OTA után működő adatolvasás; az inverter kézi óraszinkronjának eredménye „Sikeresen ellenőrizve”, a visszaolvasott idő eltérése 2 s. A napi automatikus óraszinkron időzítése és a nyers írás külön ellenőrzendő.

Éles v1.0.1 ellenőrzés (2026-12-18): beállítások migrációja és új hálózati paraméterek mentése sikeres. A közvetlen GitHub HTTPS verzióellenőrzés azonos stabil verzióval „Nincs újabb verzió” eredményt adott. A Loxone a NAS helyett közvetlenül a logger 8095-ös HTTP API-ján küldött min. SOC értékeket: 21:12:59-kor 15%, 21:13:59-kor 50%, mindkettő verified. 44 sikeres tranzakció, 0 hiba, pending=false, locked=false, fresh=true. Az átálláskori HTTP 409 oka a konkrét választest hiányában nem bizonyított, a két írás sikeres. A következő kiadás közvetlen letöltése ellenőrizendő.

Kiadás utáni, még elvégzendő **fizikai** ellenőrzés:
- Minimum SOC 55 → unchanged.
- Engedélyezett Modbus kliensről ismert, dokumentált írható, nem védelmi regiszter FC06/FC16 művelete és visszaolvasása. Nem engedélyezett kliens írása elutasítandó.
- Napi automatikus óraszinkron megfigyelése 04:15-kor.
- v1.0.2 közvetlen GitHub OTA letöltés, telepítés, újraindítás, aktuális verzió és konfiguráció megmaradásának ellenőrzése. A webes LED-jelmagyarázat ellenőrzése a panel valós jelzéseivel.
- OLED bekötés, fényerő és 180° forgatás; hosszú távú Wi-Fi/Modbus stabilitás.

A táblázat éles eredményei az adott inverterre és panelre vonatkoznak; új firmware-funkciók szimulációja nem helyettesíti a fizikai ellenőrzést.

## v1.0.6 – OLED hibatűrés és resetdiagnosztika
A natív teszt ellenőrzi a késleltetett indulást (a millis() átfordulásakor is), a sikeres inicializálás és az első teljes képkocka sorrendjét, a 0/180° és a 90/270° pixelcímzést, a hiányzó OLED, buszindítás, címzés, adatküldés és bekapcsolás hibájának kezelését, az 5 másodperces újrapróbálkozást és helyreállítást. Egy főciklusban legfeljebb egy I2C csomagot küld a meghajtó. A webes teszt a reset- és OLED státuszcímkéket is ellenőrzi.

Fizikai ellenőrzés szükséges: legalább tíz hidegindítás az inverter USB-jéről, OLED nélkül és OLED-del, stabil 3V3 ellenőrzése; kijelző összes lapja, fényerő, forgatás; OLED kommunikációs hiba után helyreállítás, miközben az inverterolvasás és a Modbus TCP elérhető. A reset oka az Áttekintés és napló segítségével ellenőrizhető. A 2,9 V-os tápfeszültségesést szoftveres teszt nem minősíti megoldottnak.

## v1.0.7 – OLED ki/be kapcsolás
Natív teszt: V8 beállításmigráció, engedélyező mező validálása, tiltott állapotban 0 I2C tranzakció és 0 újrapróbálkozás, megszakított retry, webes jelölőnégyzet és explicit 0/1 küldése. Fizikai próba: OLED kikapcsolása, mentés/újraindítás, hibaszámláló 0; új OLED csatlakoztatása áramtalanítva, visszaengedélyezés.
