# energyManager
Arduino MEGA based heating, solar collector and hot water circulation manger system

!!! FONTOS !!! Az itt szerzett információt mindenki csak a saját felelősségére használja! A szerző semmilyen felelősséget nem vállal a fűtésvezérlőre visszavezethető károkért, legyen az bármilyen természetű. Egy ház fűtése veszélyes üzem. Ha valaki nem 100%-ban biztos a saját tudásában, ha nem képes átlátni a leírtakat, ne kezdjen bele ebbe a projektbe.

Fűtésvezérlő dokumentációja

A dokumentum tartalmazza a fűtésvezérlő teljes hardveres és szoftveres anyagát a nyáktervtől a felhasználói interfaceig.

Az eszköz egy Arduino MEGA alapra épített mikrokontrolleres szabályozó rendszer, ami egyidejűleg szabályozza a fűtés, a napkollektor és a melegvíz keringetéshez szükséges perifériákat. A vezérlő puffertartállyal ellátott fűtési és használati melegvíz (továbbiakban: HMV) rendszerekhez lett tervezve.

Működési feszültség: a vezérlőmodul képes működni AC 110V és AC 230V-os 50Hz-es hálózatról is. A szivattyúk és egyéb perifáriáknak is illeszkedniük kell a helyi hálózathoz. 

A fűtési üzem összefoglalása

Ez a rendszer a fűtéstartály menedzselését végzi. A beállított szobahőmérséklet eléréséhez és stabilan tartásához kiválasztja az optimális vízhőfokot, hogy ne kapcsolóüzemben, hanem a kimenő vízhőfok modulálásával tartsa fent a kívánt hőmérsékletet.

![kép](images/Dani_V2_pic.drawio.svg)

A rendszer főbb elemei:

1. Vezérlőmodul
2. Puffertartály
3. Fűtés köri szivattyú
4. Keverőszelep (24V tápfeszültséggel, 0-10V-ig állítható szelepállással, pl. Siemens SSB161.05HF)
5. Elektromos fűtőbetét (opcionális)
6. NTC érzékelők (10kΩ THT 3977K ±1%)
7. Nyomásátalakító (5V tápfeszültség, 0.5 V - 4.5 V <-> 0 bar - 10 bar méréstartománnyal)

NTC érzékelők listája:
1. Szobahőmérő. (current_temp) Pozícionálás: a lakórészben kell elhelyezni, egy termosztáthoz hasonlóan. 1m - 1.5m magasságban, napsugárzástól, radiátortól és egyéb hősugárzó eszközöktől védve.
2. Külső hőmérő (outer_temp) Pozícionálás: az épületen kívük kell elhelyezni 1m - 1.5m magasságban, lehetőleg az épület északi oldalán, védve a napsugárzástól.
3. Kimenő cső hőmérő (heater_outgoing_temp) Pozícionálás: a puffertartály 

A fűtés kétféle módban képes működni. Gázkazán üzem, illetve Zöld üzem. Zöld üzemben a rendszer a tartály melegét használja fel fűtésre, de ha a tartály kihűlt, vagy nem szándékozunk azt a melegvizet használni, a rendszer átkapcsol gázkazán üzemre. Gázkazán üzemben a fűtésrendszer nem dolgozik párhuzamosan a gázkazánnal. A fűtési szivattyút nem indítja el, a keverőszelepet elzárja. Semleges marad mindaddig, amíg a tartály hőmérséklete nem éri el azt a szintet, amikor már képes felváltani a gázkazán működését. Ilyenkor lekapcsolja a gázkazánt és a tartály melegét használva
