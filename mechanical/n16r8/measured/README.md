# Zolee Sofar Gateway — N16R8, M1

A 2026-12-18-án a tulajdonos által fizikai panelen mért adatokból készült ház. A korábbi CAD és 3MF a szülőkönyvtárban változatlanul megmarad.

![M1 ellenőrzött CAD-hálókból készült előnézet](preview.jpg)

## Nyomtatható fájl

[Zolee_Sofar_Gateway_M1.3mf](Zolee_Sofar_Gateway_M1.3mf) — Bambu Studio / P1S geometriaprojekt, egy 256 × 256 mm-es tálca, **2 filament, 5 objektum, 7 geometria**. Nem szeletelt G-code. A külső ház 50 × 124 × 30 mm (hollandi és kiálló USB-A csatlakozó nélkül). A teljes névleges hossz a kiálló USB végéig 148,2 mm.

## Mért alkatrészek és koordináták

Az összeszerelt doboz koordinátái: +Y az inverter/hollandi iránya, +Z az OLED felé, +X jobbra a kijelző felőli nézetben. Z=0 a hátlap külső felülete; a doboz felezősíkja Z=15.

| Alkatrész | Mért adatok |
|---|---|
| ESP32-S3 N16R8 | 26,7 × 57,2 mm, antennával 64 mm; NYÁK 1,6 mm; modul teteje 4,7 mm a PCB hátától |
| COM USB-C | 11 mm széles dugótest, a PCB USB felőli élétől 19 mm a dugótest, 24 mm a merev kábelvég; 6,8 mm teljes magasság a PCB hátától |
| RGB | 18,5 mm az USB felőli PCB éltől, 9 mm a jobbszéltől; ház-koordináta X=4,35 és Y=-3,00 mm |
| OLED | 27,5 × 28 × 1,2 mm PCB, teljes vastagság 3 mm; 27,5 × 15 mm aktív felület (tüskesor felőli éltől 5–20 mm); üveg 5–24 mm |
| USB-A | 30,8 mm teljes hossz; 18,7 mm fémház-hossz, 16 mm-nél kezdődik a 15,1 × 14,8 × 1,5 mm PCB; fémház 12 × 4,4 mm, teljes magasság 6 mm |
| Csavar | 4 db 4,5 × 20 mm facsavar, lapos 8,3 mm fej, 3,5 mm mély kúpos fej |

- ESP32 PCB hátsík Z=4,4 mm, USB felőli él Y=15,5. Antenna vége Y=-48,5, legalább 11,1 mm tér az antenna végénél a belső házfalig; az antenna körül nincs fém rögzítő. Ne vezesd itt a kábelt.
- Az OLED és az ESP32 külön tartósíkokon marad. OLED üveg és az előlap ablaka között 0,65 mm légrés; az OLED tüskesorát ki kell forrasztani. Az OLED PCB hátlap és az ESP32 kábelburkolat legmagasabb konzervatív pontja között kb. 14 mm a névleges szabad tér, az OLED mögötti vezetékek/forrasztás számára ebből legalább 2 mm-t fenntartva.
- OLED ablak: 28,1 × 15,6 mm (0,3 mm peremráhagyás az aktív területre). Nem ablak az üveg inaktív felső 4 mm-es sávja. RGB ablak Ø6,5 mm. Mindkét optikai rész azonos **1,2 mm** vastagságú, süllyesztés nélküli, közös külső síkon.
- A LED fölötti baffle teljes egészében sötét anyagú, üreges Ø6,5 mm belső és Ø8,6 mm külső átmérővel. A csővége Z=10,6 (1,5 mm-rel magasabban, mint az ESP32 PCB-től mért modulburkolat teteje); a LED tényleges magassága nem volt külön mérve, ezért ellenőrizd a fénybeszűrődést és hogy a cső nem nyom alkatrészt. Nincs végig kitöltött átlátszó fényvezető.
- A panelt négy kisméretű élkampó, az OLED-et négy sarokközeli élkampó rögzíti. A kampó a PCB szélébe csak kb. 0,4 mm-t nyúl be; az OLED FPC és a forrasztási sáv szabad marad. Az ESP32 COM-csatlakozó felőli oldalon nincs a dugó útjában lévő végütköző.
- A facsavarok 8,6 mm-es bevezető süllyesztést, 4,9 mm átmenő furatot, 3,25 mm vak előfuratot kapnak. A 20 mm hosszú csavarok csúcsa Z=10, a vak furat alja Z=7,5; 11,5 mm névleges menetes befogási hossz. A belső keret és a hátlap illesztő kulcsokkal központosodik. Az előfurat próbája ajánlott (a tényleges facsavar magátmérője nem mért). Ne húzd túl, ne használj forgácslapcsavart villamos testelésre.

## Hollandi/USB-A nyak

A korábban kimért 30 mm laptávolságú, 32,5 mm maximális méretű és 12 mm magas gallér, 23,2 mm névleges belső átmérővel, két rögzítőfüllel megmarad. A gallér belső vállát a CAD szerelhetőre módosítja: a gallér a nyak **ház felőli végéről** ráhúzható, a Ø22 mm váll megtartja, de elfordulhat. A gallért a nyak házba rögzítése előtt helyezd fel. A korábbi 23,0/23,4 mm próbagallérok helyett csak 23,2 mm szerepel a tálcán; szükség esetén a `collar_tight` vagy `collar_loose` exportálható. A tényleges bajonett-illeszkedés továbbra is szárazpróbát igényel.

A nyak tengelye Z=15. A gallér legkülső síkja a nyak 18,6 mm-es axiális koordinátáján, a fémdugó csúcsa 28,6 mm-en van: **pontosan 10 mm kiállás**. A PCB-t a nyak lépcsője és a hátlap két mechanikus hátsó sarokütközője fogja meg, a forrasztási sáv a házban szabadon hozzáférhető. A lépcső 0,15 mm előre-hátra illesztési ráhagyást biztosít. A nyak határfelülete módosult, ezért az eredeti inverterbe áramtalanított állapotban először elektronika nélkül ellenőrizd. Vizuálisan ellenőrizd az USB-A orientációját, mielőtt a kábelt forrasztod; a D+/D− sorrend a breakout jelölései szerint.

Tömítőhorony 16 × 1,2 mm névleges O-gyűrűhöz. A ház, az előlap, a csavarfejek és a nyakátvezetés nem minősített vízzáró szerkezet: kültéri használat előtt ellenőrizd az IP/UV/hőállóságot, külön megfelelő tömítéssel, elektronika nélkül. Mains/akkumulátor környékén a gyártó szerelési és biztonsági előírásait kell követni.

## Nyomtatás P1S

A vastag hátsó héj és a mély belső OLED-tartó külön test: az előlap teljesen sík, a **külső felülete a tárgyasztaltól elfelé, felfelé néz**, nincs optikai ablakok feletti hídfelület. A külső felirat valódi 0,5 mm mély gravírozás. Az átlátszó ablak és pötty a sötét előlappal egy multipart objektum része, nem bedugható, ragasztandó alkatrész.

A projekt kezdeti beállítása: P1S 0,2 mm fúvóka, 0,12 mm réteg, 5 fal, 20% az általános kitöltés. A vékony előlap tömör, 10 alsó/felső réteg, az előlap-objektum legfelső felülete vasalandó (0,1 mm távolság, 10% flow, 20 mm/s kiindulás). Prime tower engedélyezett, a tálca jobb oldalán üres terület maradt. Csak az első 1,2 mm-en szükséges clear filament. A Bambu Studio verziójától függően a profil és objektum-felülírások importja ellenőrizendő. Ha a projekt nyitásakor figyelmeztetés jelenik meg, válaszd ki a P1S 0,2 mm-es profilt, és ellenőrizd a vasalást az előlap objektumon (Minőség → Vasalás → Legfelső felület). Szeletelés után nézd át a színváltást, az átlátszó részeket és a nyak/gallér kis túlnyúlásait. A filamentek legyenek egymással kompatibilis, töltőanyag nélküli PETG és átlátszó PETG, a tényleges AMS slotokra átirányítva. Az FDM átlátszó felület nem azonos a víztiszta üveggel; optikai próba javasolt. A hő és a nyomtatás helye függvényében megfelelő anyagot használj.

## Szerelés

1. Nyomtass próbaként nyakat és gallért, ellenőrizd a beakasztást; ha kell, állítsd a belső átmérőt.
2. Húzd a gallért a nyakra **a ház felőli oldalról**. Szárazon tolható be a breakout a nyak hátulja felől; ellenőrizd a 10 mm kiállást és a PCB végütközőket.
3. Szereld a hátlapba a panelt, kösd be a COM USB-C kábelét, biztosítsd a tehermentesítést. Az USB-A PCB-re forrasztott kábel ne feszüljön. A 24 mm-es merev szakasz után a breakout hátsó pontjáig névlegesen 15,9 mm kábelhely marad.
4. Tüskesor nélkül pattintsd az OLED-et a keretbe; ne feszítsd az üveget. Huzalozás után ellenőrizd az előlap ablakát, LED központosságát és a szabad szerelési hézagokat.
5. Illeszd rá a keretet és az előlapot; négy 4,5 × 20 mm-es csavarral kézzel húzd meg. Ellenőrizd a nyak megtartását, csatlakozást, majd a LED, OLED és Wi-Fi működését.

## Reprodukálás, digitális ellenőrzés

```sh
python make_3mf.py
python preview.py  # NumPy és Pillow
# Példa külön gallérváltozatra:
openscad -o collar_tight.stl -D 'part="collar_tight"' enclosure.scad
```

A generátor ellenőrzi az összes háló zártságát, orientációját, összefüggőségét, pozitív térfogatát és a tálcára helyezés ütközésmentességét; a `check_geometry.scad` a szerelési burkolók közötti térfogati ütközéseket vizsgálja (az élérintkezés szándékos). A fájl nem lett tényleges Bambu Studio alkalmazásban megnyitva/szeletelve ebben a környezetben, és fizikai próba sem történt. Első nyomtatás: M1 illesztési ellenőrzés.
