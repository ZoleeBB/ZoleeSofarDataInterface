# Zolee Sofar – D1 mini v3.0.0, kétkéréses USB próba (d1-test-v0.2.0)

Külön ESP8266 tesztprogram a D1 minihez; nem a végleges XIAO vagy az inverter firmware-e. A korábbi v0.1.0 PC-s Modbus TCP átjáró működését valódi D1 minivel és szintetikus PC válaszokkal már igazoltuk. Ez a v0.2.0 kizárólag két, a gyári loggeren rögzített FC03 olvasást engedélyez, egy webes indításra egyszer. Nem végez automatikus pollingot, nincs Modbus TCP szerver, FC06/FC16 vagy bármilyen regiszterírás. Újraindításkor tiltott, legalább 15 s bootidő és 5 s stabil Wi-Fi után kézzel indítható. A két kérés között 4 s szünet; kb. 12 s alatt eredmény, utána ismét tiltva, 10 s újrapróbálkozási szünet. Mindkét RTU-válasz külön látszik, az értékek nyers regiszterek. Hibás CRC, hibás hossz, timeout vagy Modbus kivétel nem tekinthető érvényes adatnak.

## Frissítés a már beállított D1-en

**A PC-hez csatlakoztatott D1 mini legyen az egyetlen eszköz a kábelen.** Zárd le a korábbi COM5 szimulátort (Ctrl+C). Töltsd le a v0.2.0 ZIP-et, csomagold egy külön könyvtárba, és abban nyiss PowerShellt. Ellenőrizd a `Get-FileHash .\d1-mini-test.bin -Algorithm SHA256` eredményt a kiadás ellenőrzőösszegével.

A COM5-öt szükség esetén cseréld a tényleges COM számra:
```powershell
python -m esptool --chip esp8266 --port COM5 write_flash --flash_mode dio 0x0 .\d1-mini-test.bin
```
A Wi-Fi és admin beállításokat megőrző EEPROM formátum és flash elrendezés változatlan. **Ne használj erase_flash parancsot.** Az esptool automatikusan reseteli a panelt. Előző beállítás esetén ugyanazt a helyi IP-t keresd (DHCP miatt változhat); a D1 webfelülete port 80. Az admin felhasználó `admin`, a saját, korábban megadott jelszóval. Új panelnél a `Zolee-D1-Test-...` AP, jelszó `ZoleeD1Setup`, http://192.168.4.1/ . A teszt magánhálózati /24-címre korlátozott, nincs WAN-kliens; ne továbbíts portot a WAN-ra.

## Gyors asztali ellenőrzés

A PC-re USB-n csatlakoztatva:
```powershell
python .\bench.py simulate COM5
```
Várd meg a Wi-Fi visszatérését, nyisd meg a D1 IP-jét, a **Mindkét regisztertartomány egyszeri olvasása** gombbal olvass. A PC szimulátor mesterséges értékeket ad, nem valós inverteradatot. A két kérés pontosan:
- 0x0440, 29 regiszter: `01 03 04 40 00 1D 85 27`;
- 0x1044, 19 regiszter: `01 03 10 44 00 13 40 D2`.

Mindkét eredmény `CRC OK`, `modbus_error: 0` és a teljes 29 illetve 19 regiszter esetén az új alkalmazás olvasási része igazolt. A v0.1.0 `bench.py tcp` parancs ebben a v0.2.0 buildben szándékosan nem működik: nincs élő TCP átjáró, hogy más kliens se küldhessen kéretlen kéréseket az inverter felé.

## Kísérleti inverterpróba – előfeltételek

- A D1 mini PC-s próbája nem bizonyítja az inverter USB host kompatibilitását. A CH340C eltér a gyári CH343-tól. Az alkalmazás nem látja a CH340C USB enumerációját. A ROM induláskori UART logot nem lehet alkalmazásból letiltani, és a DTR/RTS resetelhet. Nincs garancia a kompatibilitásra.
- A gyártó USB-portjának 5 V-os tápellátását és terhelhetőségét az eszköz áramfelvételéhez ellenőrizni kell; ezt a program nem méri. Ha nem igazolt a tápellátás vagy nincs megfelelő száraz, szigetelt elhelyezés, ne csatlakoztasd a próbaeszközt. Ne nyisd fel az invertert, tartsd be a gyártó csatlakoztatási és leállítási előírásait. Ne legyen PC-, külső táp- vagy más párhuzamos USB/GPIO-táp csatlakoztatva.
- Csak szabványos, sértetlen USB-A–micro-USB adatkábelt használj, száraz környezetben, mechanikailag tehermentesített, elektromosan szigetelt panellel. A panel nem időjárásálló. Ha rendellenes működés, inverterhiba vagy instabil táp jelentkezik, ne ismételd meg a próbát; a gyártói eljárás szerint állítsd vissza a gyári loggert.
- Ellenőrzött csatlakoztatás után a D1 automatikusan a mentett Wi-Fi hálózatra csatlakozik, **az alkalmazás nem küld Modbus-kérést**, amíg a weben kifejezetten el nem indítod. Ellenőrizd a webes állapotot és az üzemidőt. Azután a kétkéréses gombbal indíts próbaolvasást, az eredményt másold ki. Ha nincs válasz, ez nem bizonyítja, hogy az inverter nem támogatja a Modbus RTU-t: lehet USB-driver/host, táp vagy adatátviteli probléma. Ha érvényes Modbus kivétel jön, az már a kommunikáció jele, de nem sikeres regiszterolvasás.

## Fordítás és teszt

`pio run -d d1-test -e d1_mini_test`. Natív teszt: `g++ -std=c++17 -Wall -Wextra -Werror -pedantic d1-test/probe_policy_test.cpp -o /tmp/probe-policy && /tmp/probe-policy`; a kizárólagos cím, funkció és darabszám engedélylista, valamint mindkét gyári kérés CRC-je tesztelt. A GitHub Actions külön D1 előzetes release-t publikál SHA-256 ellenőrzőösszeggel. A XIAO kiadás nem módosul.
