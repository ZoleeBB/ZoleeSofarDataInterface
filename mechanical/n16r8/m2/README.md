# Zolee Sofar Gateway — N16R8 M2, egybeépített felső héj

Ez az M1 mért mechanikai tervének nyomtatásra módosított változata, a tulajdonos kérésére. A korábbi M1 és a korábbi prototípus **változatlanul megmarad**; a beépítési méreteket lásd az [M1 részletes leírásában](../measured/README.md).

![M2 CAD előnézet](preview.jpg)

## Nyomtatható projekt

[Zolee_Sofar_Gateway_M2.3mf](Zolee_Sofar_Gateway_M2.3mf) — Bambu Studio, P1S, egy 256 × 256 mm-es tálca, **4 objektum, 6 háló, 2 filament**. Az átlátszó elemek külön anyagú résztestek ugyanazon felső héj objektumon belül: nem külön nyomtatott alkatrészek. A doboz két héjból áll; a felső külső felület, OLED-tartó és LED-baffle egyetlen összefüggő sötét test.

- Külső méret 50 × 124 × 30 mm, négy 4,5 × 20 mm-es süllyesztett facsavar.
- OLED-ablak 28,1 × 15,6 mm, LED-ablak Ø6,5 mm; mindkettő 1,2 mm vastag.
- **A kijelző és a gravírozás felfelé néz** a tárgyasztalon; az alsó belső felületet támasz nyomtatja alá. A 0,5 mm-es gravírozás megmaradt.
- A perem a tálca síkján fekszik. A központosító nyelvek a hátlapra kerültek, a vájatok a felső héjba. Az OLED rögzítői, a nyak, a gallér, a kábelhely, a csavar- és panelméretek nem változtak.
- Az eredeti LED-baffle túllógott az illesztési síkon. A cső M2-ben az illesztési síkig ér, 13,8 mm hosszú, az alsó belépője enyhén kiszélesedő (belső Ø6,5–7,2 mm). Így a héj pereme és a cső stabilan a tálcán indul; csak a felső 1,2 mm átlátszó. A LED és a cső között nagyobb légrés van, mint M1-ben, ezért a láthatóságot fizikai próbán ellenőrizd.

## Bambu Studio beállítások

| Beállítás | M2 kiinduló érték |
|---|---|
| Fúvóka / rétegvastagság | 0,2 / 0,12 mm |
| Átlátszó ablak / LED | 100% kitöltés, 10 felső és 10 alsó réteg |
| Felső felületi sebesség | 15 mm/s |
| Belső tömör kitöltés (ablak) | 18 mm/s |
| Falak sebessége (ablak) | 20 mm/s |
| Hídfelület sebessége | 12 mm/s |
| Vasalás | Legfelső felület, 15 mm/s az ablakon, 0,10 mm osztás, 10% flow |
| Támasz | Normál, automatikus, a felső héjon |
| Felső és alsó Z-hézag | **0,24 mm** (2 réteg) |
| Támasz felületének rétegei | **2** |
| Támasz felületi vonaltávolság | **0,5 mm** |
| Támasz XY-hézag | **0,4 mm** |
| Támasz alapmintázat távolság | 3 mm |
| Támasz / érintkező anyag | Sötét PETG (1. filament) |

A ritkább támaszfelület és a két rétegnyi rés szándékosan a könnyű eltávolítást helyezi előtérbe, így a kijelző belső oldalának optikai simasága nem garantált. A támogatásnak a teljes belső tetőt, OLED-ablakot és az üreges LED-cső ablakát is alá kell érnie; ellenőrizd ezt a szeletelő előnézetében. A támasz a ház nyitott alsó oldalán keresztül hozzáférhető. A baffle kis nyílásából vékony csipesszel óvatosan távolítsd el a támaszt, az 1,2 mm-es ablakot ne feszítsd. A filament fajtájától függően a PETG-támasz így is tapadhat, ezért ez nem fizikai próbával igazolt beállítás.

A projekt a felső héjra és az átlátszó részekre objektum-/alkatrészszintű felülírásokat tartalmaz. Bambu Studio import után ellenőrizd a **Tárgyak** nézetben; ha a program verziója elveti a felülírást, kézzel alkalmazd a táblázat értékeit. A nyomtatási előnézetben nézd meg a támasz, felső optikai ablakok, filament és sebesség színezését. A másik három objektumra a támasz ki van kapcsolva; a projekt általános automatikus támasza bekapcsolva marad, hogy a felső héj ne legyen támasz nélkül akkor sem, ha objektumfelülírást nem importál a program.

Mivel FDM-mel a nyomtatott ablakban a rétegek, légrések és támasz-nyomok szórják a fényt, a víztiszta eredmény nem garantált. Száraz átlátszó PETG, kompatibilis sötét PETG és lassú nyomtatás ajánlott. Ne melegítsd nyílt lánggal: a vékony rész deformálódhat, elszíneződhet. Ha szükséges, az elektronika beszerelése előtt finom vizes csiszolás/polírozás próbálható, a tényleges filamenthez igazítva.

A geometria ellenőrzésére a `check_geometry.scad` és a `make_3mf.py` szolgál. Nem szeletelt G-code; a Bambu Studio tényleges szeletelése és fizikai próba még szükséges. A kültéri vízzárás továbbra sem minősített; lásd az M1 szerelési és biztonsági leírását.

### Digitális ellenőrzés

Az összes exportált háló zárt, irányított, pozitív térfogatú és összefüggő; a tálcaelhelyezés ütközésmentes. A vizsgált alkatrész-burkolók és a két házfél közt nincs térfogati ütközés. Az optikai anyaghatárok névlegesen közös felületek; a kör alakú LED-ablaknál az STL-pontosítás néhány mikroszkopikus hálószilánkot okoz a Boole-metszetben (összesen kb. 0,0001 mm³, nyomtatási felbontás alatti), a téglalap alakú OLED-ablaknál nincs térfogati metszet. A 3MF ZIP/XML szerkezete és az optikai/support felülírások ellenőrizve. Tényleges szeletelés és nyomtatás nem történt.
