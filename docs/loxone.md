# Loxone átállítás a Synology-ról

A korábbi NAS API címe változik; a parancs formátuma és portja azonos. A NAS konténert állítsd le az átállításkor (de a volume-ot és konfigurációt tartsd meg tartaléknak). Ne fusson párhuzamos két SOC/óra vezérlő.

1. Logger OTA után a weben ellenőrizd a `fresh=true`, `link_ok=true`, `writes_enabled=true`, `pending=false`, `locked=false` állapotot. Engedélyezd a Loxone IP-jét a Modbus TCP kliensek között, ha TCP olvasást is használsz. A webes SOC API-hoz nem kell nyers Modbus-írást engedélyezni.
2. A meglévő Loxone virtuális kimenet címe legyen `http://192.168.2.7:8095` (az aktuális logger IP-címére módosítható). A parancs **POST** `/api/soc?value=<v>`, üres HTTP body, fejléc `Authorization: Bearer LOGGER_ADMIN_TOKEN`. Cseréld a NAS tokent a logger setupkor kapott tokenjére. A tokent ne illeszd az URL-be.
3. A jelenleg beállított 55%-kal ellenőrizd a kapcsolatot. A helyes ismételt értékre két olvasás után `unchanged`, nincs inverterírás. Ellenőrizd a logger naplóját. Ezután normál hálózati üzemben próbálj szándékosan választott új határt. A tényleges töltöttséget nem az API SOC mező mutatja.
4. A 202-es HTTP válasz aszinkron: a végső eredmény `/api/status`. Meglévő Modbus RTU DOD olvasás megtartható; vagy a loggeren Modbus TCP unit 1, port 13031, FC03, PDU cím 4173 (0x104D), 1 regiszter. Loxone címzési módját ellenőrizd (0- vagy 1-alapú). Minimum SOC = 100 − DOD. A 4174 EOD másik beállítás, ne keverd össze.
5. Egész százalék értékeket küldj, csak változáskor vagy ritka állapotegyeztetésként (korábbi javaslat: első ismétlés 60 s, időköz 3600 s). Írás közbeni Busy/HTTP 409 vagy timeout esetén ne ismételd automatikusan; előbb olvasd a státuszt. A Loxone vezérlési logika, szigetüzemi korlát és áramkimaradásra felkészülés szabályai a Miniserveren maradnak; itt nem módosulnak.
6. Nyers FC06/FC16 csak akkor kell, ha a Loxone kifejezetten más regisztereket ír, és a gyártói dokumentáció alapján jogosult rá. Külön válaszd ki a megfelelő Modbus kliens IP-jét írásra. A SOC-hoz a visszaellenőrzött HTTP API az ajánlott.
7. Ha az új logger működése tartósan rendben van, a NAS konténer maradhat leállítva. Visszaállásnál előbb állítsd le/kapcsold ki az új írásokat; a gyári logger visszahelyezése és a NAS URL/token visszaállítása után ellenőrizd a működést.

A meglévő Loxone konfiguráció nincs automatikusan átírva. A felhasználó végzi az ellenőrzött átkapcsolást; a NAS és az ESP32 egyszerre ne írjon beállítást.
