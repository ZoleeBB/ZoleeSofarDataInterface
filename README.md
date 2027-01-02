# Zolee Sofar Data Interface

Helyi SOFAR HYD inverter USB–Modbus átjáró és akkumulátorvezérlő ESP32-S3-on. A gyári logger helyére csatlakozik, felhő és Synology köztes szolgáltatás nélkül.

**v1.0.0 – HESTORE N16R8 (16 MB flash, 8 MB PSRAM, integrált CH343P).** A firmware kizárólag N16R8-ra készül.

## Igazolt hardver

A konkrét SOFAR HYD 10KTL-3PH + BTS5K rendszeren 2026-12-18-án az N16R8 CH343P portja felismerhető volt, a 115200 baud / 8N1.5 profil kétirányú RTU-kommunikációt adott. Mindkét 0x0440/29 és 0x1044/19 FC03 kérés CRC-helyes. A tartós lekérdezés és Modbus TCP olvasás működött. A 19 regiszteres FC16 SOC-írás 50 → 55% (DOD 50 → 45%) sikeres, kétszer visszaolvasva, majd az inverteren fizikailag visszaigazolva; EOD 90 és a blokk többi értéke változatlan. Az NTP és a Wi-Fi profil is igazolt. Az új v1.0.0 nyers Modbus-írási, óraszinkronizálási és OLED funkcióinak fizikai ellenőrzése még hátra van.

- Kizárólag a CH343P-hez tartozó COM USB-C aljzat csatlakozik az inverterhez. A natív USB csak PC-s szervizre, külön táplálással.
- OLED: SSD1306 128×64 I2C, 0x3C, 3V3, GND, GPIO5 SDA, GPIO6 SCL. OLED nélkül is működik. Az OLED v1.0.6-tól 100 kHz-es, késleltetett, automatikusan újrapróbálkozó meghajtást használ.
- RGB: GPIO48. Online zöld, olvasás kék, írás lila, Wi-Fi kiesés piros kettős villogás, RTU hiba narancssárga, OTA fehér. A kezdőoldalon, admin token nélkül is látható animált, színes LED-jelmagyarázat. Részletek: [N16R8 bekötés](docs/n16r8.md).
- A [mért N16R8 ház (M1, M2 és M3 Edge)](docs/mechanical.md) CAD és Bambu Studio 3MF fájljai elkészültek; az M3 aktuális változata tárgyasztalra fektetett, fóliaablakos, fehér feliratos előlapot tartalmaz. Fizikai illesztési próba szükséges.

## Webes kezelés

Nyisd meg a logger IP-címét a 8095-ös porton, pl. `http://192.168.2.7:8095/`. Add meg a setupkor generált admin tokent. Áttekintés, minimum SOC, inverteróra, hálózat, Modbus kliensjogok, OLED fényerő/180° forgatás, UART, NTP, napló és OTA kezelhető. A státusz 5 másodpercenként frissül. Az újraindításokat 30 s után ellenőrzi a böngésző; a mentett IP/token/kliensek megmaradnak a 0.4.6-dev verzióról migrálva. A 115200/8N1.5 profilú, igazolt N16R8 konfigurációban az SOC-írás automatikusan engedélyezett, nyers Modbus-írás és napi óraszinkron külön opt-in.

**Akkumulátormodulok (v1.0.3):** az elvárt modulszám megadásával engedélyezhető, egyébként kikapcsolt. A modulonkénti tényleges SOC az OLED-en és a webfelületen megjelenik; a mérési kör kétpercenként indul. A minimum-SOC konfiguráció automatikus olvasása percenként történik. [Részletes beállítás és Loxone-átállás](docs/module-monitor.md).

**SOC:** 10–99 egész százalék (az EOD további korlátot határoz meg). SOC itt a beállított minimum, nem a mért töltöttség! Két friss, teljes 19 regiszteres olvasás, változatlan többi paraméter, csak DOD és átmeneti control módosítása. Egy FC16, tartós mentés előtte, két teljes visszaolvasás utána. Már beállított értéknél nincs FC16. Bizonytalan írásnál nincs automatikus újraküldés; a zárolás csak ellenőrzéssel oldható.

**Óra:** NTP (helyi szerver, Europe/Budapest), idő és eltérés olvasása. A kézi, megerősített szinkron egy FC16 0x1004–0x100A írással dolgozik (év mínusz 2000, hónap, nap, óra, perc, másodperc, apply). Két előrehaladó, legfeljebb 30 másodperc eltérésű, control=0 olvasás igazolja az eredményt. Automatikus napi ellenőrzés 04:15 után csak külön bekapcsolva és sikeres kézi teszt után, naponta egyszer, legfeljebb 2 órányi eltérésre; 5 s-on belül nincs írás. A felülvizsgálat csak olvas. Az inverter időzített töltését érintheti az óra átállítása. Éles igazolásig a napi szinkron maradjon kikapcsolva.

**OLED oldalnézetek (v1.0.9):** nagy méretű SOC számok, akkumulátor-piktogramok, teljes magyar ékezetes feliratok és külön hibaképernyők. Az oldalváltás menthető időköze 3–60 mp (alapérték 10 mp); a mérések és a kijelző képkocka-frissítése változatlan. Az első oldal a teljes akkumulátorcsomag SOC-ja, a második a minimum SOC; opcionális külön moduloldalak, modulösszesítő, inverter, Wi-Fi és rendszerinformáció. Igazolt modulszámeltéréskor az egyedi moduloldalak helyett az összesítő figyelmeztet. Régi NVS konfiguráció automatikusan migrálódik, az OLED engedélyezése és a többi beállítás megmarad.

**OLED hibakódmagyarázat (v1.0.8):** a webes Beállításokban a számkód mellett magyar leírás látható; az állapot és a napló JSON-ban az új `display_last_error_text` mező egészíti ki a változatlan numerikus `display_last_error` mezőt.

**OLED engedélyezése (v1.0.7):** a Beállítások → Kijelző és idő jelölőnégyzetével, mentés és újraindítás után kikapcsolható az OLED. Ilyenkor sem buszindítás, sem újrapróbálkozás nincs; a működő kijelzőt mentéskor egyszer kikapcsolja. A korábbi beállítások migrációjakor az OLED engedélyezett marad.

**OLED és reset diagnosztika (v1.0.6):** az OLED indítása a Wi-Fi indítása után legalább 2 s múlva történik, I2C hibánál 5 s múlva újrapróbálkozik. A 32 bájtos képadatcsomagok között az átjáró többi feladata fut; az első képkocka teljes elküldéséig a kijelző kikapcsolt állapotban marad. A webes Áttekintés mutatja az utolsó reset okát, a Beállítások az OLED indítási próbáit és hibáit. A napló JSON-ban: `reset_reason`, `reset_reason_code`, `display_status`, `display_init_attempts`, `display_errors`, `display_last_error`, `display_i2c_hz`. Ezek az aktuális indulás óta mért értékek; nincs külön flash-írás. A firmware nem szüntet meg fizikai tápfeszültségesést; a kijelzővel mért 2,9 V-os 3V3 sín külön hardveres vizsgálatot igényel.

**Napló:** utolsó 20 művelet eredménye időbélyeggel NVS-ben, korábbi/tervezett SOC-blokk, aktuális állapot és az utolsó RTU adatok. Az uptime és tranzakciószámlálók újraindításkor nullázódnak. NTP nélkül az idő null.

## Modbus TCP (13031, unit 1)

- Legfeljebb 3 megadott, konfigurált helyi alhálózati IPv4-cím engedélyezett, 3 kapcsolat.
- FC03/FC04: bármely cím 0–65535, 1–125 egymást követő regiszter; az inverter az érvénytelen/nem támogatott címekre hibát küldhet.
- FC06: egy, FC16: 1–123 egymás melletti holding regiszter nyers írása. Külön válaszd ki **egyet** a három megadott Modbus kliensből írásra, és engedélyezd az inverterírást. Alapból nincs nyers írási jogosultság. Nincs regiszterlista-szűrés, a kliens felel a cím és érték helyességéért. Ez nem igazolja az inverter által támogatott címeket vagy írási parancsokat.
- A nyers írási nyugta nem jelenti az érték alkalmazásának ellenőrzését. Végezzen a kliens olvasást. Nem ismétlünk automatikusan; timeout esetén az állapotot ellenőrizd. Az üzemi és hálózatvédelmi paramétereket ne módosítsd jogosultság és gyártói eljárás nélkül. Webes SOC/RTC tranzakció és zárolás közben a nyers írás tiltott. A TCP és helyi műveletek sorosítottak; aktív beállítási művelet közben Busy kivétel lehetséges.

A Modbus TCP nem titkosított és nem tokenes. IP-szűrés csak megbízható elkülönített LAN-on alkalmazható; internetre ne továbbíts portot.

## HTTP API / Loxone

A konfigurációs végpontokhoz `Authorization: Bearer TOKEN` szükséges; a token ne szerepeljen URL-ben, repóban vagy naplóban. HTTP nem titkosított.

| Módszer | Útvonal | Funkció |
|---|---|---|
| GET | /healthz | verzió, boot ID, uptime |
| GET | /api/status | minimum SOC, DOD, EOD, fresh, link_ok, állapot |
| POST | /api/soc?value=55 | minimum SOC, üres body vagy JSON `{"value":55}` a /api/soc végponton |
| GET | /api/inspect | teljes akkublokk |
| GET | /api/logs | műveleti napló |
| POST | /api/review/reconcile?confirmed=true | bizonytalan SOC eredmény olvasásos ellenőrzése |
| GET | /api/clock | inverter és logger ideje, eltérés |
| POST | /api/clock/sync?confirmed=true | inverteróra beállítása |
| POST | /api/clock/review?confirmed=true | óraszinkron felülvizsgálata |

HTTP 202 = sorba állítva, nem igazolt írás. `/api/status` result=verified vagy unchanged; pending=false, locked=false és fresh=true szükséges a megerősítéshez. HTTP 409 = foglalt vagy tiltott. A Loxone számára részletes átállás: [Loxone migráció](docs/loxone.md).

## Telepítés

A [Releases](https://github.com/ZoleeBB/ZoleeSofarDataInterface/releases) oldalon az N16R8 OTA .bin és SHA256SUMS.txt. Meglévő rendszeren a webes OTA-t használd, ne az első flash ZIP-et. A partíciótábla változatlan, így a beállítások megmaradnak. Az első telepítéshez a ZIP tartalmazza a teljes képet, pontos flash parancsot és SHA256 ellenőrzést. A firmware csak az ESP32-re való, nem az inverterre. Régi firmware-re NVS-migráció után nem ajánlott visszaváltani: a konfigurációs rekord formátuma új.

### Közvetlen GitHub OTA (v1.0.1-től)

A firmware a projekt nyilvános GitHub Releases oldaláról közvetlenül keresi az újabb stabil, `vMAJOR.MINOR.PATCH` kiadást. HTTPS és szervertanúsítvány-ellenőrzés, korlátozott GitHub átirányítások, pontos N16R8 fájlnév, SHA256SUMS és (ha a GitHub megadja) asset digest, méret és hardverprofil ellenőrzése után állítja át az indítandó OTA-partíciót. A korábbi helyi manifest szerver és HMAC kulcs nem szükséges.

- DHCP esetén a router adja a hálózati paramétereket. Fix IP-nél az első Wi-Fi-beállításkor vagy a webes Beállításokban add meg az alhálózati maszkot (alapérték 255.255.255.0), átjárót és DNS-t. Helyi használatra az átjáró/DNS együttesen üres maradhat; GitHub OTA-hoz szükségesek.
- Adj meg helyi NTP-szervert, várd meg a sikeres időszinkront. A TLS-hez helyes rendszeridő szükséges. A routeren csak kimenő HTTPS/DNS kapcsolat kell, bejövő internetes portnyitás nem.
- A Firmware-frissítés szakaszban a **GitHub-frissítés keresése és telepítése** gomb azonnal ellenőriz és csak újabb megfelelő kiadást telepít. Az automatikus frissítés kapcsolójával helyi idő szerint 00:00–00:59 között naponta egyszer próbálkozik, ha az eszköz online, NTP-szinkronizált és nincs írási művelet vagy zárolás.
- A Modbus-kiszolgálás a frissítési ellenőrzés/letöltés alatt átmenetileg szünetel. Sikertelen letöltés/ellenőrzés esetén az aktív firmware megmarad. A kézi feltöltés továbbra is használható.
- A v1.0.0-ról először kézzel töltsd fel a v1.0.1 N16R8 OTA binárisát és annak SHA-256 összegét. A migráció megtartja az admin tokent, a többi hálózati és eszközbeállítást, viszont az új OTA-forrást külön kell engedélyezni. A régi konfiguráció helyi frissítési adatai törlődnek.

## Fordítás és ellenőrzés

```sh
pio run -e hestore_n16r8
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -Iinclude tests/native.cpp -o /tmp/native && /tmp/native
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -Iinclude tests/hardware.cpp -o /tmp/hardware && /tmp/hardware
node tests/web_restart.js
python tools/ch343_probe.py self-test
```

A GitHub Actions ellenőrzi és csomagolja az N16R8 firmware-t. A mért kommunikációs eredmények és elfogadási kritériumok: [Ellenőrzési jegyzőkönyv](docs/verification.md).
