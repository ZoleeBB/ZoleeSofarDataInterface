# Akkumulátormodulok figyelése

A gateway a minimum-SOC (DOD/EOD konfiguráció) blokkot percenként olvassa automatikusan. A kézi olvasások, SOC-módosítások ellenőrzése és külső Modbus-kérések ettől függetlenek. A konfigurációs gyorsítótár 75 másodperc után elavul.

## Átváltás Loxone PicoC-ről

1. Állítsd le az összes korábbi modulválasztó programot és Modbus-kimenetet; a 36896-os regisztert egyszerre csak egy vezérlő kezelheti (a különálló RTU mastert is beleértve).
2. A gateway Beállítások / Akkumulátormodulok mezőjében add meg az elvárt aktív modulok számát (0 = kikapcsolva). A 0–16 határ a gateway szoftverének korlátja, nem az inverter támogatott moduljainak igazolása.
3. A modulválasztó FC16 tranzakcióhoz az inverterírásnak engedélyezettnek kell lennie. Mentsd a beállításokat.
4. Az újraindulás után ellenőrizd az aktív/összes modulszámot és a modulonkénti SOC értékeket.

OTA migrációkor a korábbi beállítások megmaradnak, a modulfigyelés alapértelmezésben kikapcsolt. Engedélyezett modulfigyelésnél a külső TCP FC06/FC16 kérések a 36896-os regisztert érintő tartományra Busy választ kapnak. Más regiszterek változatlanul elérhetők a meglévő jogosultsági szabályok szerint.

## Modbus műveletek

| Funkció | Regiszter (decimális) | Érték |
|---|---:|---|
| FC03 | 1544 | Akkumulátortorony összesített SOC, 0–100 egész százalék |
| FC03 | 24580 | Aktív modulszám |
| FC03 | 24736 | Összes modulszám |
| FC16 | 36896 | Egy regiszter, 0, 256, 512… |
| FC03 | 36896 | Modulválasztó kontrollszó visszaolvasása és ellenőrzése |
| FC03 | 36986 | Kiválasztott modul SOC, 0–100 egész százalék |

Az összesített SOC önálló, csak olvasó lekérdezése 120 másodpercenként fut, a modulfigyelés beállításától és a kiválasztott modultól függetlenül. Hibás vagy elavult értéknél a webes kártya nem mutat százalékot. A modulonkénti mérési kör indulása kétpercenként történik. Sikeres FC16 nyugta után 1 másodperc várakozás következik, majd FC03-mal visszaolvassa a 36896-os kontrollszót. Csak a kért értékkel pontosan egyező visszaolvasás után olvassa a 36986-os SOC-regisztert. Eltérés/kommunikációs hiba esetén legfeljebb három visszaolvasási kísérlet történik, egymástól 1 másodpercre; nincs újabb FC16 ismétlés. Sikertelen ellenőrzésnél a modul SOC-ja hiányzó. A következő modul kiválasztása előtt szintén 1 másodpercet vár a gateway. A rövid időzítés éles ellenőrzését a korábbi modulértékekkel való összevetés igazolja; a kontrollszó-egyezés önmagában nem bizonyítja az inverter belső adatfrissítését. A várakozás nem blokkolja a többi műveletet, az RTU tranzakciók sorosak. Ha egy kör 120 másodpercnél tovább tart, az új kör csak az előző befejezése után indul. Sikertelen választás vagy érvénytelen SOC esetén az érintett érték hiányzó (nem 0%).

Ha az aktív modulszám eltér az elvárttól, vagy az összes modulszám kisebb az aktívnál, a gateway figyelmeztet és nem rendel bizonytalan SOC-értékeket a modulokhoz. A következő mérési körben újra ellenőrzi a darabszámokat. Az OLED és a webfelület a RAM-ban tárolt eredményeket jeleníti meg; a kijelzés nem indít extra Modbus-tranzakciókat.

## API

A hitelesített `GET /api/status` és a napló `state` objektumában a `modules` mező tartalmazza az `expected`, `active`, `total`, `warning`, `scanning`, `result`, `soc`, `pack_soc`, `last_round_ms` adatokat. A `last_round_ms` a legutóbbi befejezett mérési kör időtartama ezredmásodpercben (null az első befejezésig). A `pack_soc` a teljes akkumulátortorony 1544-es regiszterből olvasott SOC-ja (null, ha nincs friss mérés). A `soc` tömb nullás indexe az első modul; `null` jelentése hiányzó vagy elavult mérés, a 0 érvényes százalékérték. A hosszú mérési körök és a frissességi idő dinamikusan követik a konfigurált modulszámot.

A `/api/settings` oldalon az `expectedModules` egész szám a konfiguráció része.

A kezdőoldal RGB LED-jelmagyarázata statikus, a helyi hálózatról admin token nélkül is megtekinthető. A tényleges inverteradatok és vezérlési műveletek hitelesítése változatlan.
