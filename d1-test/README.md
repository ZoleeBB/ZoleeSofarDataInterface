# Zolee Sofar – D1 mini v3.0.0 asztali teszt (d1-test-v0.1.0)

**Kizárólag PC-s teszt, nem inverterre telepítendő!** Ez egy külön ESP8266 projekt, nem a végleges XIAO firmware. A v3.0.0 gyári CH340C USB–UART chipje és az ESP8266 UART0 portja közötti 9600 8N1 adatút szolgál a próbához. Az ESP8266 ROM induláskor 74880 baud diagnosztikai adatot küldhet, a CH340C DTR/RTS automatikus resetet is okozhat. Az inverter CH340C-kompatibilitása nem igazolt. Ne csatlakoztasd az inverterhez ezt az asztali buildet. A cél a kérés/válasz, Wi-Fi, Modbus TCP és Loxone olvasás előzetes próbája.

## Első telepítés Windows PC-n

1. A D1 mini meglévő programja felülíródik. A panel kizárólag a PC USB-portjához csatlakozzon, normál adatkábel segítségével. Ellenőrizd az Eszközkezelőben a CH340 COM számát. A gyári XIAO firmware erre **nem jó**.
2. A release ZIP kicsomagolása után nyiss PowerShellt abban a mappában. A korábban telepített Python használható. Ellenőrzés: `Get-FileHash .\d1-mini-test.bin -Algorithm SHA256` és hasonlítsd össze a ZIP SHA256SUMS.txt fájljával.
3. Telepítsd a szükséges PC-s csomagokat: `python -m pip install esptool==4.8.1 pyserial==3.5`.
4. A COM4-et módosítsd a tényleges COM számra. A portot más program ne használja:
   ```powershell
   python -m esptool --chip esp8266 --port COM4 write_flash --flash_mode dio 0x0 .\d1-mini-test.bin
   ```
   Ha a korábbi programból véletlenül megmaradt beállítás problémát okoz, csak a D1 mini meglévő adatairól készült mentés után és tudatosan alkalmazható a teljes D1 flash törlése (`python -m esptool --chip esp8266 --port COM4 erase_flash`, majd újratelepítés). Ez NEM a logger/inverter vagy a XIAO törlésére szolgál.
5. Újraindítás után csatlakozz a `Zolee-D1-Test-...` Wi-Fi-hez: ideiglenes jelszó `ZoleeD1Setup`. Böngésző: http://192.168.4.1/ . Add meg a 2,4 GHz-es Wi-Fi SSID-t/jelszót, egy legalább 12 karakteres új admin jelszót, PC IPv4-címét (PowerShell `ipconfig`) és opcionálisan Loxone Miniserver IPv4-címét. A teszt /24 privát LAN-hoz van korlátozva; csak a két megadott kliens olvashat Modbus TCP-n. Sikeres csatlakozáskor ment és újraindul STA módban; AP kikapcsol. Az új IP-t az oldal jelzi, vagy a router DHCP klienslistájában találod. Ha a később mentett Wi-Fi megszűnik, nem indít szabad AP-t.
6. Nyisd meg a D1 IP-jét a böngészőben (http, port 80). Felhasználó: `admin`, jelszó: a beállított saját jelszó. A HTTP Basic Auth és a Modbus TCP nem titkosított – csak megbízható elkülönített LAN-on, router WAN-tiltással. Ne továbbítsd a portokat az internetre.

## PC-s kommunikáció igazolása

A D1 mindvégig a PC USB-portján marad. Nincs második tápegység vagy inverter. Indítsd el előbb a szimulátort az előbb megállapított COM porttal:

```powershell
python .\bench.py simulate COM4
```

A PC-s szimulátor nem valódi mérés: minden regiszter értéke a saját címe, csak szabályos Unit 1 FC03/04 kérést válaszol meg, CRC-vel. A nyitásakor esetleg újraindul a D1, ezért várj a Wi-Fi visszatérésére. A weben nyomd meg a **PC-s próba engedélyezése** gombot (újraindítás vagy Wi-Fi kiesés után mindig újra), majd a 0x0440 és 0x1044 tesztgombot; a diagnosztika HEX TX/RX, siker- és hibaszámláló. Az első kérésnek pontosan `01 03 04 40 00 1D 85 27`, a másodiknak `01 03 10 44 00 13 40 D2` értéket kell mutatnia. A válaszok mesterségesek, nem inverteradatok.

Másik PowerShellben, a tényleges D1 IP-címmel (példa):

```powershell
python .\bench.py tcp 192.168.2.123
```

Ez a Wi-Fi Modbus TCP kliensnek teljes körben ellenőrzi a két ismert olvasást. A Loxone számára TCP 13031, unit 1, FC03/04, 0-alapú címek. A firmware FC06/FC16 és minden más író funkciót elutasít; nincs SOC vezérlés, nincs OTA, nincs OLED igény vagy automatikus polling ebben az ideiglenes tesztben. Az ESP8266 boot-ROM naplója miatt az USB-UART kapcsolaton induláskor megjelenhetnek nem Modbus bájtok. PC-s teszt eredménye nem igazolja az inverter USB host kompatibilitását; a valós inverterrel a célhardveren folytatjuk.

## Fordítás és ellenőrzés

`pio run -d d1-test -e d1_mini_test` a repo gyökeréből. A dedikált Action és előzetes release csak a D1 tesztbuildet csomagolja; a XIAO kiadás nem módosul. `python d1-test/bench.py self-test` szintetikus protokoll ellenőrzés. A megvalósítás a közös CRC/RTU/MBAP feldolgozást használja, de önálló ESP8266 alkalmazás.
