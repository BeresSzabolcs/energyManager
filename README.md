# energyManager
Arduino MEGA based heating, solar collector and hot water circulation manger system

!!! FONTOS !!! Az itt szerzett információt mindenki csak a saját felelősségére használja! A szerző semmilyen felelősséget nem vállal a fűtésvezérlőre visszavezethető károkért, legyen az bármilyen természetű. Egy ház fűtése veszélyes üzem. Ha valaki nem 100%-ban biztos a saját tudásában, ha nem képes átlátni a leírtakat, ne kezdjen bele ebbe a projektbe.

Fűtésvezérlő dokumentációja

A dokumentum tartalmazza a vezérlőmodul teljes hardveres és szoftveres anyagát a nyáktervtől a felhasználói interfaceig.

__TARTALOM__

[I. A vezérlőrendszer bemutatása](#i)

[II. A fűtési rendszer működésének elvi ábrája](#ii)

[III. A rendszer kezelése.](#iii)

[IV. Fűtésvezérlés](#iv)

[V. A kollektor rendszer működésének elvi ábrája](#v)

[VI. Kollektor vezérlés](#vi)

[VII. HMV keringetés](#vii)

[VIII. Perifériák telepítése](#viii)

[IX. PC telepítése](#ix)

<a id="i"></a>
## I. A VEZÉRLŐRENDSZER BEMUTATÁSA

Az eszköz egy Arduino MEGA alapra épített mikrokontrolleres szabályozó rendszer, ami egyidejűleg szabályozza a fűtés, a napkollektor és a melegvíz keringetéshez szükséges perifériákat. A vezérlő puffertartállyal ellátott __radiátoros__ fűtési és használati melegvíz (továbbiakban: HMV) rendszerekhez lett tervezve. A vezérlőegység kiegészíthető egy szerver PC-vel, ami eltárolja az előzmények adatait, illetve távolról is vezérelhetővé válik a berendezés.

Működési feszültség: a vezérlőmodul képes működni AC 110V és AC 230V-os 50Hz-es hálózatról is. A szivattyúk és egyéb perifáriáknak is illeszkedniük kell a helyi hálózathoz. 

Ez a vezérlőmodul három alegységet foglal magába. 
1. Fűtésvezérlés. A fűtéstartály menedzselését végzi. A beállított szobahőmérséklet eléréséhez és stabilan tartásához kiválasztja az optimális vízhőfokot, hogy ne kapcsolóüzemben, hanem a kimenő vízhőfok modulálásával tartsa fent a kívánt hőmérsékletet, illetve menedzseli a fűtéstartály melegítését.
2. Napkollektor rendszer menedzselése. Ez a modul nem a hagyományos glykolos, hanem Drain-Back, vagy visszafolyós rendszerű kollektorhoz lett tervezve. Mint ilyen, a hagyományos rendszerrel is képes együttműködni.
3. Melegvíz keringetés vezérlése. A használati melegvíz (továbbiahban: HMV) tartály szivattyúvezérlése. Használatával melegen tarthatóak a HMV csövek a magasabb komfortért.

<a id="ii"></a>
## II. A FŰTÉSRENDSZER MŰKÖDÉSÉNEK ELVI ÁBRÁJA

![kép](images/futes.drawio.svg)

<a id="iii"></a>
## III. A RENDSZER KEZELÉSE (UI)

A fűtésvezérlő beállításait két módon lehet módosítani. 
1. Lokálisan a vezérlőn található LCD kijelző és az alatta található navigáló gombok segítségével.
2. A webes felhasználói felületen keresztül.

__Navigáló gombok és LCD__

Az LCD kijelző alaphelyzetben sötét, nem jelenít meg adatokat. A navigáló gombok bármelyikének megnyomására éled fel a kijelző.
A navigáló gombokkal fel, le, jobbra és balra lehet navigálni. A fel és le gombokkal a menüpontok között lehet haladni. A jobbra és balra gombokkal lehet belépni egy menübe, vagy beállítani egy változó értékét. A főmenübe navigálva az LCD háttérfénye 10 másodperc inaktivitás után lekapcsol. Az almenükben maradva a kijelző nem inaktíválódik.

__Webes felület__

A webes felületen az allData.php oszt meg részletes információkat a rendszer állapotáról, ahol minden beállítási lehetőség is elérhető.

__RESET__

A vezérlőegység paneljának jobb felső sarkában található egy fizikai RESET gomb. Ennek megnyomása után az egész rendszer újraindul. Teljes újraindításkor érdemes resetelés előtt hihúzni az USB kábelt a mikrokontrollerből, mert a hozzá kapcsolt számítógép képes tápfeszültség alatt tartani a perifériákat a reset időtartama alatt is. 

<a id="iv"></a>
## IV. FŰTÉSVEZÉRLÉS

A fűtésrendszer főbb elemei:

1. Vezérlőmodul
2. Puffertartály
3. Fűtés köri szivattyú
4. Keverőszelep (24V tápfeszültséggel, 0-10V-ig állítható szelepállással, pl. Siemens SSB161.05HF)
5. Elektromos fűtőbetét (opcionális)
6. NTC érzékelők (10kΩ THT 3977K ±1%)
7. Nyomásátalakító (5V tápfeszültség, 0.5 V - 4.5 V <-> 0 bar - 10 bar méréstartománnyal)

NTC érzékelők listája:
1. Szobahőmérő. (current_temp) Pozícionálás: a lakórészben kell elhelyezni, egy termosztáthoz hasonlóan. 1m - 1.5m magasságban, napsugárzástól, radiátortól és egyéb hősugárzó eszközöktől védve.
2. Külső hőmérő. (outer_temp) Pozícionálás: az épületen kívük kell elhelyezni 1m - 1.5m magasságban, lehetőleg az épület északi oldalán, védve a napsugárzástól.
3. Kimenő cső hőmérő. (heater_outgoing_temp) Pozícionálás: a felszálló ági fűtéscsőre kell elhelyezni, a keverőszelep és a szivattyú után, a visszacsapó szelep elé.
4. Visszatérő cső hőmérő (heater_incoming_temp) Pozícionálás: a leszálló agi fűtéscsőre kell elhelyezni, még a keverőszelep és a tartály elosztása elé.
5. Visszatérő cső hőmérő 1. strang ---> elavult. A panel módosítva lett, a helyére a fűtés nyomásmérője lett elhelyezve. 
6. Visszatérő cső hőmérő 2. strang ---> elavult. A panel módosítva lett, a helyére a kollektor kimenő ágának a nyomásmérője lett elhelyezve. 
7. Visszatérő cső hőmérő 3. strang ---> elavult. A panel módosítva lett, a helyére a HMV tartály nyomásmérője lett elhelyezve. 
8. Fűtéstartály hőmérő. Pozícionálás: a fűtéstatály felső szegmensében, merülőhüvelyben kell elhelyezni.
9. Fosszilis kazán hőmérő. Pozícionálás: a kazán kimenő, meleg oldali csövére kell elhelyezni, a puffertartályhoz közelebb. (A kémény sugárzó hőjétől távolabb a nagyobb pontosságért)

A fűtésrendszer üzemmódjai:
1. Automata üzemmód
2. Kézi üzemmód. 

Automata üzemmódban a rendszer mérlegel és az optimális fűtési üzemmódot használja. 

Kézi üzemmódban a felhasználó dönti el, hogy melyik fűtési forrás legyen aktív. 
__Fontos__: A vezérlőmodul kézi üzemmód esetén nem változtat a beállításain addig, amíg minden szenzoradat a megfelelő. Amennyiben hibát, túlmelegedést vagy túlnyomást érzékel, bekapcsol a vészhelyzeti- és hibakezelés szekcióban taglalt hibakezelés, ami az automatika bekapcsolása nélkül is változtathat a rendszer pillanatnyi beállításain. Ilyenkor rendszerint az adott veszélyhelyzetet igyekszik elkerülni és annak megfelelően jár el. Túlmelegedés esetén lekapcsolja a gázkazánt (ha aktív), kinyitja a tartály szelepét és bekapcsolja a keringető szivattyúját, hogy mihamarabb visszahűtse a rendszert. Fagyveszély esetén elindítja a keringetést, hogy áramlást biztosítson és elkerülje a csövek befagyását, stb. A részletes vészhelyzeti és hibakezelési protokoll az __[emergyManager.ino 618. - 763.]__ soráig van taglalva.

__Karbantartást kizárólag leáramtalanított állapotban végezzünk!__

A fűtés forrásai a következők:
1. Gázkazán üzem
2. Zöld üzem

Automata üzemmódban a vezérlő dönti el, hogy melyik forrást használja a fűtéshez. Amennyiben zöld üzemről képes elérni, vagy fenntartani a kívánt hőmérsékletet, a zöld üzemre kapcsol. Ha a tartály hőmérséklete alacsonyabb, mint a kalkulált cél kimenő hőmérséklet, a rendszer átvált gázkazán üzemre. 

__Gázkazán üzemben__ a gázkazán látja el a fűtési közeg melegítését. A hatékonyság növelése érdeklében a vezérlő figyeli a visszatérő cső és a tartály hőmérsékletét és azt a forrást állítja a gázkazán bemenetére, amelyik felől a melegebb fűtőközeget tudja biztosítani. Gázkazán üzemben a külső keringető szivattyú nem üzemel. A vezérlő átadja az irányítást a gázkazán termosztátjának. 

A __Zöld üzemi__ fűtés egy hőmérséklet modulált fűtési mód. A keringetőszivattyú állandó működése mellett a kimenő hőmérséklet változtatásával éri el és tartja fent a kívánt hőmérsékletet. __[energyManager.ino 1785-1951]__


__A tartály felfűtése__

A tartály felfűtése háromféle módon lehetséges. 
1. Fosszilis energiával. Bármilyen fa, szén, pellet, stb. kazán segítségével. (Elsődleges fűtési mód)
2. Napkollektor által (Amennyiben a melegvíztartály már meleg, a kollektor a fűtésrendszer vizét melegíti tovább.)
3. Elektromos fűtőbetéttel.

__Fosszilis kazán használata__

A tartály felfűtésének elsődleges módja egy külső kazán használata. Ezt be lehet közni a tartályba gravitációs és szivattyú által vezérelt módon is, de ezt a szivattyút nem tudja a vezérlőpanel megvezérelni. Ezt egy külső termosztát (pl. csőtermosztát) segítségével könnyedén megtehető. A tartály felfűtése közben a vezérlő lekapcsolja az elektromos fűtőbetét kimenetét. A tartály felfűtésénél ügyelni kell, hogy a tartályt ne melegítsük fel jobban, mint 80°C. 80°C alatt a bypass szelep csak annyi melegvizet kever hozzá a visszatérő fűtés folyadékához, hogy fent tudja tartani a cél kimenő hőmérsékletet. 90°C elérése esetén a vezérlő vészüzemi protokollja elindul, visszanyitja a bypass szelepet a tartály irányába és igyekszik megszabadulni minden hőtől, amíg a tartály hőmérséklete a biztonságos érték alá nem csökken.

__Napkollektor használata__

A napkollektor alapértelmezetten használati melegvizet készít. Téli időszakban nem képes elegendő energiát biztosítani a fűtéshez, de a nyári időszakban a fűtési tartályt használva képes visszahűteni magát a rendszer a nap végén. A használatával csekély energiamegtakarítás érhető el, ha csak a fűtési rendszert vesszük alapul.

__Elektromos fűtőbetét vezérlése__

A fűtőbetét kivezérlésének feltétele, hogy az elektromos tartályfűtés bemenet aktív legyen. Így időszakosan vezérelhetővé válik az elektromos fűtés külső termosztát, vagy a B tarifás időszakos áramforrás használatával. Ha a bemenet aktív, a kimenet engedélyezve van és a fosszilis kazán nem melegít (tehát a fosszilis kazán csöve hidegebb, mint a tartály hőmérséklete), a kimenet aktív lesz. __FONTOS!__ A kimenet csak vezérlésre szolgál (TTL jelszint). Külső SSR, vagy relé, vagy kontaktor használata kötelező! __[energyManager.ino 831-859]__
Az elektromos fűtés folyamtos üzemre van tervezve. A tartályt 80.5°C-ig fűti fel, ott lekapcsolja a kimenetét. 80°C alatt a kimenet automatikusan visszakapcsol. A fosszilis kazán használata esetén, ha a fosszilis kazán kimenete melegebb, mint a tartály hőmérséklete, a fűtőbetét kimenete kikapcsol. Miután a cső hőmérséklete újra alacsonyabb, mint a tartály hőmérséklete, az elektromos fűtés automatikusan visszakapcsol.

<a id="v"></a>
## V. A kollektor rendszer működésének elvi ábrája
![kép](images/Kollektor.drawio.svg)

<a id="vi"></a>
## VI. KOLLEKTOR VEZÉRLÉS

A kollektorrendszer főbb elemei:

1. Vezérlőmodul
2. Fűtéstartály (hőcserélő kör)
3. HMV tartáy (hőcserélő kör)
4. Hűtőközeg gyűjtőtartály (Draink-back tartály)
5. Kollektor szivattyú
6. Keverőszelep (24V tápfeszültséggel, 0-10V-ig állítható szelepállással, pl. Siemens SSB161.05HF)
7. Kollektor fej
8. NTC érzékelők
9. Nyomásátalakító (5V tápfeszültség, 0.5 V - 4.5 V <-> 0 bar - 10 bar méréstartománnyal)
10. Vízszintmérő modul
11. Adatgyűjtő bővítőmodul

NTC érzékelők listája:
1. Kollektor fej hőmérő. (collector_head_temp) Pozícionálás: A kollektor fejben található merülőhüvelybe kell szerelni, ennek hiányában közvetlenül a kollektor bekötő csövére, közel a fejhez.
2. Kimenő hőmérséklet hőmérő. (collector_outgoing_temp) Pozícionálás: Közvetlenül a keverőszelep után, ahol már mindkét kör eredő hőmérsékletét tudja mérni.
3. Bejövő (visszatérő) hőmérséklet hőmérő. (collector_incoming_temp) Pozícionálás: a leszálló ági vízcsőre kell elhelyezni, ahol a fejtől leérkező melegvíz hőmérsékletét tudja mérni.
4. Fűtéstartály hőmérő. Pozícionálás: a fűtéstatály felső szegmensében, merülőhüvelyben kell elhelyezni. (Megegyezik a fűtésrendszer hőmérőjével, a kollektor rendszerhez nem kell külön mégegyet felszerelni)
5. HMV tartály hőmérő. Pozícionálás: a használati melegvíztatály felső szegmensében, merülőhüvelyben kell elhelyezni.

A kollektor rendszer üzemmódjai:

1. Automata üzemmód
2. Kézi üzemmód

Automata üzemmódban a rendszer mérlegel, ideális időpontban indítja és állítja le a kollektorszivattyút, illetve önműködően állítja a keverőszelepet is, ami a két tartály közül választja ki a melegítendő tartályt.

__Az automatikus bekapcsolás:__
A szivattyú akkor indul el automatikusan, ha a kollektor fej hőmérséklete melegebb, mint a melegebbik tartály hőmérséklete + 50°C, vagy ha a fej hőmérséklete magasabb, mint 90°C, de a szivattyú indítása több feltételhez van kötve. Mivel a különböző hőmérsékleten a víz oxigéntartalma folyamatosan változik, ezért meleg állapotban történő indításnál másképpen viselkedik a szivattyú, mint hidegen. Meleg állapotban hajlamos lehet a levegősödésre, ami hatására nem tudja előállítani a szükséges víznyomást az újrainduláshoz. Ezért a szivattyú indítása több lépcsős feladat. Hideg rendszernél a szivattyú "cold start" üzemmódban azonnal indul. Meleg állapotban azonban több indítási lökettel, a "kick start" üzemmódot használva indul el. Indítás után figyeli, hogy felépül-e a nyomás a felszálló ágon, illetve azt is, hogy visszahűlt-e a kollektor fej az indításkor eltárolt állapothoz képest. Ha bármelyik hiányzik, a szivattyú megáll. Megvárja amíg a nyomás távozik a felszálló ági csőből, majd újabb kísérletet tesz az indításra. Ha 15 alkalommal sem sikerült az indítási folyamat, a rendszer hibaüzenetet generál és kikapcsolja saját magát. Amennyiben az indítási folyamat sikerrel zárul, a rendszer üzemmódot vált.

__Az automatikus futás:__
A rendszer alapértelmezetten a HMV tartályt melegíti fel először. Ha a tartály elérte a 80°C-t, a rendszer átvált a fűtéstartály körre. Meleg (80°C) fűtéstartály esetén a szelep visszaállítja a keringést a HMV tartály felé. ha mindkét tartály forró, a szelepet a fűtéstartály felé állítva folytatja a rendszer a melegítést. (A fűtéstartály jobban védve van a túlmelegedéstől, képes a rendszer automatikusan visszahűteni túlmelegedés esetén.)
A melegítési folyamat: a HMV tartály melegítésekor a rendszer figyeli a kimenő és a visszatérő csövek hőmérsékletének a különbségét. Nagy hőkülönbség esetén a HMV tartályt melegíti a rendszer először. A napsugárzás mérséklődése esetén a két cső hőmérsékletkülönbsége csökken. Ilyenkor a szivattyú nem áll le, hanem a szelep átvált a másik tartály irányába. A hűvösebb tartálynál a két cső hőkülönbsége magasabb lesz.

__Az automatikus leállás:__
Automatikus leállást több esemény is ki tud váltani.
<ul>
<li>Üzemszerűen: amikor a két cső hőkülönbsége 1°C alá csökken és a szelep már a hidegebb tartály felé áll, akkor állítja meg a szivattyút.</li>
<li>Levegősödés esetén: ha a felszálló oldal nyomása 0.2 bar alá csökken, a szivattyút leállítja.</li>
<li>Üzemzavar esetén: ha a Drain-back tartály vízszintje eléri az üres jelzést és legalább 30 másodpercig nem tér vissza a tartály szintje, azt feltételezi a rendszer, hogy nincs elegendő hűtőközeg. Ilyenkor a rendszer megáll.</li>
</ul>

__Kézi üzemmód:__
A felhasználó által kapott utasításokat hajtja végre. Ilyenkor nincs hibakezelés. Nem figyeli a rendszernyomást és a tartály telítettségét sem.  


<a id="vii"></a>
## VII. HMV KERINGETÉS

<a id="viii"></a>
## VIII. PERIFÉRIÁK TELEPÍTÉSE

__Vezérlőpanel programozása__

A panel programozásához egyszerűen töltse fel az energyManager.ino fájlt az Arduino IDE segítségével. Fontos, hogy előtte válassza ki a helyes portot és a panel típusát (Arduino MEGA 2560).

__NTC érzékelők telepítése__

A költséghatékonyság céljából csak egyféle NTC érzékelőt használ minden hőmérő bemenet: 10kΩ THT 3977K ±1%

A hőmérőket több módon lehet csatlakoztatni a kábelvégekre. Csatlakozó használatával, vagy forrasztással. Előbbi opció előnyösebbnek tűnik ugyan, hiszen oldható kötés, de a gépészei helység páratartalma ellen így védekezni kell. A csatlakozókat kezelni kell korrózió ellen a hosszútávú működés érdekében. Az utóbbi megoldás ezért biztosabb és talán gyorsabb is. Az NTC érzékelőket mindkét esetben elektromosan szigetelni kell. Elektromosan nem érintkezhetnek a lábak sem egymással, sem a környezettel. Egy ideiglenesen okozott zárlat esetén nincs baj, a vezérlőegység rövidzár ellen védve van, de a vezérlőegység így hibát fog jelezni. A rendszer javítása mindezek ellenére kizárólag leáramtalanított állapotban történjen!
Az NTC érzékelők elhelyezése: Az elekromosan bekötött és szigetelt érzékelőket hővezető paszta használata mellett kell rögzíteni a rézcsövekhez. __MŰANYAG CSŐRE NEM ALKALMAZHATÓ__ a cső hőszigetelő hatása miatt. A mérés pontatlan lesz. Ez esetben jó hővezető mérőpontok kialakítása szükséges, például merülőhüvellyel. Vízszintes csövek esetén a cső tetejére, függőleges csövek esetén tetszőleges oldalra. Ha több cső is található az adott szakasznál, akkor olyan elhelyezést kell választani, ami nem befolyásolja a pontos mérést. A rögzítés történhet klipsszel, vagy egyszerűen bandázsolással. FONTOS! Olyan hőálló bandázsszalagot kell alkalmazni, ami nem szívja magába a nedvességet. A többi bandázs anyaga hajlamos lehet az öregedésre és ezért leválhat. Szigetelőszalag sem alkalmas bandázsolásra, mert hő hatására az is leválhat.
Telepítéskor a rézcsőre egy réteg szigetetlőszalagot kell tekerni, arra kerüljön a hővezető paszta, a pasztára az érzékelő. Így az NTC elektromosan szigetelve lesz, miközben a hővezetés megmarad.

<a id="ix"></a>
## IX. PC TELEPÍTÉSE

Ez a rendszer úgy lett kialakítva, hogy zökkenőmentesen működjön **Linux és Windows operációs rendszereken** egyaránt. A vezérlőpanel és a számítógép közötti kommunikáció egy **USB-B/USB-A kábelen** keresztül, a soros portot használva valósul meg.

__Architektúra__

A projekt főbb komponensei és azok működése a következő:

* **Python segédprogram**: Ez a modul vezérli a kommunikációt. Létrehoz egy **duplex kapcsolatot** a vezérlőpanel és egy **MySQL szerver** között.
* **Webes felhasználói felület**: A rendszer felhasználói interfésze teljes mértékben böngészőből érhető el.
* **Adatbázis**: A MySQL szerver kezeli az adatokat.

__Függőségek és telepítés__

A rendszer futtatásához az alábbi szoftverek előtelepítése szükséges a számítógépre:

* **Apache szerver** a webes felület kiszolgálásához.
* **MySQL adatbáziskezelő** az adatok tárolásához.
* **Python** futtatókörnyezet a kommunikációs modulhoz.