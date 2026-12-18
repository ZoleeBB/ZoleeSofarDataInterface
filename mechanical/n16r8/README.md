> **Új, mért M1 konstrukció:** [Zolee Sofar Gateway — N16R8](measured/README.md). Az alábbi korábbi prototípus archivált, fájljai változatlanok.

# N16R8 ház – 44 × 118 × 30 mm, előzetes illesztési prototípus

![CAD előnézet – hátlap, előlap optikai ablakokkal, hollandi és nyak](preview.jpg)

A két héj és a mért hollandi/nyak geometria egyetlen P1S tálcán. A három hollandi 23,0 / 23,2 / 23,4 mm közül csak az egyik szükséges a végén; az első nyomtatásnál a gallér-illeszkedés ellenőrzése érdekében maradt mindhárom.

- N16R8 PCB: feltételezett 28 × 57 mm PCB, a túlnyúló alkatrészekkel max. kb. 64 mm helyet hagytunk. A pontos HESTORE darab mérete még mérendő. Pozíciója a hátlapban, komponensoldal az előlap felé, USB-C aljzatok az inverter felé. Négy bepattanó éltartó, két végütköző, vezetéktartó fülek.
- A kijelző az előlapban, saját négy bepattanó kampóval, alacsonyabb hosszirányú pozícióban. A panel és OLED külön síkon van. A névleges PCB alapmagasság 4,8 mm, vastagság 1,6 mm. 5,5 mm magas komponenssel a panel felső felülete 11,9 mm; a szemközti OLED hátoldala névlegesen min. 18,7 mm-re van a hátlap külső síkjától (kb. 6,8 mm tartalék). A tüskesorokat nem kell beforrasztani; rövid, lapos vezetékeket használj, végleges méréssel ellenőrizd az érintkezésmentességet.
- A két USB-C aljzat előtt, a nyak belső térfeléig kb. 40 mm szabad kábelterület. Kis/közepes egyenes USB-C dugó, rövid hajlékony adatkábel; a konkrét dugó hosszát ellenőrizd. A végleges kialakításban a gyári COM-aljzatba dugott USB-C adatkábel marad; közvetlen forrasztást a tulajdonos elvetette.
- RGB: prototípus a GPIO48 LED-jéhez, átmérő 6 mm-es átlátszó fényvezető, 8 mm-es külső síkú perem. A LED és az OLED egymás vetületén kívül: a LED középpontja névlegesen y=5,5 mm, OLED y=-25 mm. Átlátszó rész az előlappal egy multipart objektumban, külön filamenttel, a kijelző ablaka ugyanígy. A 15 mm-es, sötét baffle/clear fényvezető vége nem ér hozzá a panelhez (névlegesen min. 3,1 mm a legmagasabb alkatrészig).
- A LED tényleges x/y pozíciója nem gyárilag méretezett; a CAD paramétere `led_board_x=7.5`, `led_from_usb_edge=9`. A front tükörkoordinátája automatikus. Mérd a LED középpontját a PCB középvonalától jobbra/balra (x), illetve az USB-s PCB élétől az antenna irányába (y), plusz a LED tetejének magasságát. Ezeket a két paramétert, a PCB méretét és a szükséges fényvezető hosszát módosítva generálható a pontosított 3MF. Első nyomtatás előtt ellenőrizendő a LED x/y helyzete, a klipszek üres PCB élfelülete és a kábelméret.

## Egy tálca, két anyag
Filament 1: burkolat, nyak, gallérok; filament 2: clear OLED ablak (0,8 mm) és RGB fényvezető. Mindegyik ugyanazon anyagcsalád (például PETG + clear PETG) – nem különálló behelyezendő lencsék. A Bambu Studio-ban rendeld hozzá a tényleges AMS slotokat, ellenőrizd a prime tower és az elülső részek rétegelőnézetét. Az FDM átlátszóság nem azonos a víztiszta üveggel; elszíneződhet/szórhat, és nem garantált az anyaghatár vízzárása. A tömítőhorony, a neck/O-gyűrű, az USB átvezetés és a csavarfejek külön tömítést igényelnek. M2.5 csavarhossz az új 30 mm héjhoz pontosítandó, túl hosszú csavar ne fúrja át a hátlapot. A gyári csatlakozóval csak áramtalanított, elektronika nélküli próba. Következő lépés a száraz illesztés, majd vízteszt elektronika nélkül. Kültéri használatra UV-, hő- és vízálló kivitel igazolása szükséges; nincs IP-minősítés.

## Generálás
```sh
python mechanical/n16r8/make_3mf.py
```
OpenSCAD és Python 3; ellenőrzi a mesh zártságot, irányítottságot, pozitív térfogatot, egy tálca határait és objektumok közötti távolságot. Nem szeletelt nyomtatási fájl.
