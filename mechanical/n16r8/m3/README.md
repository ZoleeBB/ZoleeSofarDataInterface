# Zolee Sofar Gateway — M3 Edge

[**M3 — élére állított felső héj, Bambu Studio 3MF**](Zolee_Sofar_Gateway_M3_Edge.3mf)

Alternatíva a változatlan [M2 felfelé néző előlapos projekthez](../m2/Zolee_Sofar_Gateway_M2.3mf). A [korábbi M1](../measured/README.md) is megmarad. Az M3 nem méretmódosítás: a hat háló bitazonos az M2 hálóival, beleértve a gravírozást, az OLED- és LED-ablakot, a rögzítőket, a hollandi nyakat és csavarfuratokat. A négy objektum egy tálcán maradt; a felső héj és a két átlátszó rész közös, három résztestes objektum. Az ablakok továbbra is 1,2 mm vastagok.

## Tájolás

A felső héj 90°-kal a 124 mm hosszú oldala mentén elfordul, így a tálca feletti magassága 50 mm, a helyigénye 15 × 124 mm. A függőleges külső előlap a tálca −X irányába néz. Az OLED ablak 10,95–39,05 mm, a LED ablak 26,10–32,60 mm magasan van; a LED teljes nyomtatási magassága az OLED tartományán belülre esik, tehát önmagában nem hosszabbítja meg a kétszínű rétegek szakaszát. 0,16 mm-es réteggel körülbelül 176 kétszínű réteg várható (nem pontos filamentcsere-szám, amely a szeletelőtől függ). A jobb oldali tálcaterület szabadon marad a szeletelő által elhelyezett tisztítótornynak.

## Nyomtatási profil — Bambu Lab P1S, 0,4 mm-es fúvóka

| Tétel | M3 Edge |
|---|---|
| Filament 1 / 2 | Prof. Lab szürke PETG / átlátszó PETG, Generic PETG alap |
| Rétegmagasság / első réteg | 0,16 / 0,20 mm |
| Normál falak / kitöltés | 5 fal, 20% gyroid, 5 felső/alsó réteg |
| Felső héj és optikai ablakok | **100% tömör**, egyenes vonalas; az objektum egészére is 100%, hogy alkatrész-felülírás elvetésekor se legyen üreges az ablak |
| Külső / belső fal, felső héj | 20 / 25 mm/s; ablak 20 / 20 mm/s |
| Héj / ablak tömör kitöltése | 20 / 18 mm/s |
| Más tárgyak külső/belső fal | 45 / 60 mm/s |
| Híd sebessége (felső héj) | 15 mm/s |
| Stabilitás | 10 mm külső perem, 0,1 mm hézag; a többi tárgy 3 mm |
| Fal gyorsulása / első réteg | 1000 / 500 mm/s² |
| Támasz | Normál, 30° küszöb, csak a felső héj objektumon; nem csak a tálcáról |
| Támasz Z-hézag / XY-hézag | 0,32 / 0,45 mm |
| Támasz érintkező rétegek / vonaltávolság | 2 / 0,6 mm |
| Támasz alapmintázat / anyag | 3 mm, filament 1 |
| Fúvókahőfok | 240 °C szürke, 245 °C átlátszó; első réteg 245 °C |
| PEI tárgyasztal | 80 °C |
| Max. térfogatáram | 6 / 3 mm³/s |
| Alkatrészhűtés | 25–50% / 15–30%, hidaknál magasabb; első 3 réteg kikapcsolva |
| Vasalás | Ki; függőleges előlapot a vasalás nem tud kezelni |
| Tisztítótorony | Be, 35 mm; ürítés a tárgyba, kitöltésbe és támaszba kikapcsolva |
| Öblítés, szürke → átlátszó / átlátszó → szürke | 500 / 180 mm³, óvatos kiinduló érték; a tényleges színekhez igazítható |

Az M2 0,2 mm-es fúvókája helyett a 0,4 mm-es fúvóka és a 0,16 mm-es magasság itt tudatos kompromisszum: kevesebb réteghatár/filamentcsere, szélesebben lerakott szálak és még mindig finom függőleges felület. Az ablak minőségéhez száraz filament, a szürke pigment teljes kiöblítése, és megfelelő áramlási kalibráció szükséges. A beállítások a két Prof. Lab anyaghoz induló értékek, nem fizikai kalibrációval igazolt végleges értékek. A sötét és átlátszó PETG azonos anyagcsalád legyen. A tömör felső héj valamivel több anyagot használhat; a többi alkatrészt nem kell 100%-ra tölteni.

## Szeletelés előtt és után

1. A projekt megnyitásakor válaszd a P1S 0,4 mm fúvókát (a nyomtatóban is ez legyen), rendeld hozzá a két PETG tekercset az AMS helyeihez. Ne válassz PLA profilt.
2. A Tárgyak nézetben ellenőrizd a felső héj 100%-os kitöltését, 10 mm-es peremét, lassú falait és támaszait; ha a Studio valamelyik felülírást nem importálja, add meg a táblázat szerint. Ne használd az automatikus tájolást.
3. Az öblítési párbeszédablakban ellenőrizd az irányonkénti értékeket, illetve a tisztítótorony helyét. A szürke → átlátszó értéket csak színtiszta eredmény esetén csökkentsd. A két anyag legyen megfelelően szárított.
4. A szeletelési előnézetben nézd meg, hogy mindkét ablak végig tömör, függőleges, az átlátszó részek a 2. filamentet használják, és a támasz a belső vízszintes túlnyúlásokhoz kerül, nem takarja végig a függőleges optikai felületet. A felső hosszú oldalfal, a csavarvezetők és a vízszintesen fekvő LED-fénycső belső túlnyúlásai továbbra is igényelhetnek támaszt; hozzáférésük a nyitott oldal felől lehetséges. Ne indítsd el a nyomtatást, ha a támasz vagy tisztítótorony ütközik. A slicer által megadott időt és anyagigényt hasonlítsd az M2-höz.

A függőleges ablakon kevesebb támasznyomra számítunk, de az FDM rétegvonalak megmaradnak, ezért a víztiszta átlátszóság nem garantált. A ház kültéri vízzárása nem minősített.

## Digitális ellenőrzés és reprodukció

`python make_3mf.py` — a testvérkönyvtárban lévő eredeti M2 3MF-ből, csak Python standard könyvtárral készít M3-at. Ellenőrzi a ZIP/XML-t, a hat mesh és a lokális komponens-transzformációk azonosságát, a valódi merev (det=+1) elforgatást, a többi három tárgy helyzetét, a tálca/perem befoglaló dobozainak ütközésmentességét, az 1,2 mm-es függőleges ablakokat és a két darab 100%-os optikai felülírást. Az eredeti M2 fájlt nem írja felül. A tényleges Bambu Studio-szeletelés és fizikai próba még szükséges; ezen a környezeten nincs Bambu Studio CLI.
