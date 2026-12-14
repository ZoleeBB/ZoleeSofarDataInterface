# Gyári Sofar/Solarman logger USB-vizsgálata Windows alatt

**Cél:** a gyári LSW3 USB azonosítóinak, interfészeinek és induláskori PC-s USB-forgalmának rögzítése, majd összehasonlítása a CH343P modullal. A gyári eszközön csak olvasunk, sem firmware-t, sem EEPROM-ot, sem konfigurációt nem módosítunk.

Korábbi megfigyelés: USB-Enhanced-SERIAL CH343 (COM4), VID 1A86, PID 55D3; soros forgalom 9600 8N1. A D1 mini CH340C az inverteren ID145 USBFault hibát okozott; a gyári logger visszahelyezése helyreállította a működést.

## 0. Előkészület

- Az inverterből a loggert csak a gyártó csatlakoztatási/leválasztási előírása szerint távolítsd el. Ne nyisd fel az invertert. Ez a vizsgálat kizárólag PC-hez csatlakoztatott eszközön fut.
- A gyári logger és az új CH343P ne legyen egyszerre bedugva. Az új modult először önállóan, XIAO és inverter nélkül vizsgáljuk.
- A mentéshez PowerShellben hozz létre mappát:

```powershell
New-Item -ItemType Directory -Force C:\tmp\sofar-usb
Set-Location C:\tmp\sofar-usb
```

- A soros portot használó programokat (korábbi sofar.ps1, Python, terminál, flasher) állítsd le.
- USB-forgalomban más USB eszközök (billentyűzet, tároló) adatai is előfordulhatnak. Lehetőleg külön root hubon rögzíts; felvétel közben ne használj más USB-eszközöket, ne gépelj jelszót. Megosztás előtt csak a vizsgált eszköz csomagjait exportáld, és az egyéb érzékeny adatokat távolítsd el.

## 1. Gyors USB azonosító ellenőrzés – nincs külön program

A gyári loggert dugd be a PC-be, várd meg az Eszközkezelőben a COM portot. A PowerShellben:

```powershell
Get-PnpDevice -PresentOnly -Class Ports |
    Format-List Status, FriendlyName, InstanceId |
    Out-File -Encoding utf8 .\gyari-ports.txt

Get-Content .\gyari-ports.txt
```

Az InstanceId-ben keresd a VID_1A86&PID_55D3 eszközt. Ha csak egy találat van:

```powershell
$dev = Get-PnpDevice -PresentOnly -Class Ports |
    Where-Object { $_.InstanceId -like 'USB\VID_1A86&PID_55D3*' }

$dev | Format-List Status, FriendlyName, InstanceId

$dev | ForEach-Object {
    Get-PnpDeviceProperty -InstanceId $_.InstanceId -KeyName DEVPKEY_Device_HardwareIds
} | Format-List | Out-File -Encoding utf8 .\gyari-hardwareids.txt
```

Ha a VID/PID eltérne, ne módosíts semmit; a teljes portlistában nézzük meg, melyik a logger. A COM sorszám és az USB serial number két külön dolog.

## 2. USB leírók kiolvasása – USB Device Tree Viewer

Ez a legegyszerűbb mód az eszköz jellemzőinek rögzítésére, Wireshark nélkül is.

1. Letöltés: [USB Device Tree Viewer – Uwe Sieber](https://www.uwe-sieber.de/usbtreeview_e.html). Válaszd a Windows x64 verziót, csomagold ki, indítsd el az UsbTreeView.exe-t.
2. A gyári logger PC-n csatlakoztatva legyen. A bal oldali USB-fában keresd a CH343-at / 1A86:55D3 eszközt. Ha nem találod, figyeld, melyik ág változik a logger ki- és bedugásakor.
3. Kattints a konkrét eszközre, **ne az egész USB hubra**. A jobb oldali szöveges részben láthatók a leírók.
4. A jobb oldali szöveget jelöld ki és másold Jegyzettömbbe (vagy a program kijelölt eszközhöz tartozó riportmentési lehetőségét használd). Mentsd `gyari-usb-descriptors.txt` néven.
5. Ellenőrizd, hogy legalább Device Descriptor, Configuration Descriptor, Interface Descriptor és Endpoint Descriptor blokk szerepel a riportban.

### Mit hasonlítunk majd össze?

| Mező | Jelentés |
|---|---|
| idVendor / idProduct | gyártó- és termékazonosító (gyári: 1A86:55D3) |
| bcdUSB / bcdDevice | USB specifikáció / eszközverzió |
| bDeviceClass / SubClass / Protocol | eszközosztály |
| iManufacturer / iProduct | gyártó és terméknév szövege |
| iSerialNumber | USB sorozatszám (nem COM sorszám) |
| bNumConfigurations / bNumInterfaces | konfigurációk és interfészek száma |
| bInterfaceClass / SubClass / Protocol | interfészosztályok |
| bEndpointAddress / bmAttributes / wMaxPacketSize / bInterval | végpontok és átviteltípus |
| bMaxPower / bmAttributes | deklarált áramigény és tápkonfiguráció, nem tényleges fogyasztás |

**Nem kell minden értéknek egyeznie azonnal.** A cél az eltérések megértése. A CH343P-n több USB-paraméter konfigurálható, de eltérő chiprevízió által nem támogatott viselkedést nem lehet pusztán a VID/PID átírásával megoldani. Egyelőre semmit nem írunk át. A sorozatszám különbsége önmagában normális.

## 3. Induláskori USB-forgalom monitorozása – Wireshark + USBPcap

### Telepítés

- Letöltés: [Wireshark](https://www.wireshark.org/download.html).
- A Windows telepítő összetevői között, ha felkínálja, jelöld be a **USBPcap** telepítését is. Ha nincs ilyen lehetőség, a [USBPcap hivatalos oldala](https://desowin.org/usbpcap/) segít.
- Ha a telepítő újraindítást kér, indítsd újra a PC-t. Wiresharkban az USBPcap1, USBPcap2 stb. rögzítési interfészeknek meg kell jelenniük; ezek USB root hubok, nem COM portok.
- Az USBPcap illesztőprogram telepítése rendszergazdai jogosultságot igényelhet. Ha az USBPcap interfész nem látszik, ellenőrizd a telepítést és a [USBPcap útmutatóját](https://desowin.org/usbpcap/tour.html), ne telepíts véletlenszerű drivercsomagokat.

### Első felvétel – csak a csatlakozás

1. A gyári logger legyen kihúzva a PC-ből. Tudd, melyik USB portot fogod használni (UsbTreeView-ben a root hub azonosítható). Zárd be a COM-portot használó programokat.
2. Indítsd el a Wiresharkot. Az USBPcap interfész melletti fogaskerékkel azonosítható, milyen eszközök vannak a hubon. Válaszd azt a hubot, amelyhez a logger portja tartozik, és – ha van ilyen opció – az újonnan csatlakoztatott eszközök rögzítését.
3. **A rögzítést a logger bedugása előtt indítsd el.** A hub USB forgalmát figyeljük.
4. Dugd be a gyári loggert ugyanabba a PC USB portba. Várj 30–60 másodpercet. Ne nyiss soros portot, ne küldj parancsot; ha a Wireshark a COM portot nem nyitja meg, a soros adatok egy része nem feltétlenül jut el a PC-s alkalmazásig.
5. Állítsd le a felvételt a piros Stop gombbal. File → Save As: helyben `gyari-enumeration-local.pcapng`.
6. A csomaglistában keress GET DESCRIPTOR, SET ADDRESS, SET CONFIGURATION kéréseket. A Device Descriptor válaszban az idVendor/idProduct azonosítja a loggert. Megjelenítési szűrőként az alábbi segíthet az azonosító keresésében:

```text
usb.idVendor == 0x1a86 && usb.idProduct == 0x55d3
```

Ez csak a mezőket tartalmazó csomagokat találja; **nem az összes loggerforgalmat**. A megtalált csomagban nézd meg az USB busz és eszközcím értékeit. A cél-eszköz szűrőjének példája (az 1 és 5 helyére a tényleges érték kerül):

```text
usb.bus_id == 1 && (usb.device_address == 0 || usb.device_address == 5)
```

A 0-ás cím a címkiosztás előtti szakaszhoz fontos lehet. A teljes felvételt tartsd meg helyben; nézd végig, hogy a szűrt címekhez nem tartoznak-e más eszközök adatai. Ha a Wireshark verzióban a mezőnév eltér, a USB fejléc mezőjén jobb kattintás → Apply as Filter segít.

7. File → Export Specified Packets, csak a megjelenített, ellenőrzött csomagok exportálása: `gyari-enumeration.pcapng`. Ha kétséges a szűrés, ne oszd meg a teljes hubfelvételt; küldd először a leíróriportot.

### Második felvétel – soros port megnyitása, passzív adat

Ez a már ismert 9600 8N1 kommunikáció inicializálását és a PC-s driver vezérlőkéréseit mutathatja meg. A logger továbbra is csak a PC-re legyen kötve.

1. Wiresharkban új rögzítés ugyanazon a hubon; a logger legyen csatlakoztatva.
2. A PowerShellben a korábban használt COM port olvasó `sofar.ps1` is alkalmas, ha kizárólag olvasási műveletet tartalmaz. Alternatívaként, ha Python/pyserial telepítve van, a projekt egyszerű, kizárólag RX szkriptje: `python .\usb_passive_rx.py COM4 --seconds 120` (cseréld a COM4-et a tényleges portra).
   Az új olvasó letöltése a projektből és a függőség telepítése (ha szükséges):

   ```powershell
   Set-Location C:\tmp\sofar-usb
   Invoke-WebRequest -Uri 'https://raw.githubusercontent.com/ZoleeBB/ZoleeSofarDataInterface/main/tools/usb_passive_rx.py' -OutFile .\usb_passive_rx.py
   python -m pip install pyserial
   ```

3. Várj két percet. A soros olvasó 9600 8N1-re nyitja meg a portot, RTS/DTR alapból kikapcsolt. A port megnyitása USB vezérlőkéréseket okozhat, de Modbus parancsot nem küldünk.
4. Állítsd le a Wireshark felvételt, mentsd helyben. A fentiek szerint kizárólag a cél-eszköz ellenőrzött csomagjait exportáld `gyari-serial.pcapng` néven.
5. A soros naplót `gyari-uart.txt` néven mentsd; PowerShellből például:

```powershell
python .\usb_passive_rx.py COM4 --seconds 120 | Tee-Object -FilePath .\gyari-uart.txt
```

Ha hiba van, ne állíts át azonosítót, baud rate-et vagy EEPROM-ot találomra. Küldd el a pontos hibajelzést.

## 4. Az új CH343P modul vizsgálata

Amikor megérkezik, a gyári loggert húzd ki a PC-ből, majd az új CH343P-t **önállóan**, a XIAO és inverter nélkül csatlakoztasd ugyanabba a PC USB portba. Ugyanazon lépéseket ismételd meg, csak a COM port és fájlnevek változnak:

- `ch343p-ports.txt`
- `ch343p-usb-descriptors.txt`
- `ch343p-enumeration.pcapng`
- `ch343p-serial.pcapng`

A CH343P-n az üres UART miatt normális, ha soros adat nem érkezik; a cél most az USB leírók és driverinicializáció összevetése. A VIO jumpere, a valódi 3,3 V logikai szint és a tápút külön ellenőrzést igényel majd, mielőtt a XIAO-t hozzákötjük.

## 5. Mit küldj elsőként?

Ha sietsz, **először csak az 1–2. lépés legyen meg**, ez már sok információt ad.

- `gyari-ports.txt`
- `gyari-usb-descriptors.txt`
- Utána, ha elkészült: `gyari-enumeration.pcapng`, `gyari-serial.pcapng` és `gyari-uart.txt`.

Az USB leírók gyári, egyedi sorozatszámot tartalmazhatnak; ezeket ne publikáljuk a nyilvános GitHub repóba. A fájlokat a beszélgetéshez csatold, az egyéb eszközök adatait kihagyva.

## 6. Mit tud ez igazolni, és mit nem?

- Az eszköz USB azonosítói, leírói, Windows USB driverének inicializáló kérései összehasonlíthatók.
- A CH343P EEPROM konfigurálható paraméterei szükség esetén később külön döntés alapján módosíthatók az új modulon. A gyári logger érintetlen marad.
- A COM-port olvasás UART-payloadot mutat; **nem** USB enumerációt. A PC USB-rögzítés a **Windows** és a logger közötti forgalom, nem az inverter és a logger tényleges párbeszéde.
- Ha az inverter küld saját USB vendor-kérést, vagy alkalmazásszintű kézfogást vár, a valódi inverter–logger kapcsolat monitorozásához egy USB 2.0 full-speed protokollanalizátor (vagy igazolt, megfelelő interposer) kell. Egy párhuzamos USB Y-kábelbe kötött PC nem alkalmas erre és nem biztonságos.
- A v0.4.0-dev FW saját CH343P UART RX oldalán az első kézi próba előtt passzívan naplózza az érkező bájtokat. Az USB host speciális vezérlőkérései ezen nem láthatók. Két sikeres RTU olvasás kell a tartós adatkapcsolat engedélyezéséhez, és a kiadásban minden inverterírás tiltott.

Források: [Wireshark USB capture](https://wiki.wireshark.org/capturesetup/usb), [USBPcap](https://desowin.org/usbpcap/tour.html), [USBTreeView](https://www.uwe-sieber.de/usbtreeview_e.html), [CH343 adatlap, 5.5](https://bitsavers.trailing-edge.com/components/wch/_dataSheets/CH343DS1.PDF#page=7).

### Ha a Wireshark nem jeleníti meg az USBPcap interfészeket

A gyári logger Windows 10 + Wireshark 5.0.0 + USBPcap 1.5.4.0 környezetében ez előfordult. Az USBPcapCMD.exe-t a Help → About Wireshark → Folders → Global Extcap path mappába másoltuk, de a GUI továbbra sem listázott interfészeket. A közvetlen CMD rögzítés viszont működött, Npcap nélkül is.

1. Admin PowerShell: `& "C:\Program Files\Wireshark\extcap\USBPcapCMD.exe" --extcap-interfaces` és `sc.exe query USBPcap`. A driver RUNNING legyen.
2. A `USBPcapCMD.exe` argumentum nélkül megmutatja a csatlakozó eszközök root hubját. Esetünkben USBPcap3 (a te gépeden eltérhet). Lépj ki q-val.
3. Az eszközt húzd ki; admin CMD (nem PowerShell): `"C:\Program Files\Wireshark\extcap\USBPcapCMD.exe" -d \\.\USBPcap3 --capture-from-new-devices -o C:\tmp\sofar-usb\gyari-full.pcap`. A parancssor azonnal visszatérhet, a rögzítő közben fut; `tasklist /FI "IMAGENAME eq USBPcapCMD.exe"` ellenőrzéssel látod. Ne csatlakoztass más eszközt.
4. Dugd vissza a loggert, várj 10 s, egy másik PowerShellben futtasd a fent letöltött `python .\usb_passive_rx.py COM4 --seconds 60` parancsot. A CMD ablakban Ctrl+C; ellenőrizd, hogy a folyamat leállt. A 24 bájtos PCAP csak üres fejléc, a sikeres teljes felvétel nálunk 3273 bájt / 68 csomag volt. Önmagában az előzetesen csatlakoztatott eszközre szűrt `--devices 5` próbánál nem lett adat, ezért ezt ne tekintsük megismételhetőnek.
5. A teljes felvételt megosztás előtt szűrd/ellenőrizd, hogy csak a cél eszköz adatai szerepelnek. Az eredeti USB sorozatszámot és nyers felvételeket ne töltsd fel nyilvános repóba.
