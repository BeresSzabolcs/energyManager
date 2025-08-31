# energyManager
Arduino MEGA based heating, solar collector and hot water circulation manger system

!!! FONTOS !!! Az itt szerzett információt mindenki csak a saját felelősségére használja! A szerző semmilyen felelősséget nem vállal a fűtésvezérlőre visszavezethető károkért, legyen az bármilyen természetű. Egy ház fűtése veszélyes üzem. Ha valaki nem 100%-ban biztos a saját tudásában, ha nem képes átlátni a leírtakat, ne kezdjen bele ebbe a projektbe.

Fűtésvezérlő dokumentációja

A dokumentum tartalmazza a vezérlőmodul teljes hardveres és szoftveres anyagát a nyáktervtől a felhasználói interfaceig.

Az eszköz egy Arduino MEGA alapra épített mikrokontrolleres szabályozó rendszer, ami egyidejűleg szabályozza a fűtés, a napkollektor és a melegvíz keringetéshez szükséges perifériákat. A vezérlő puffertartállyal ellátott fűtési és használati melegvíz (továbbiakban: HMV) rendszerekhez lett tervezve.

Működési feszültség: a vezérlőmodul képes működni AC 110V és AC 230V-os 50Hz-es hálózatról is. A szivattyúk és egyéb perifáriáknak is illeszkedniük kell a helyi hálózathoz. 

A fűtésrendszer elvi kapcsolási rajza:

![kép](images/Dani_V2_pic.drawio.svg)

Ez a vezérlőmodul három alegységet foglal magába. 
1. Fűtésvezérlés. A fűtéstartály menedzselését végzi. A beállított szobahőmérséklet eléréséhez és stabilan tartásához kiválasztja az optimális vízhőfokot, hogy ne kapcsolóüzemben, hanem a kimenő vízhőfok modulálásával tartsa fent a kívánt hőmérsékletet, illetve menedzseli a fűtéstartály melegítését.
2. Napkollektor rendszer menedzselése. Ez a modul nem a hagyományos glykolos, hanem Drain-Back, vagy visszafolyós rendszerű kollektorhoz lett tervezve. Mint ilyen, a hagyományos rendszerrel is képes együttműködni.
3. Melegvíz keringetés vezérlése. A használati melegvíz (továbbiahban: HMV) tartály szivattyúvezérlése. Használatával melegen tarthatóak a HMV csövek a magasabb komfortért.

__FŰTÉSVEZÉRLÉS__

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
__Fontos__: A vezérlőmodul kézi üzemmód esetén nem változtat a beállításain addig, amíg minden szenzoradat a megfelelő. Amennyiben hibát, túlmelegedést vagy túlnyomást érzékel, az automatika bekapcsolása nélkül is változtathat a beállításain. Ilyenkor rendszerint az adott veszélyhelyzetet igyekszik elkerülni és annak megfelelően jár el. Túlmelegedés esetén lekapcsolja a gázkazánt (ha aktív), kinyitja a tartály szelepét és bekapcsolja a keringető szivattyúját, hogy mihamarabb visszahűtse a rendszert. Fagyveszély esetén elindítja a keringetést, hogy áramlást biztosítson és elkerülje a csövek befagyását. Stb.

__Karbantartást kizárólag leáramtalanított állapotban végezzünk!__

A fűtés forrásai a következők:
1. Gázkazán üzem
2. Zöld üzem. 

Gázkazán üzemben a vezérlő átadja az irányítást a gázkazán termosztátjának. Nem avatkozik be az irányításZöld üzemben a rendszer a tartály melegét használja fel fűtésre, de ha a tartály kihűlt, vagy nem szándékozunk még azt a melegvizet használni, a rendszer átkapcsolható gázkazán üzemre. Gázkazán üzemben a fűtésrendszer nem dolgozik párhuzamosan a gázkazánnal. 
A fűtési szivattyút nem indítja el, a keverőszelepet elzárja. Semleges marad mindaddig, amíg a tartály hőmérséklete nem éri el azt a szintet, amikor már képes felváltani a gázkazán működését. Ilyenkor lekapcsolja a gázkazánt és a tartály melegét használva
