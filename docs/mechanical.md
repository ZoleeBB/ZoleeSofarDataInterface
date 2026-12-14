# Mechanikai prototípus (Bambu Lab P1S)

A 3MF 5 külön tálcát tartalmaz: 1. három hollandi (23,0 / 23,2 / 23,4 mm); 2. szerelőnyak; 3. hátlap; 4. OLED előlap; 5. külön átlátszó ablak. 0,4 mm fúvóka, próba PLA. Az összeállítás névleges burkolata 36 × 80 × 24 mm a csatlakozó nélkül. Az antenna belül, a ház alsó részében; a fém résztől és vezetékektől távol.

## Felmért, illetve feltételezett méretek
- Eredeti hollandi: 30 mm kulcsnyílás, 32,5 mm csúcsátmérő, 12 mm magas, 23,2 mm belső átmérő; 2 szemben álló fül, egy szinten, 3 mm széles, 1,1 mm benyúlás, 1 mm vastag, 0,5 mm-re a felső síktól.
- Talp 20 mm; a dugó ebből 10 mm-t, a hollandi felső síkjából 4 mm-t áll ki. Tervezett nyak talpa a hollandi teteje alatt 6 mm.
- Névleges panelméret: XIAO 17,8 × 21 mm, kijelző 27,3 × 27,8 × 3,7 mm, USB modul teljes 15 × 30 × 6 mm.
- HW-027 panel mechanikai mérete nem dokumentált a bolti oldalon: a 16 × 12 mm-es klipszelhető hely **becslés**, a panel pontos mérete, a PCB vastagsága, csatlakozók/forrasztás magassága, kijelző aktív területének pozíciója és az adapter USB dugójának kiállása a kézhezvétel után megmérendő.
- A forgó gallér alsó 20,6 mm-es pereme és a nyak 22 mm-es fogóválla saját konstrukció. Nem gyári méret. A 16 × 1,2 mm O-gyűrű horony előzetes: az inverter tömítőfelületén ellenőrizni kell. Az eredeti kisebb radiális hézagot nem szabad erőltetni.

## Összeszerelés
1. Először csak az 1. tálca három próbahollandiját nyomtasd, kapcsolódó elektronika nélkül. A gyártó előírása szerint biztonságosan áramtalanított készüléken kézzel, erőltetés nélkül próbáld az illesztést. A 4 mm kiállást és fülmagasságot ellenőrizd; ha bármelyik szorul, ne használd.
2. A kiválasztott hollandi alsó peremét a külön nyak alsó végéről húzd fel, a nyak vállán akad fenn. A nyak hornyát a két héj végfalába illesztjük. Szabadon forogjon, a USB-A dugó ne forogjon vele.
3. A USB-A kifejtőpanelt a nyakban pontosítandó váll és a hátlap klipszei tartsák, tengelyirányú terhet a műanyag nyak viselje, ne a forrasztás. Az elektromos protokoll tisztázásáig csak száraz mechanikai próba. A PCB áramköreihez ne érjen kampó. A két panel pozíciója a megadott méretekre készült; ellenőrizd az illesztést és vezetékhajlítási sugarat.
4. A kijelző a front burkolat belsején lévő négy kampóba kerül, a nyílás felé nézve. Ne terheld az OLED üveget. Az ablakot kívülről a süllyesztésbe illeszd; 0,8 mm valóban átlátszó polikarbonát lap jobb optikát ad, mint FDM. A 3MF külön, 0,8 mm-es PETG / clear prototípusablakot is tartalmaz. Peremén folyamatos kompatibilis ragasztó/tömítő (pl. elektronikai, semleges kötésű szilikon); nem ragasztható közvetlenül az OLED-re.
5. A hátlap peremén 0,55 mm mély csatorna tömítőzsinór/bead számára. A nyak körül és az USB átvezetésnél külön tömítést kell kialakítani; a nyak belső ürege nem lehet vízút. 4 × M2.5 kb. 18–22 mm csavar (próbáld ki előbb a hosszúságot, a hátlap furata 2,05 mm-es előfurat). Ne húzd túl. A csavarfejeket és optikai ablakot is tömíteni kell. Kültéri végső anyag ASA, az ablak lehet PC; PLA csak próba.
6. Minden tömítés után **elektronika nélküli** száraz illesztés és vízbehatolás-próba; nincs IP65/IP67 minősítés. Ellenőrizni kell UV, üzemi hő, párakicsapódás, anyagkúszás és csatlakozó mechanikai terhelés kockázatát. Kültéri inverterre csak igazoltan megfelelő, tömített konstrukció kerülhet.

## Nyomtatási javaslat
Próba: 0,16 mm réteg, 5 fal, 25% gyroid, a hollandin 100% vagy 5+ fal. A fülek 1 mm vékonyak: ellenőrizd a szeletelő előnézetet és az illeszkedést. A hollandi felső síkja a tálcán fekszik; az esetleges támaszok szükségességét szeleteléskor ellenőrizd. Az átlátszó ablak külön tálca: tiszta, megfelelően szárított átlátszó anyag, teljes kitöltés; a nyomtatott átlátszóság nem garantált. A projekt 3MF geometriai többtálcás csomag; a Bambu Studio konkrét filamentprofilját nyomtatás előtt válaszd ki. Nem szeletelt G-code.

## Újragenerálás
OpenSCAD és Python 3; `python mechanical/make_3mf.py`. A `mechanical/meshes` átmeneti mappa törölhető, a generátor szükség esetén újrarenderel. Minden darabot zárt, összefüggő, orientált mesh és pozitív térfogat alapján validál.

## v0.2 – közös tálca, beépített védőablak
Az új `ZoleeSofarDataInterface_one_plate.3mf` egyetlen tálca, 6 objektum / 7 résztest. Egy objektumba csoportosított előlap és 0,8 mm-es ablak, egymásba illeszkedő közös határfelületekkel. Az előlap nyílásának pereme a helyben nyomtatott ablakot mechanikusan körülveszi. Filament 1: minden fekete/opaque test; filament 2: clear, **azonos anyagcsalád** (pl. PETG+PETG). PLA/PETG nem ajánlott szerkezeti kötéshez. A generált csomagban mindkettő PETG; a Bambu Studio-ban állítsd be a tényleges filamentprofilt, ellenőrizd az extruder hozzárendelést, legyen prime tower, rétegenkénti (nem objektumonkénti) nyomtatás. A két anyag közti kötés, FDM ablak átlátszósága és tömítettsége még próba. Rétegek közti szivárgás ellen külön tömítési próba. A korábbi öttálcás csomag a külön lencsés alternatíva; a fenti régi szerelési útmutató arra vonatkozik. 
