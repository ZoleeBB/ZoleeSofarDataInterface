# Zolee Sofar Gateway — M3, fóliaablakos előlap

[**Aktuális Bambu Studio 3MF**](Zolee_Sofar_Gateway_M3_Edge.3mf)

A 2026-12-29-i, tulajdonos által módosított háromtálcás Bambu P1S projektből készült. A hátlap (a hozzáadott erősítő kockákkal együtt), USB nyak, hollandi, elhelyezésük és objektumbeállításaik változatlanok. A felfelé és élére állított korábbi geometriához referenciaként megmaradt az [M2](../m2/README.md) és a régi M3 generátor (más fájlnévvel).

## Előlap

- Az előlap nyomtatáskor a külső oldalával lefelé fekszik a tárgyasztalon, a tulajdonos beállítása szerint.
- A Zolee Sofar Gateway felirat 0,5 mm mély gravírozása külön fehér PETG résztesttel síkba van töltve. A betűk nem kiemelkedők és nem külön nyomtatandók.
- A nyomtatott OLED lencse elmarad. A 28,1 × 15,6 mm-es látható nyílásba belülről **32 × 18,6 × 0,3 mm-es** víztiszta fóliát kell vágni. A téglalap alakú fészek 32,4 × 19,0 mm, a fedél belső síkjába 0,4 mm mély, a megmaradó külső perem vastagsága 0,8 mm.
- A fóliát először szárazon illeszd be. A peremre használj minimális mennyiségű, a műanyaghoz megfelelő, nem párásító ragasztót vagy vékony kétoldalas optikai ragasztószalagot, a nyílásra ne kerüljön. A 0,3 mm fóliához kb. 0,1 mm ragasztóréteg hely jut; a kijelző üvegének névleges síkja a fólia belső síkjába esik. Ne kényszerítsd az üveget a fóliára; vastagabb ragasztó esetén ellenőrizd a felfekvést.
- A kijelzőpanel 27,5 × 28 × 1,2 mm. A négy bepattintó fül függőleges szára oldalanként 1 mm-rel kifelé mozdult. A keskeny, kúpos horog névlegesen 0,2 mm-rel ér a PCB széle fölé. A támaszok 0,65 mm-rel közelebb viszik az OLED üvegét a fedélhez. A felhasználó által hozzáadott magas első erősítő kockák helyett 4 alacsony, integrált gyökerősítő készült, hogy a fül felső része hajolhasson.
- A 6,5 mm-es, 1,2 mm vastag LED ablak geometriája és helyzete változatlan; külön átlátszó PETG anyaghelyet kapott. A ház és a fehér felirat is PETG legyen.

## Bambu P1S nyomtatás

1. Első tálca: előlap (1: fekete, 2: fehér, 3: víztiszta PETG). A 0,4 mm-es fúvóka megmaradt, az előlap objektumspecifikus rétegmagassága 0,16 mm; a többi tálca eredeti 0,24 mm-es profilja megmaradt.
2. Ellenőrizd az AMS szín-hozzárendeléseket és a tényleges filamentprofilt. A fehér betűknek és a nyomtatott LED-ablaknak a külső síkban kell megjelenniük; az OLED-nyílásnak üresnek kell maradnia. Tisztítótorony szükséges a színváltáshoz. A fólia nem nyomtatandó.
3. Ellenőrizd a támaszokat és az esetleges támaszmaradványokat a fóliafészekben és a füleknél; finoman távolítsd el azokat. Elsőként csak az előlapot nyomtasd, és az OLED-et ragasztás előtt próbáld be.
4. A fóliafészek és a kampók digitálisan ellenőrzöttek, de a nyomtatott PETG rugalmassága és az illesztés a tényleges méretpontosságtól függ. A ház vízzárása nem minősített.

## Szerkeszthető forrás és digitális ellenőrzés

- [enclosure_foil.scad](enclosure_foil.scad): az előlap paraméteres geometriája.
- [update_foil_3mf.py](update_foil_3mf.py): a módosított 3MF-ből regenerálja az előlapot és a szövegbetétet (OpenSCAD, Python, NumPy, Pillow, lxml); a többi három objektum hálóját és a build-transzformációkat változatlanul hagyja.
- Használat: `python update_foil_3mf.py Zolee_Sofar_Gateway_M3_Edge.3mf uj.3mf`.
- Ellenőrzés: zárt, következetesen orientált háromszöghálók, 50 × 124 × 15 mm-es előlap, 0,5 mm-es betűbetét, 3 tálca, eredeti hátlap/USB/hollandi hálók és pozíciók. A fólia és az OLED névleges méretű befoglaló teste nem ütközik a héjjal.
- Bambu Studio szeletelés és valódi nyomtatási próba nincs igazolva.
