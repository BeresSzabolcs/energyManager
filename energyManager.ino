// ----------------------------------------------------- //
// Arduino Smart Boiler Control v1.2                     //
//                                                       //
// Hardware: Arduino Mega 2560                           //
// LCD: 20x4 I2C LCD                                     //
// CAN Bus: MCP2515                                      //
// Relays: 3 x SSR TTL max 3A                            //
// Temperature sensors: NTC 10k Thermistors              //
// Pressure sensors: Analog pressure sensors (0.5-4.5V)  //
//                                                       //
// ----------------------------------------------------- //

//Sketch uses 54628 bytes (21%) of program storage space. Maximum is 253952 bytes.
//Global variables use 5894 bytes (71%) of dynamic memory, leaving 2298 bytes for local variables. Maximum is 8192 bytes.

// Könyvtárak importálása
#include <EEPROM.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "SiemensValve.h"
#include <SPI.h>
#include <mcp2515.h>
#include <avr/wdt.h>

// Tömb elemeinek száma
#define ARRLENGTH(arg) ((unsigned int) (sizeof (arg) / sizeof (arg [0])))

// --- PIN DEFINÍCIÓK ÁTHELYEZVE A STRUKTÚRÁK ELÉ ---
// Hőmérséklet szenzor pin definíciók
const int heater_outgoing_temp_pin = A0;
const int heater_incoming_temp_pin = A1;
const int heater_tank_temp_pin = A5;
const int heater_wood_burning_temp_pin = A6;
const int hot_water_tank_temp_pin = A7;
const int hot_water_outgoing_temp_pin = A8;
const int hot_water_incoming_temp_pin = A9;
const int collector_outgoing_temp_pin = A10;
const int collector_incoming_temp_pin = A11;
const int outer_temp_pin = A12;
const int current_temp_pin = A13;

// --- EEPROM Segédváltozók
const int MAGIC_NUMBER = 12345;
const int EEPROM_START_ADDRESS = 0;

// --- EEPROM ADATSTRUKTÚRA ---
// Ez a struktúra tárolja az összes, EEPROM-ba mentendő adatot.
struct EepromData {
  int magic_number = 12345;
  float target_temp = 22.0;
  int heating_is = 1;
  int collector_is = 1;
  int water_circulation_is = 0;
  int gas_boiler = 0;
  int AC_heating = 0;
  int bypass_valve = 50;
  int collector_valve = 51;
  int heating_mode = 0;
  float max_outgoing_temp = 65.0;
  float target_outgoing_temp = 35.0;
  int AC_heating_element = 4500;
  float min_hot_water_temp = 45.0;
  int collector_pump = 1;
  float max_hot_water_temp = 50.0;
};


// --- SZENZOR ADATSTRUKTÚRA ---
// Ezt a struktúrát használjuk a csúszóátlaghoz
#define ARRAY_SIZE 50
struct SensorData {
  int pin;
  float current_value;
  float readings_array[ARRAY_SIZE];
  float sum;
  bool is_initialized;
  float previous_value;
  float trend;
};

// --- ÚJ SensorData struktúrák a csúszóátlaghoz ---
// Ezek az új "rejtett" változók végzik majd a csúszóátlagolást
SensorData heater_outgoing_temp_sensor = {heater_outgoing_temp_pin};
SensorData heater_incoming_temp_sensor = {heater_incoming_temp_pin};
SensorData current_temp_sensor = {current_temp_pin};
SensorData heater_tank_temp_sensor = {heater_tank_temp_pin};
SensorData heater_wood_burning_temp_sensor = {heater_wood_burning_temp_pin};
SensorData hot_water_tank_temp_sensor = {hot_water_tank_temp_pin};
SensorData hot_water_outgoing_temp_sensor = {hot_water_outgoing_temp_pin};
SensorData hot_water_incoming_temp_sensor = {hot_water_incoming_temp_pin};
SensorData collector_outgoing_temp_sensor = {collector_outgoing_temp_pin};
SensorData collector_incoming_temp_sensor = {collector_incoming_temp_pin};
SensorData outer_temp_sensor = {outer_temp_pin};


//Adatküldés segédfüggvények
struct Status {
    float current_temp;
    float target_temp;
    bool heating_is;
    bool collector_is;
    bool water_circulation_is;
    bool gas_boiler;
    bool heater_pump;
    bool collector_pump;
    bool water_pump;
    bool AC_incoming;
    bool AC_heating;
    bool AC_remote;
    bool AC_heating_element;
    bool bypass_valve;
    bool collector_valve;
    float outer_temp;
    float heater_pressure;
    float heater_outgoing_temp;
    float heater_incoming_temp;
    float heater_incoming_temp1;
    float heater_incoming_temp2;
    float heater_incoming_temp3;
    float heater_tank_temp;
    float heater_wood_burning_temp;
    float hot_water_tank_temp;
    float collector_pressure_air;
    float collector_pressure_water;
    float collector_outgoing_temp;
    float collector_incoming_temp;
    float collector_head_temp;
    int collector_tank_level;
    int collector_starting_faults;
    float hot_water_outgoing_temp;
    float water_pressure;
    float max_hot_water_temp;
    float min_hot_water_temp;
    float hot_water_incoming_temp;
    int heating_mode;
    float max_outgoing_temp;
    int target_outgoing_temp;
    String error_message;
    float dT;
};

Status previousValues;

unsigned long lastFullSendTime = 0;
const long fullSendInterval = 5000; // 5 másodperc

// Változó a CAN olvasás állapotának jelzésére
bool canReading = false;


// Globális változók
LiquidCrystal_I2C lcd(0x27, 20, 4); // LCD objektum inicializálása
String jsonInput;

// Debug és időzítők
int a = 0;
int debug = 1;
int CANdebug = 0;
unsigned long timeCounter = 0;

// Időzítések
unsigned long lastSendingTime = 0;
unsigned long sendingDelay = 1000;

unsigned long lastMenuUpdateTime = 0;
unsigned long menuUpdateDelay = 2000;

unsigned long lastCANReceiving = 0;
unsigned long CANDelay = 120000;

unsigned long pushingDelay = 180;
unsigned long lastPushing = 0;
unsigned long updateAfterLastPushing = 3000;

unsigned long valveDelay = 10000;
unsigned long lastValveMove = 0;

unsigned long lastGetValues = 0;
unsigned long getValuesDelay = 1000;

unsigned long lastHeatingManage = 0;
unsigned long heatingManagementDelay = 60000;

unsigned long lastWaterManage = 0;
unsigned long waterManagementDelay = 30000;

// Delta T időzítő
//unsigned long dTDelay = 900000; // 15 perc
unsigned long lastdTReading = 0;
float dT = 0;
float last_temp = -100;

// Változók a fűtésszelep működésének ellenőrzéséhez
unsigned long lastGreenModeStart = 0;
const unsigned long greenModeStabilizationDelay = 600000; // 10 perc
bool isGreenModeStabilized = false;

// CAN-BUS pin definíciók
const int sck = 52;
const int mosi = 51;
const int miso = 50;
const int cs = 53;
MCP2515 mcp2515(cs);
struct can_frame canMsg;

// Termisztor konverziós konstansok
float R1 = 10000;
float logR2, R2, T, Tc, Tf;
float c1 = 1.009249522e-03, c2 = 2.378405444e-04, c3 = 2.019202697e-07;

// Rendszerhiba kezelés
const int system_error_pin = 33;
int system_error = 0;
int error_trigger = 0;
int error_message = 0;
int release = 0;

// Gázkazán / Zöld energia üzem figyelő szenzorok
const int gas_boiler_status_pin = 35;
const int gas_boiler_on_pin = 39;
const int gas_boiler_off_pin = 37;

// Nyomásmérő pin definíciók
const int heater_pressure_pin = A2;
const int water_pressure_pin = A3;
const int collector_pressure_water_pin = A4;
int pressureZeroAdapt = 100;

// Keverőszelepek (SiemensValve osztály példányai)
const int bypass_valve_pin = 3;
const int collector_valve_pin = 2;
Valve BYPASS(bypass_valve_pin);
Valve COLLECTOR(collector_valve_pin);

// Szivattyú pin definíciók
const int heater_pump_pin = 27;
const int collector_pump_pin = 29;
const int water_pump_pin = 31;

// Éjszakai áram figyelés
const int AC_incoming_pin = 41;

// Fűtőbetét SSR kimenet
const int AC_heating_pin = 25;

// Kezelő gombok pin definíciók
const int upBtn = 49;
const int downBtn = 43;
const int leftBtn = 47;
const int rightBtn = 45;
int pushed = 0;

// --- GLOBÁLIS RENDSZERÁLLAPOT VÁLTOZÓK ---
// Ezek a változók az EepromData struktúrából kapják az értéket a setup-ban. Az alapértelmezett értékekkel deklarált változók. Ha az EEPROM rendszerbetöltéskor nem üres, felülírja ezeket az értékeket.
float target_temp = 22.0;
int heating_is = 1;
int collector_is = 1;
int water_circulation_is = 0;
int gas_boiler = 0;
int AC_heating = 0;
int bypass_valve = 50;
int collector_valve = 51;
int heating_mode = 0;
float max_outgoing_temp = 65.0;
float target_outgoing_temp = 35.0;
int AC_heating_element = 4500;
float min_hot_water_temp = 45.0;
int collector_pump = 1;
float max_hot_water_temp = 50.0;
// Ezek a változók nem frissülnek az EEPROM-ból.
float current_temp;
int last_gas_boiler_status;
int heater_pump = 0;
int last_heater_pump_status = 0;
int last_collector_pump_status = 0;
int water_pump = 0;
int last_water_pump_status = 0;
int AC_incoming = 0;
int AC_remote = 0;
int last_bypass_valve_position = 50;
int last_collector_valve_position = 51;
float outer_temp;
float heater_incoming_temp1 = 0;
float heater_incoming_temp2 = 0;
float heater_incoming_temp3 = 0;
float hot_water_outgoing_temp;
float hot_water_incoming_temp;
float max_hot_water_outgoing_temp = 55.0;
float water_pressure;
float heater_pressure;
float heater_outgoing_temp;
float heater_incoming_temp;
float heater_tank_temp;
float heater_wood_burning_temp;
float hot_water_tank_temp;
float collector_pressure_water;
float collector_outgoing_temp;
float collector_incoming_temp;

int collector_starting_faults = 0;
float collector_head_temp_when_started = 95;
float collector_starting_temp = 90;
unsigned int collector_process_cycle_counter = 0;
float collector_redirect_treshold = 3;
float collector_stop_treshold = 1;
int unsuccesful_collector_pump_launch_limit = 15;
int target_collector_valve_position = 100;
const float min_redirect_pressure = 0.34;

// Globális változók a nem-blokkoló indításhoz
unsigned long lastPumpActionTime = 0;
bool startupKickInProgress = false;
byte kickStage = 0;
const unsigned int PUMP_KICK_ON_DURATION = 1500;
const unsigned int PUMP_KICK_OFF_DURATION = 2000;
int KICK_ATTEMPTS = 3;
int currentKickAttempt = 0;

// --- Állapotok a pumpa indítási folyamat kezelésére ---
enum PumpState {
  PUMP_OFF,
  PUMP_KICK_START,
  PUMP_RUNNING,
  PUMP_WAIT_RESTART
};

// Globális változók (példák, ezeket a te kódból vedd át, vagy állítsd be megfelelően)
PumpState pumpState = PUMP_OFF;

unsigned long pumpWaitStartTime = 0;     // pumpa leállítás utáni várakozás kezdete
unsigned long lastSlowCycleTime = 0;     // lassú ciklus időzítő

// Konstansok (állítsd be az értékeket a te projekted szerint)
const unsigned long SLOW_CYCLE_INTERVAL = 30000;       // 30 mp
const unsigned long PUMP_RESTART_DELAY = 5UL * 60UL * 1000UL;  // 5 perc

//globális változó a kollektorszivattyú leállítási idejéről
unsigned long lastPumpShutdownTime = 0;

// Globális változók a kollektor szelepállításhoz
unsigned long lastValveChangeTime = 0;
const unsigned long valveChangeInterval = 30000; // 30 mp

// Globális változók az időzített tartály leállításhoz
unsigned long emptyTankStartTime = 0;
bool emptyTankCheckInProgress = false;
const unsigned long EMPTY_TANK_DELAY = 60000;
unsigned long pumpStartTime = 0;

// VÁLTOZÓK: Globális változók a pumpa futásidejének méréséhez és a késleltetésekhez
const unsigned long DELAY_5_SECONDS = 5000;
const unsigned long DELAY_10_SECONDS = 10000;
const unsigned long DELAY_1_MINUTE = 60000;
const unsigned long DELAY_2_MINUTES = 120000;
const unsigned long DELAY_2_5_MINUTES = 150000;
const unsigned long DELAY_5_MINUTES = 300000;
const unsigned long DELAY_10_MINUTES = 600000;
const unsigned long DELAY_15_MINUTES = 900000;
const unsigned long DELAY_30_MINUTES = 1800000;
const unsigned long DELAY_1_HOUR = 3600000;
const unsigned long DELAY_2_HOURS = 7200000;

// Változók a szivattyú letapadásgátlóhoz
unsigned long last_heater_pump_off = 0;
unsigned long anti_adhesion_start_time = 0;
int anti_adhesion_process = 0;
const unsigned long PUMP_ANTI_ADHESION_INTERVAL = 24UL * 60 * 60 * 1000; // 1 nap, milliszekundumban. (Az 'UL' biztosítja, hogy unsigned long legyen)

// Változók a fűtési szivattyú késleltetett indításához ( Megvárni, amíg a gázkazán teljesen leáll )
unsigned long gas_boiler_off_time;

// Változó a fűtéstartály tendencia figyeléséhez
float last_heater_tank_temp = 0;

// Globális változók a PID-hez, a heatManagement hőmérsékletszabályozásához
float Kp = 12.0; // Proporcionális tényező (maradhat 1.0)
float Ki = 0.5; // Integráló tényező (nagyon kicsi, pl. 0.005)
float Kd = -8.0; // Deriváló tényező (erősen csökkentve 10.0-ról 3.0-ra!)
float integral_sum = 0.0;
const float INTEGRAL_LIMIT = 50.0; // Limit az I-tag túlcsordulása ellen

float max_tank_temp = 90;
float min_tank_temp = 5;
int emergency_mode = 0;
int bypass_valve_em_position = 50;

// CAN buszról érkező adatok
float collector_pressure_air = 0.0;
float collector_head_temp = 0.0;
int collector_tank_level = 0;

// Új globális változó a Delta T végrehajtásához
int dt_exe = 0;

// IDE HELYEZTÜK ÁT AZ LCDMAINMENU.H INCLUDE-OT
#include "LcdMainMenu.h"

// LCD menü objektum
lcdMenu menu;

// LCD háttérvilágítás időzítés
unsigned long displayTimer = 0;
unsigned long displayDelay = 10000;
int backLight = 1;

// Funkció deklarációk (a LcdMainMenu.h-ból)
extern void up();
extern void down();
extern void left();
extern void right();
extern void changeMenu();
extern void noBacklight();
extern void backlight();

// --- FÜGGVÉNY PROTOTÍPUSOK ---
void collectorManagement();
void water_circulation_management();
void putVar(String json);
void sendStatus();
void getValues();
float getP(int pressureSensorPin, float originalVal);
float getP4d5(int pressureSensorPin, float originalVal);
void intToCAN(byte can_id, int isCommand, int i);
void floatToCAN(byte can_id, int isCommand, float f);
void heatManagement();
void set_bypass_valve();
void saveToEeprom();
void initializePins();
void readEepromData();
void initializePeripherals();
void checkBypassValveStatus();


// --- FÜGGVÉNY PROTOTÍPUSOK ---
// Ezek a függvények segítik a csúszóátlagolást. A getSlidingAverageTemperature() a legfontosabb.
float getRawTemperature(int pin);
float getSlidingAverageTemperature(SensorData& sensor);


// --- FÜGGVÉNY DEFINÍCIÓK ---
// Itt találhatók a prototípusokhoz tartozó függvények.

float getRawTemperature(int pin) {
	if (pin == current_temp_pin) {
        // Hagyjon időt a hosszú kábel miatti RC-tag feltöltődésére
        delayMicroseconds(100); 
    }
    long Vo_raw = analogRead(pin);
    float R2 = R1 * (1023.0 / (float)Vo_raw - 1.0);
    float logR2 = log(R2);
    float T = (1.0 / (c1 + c2*logR2 + c3*logR2*logR2*logR2));
    float Tc = T - 273.15;
    return Tc;
}

#define TRIM_COUNT 10

float getSlidingAverageTemperature(SensorData& sensor) {
    if (!sensor.is_initialized) {
        sensor.sum = 0.0f;
        for (int i = 0; i < ARRAY_SIZE; i++) {
            float temp_reading = getRawTemperature(sensor.pin);
            sensor.readings_array[i] = temp_reading;
            sensor.sum += temp_reading;
            delay(1);
        }
        sensor.is_initialized = true;
        sensor.current_value = sensor.sum / ARRAY_SIZE;
		sensor.previous_value = sensor.current_value;
        sensor.trend = 0;
    } else {
        float new_raw_value = getRawTemperature(sensor.pin);
        sensor.sum -= sensor.readings_array[0];
		
        for (int i = 0; i < ARRAY_SIZE - 1; i++) {
            sensor.readings_array[i] = sensor.readings_array[i + 1];
			//Serial.print(sensor.readings_array[i]);
			//Serial.print(",");
        }
		//Serial.println("");
        sensor.readings_array[ARRAY_SIZE - 1] = new_raw_value;
        sensor.sum += new_raw_value;
        sensor.current_value = sensor.sum / ARRAY_SIZE;
		
		// ---- trend ----
		
		float new_avg = sensor.current_value;
        
        const float TH = 0.1f;   // küszöb (állítsd)
        float diff = new_avg - sensor.previous_value;

        if (diff > TH) sensor.trend = 1;
        else if (diff < -TH) sensor.trend = -1;
        else sensor.trend = 0;

        sensor.previous_value = new_avg;
        sensor.current_value = new_avg;
		
    }
    return sensor.current_value;
}


// ---- paraméterek ----
#define BASE_STEP   0.12f   // normál max változás / ciklus
#define FAST_STEP   0.50f   // hirtelen eseménynél
#define FAST_DELTA  2.0f    // mi számít hirtelennek
#define ALPHA       0.05f   // simítás

float getSlidingAverageTemperatureForCurrentTemp(SensorData& sensor) {

    if (!sensor.is_initialized) {
        sensor.sum = 0.0f;
        for (int i = 0; i < ARRAY_SIZE; i++) {
            float t = getRawTemperature(sensor.pin);
            sensor.readings_array[i] = t;
            sensor.sum += t;
            delay(1);
        }
        sensor.is_initialized = true;
        sensor.current_value = sensor.sum / ARRAY_SIZE;
        return sensor.current_value;
    }

    // ---- új nyers mérés ----
    float raw = getRawTemperature(sensor.pin);

    // ---- adaptív lépéskorlát ----
    float step = BASE_STEP;
    if (fabsf(raw - sensor.current_value) > FAST_DELTA)
        step = FAST_STEP;

    // ---- clipping (nem eldobás!) ----
    float filtered = raw;
    if (filtered > sensor.current_value + step)
        filtered = sensor.current_value + step;
    else if (filtered < sensor.current_value - step)
        filtered = sensor.current_value - step;

    // ---- csúszóátlag frissítés ----
    sensor.sum -= sensor.readings_array[0];
    for (int i = 0; i < ARRAY_SIZE - 1; i++) {
        sensor.readings_array[i] = sensor.readings_array[i + 1];
    }
    sensor.readings_array[ARRAY_SIZE - 1] = filtered;
    sensor.sum += filtered;

    float slidingAvg = sensor.sum / ARRAY_SIZE;

    // ---- EMA simítás ----
    sensor.current_value += ALPHA * (slidingAvg - sensor.current_value);

    return sensor.current_value;
}


void saveToEeprom() {
	EepromData myData; // Ideiglenes változó az EEPROM struktúrához
	// A globális változók aktuális értékének frissítése a struktúrában
	myData.target_temp = target_temp;
	myData.heating_is = heating_is;
	myData.collector_is = collector_is;
	myData.water_circulation_is = water_circulation_is;
	myData.gas_boiler = gas_boiler;
	myData.AC_heating = AC_heating;
	myData.bypass_valve = bypass_valve;
	myData.collector_valve = collector_valve;
	myData.heating_mode = heating_mode;
	myData.max_outgoing_temp = max_outgoing_temp;
	myData.target_outgoing_temp = target_outgoing_temp;
	myData.AC_heating_element = AC_heating_element;
	myData.min_hot_water_temp = min_hot_water_temp;
	myData.collector_pump = collector_pump;
	myData.max_hot_water_temp = max_hot_water_temp;

	// Az egész struktúra kiírása az EEPROM-ba
	EEPROM.put(EEPROM_START_ADDRESS, myData);
}
void readEepromData() {
	// EEPROM-adatok beolvasása egy ideiglenes struktúrába
	EepromData tempData;
	EEPROM.get(EEPROM_START_ADDRESS, tempData);

	// Ellenőrizzük, hogy a beolvasott magic_number egyezik-e
	if (tempData.magic_number == 12345) {
		//myData = tempData;
		Serial.println(F("EEPROM: Valid data found. Loading settings."));
		// Ezután másold át az adatokat a globális változókba
		target_temp = tempData.target_temp;
		heating_is = tempData.heating_is;
		collector_is = tempData.collector_is;
		water_circulation_is = tempData.water_circulation_is;
		gas_boiler = tempData.gas_boiler;
		AC_heating = tempData.AC_heating;
		bypass_valve = tempData.bypass_valve;
		collector_valve = tempData.collector_valve;
		heating_mode = tempData.heating_mode;
		max_outgoing_temp = tempData.max_outgoing_temp;
		target_outgoing_temp = tempData.target_outgoing_temp;
		AC_heating_element = tempData.AC_heating_element;
		min_hot_water_temp = tempData.min_hot_water_temp;
		collector_pump = tempData.collector_pump;
		max_hot_water_temp = tempData.max_hot_water_temp;
	} else {
		Serial.println(F("EEPROM: No valid data found. Using default settings and saving to EEPROM."));
		//EEPROM.put(EEPROM_START_ADDRESS, myData);
		saveToEeprom();
	}
}
// Szabad memória lekérdezése
int freeMemory() {
  extern int __heap_start, *__brkval;
  int v;
  return (int)&v - (__brkval == 0 ? (int)&__heap_start : (int)__brkval);
}

void initializePins() {
  // Pin módok beállítása

  // --- Gombok ---
  pinMode(upBtn, INPUT);
  pinMode(downBtn, INPUT);
  pinMode(leftBtn, INPUT);
  pinMode(rightBtn, INPUT);

  // --- Nyomásérzékelők ---
  pinMode(heater_pressure_pin, INPUT);
  pinMode(water_pressure_pin, INPUT);
  pinMode(collector_pressure_water_pin, INPUT);

  // --- Szivattyúk és kimenetek ---
  pinMode(heater_pump_pin, OUTPUT);
  pinMode(collector_pump_pin, OUTPUT);
  pinMode(water_pump_pin, OUTPUT);

  // --- Fűtőbetét és hálózati érzékelők ---
  pinMode(AC_heating_pin, OUTPUT);
  pinMode(AC_incoming_pin, INPUT);

  // --- Gázkazán vezérlés ---
  pinMode(gas_boiler_status_pin, INPUT);
  pinMode(gas_boiler_on_pin, OUTPUT);
  pinMode(gas_boiler_off_pin, OUTPUT);

  // --- Hiba jelző ---
  pinMode(system_error_pin, OUTPUT);
  digitalWrite(system_error_pin, LOW); // Hibajelző kikapcsolása
}

void initializePeripherals() {
  analogReference(EXTERNAL); // Analóg referencia feszültség beállítása
  Serial.begin(115200); // Soros kommunikáció indítása

  // LCD inicializálása és bekapcsolása
  lcd.init();
  lcd.backlight();
  lcd.setCursor(2, 1);
  lcd.print("Initializing....");

  // Szelepek inicializálása
  BYPASS.rotate(bypass_valve);
  COLLECTOR.rotate(collector_valve);
  
  // MCP2515 CAN modul inicializálása
  mcp2515.reset();
  mcp2515.setBitrate(CAN_125KBPS);
  mcp2515.setNormalMode();

  lcd.clear();
  lcd.setCursor(0, 1);
  lcd.print("-- Szenzor adatok --");
  lcd.setCursor(0, 2);
  lcd.print("--    frissitese    --");
}

// --- SETUP FÜGGVÉNY ---
void setup() {
	readEepromData();
	initializePins();
	initializePeripherals();

	// Kollektor szivattyú ellenőrzése újraindításkor
	if (collector_pump == 1) {
		if (collector_is == 1) {
			digitalWrite(collector_pump_pin, HIGH);
			pumpState = PUMP_RUNNING;
			Serial.println(F("Kollektor szivattyú újraindítva az EEPROM adatok alapján."));
		}
		else
		{
			Serial.println(F("A kollektor szivattyú EEPROM szerint futott, de a kollektor_is állapot inaktív. A szivattyú nem indul el."));
			digitalWrite(collector_pump_pin, LOW);
		}
	}
	else
	{
		digitalWrite(collector_pump_pin, LOW);
	}

	// Szenzor adatok első beolvasása (blokkoló)
	getValues();

	Serial.println(F("Heating Controller v1.2"));
	Serial.println(F("Service starting..."));
	Serial.print(F("Heating is: ")); Serial.println(heating_is);
	Serial.print(F("Collector is: ")); Serial.println(collector_is);
	Serial.print(F("Water_circulation_is: ")); Serial.println(water_circulation_is);

	// Kezdeti menedzsment logikák futtatása
	heatManagement();
	collectorManagement();
	water_circulation_management();

	Serial.print(F("Free RAM: ")); Serial.print(freeMemory()); Serial.println(" byte");
	wdt_enable(WDTO_8S);
}

// --- LOOP FÜGGVÉNY ---
void loop(){
	timeCounter = millis(); // Az aktuális idő frissítése a loop elején
	wdt_reset();

	// --- Vészhelyzeti és hiba kezelés ---
	if(release == 1){
		system_error = 0;
		release = 0;
		error_message = 0;
		digitalWrite(system_error_pin, LOW);
		Serial.println(F("System restarting..."));
	}
	if(error_trigger != 0 && system_error == 0){
		system_error = error_trigger;
		digitalWrite(system_error_pin, HIGH);
		Serial.println(F("System error"));
		error_trigger = 0;
	}
	if(error_trigger != 0 && system_error != 0 && emergency_mode == 0){ // Több egyidejű hiba esetén mindent lekapcsol
		Serial.println(F("All systems stopped"));
		gas_boiler = 1;
		heater_pump = 0;
		collector_pump = 0;
		pumpState = PUMP_OFF;
		water_pump = 0;
		system_error = 7;
		bypass_valve = 0;
		heating_is = 0;
		collector_is = 0;
		water_circulation_is = 0;
		error_trigger = 0;
		error_message = 1; // "Teljes leállás"
	}
	
	// --- Szenzor hibaellenőrzések és vészüzem aktiválás ---
	// Ezek a blokkok a kérésnek megfelelően változatlanok maradtak.
	// Fontosak a rendszer biztonságos működéséhez.
	if(heater_outgoing_temp < -100 || heater_outgoing_temp > 150){
		error_trigger = 1; heating_is = 0; gas_boiler = 1;
		if(heater_tank_temp > 50){ bypass_valve = 0; }else{ bypass_valve = 50; }
		Serial.println(F("Heater outgoing temp sensor fault")); error_message = 2;
	}
	if(heater_tank_temp < -100 || heater_tank_temp > 150){
		error_trigger = 4; heating_is = 0; collector_is = 0; gas_boiler = 0; bypass_valve = 0; heater_pump = 1;
		Serial.println(F("Heater tank temp sensor fault")); error_message = 3;
	}
	if(current_temp < -100 || current_temp > 100){
		error_trigger = 1; heating_is = 0; gas_boiler = 1;
		if(heater_tank_temp > 50){ bypass_valve = 0; }else{ bypass_valve = 50; }
		Serial.println(F("Current temp sensor fault")); error_message = 4;
	}
	if(heater_pressure < -0.5 || heater_pressure > 10.5){ // VISSZAKAPCSOLNI ELESBEN!
		error_trigger = 1; heating_is = 0; gas_boiler = 1;
		if(heater_tank_temp > 50){ bypass_valve = 0; }else{ bypass_valve = 50; }
		Serial.println(F("Heater pressure sensor fault")); error_message = 5;
	}
	if(heater_tank_temp > max_tank_temp + 2){
		emergency_mode = 1; gas_boiler = 0; bypass_valve_em_position = bypass_valve; bypass_valve = 0; heater_pump = 1; water_pump = 1;
		Serial.print(F("Heater tank overheated")); error_message = 6;
	}else{
		if(error_message == 6 && (heater_tank_temp <= max_tank_temp)){
			error_message = 0;
			if(heating_is == 0) heater_pump = 0;
			if(water_circulation_is == 0) water_pump = 0;
			emergency_mode = 0;
			bypass_valve = bypass_valve_em_position;
		}
	}
	if(heater_wood_burning_temp > max_tank_temp + 9){
		emergency_mode = 1; gas_boiler = 0; bypass_valve_em_position = bypass_valve; bypass_valve = 0; heater_pump = 1; water_pump = 1;
		Serial.println(F("Wood burner boiler overheated")); error_message = 17;
	}else{
		if(error_message == 17 && (heater_wood_burning_temp <= max_tank_temp + 5)){
			error_message = 0;
			if(heating_is == 0) heater_pump = 0;
			if(water_circulation_is == 0) water_pump = 0;
			emergency_mode = 0;
			bypass_valve = bypass_valve_em_position;
		}
	}
	if(collector_is == 1 && (collector_incoming_temp < -100 || collector_incoming_temp > 150)){
		collector_is = 0; collector_pump = 0; pumpState = PUMP_OFF;
		Serial.println(F("Collector incoming temp sensor fault")); error_message = 7;
		digitalWrite(system_error_pin, HIGH);
	}
	if(collector_is == 1 && (collector_pressure_water < -0.5 || collector_pressure_water > 10.5)){ // VISSZAKAPCSOLNI ELESBEN!
		collector_is = 0; collector_pump = 0; pumpState = PUMP_OFF;
		Serial.println(F("Collector water pressure sensor fault")); digitalWrite(system_error_pin, HIGH); error_message = 8;
	}
	/*
	//Az üres tankos leállítást a collectorManagement függvényben kezeljük
	
	if(collector_is == 1 && collector_tank_level == 0 && collector_pump == 1 && collector_pressure_water < 0.1){
		collector_is = 0; collector_pump = 0;
		Serial.println(F("Collector drain-back tank water level low! Collector pressure low!")); digitalWrite(system_error_pin, HIGH); error_message = 9;
	}
	*/
	if(heater_tank_temp < -100 || heater_tank_temp > 150){
		error_trigger = 4; heating_is = 0; collector_is = 0; gas_boiler = 0; bypass_valve = 0; heater_pump = 1;
		Serial.println(F("Heater tank temp sensor fault")); error_message = 10;
	}
	if(hot_water_tank_temp < -100 || hot_water_tank_temp > 150){
		error_trigger = 6; collector_is = 0; collector_pump = 0; pumpState = PUMP_OFF;
		Serial.println(F("Hot water tank temp sensor fault"));
		error_message = 11;
	}
	if(hot_water_tank_temp > max_tank_temp + 2){
		emergency_mode = 1; collector_valve = 0; collector_is = 0; collector_pump = 0; water_pump = 1; heater_pump = 1; bypass_valve = 0;
		Serial.println(F("Hot water redirect fault. Hot water tank overheated."));
		error_message = 12;
	}else{
		if(error_message == 12 && (hot_water_tank_temp < max_tank_temp)){
			error_message = 0;
			if(heating_is == 0) heater_pump = 0;
			if(water_circulation_is == 0) water_pump = 0;
			emergency_mode = 0;
		}
	}
	if(lastCANReceiving + CANDelay < timeCounter && lastCANReceiving != 0 && collector_is == 1){
		collector_head_temp = -1; collector_tank_level = 0; collector_pressure_air = -1; error_trigger = 2;
		Serial.println(F("CAN-BUS data missing")); error_message = 13;
	}
	if(system_error == 2 && error_message == 13 && emergency_mode == 0){
		if(lastCANReceiving + CANDelay > timeCounter){
			system_error = 0; error_message = 0;
			Serial.println(F("CAN-BUS connection reestablished"));
			digitalWrite(system_error_pin, LOW);
		}
	}
	if(water_circulation_is == 1 && emergency_mode == 0){
		if(hot_water_tank_temp < -100 || hot_water_tank_temp > 150){
			error_trigger = 6; water_circulation_is = 0; water_pump = 0;
			Serial.println(F("Hot water tank temp sensor fault")); error_message = 14;
		}
	}
	if(heater_tank_temp > max_tank_temp + 2 && hot_water_tank_temp > max_tank_temp + 2){
		gas_boiler = 0; emergency_mode = 1; heater_pump = 1; bypass_valve = 0; water_pump = 1;
		Serial.print(F("System overheated. Recooling in progress. Tank temp: ")); Serial.print(heater_tank_temp); Serial.println(F("C"));
		error_message = 15;
	}else if(heater_tank_temp <= min_tank_temp || hot_water_tank_temp <= min_tank_temp){
		gas_boiler = 0; emergency_mode = 1; heater_pump = 1; bypass_valve = 50; water_pump = 1;
		Serial.print(F("Danger of frost. Water circulation in progress. Tank temp: ")); Serial.print(heater_tank_temp); Serial.println(F("C"));
		error_message = 16;
	}else{
		if(error_message == 15 || error_message == 16){
			error_message = 0;
			if(heating_is == 0) heater_pump = 0;
			if(water_circulation_is == 0) water_pump = 0;
			emergency_mode = 0;
		}
	}
	
	// --- Kimeneti eszközök vezérlése ---
	// Fűtés szivattyú
	if(heater_pump == 1 && last_heater_pump_status == 0){
		digitalWrite(heater_pump_pin, HIGH); Serial.println(F("Heater pump ON")); last_heater_pump_status = heater_pump;
	}
	if(heater_pump == 0 && last_heater_pump_status == 1){
		digitalWrite(heater_pump_pin, LOW); Serial.println(F("Heater pump OFF")); last_heater_pump_status = heater_pump; last_heater_pump_off = millis();
	}

	if(collector_pump == 1 && last_collector_pump_status == 0){
		digitalWrite(collector_pump_pin, HIGH); Serial.println(F("Collector pump ON")); last_collector_pump_status = collector_pump;
	}
	if(collector_pump == 0 && last_collector_pump_status == 1){
		digitalWrite(collector_pump_pin, LOW); Serial.println(F("Collector pump OFF")); last_collector_pump_status = collector_pump;
	}

	// Víz szivattyú
	if(water_pump == 1 && last_water_pump_status == 0){
		digitalWrite(water_pump_pin, HIGH); Serial.println(F("Water pump ON")); last_water_pump_status = water_pump;
	}
	if(water_pump == 0 && last_water_pump_status == 1){
		digitalWrite(water_pump_pin, LOW); Serial.println(F("Water pump OFF")); last_water_pump_status = water_pump;
	}
	
	// Bypass szelep vezérlés (PWM)
	if(bypass_valve != last_bypass_valve_position){
		BYPASS.rotate(bypass_valve); // Hívja a SiemensValve osztály rotate() metódusát
		//Serial.print(F("Bypass valve position: ")); Serial.print(bypass_valve); Serial.println(F("%"));
		last_bypass_valve_position = bypass_valve;
	}
	
	// Kollektor szelep vezérlés (PWM)
	if(collector_valve != last_collector_valve_position){
		COLLECTOR.rotate(collector_valve); // Hívja a SiemensValve osztály rotate() metódusát
		//Serial.print(F("Collector valve position: ")); Serial.print(collector_valve); Serial.println(F("%"));
		last_collector_valve_position = collector_valve;
	}
	
	// Hálózati feszültség figyelés
	AC_incoming = (digitalRead(AC_incoming_pin) == HIGH) ? 1 : 0;
	
	// Gázkazán állapot figyelés és vezérlés (impulzusok)
	if(digitalRead(gas_boiler_status_pin) == HIGH){
		if(last_gas_boiler_status == 0){ gas_boiler = 1; heater_pump = 0; }		
	}else{
		if(last_gas_boiler_status == 1){ gas_boiler = 0; }		
	}
	
	
	
	if(last_gas_boiler_status != gas_boiler){
		if(gas_boiler == 0){
			digitalWrite(gas_boiler_off_pin, HIGH);
			delay(500); // Késleltetés impulzushoz
			digitalWrite(gas_boiler_off_pin, LOW);
			gas_boiler_off_time = millis();
		}else{
			digitalWrite(gas_boiler_on_pin, HIGH);
			delay(500); // Késleltetés impulzushoz
			digitalWrite(gas_boiler_on_pin, LOW);
		}
		last_gas_boiler_status = gas_boiler;
		saveToEeprom();
		Serial.print("{\"gas_boiler\": "); Serial.print(gas_boiler); Serial.println(F("}"));
		menu.update(); // Menü frissítése
	}
	
	// Elektromos fűtés szabályozás
	if(heating_is == 1 && AC_heating == 1 && AC_incoming == 1){
		if(heater_tank_temp < 80.5){
			if(heater_tank_temp < 80 && heater_wood_burning_temp < heater_tank_temp - 5){
				if(AC_remote == 0){
					digitalWrite(AC_heating_pin, HIGH); AC_remote = 1;
					if(debug == 1) Serial.println(F("A tartaly homerseklete 80 fok alatt. Az elektromos futes bekapcsol.."));
				}
			}else if(heater_wood_burning_temp > heater_tank_temp){
				if(AC_remote == 1){
					digitalWrite(AC_heating_pin, LOW); AC_remote = 0;
					if(debug == 1) Serial.print(F("Vegyestuzeles homerseklete magasabb, mint a tartaly homerseklete."));
					if(debug == 1) Serial.println(F("Az elektromos futes kikapcsol.."));
				}
			}
		}else{
			if(AC_remote == 1){
				digitalWrite(AC_heating_pin, LOW); AC_remote = 0;
				if(debug == 1) Serial.print(F("A tartaly homerseklete elerte a 80.5 fokot."));
				if(debug == 1) Serial.println(F("Az elektromos futes kikapcsol.."));
			}
		}
	}else{
		if(AC_remote == 1){
			digitalWrite(AC_heating_pin, LOW); AC_remote = 0;
			if(debug == 1) Serial.print(F("Az elektomos futes engedelye megvonva, vagy AC halozat hianyzik."));
			if(debug == 1) Serial.println(F("Az elektromos futes kikapcsol.."));
		}
	}
	
	// --- Gombnyomások kezelése (nem blokkoló debouncing-gal) ---
	// Ez a logika a pushingDelay és lastPushing változókkal működik.
	// A pushed változó most már csak a gombok aktuális lenyomott állapotát jelzi, nem blokkol.
	bool buttonPressedThisCycle = false;
	if (digitalRead(upBtn) == HIGH) {
		if (timeCounter - lastPushing > pushingDelay) { menu.up(); buttonPressedThisCycle = true; }
	}
	if (digitalRead(downBtn) == HIGH) {
		if (timeCounter - lastPushing > pushingDelay) { menu.down(); buttonPressedThisCycle = true; }
	}
	if (digitalRead(leftBtn) == HIGH) {
		if (timeCounter - lastPushing > pushingDelay) { menu.left(); buttonPressedThisCycle = true; }
	}
	if (digitalRead(rightBtn) == HIGH) {
		if (timeCounter - lastPushing > pushingDelay) { menu.right(); buttonPressedThisCycle = true; }
	}

	if (buttonPressedThisCycle) {
		pushed = 1; // Jelzi, hogy gombnyomás történt
		displayTimer = timeCounter;
		lastMenuUpdateTime = timeCounter;
		if (backLight == 0) { menu.backlight(); backLight = 1; }
		lastSendingTime = timeCounter;
		lastPushing = timeCounter; // Frissíti az utolsó gombnyomás idejét
	} else {
		pushed = 0; // Nincs gombnyomás
	}
	
	// LCD háttérvilágítás kikapcsolása időzítővel
	if(backLight == 1 && (displayTimer + displayDelay < timeCounter)){
		menu.noBacklight();
		backLight = 0;
	}
	
	// Soros portról érkező parancsok feldolgozása
	if(Serial.available()){
		jsonInput = Serial.readStringUntil('\n');
		jsonInput.trim();
		//Serial.println(jsonInput);
		putVar(jsonInput); // JSON parancs feldolgozása
		
		// Soros portos gombnyomás szimulációk (megtartva, ha használni szeretnéd)
		if (jsonInput == "f"){ pushed = 1; displayTimer = timeCounter; lastMenuUpdateTime = timeCounter; if(backLight == 0){ menu.backlight(); backLight = 1; }else{ menu.up(); } lastSendingTime = timeCounter; }
		else if (jsonInput == "l"){ pushed = 1; displayTimer = timeCounter; lastMenuUpdateTime = timeCounter; if(backLight == 0){ menu.backlight(); backLight = 1; }else{ menu.down(); } lastSendingTime = timeCounter; }
		else if (jsonInput == "b"){ pushed = 1; displayTimer = timeCounter; lastMenuUpdateTime = timeCounter; if(backLight == 0){ menu.backlight(); backLight = 1; }else{ menu.left(); } lastSendingTime = timeCounter; }
		else if (jsonInput == "j"){ pushed = 1; displayTimer = timeCounter; lastMenuUpdateTime = timeCounter; if(backLight == 0){ menu.backlight(); backLight = 1; }else{ menu.right(); } lastSendingTime = timeCounter; }
		jsonInput = ""; // Input buffer törlése
	}
	
	// --- Időzített feladatok ---
	// Hőmérők és nyomásmérők olvasása (BLOKKOLÓ, ahogy kérted)
	// Ez a hívás 20 másodpercenként blokkolni fogja a loop-ot a frissítés idejére.
	if((lastGetValues + getValuesDelay < timeCounter) && (lastPushing + updateAfterLastPushing < timeCounter)){
		getValues();
		lastGetValues = timeCounter;
		// menu.update(); // Már meghívódik a getValues() végén
	}
	
	// Delta T kiszámolása (nem blokkoló)
	if(lastdTReading + DELAY_15_MINUTES < timeCounter || lastdTReading == 0){
		// current_temp már frissül a getValues() hívásakor
		if(last_temp == -100){ dT = 0; }
		else{ 
			dT = current_temp - last_temp; 
			/*
			Serial.print(F("current_temp: ")); Serial.print(current_temp);
			Serial.print(F(" - last_temp: ")); Serial.print(last_temp);
			Serial.print(F(" = dT ")); Serial.println(dT, 3);
			*/
			/*
			if(heating_is == 1){
				if(debug == 1){
					Serial.print(F("Heat management is active. dT: ")); 
					Serial.println(dT, 3);
				}
			}
			*/
			
		}
		last_temp = current_temp;
		lastdTReading = timeCounter;
		dt_exe = 0;
	}

	// Fűtésmenedzsment (nem blokkoló)
	if(lastHeatingManage + heatingManagementDelay < timeCounter){
		heatManagement();
		lastHeatingManage = timeCounter;
	}
	
	// Kollektor menedzsment (nem blokkoló)
	/*
	if(lastCollectorManage + collectorManagementDelay < timeCounter){
		collectorManagement();
		lastCollectorManage = timeCounter;
	}
	*/
	collectorManagement();
	
	antiAdhesion();

	// Víz keringetés menedzsment (nem blokkoló)
	if(lastWaterManage + waterManagementDelay < timeCounter){
		water_circulation_management();
		lastWaterManage = timeCounter;
	}

	// Szelepmozgatás (nem blokkoló)
	if(lastValveMove + valveDelay < timeCounter){

		set_bypass_valve(); // A bypass szelep vezérlése
		// set_collector_valve(); // Ha van külön függvény a kollektor szelepnek
		lastValveMove = timeCounter;
	}
	
	// CAN adat olvasás (nem blokkoló)
	if (mcp2515.readMessage(&canMsg) == MCP2515::ERROR_OK) {
		canReading = true;
		lastCANReceiving = timeCounter;
		// CAN üzenet feldolgozása
		if(canMsg.data[1] == 0){ // if val == int
			int val = canMsg.data[3];
			if(canMsg.data[2] == 1) val = val * -1;
			if(canMsg.can_id == 0x23){ collector_tank_level = val; }
		}
		if(canMsg.data[1] == 1){ // if val == float
			float dec = float(canMsg.data[4]);
			float val = dec / 100.0;
			val = val + float(canMsg.data[3]);
			if(canMsg.data[2] == 1) val = val * -1;
			if(canMsg.can_id == 0x22){ collector_pressure_air = val; }
			if(canMsg.can_id == 0x1B){ collector_head_temp = val; }
		}
		canReading = false;
	}
	
	// Adatok kiküldése soros portra (nem blokkoló)
	if(lastSendingTime + sendingDelay < timeCounter && !canReading){
		sendStatus();
		lastSendingTime = timeCounter;
	}

	checkBypassValveStatus();
	delay(20);
}

// --- FÜGGVÉNY IMPLEMENTÁCIÓK ---
// Ezek a függvények korábban header fájlokban voltak definiálva,
// de most áthelyezésre kerültek ide, hogy a globális változók
// definíciója előbb megtörténjen.

// Nyomás szenzor olvasása és konverziója (BLOKKOLÓ)
float getP(int pressureSensorPin, float originalVal){
	int ip = analogRead(pressureSensorPin);
	// Konverzió 0.5V - 3.5V = 1 - 10 bar tartományra
	float convPress = map(ip, 102, 716, 0, 1000); // 102 (0.5V) - 716 (3.5V)
	float p = -1;
	if(ip > 75 && ip < 800){ // Érvényes nyers érték tartomány ellenőrzése
		p = convPress / 100.0; // Konverzió bar-ra
	}
	return p;
}

// Nyomás szenzor olvasása és konverziója 4.5V-os szenzorhoz (BLOKKOLÓ)
float getP4d5(int pressureSensorPin, float originalVal){
	
	int ip = analogRead(pressureSensorPin);
	// Konverzió 0.5V - 3.5V = 1 - 10 bar tartományra, adaptív nullponttal
	float convPress = map(ip, pressureZeroAdapt, 716, 0, 1000);
	float p = -1;
	if(ip > 75 && ip < 800){ // Érvényes nyers érték tartomány ellenőrzése
		p = convPress / 100.0;
		if(collector_pump == 0){
			unsigned long currentTime = millis();
			unsigned long timeSinceLastShutdown = currentTime - lastPumpShutdownTime;
			if(timeSinceLastShutdown > DELAY_2_HOURS && ip < 110){
				// Ha az érték negatív, adaptálja a nullpontot
				pressureZeroAdapt = ip;
			}
		}
	}
	return p;
}

// Összes szenzor értékének beolvasása (BLOKKOLÓ)
// Ezt a setup()-ban és a loop()-ban is meghívjuk, ahogy kérted.
// A benne lévő getP hívások blokkolók.
void getValues(){
	
	heater_outgoing_temp = getSlidingAverageTemperature(heater_outgoing_temp_sensor);
    heater_incoming_temp = getSlidingAverageTemperature(heater_incoming_temp_sensor);
    current_temp = getSlidingAverageTemperatureForCurrentTemp(current_temp_sensor);
    heater_tank_temp = getSlidingAverageTemperature(heater_tank_temp_sensor);
    heater_wood_burning_temp = getSlidingAverageTemperature(heater_wood_burning_temp_sensor);
    hot_water_tank_temp = getSlidingAverageTemperature(hot_water_tank_temp_sensor);
    hot_water_outgoing_temp = getSlidingAverageTemperature(hot_water_outgoing_temp_sensor);
    hot_water_incoming_temp = getSlidingAverageTemperature(hot_water_incoming_temp_sensor);
    collector_outgoing_temp = getSlidingAverageTemperature(collector_outgoing_temp_sensor);
    collector_incoming_temp = getSlidingAverageTemperature(collector_incoming_temp_sensor);
    outer_temp = getSlidingAverageTemperature(outer_temp_sensor);
	
	heater_pressure = getP(heater_pressure_pin, heater_pressure);
	water_pressure = getP(water_pressure_pin, water_pressure);
	collector_pressure_water = getP4d5(collector_pressure_water_pin, collector_pressure_water);
	
	menu.update(); // Menü frissítése az új adatokkal
	delay(5); // Késleltetés a getValues() végén (megtartva a kérésnek megfelelően)
}
/*
// Kollektor menedzsment logika
void collectorManagement(){
	if(collector_valve > 100) collector_valve = 100;
	if(collector_valve < 0) collector_valve = 0;
	if(emergency_mode == 0){
		if(collector_is == 1){
			if(debug == 1) Serial.print(F("CollectorManagement started. Cycle number: "));
			if(debug == 1) Serial.println(collector_process_cycle_counter);
			float warmer_tank_temp;
			if(hot_water_tank_temp > heater_tank_temp){
				warmer_tank_temp = hot_water_tank_temp;
			}else{
				warmer_tank_temp = heater_tank_temp;
			}
			if(collector_pump == 0 && (collector_head_temp >= warmer_tank_temp + 50 || collector_head_temp >= collector_starting_temp)){
				if(hot_water_tank_temp < 70){
					collector_valve = 100;
				}else{
					collector_valve = 0;
				}
				if(collector_pump == 0){		
					collector_pump = 1;					
					if(debug == 1) Serial.println(F("Collector pump started"));
					collector_head_temp_when_started = collector_head_temp;
					if(debug == 1) Serial.print(F("Collector head temp:"));
					if(debug == 1) Serial.print(collector_head_temp_when_started);
					if(debug == 1) Serial.println(F("C"));
					collector_process_cycle_counter = 0;
				}
			}else if(collector_pump == 1 && heater_tank_temp > 85 && hot_water_tank_temp > 85){
				if(collector_pump != 0){
					if(debug == 1) Serial.println(F("Heater tank temp and hot water tank temp also high. Flow redirect to heating tank"));
					if(collector_valve > 0) collector_valve = collector_valve - 5;
					if(collector_valve < 0) collector_valve = 0;
				}
			}else if(collector_valve != 0 && heater_tank_temp < 80 && hot_water_tank_temp >= 80){
				if(debug == 1) Serial.println(F("Hot water tank temp too high. Flow redirect to heating tank"));
				if((collector_pressure_water > 0.35 || collector_process_cycle_counter % 10 == 0) && collector_valve > 0){
					if(collector_valve > 0) collector_valve = collector_valve - 5;
					if(collector_valve < 0) collector_valve = 0;
				}
				
			}else if(collector_valve != 100 && hot_water_tank_temp < 80 && heater_tank_temp >= 80){
				if(debug == 1) Serial.println(F("Heater tank temp too high. Flow redirect to hot water tank"));
				if((collector_pressure_water > 0.35 || collector_process_cycle_counter % 10 == 0) && collector_valve < 100){
					if(collector_valve < 100) collector_valve = collector_valve + 5;
					if(collector_valve > 100) collector_valve = 100;
				}
				
			}else if(collector_pump == 1 && hot_water_tank_temp < 80 && (collector_incoming_temp - collector_outgoing_temp > 4) && collector_process_cycle_counter > 10){
				if(debug == 1) Serial.println(F("Sunshine UV radiation is strong. Flow redirect to the hot water tank"));
				if((collector_pressure_water > 0.35 || collector_process_cycle_counter % 10 == 0) && collector_valve < 100){
					if(collector_valve < 100) collector_valve = collector_valve + 5;
					if(collector_valve > 100) collector_valve = 100;
				}

			}else if(collector_incoming_temp <= collector_outgoing_temp + collector_redirect_treshold && collector_process_cycle_counter > 30){
				if(collector_pump != 0){
					
					if(collector_valve != 0 && heater_tank_temp < hot_water_tank_temp && collector_outgoing_temp + collector_stop_treshold < collector_incoming_temp){
						if(debug == 1) Serial.println(F("In - out temp reach treshold. Flow redirect from hot water tank to heater tank"));
						if((collector_pressure_water > 0.35 || collector_process_cycle_counter % 10 == 0) && collector_valve > 0){
							if(collector_valve > 0) collector_valve = collector_valve - 5;
							if(collector_valve < 0) collector_valve = 0;
						}
						
					}else if(collector_valve != 100 && heater_tank_temp > hot_water_tank_temp && collector_outgoing_temp + collector_stop_treshold < collector_incoming_temp){
						if(debug == 1) Serial.println(F("In - out temp reach treshold. Flow redirect from heater tank to hot water tank"));
						if((collector_pressure_water > 0.35 || collector_process_cycle_counter % 10 == 0) && collector_valve < 100){
							if(collector_valve < 100) collector_valve = collector_valve + 5;
							if(collector_valve > 100) collector_valve = 100;
						}
						
					}else if(collector_incoming_temp <= collector_outgoing_temp + collector_stop_treshold){
						if(debug == 1) Serial.println(F("In - out temp equal. Collector pump stopped"));
						if(collector_pump == 1 && collector_tank_level == -1){
							collector_starting_faults = 0; // hibaszamlalo torlese
						}
						collector_pump = 0;
					}
				}
			}else if(collector_pump == 1 && collector_tank_level >= 1 && collector_process_cycle_counter > 4){
				collector_pump = 0;
				if(debug == 1) Serial.println(F("Collector malfunction. Unexpected value of tank level. (collector_tank_level >= 1) Pump stopped."));
				collector_starting_faults++;
				if(debug == 1) Serial.print(F("Unsuccessful collector pump starting: "));
				Serial.println(collector_starting_faults);
				if(collector_starting_faults > unsuccesful_collector_pump_launch_limit){
					collector_pump = 0;
					collector_is = 0;
					if(debug == 1) Serial.print(unsuccesful_collector_pump_launch_limit);
					if(debug == 1) Serial.println(F(" unsuccessful collector pump starts. Collector system stopped."));
				}
				
			}else if(collector_pump == 1 && collector_process_cycle_counter > 10 && collector_process_cycle_counter < 20 && collector_head_temp >= collector_head_temp_when_started - 5 && collector_pressure_water < 0.3){
				collector_pump = 0;
				if(debug == 1) Serial.println(F("Collector pump didn't push up the water to the collector head. Head temp not decreased. Pump stopped."));
				collector_starting_faults++;
				if(debug == 1){
					Serial.print(F("Unsuccessful collector pump launchings: "));
					Serial.print(collector_starting_faults);
					Serial.print(F(" / "));
					Serial.println(unsuccesful_collector_pump_launch_limit);
				}
				if(collector_starting_faults > unsuccesful_collector_pump_launch_limit){
					collector_pump = 0;
					collector_is = 0;
					if(debug == 1) Serial.print(unsuccesful_collector_pump_launch_limit);
					if(debug == 1) Serial.println(F(" unsuccessful collector pump starts. Collector system stopped."));
				}
				
			}else if(collector_pump == 1 && collector_process_cycle_counter > 20 && (collector_head_temp >= 100 || collector_head_temp > collector_incoming_temp + 10)){
				collector_pump = 0;
				collector_starting_faults = 0;
				if(debug == 1) Serial.println(F("Collector pump filled with air while running. Circulation malfunction. Pump stopped."));
				
			}else if(collector_pump == 1 && collector_process_cycle_counter > 2 && collector_pressure_water < 0.2){
				collector_pump = 0;
				collector_starting_faults++;
				if(debug == 1) Serial.println(F("Collector water pressure pump didn't push up the water to the collector head. (Water pressure lower than 0.2 bar) Outgoing water pressure not increased. Pump stopped."));
			}
			if(collector_tank_level == 0){
				if(collector_pump != 0){
					collector_pump = 0;
					if(debug == 1) Serial.println(F("Collector tank level: 0 -- Collector pump stopped"));
					if(collector_pump == 1 && collector_tank_level == -1){
						collector_starting_faults = 0; //hibaszamlalo torlese
					}
				}
			}
			collector_process_cycle_counter++;
		}else{

		}
	}
}
*/
// -------------------------------


void collectorManagement() {
	unsigned long currentTime = millis();
	if (emergency_mode == 0 || collector_is == 1) {
		/*
		if (emergency_mode != 0 || collector_is != 1) {
		// Ha vész vagy nincs működés, pumpát leállítjuk, állapotokat reseteljük rg
		if (pumpState != PUMP_OFF) {
		if (debug) Serial.println(F("Collector: Emergency mode or system off, stopping pump."));
		pumpState = PUMP_OFF;
		collector_pump = 0;
		}
		return;
		}
		*/
		// --- Tartályszint figyelés (gyors ciklusban) ---

		if (collector_tank_level == 0) {
			if (!emptyTankCheckInProgress) {
				emptyTankStartTime = currentTime;
				emptyTankCheckInProgress = true;
				if (debug) Serial.println(F("Collector warning: Tank empty, starting 60s shutdown timer."));
			} else if (currentTime - emptyTankStartTime >= EMPTY_TANK_DELAY) {
				if (collector_pump != 0) {
					if (debug) Serial.println(F("Collector warning: Tank empty > 60s, emergency shutdown."));
					pumpState = PUMP_OFF;
					collector_pump = 0;
					collector_is = 0;
				}
			}
		} else {
			// Tank nem üres, időzítő reset
			if (emptyTankCheckInProgress){
				if (debug) Serial.println(F("Collector tank level normal, shutdown timer canceled."));
				emptyTankCheckInProgress = false;
			}
		}

		// --- Pumpa állapotgépe ---
		switch (pumpState) {
			case PUMP_OFF:
				// Indítási feltételek ellenőrzése (indulhat-e a pumpa)
				if (canStartPump(currentTime)) {
				if (debug) Serial.println(F("Collector: Pump starting."));
				startPump(currentTime);
				}
				break;

			case PUMP_KICK_START:
				// Kick-start logika: pumpa rövid ideig megy, majd szünet, ismétlés max KICK_ATTEMPTS alkalommal
				handleKickStart(currentTime);
				break;

			case PUMP_RUNNING:
				// Folyamatos hibák ellenőrzése, szükség esetén pumpa leállítás
				monitorRunningPump(currentTime);
				break;

			case PUMP_WAIT_RESTART:
				// Várakozás az újraindításra, csak 5 perc után engedi az újraindítást
				if (currentTime - pumpWaitStartTime >= PUMP_RESTART_DELAY) {
				if (debug) Serial.println(F("Collector: Pump restart wait time elapsed, pump can be started again."));
				pumpState = PUMP_OFF;
				}
				break;
		}
		
		// --- Lassú ciklus hívása 30 mp-enként ---
		/* if (currentTime - lastSlowCycleTime >= SLOW_CYCLE_INTERVAL) {
		lastSlowCycleTime = currentTime;
		collectorManagementSlow();
		} */
		
	}else{
		pumpState = PUMP_OFF;
		collector_pump = 0;
	}
}

// Segédfüggvények

bool canStartPump(unsigned long currentTime) {
  // Feltételek az indításhoz, eredeti logikát követve
  if (collector_pump == 0) {
	
    float warmer_tank_temp = (hot_water_tank_temp > heater_tank_temp) ? hot_water_tank_temp : heater_tank_temp;
    bool tempIsHighEnough = (collector_head_temp >= warmer_tank_temp + 50) || (collector_head_temp >= collector_starting_temp);
	bool headOverheating = collector_head_temp > 150;
	bool buffersOverheated = (heater_tank_temp >= 80 && hot_water_tank_temp >= 80);
    bool tankLevelOk = collector_tank_level != 0;
    bool pipePressureOk = collector_pressure_water < 0.09;
    if (tempIsHighEnough && tankLevelOk && pipePressureOk && !headOverheating && !buffersOverheated) {
      // Ellenőrizzük, hogy nem vagyunk-e még várakozó állapotban (pl. újraindítási késleltetés)
      if (pumpState == PUMP_WAIT_RESTART) return false;
	  
	  collector_valve = target_collector_valve_position = (hot_water_tank_temp < 70) ? 100 : 0;
	  
      return true;
    }
  }
  return false;
}

void startPump(unsigned long currentTime) {
  // Indítás: kick-start vagy hidegindítás az eredeti logika szerint

  unsigned long timeSinceLastShutdown = currentTime - lastPumpShutdownTime;

  if (timeSinceLastShutdown > DELAY_2_HOURS) {
    // Hideg indítás
    if (debug) Serial.println(F("Collector message: Cold Start"));
	/*
    collector_pump = 1;
    pumpState = PUMP_RUNNING;
    collector_head_temp_when_started = collector_head_temp;
    pumpStartTime = currentTime;
	*/
	pumpState = PUMP_KICK_START;
    kickStage = 1;
    currentKickAttempt = 0;
    KICK_ATTEMPTS = 1;
    lastPumpActionTime = currentTime;
    collector_pump = 1;
    collector_head_temp_when_started = collector_head_temp;
	collector_process_cycle_counter = 0;
  } else if (timeSinceLastShutdown > DELAY_1_HOUR) {
    if (debug) Serial.println(F("Collector message: Collector pump kick-start initiated (1 hour)."));
    pumpState = PUMP_KICK_START;
    kickStage = 1;
    currentKickAttempt = 0;
    KICK_ATTEMPTS = 2;
    lastPumpActionTime = currentTime;
    collector_pump = 1;
    collector_head_temp_when_started = collector_head_temp;
	collector_process_cycle_counter = 0;
  } else {
    if (debug) Serial.println(F("Collector message: Collector pump kick-start initiated (short)."));
    pumpState = PUMP_KICK_START;
    kickStage = 1;
    currentKickAttempt = 0;
    KICK_ATTEMPTS = 5;
    lastPumpActionTime = currentTime;
    collector_pump = 1;
    collector_head_temp_when_started = collector_head_temp;
	collector_process_cycle_counter = 0;
  }
}

void handleKickStart(unsigned long currentTime) {
  if (kickStage == 1) {
    if (currentTime - lastPumpActionTime >= PUMP_KICK_ON_DURATION) {
      collector_pump = 0;
      kickStage = 2;
      lastPumpActionTime = currentTime;
      if (debug) {
        Serial.print(F("Collector message: "));
        Serial.print(currentKickAttempt);
        Serial.println(F(". pump kick finished, entering pause."));
      }
    }
  } else if (kickStage == 2) {
    if (currentTime - lastPumpActionTime >= PUMP_KICK_OFF_DURATION) {
      currentKickAttempt++;
      if (currentKickAttempt < KICK_ATTEMPTS) {
        kickStage = 1;
        lastPumpActionTime = currentTime;
        collector_pump = 1;
        if (debug) {
          Serial.print(F("Collector message: "));
          Serial.print(currentKickAttempt);
          Serial.println(F(". kick-start attempt"));
        }
      } else {
        // Kick-start vége, pumpa fut tovább
        pumpState = PUMP_RUNNING;
        collector_pump = 1;
        pumpStartTime = currentTime;
        if (debug) Serial.println(F("Collector message: Kick-start successful. Pump is now running."));
      }
    }
  }
}

void monitorRunningPump(unsigned long currentTime) {
	// Hibakezelés és szelepvezérlés a pumpa futása közben

	// 1. Hibák kezelése (gőzképződés, levegősödés, nyomás, túlmelegedés, stb.)
	bool stopPumpFlag = false;

	// Gőzképződés vagy túlmelegedés
	if (currentTime - pumpStartTime > DELAY_5_MINUTES && (collector_head_temp >= 120 || collector_head_temp > collector_head_temp_when_started + 10)) {
		if (debug) Serial.println(F("Collector message: Possible steam formation or overheating. Stopping pump."));
		stopPumpFlag = true;
		collector_starting_faults++;
	}

	// Nyomásprobléma (alacsony nyomás)
	if ((currentTime - pumpStartTime > DELAY_2_MINUTES) && collector_pressure_water < 0.2 && collector_head_temp > 100) {
		if (debug){
			Serial.print(F("Collector message: Collector head is hot and low water pressure detected: "));
			Serial.print(collector_pressure_water);
			Serial.println(F(" bar. Stopping pump."));
		}
		stopPumpFlag = true;
		collector_starting_faults++;
	}

	// Indítási hibák törlése, ha a szivattyú már 1 órája fut és a nyomás is megfelelő. 
	if ((currentTime - pumpStartTime > DELAY_1_HOUR) && (collector_head_temp < 100)) {
		collector_starting_faults = 0;
	}
	// Tartály szint probléma már gyors ciklusban kezelve (nem kell itt)

	if (stopPumpFlag) {
		stopPump(currentTime);
		return;
	}

	// 2. Szelepvezérlés és pumpa leállítási logika (összes fő szabály rendszerezve)
	if(collector_is == 1){
		// Először számoljuk ki a melegebb és hidegebb tartályt, a cél szelepállást és a többieket...
		float warmer_tank_temp = (hot_water_tank_temp > heater_tank_temp) ? hot_water_tank_temp : heater_tank_temp;
		float cooler_tank_temp = (hot_water_tank_temp > heater_tank_temp) ? heater_tank_temp : hot_water_tank_temp;
		bool coldHead = collector_incoming_temp <= collector_outgoing_temp + collector_redirect_treshold;
		bool tempDifferenceForStop = collector_incoming_temp <= collector_outgoing_temp + collector_stop_treshold;
		int cooler_tank = (hot_water_tank_temp < heater_tank_temp) ? 100 : 0;

		// Szelep vezérlés
		if (heater_tank_temp > 80 && hot_water_tank_temp > 80) {
			// Mindkettő túl meleg: szelep fix 35%
			if (collector_valve != 35) {
				collector_valve = 35;
				if (debug) Serial.println(F("Both tanks hot, valve set to 35%"));
				lastValveChangeTime = currentTime;
			}
			stopPump(currentTime);
		} else if (hot_water_tank_temp >= 80 && heater_tank_temp < 80) {
			// HMV túl meleg, szelep csökkent
			if (collector_valve > 0 && (currentTime - lastValveChangeTime >= valveChangeInterval) && (abs(collector_incoming_temp - collector_outgoing_temp) < 6)) {
				collector_valve -= 5;
				if (collector_valve < 0) collector_valve = 0;
				lastValveChangeTime = currentTime;
				if (debug) Serial.print(F("HMV too hot, decreasing valve to "));
				if (debug) Serial.print(collector_valve);
				if (debug) Serial.println(F("%"));
			}
		} else if (collector_head_temp > 99 && collector_outgoing_temp > 90) {
			// Fej túl meleg, a hidegebb tartályra váltunk
			if (cooler_tank == 0 && collector_valve > 0 && (currentTime - lastValveChangeTime >= valveChangeInterval) && (abs(collector_incoming_temp - collector_outgoing_temp) < 6)) {
				collector_valve -= 5;
				if (collector_valve < 0) collector_valve = 0;
				lastValveChangeTime = currentTime;
				if (debug) Serial.print(F("Collector head overheated, decreasing valve to "));
				if (debug) Serial.print(collector_valve);
				if (debug) Serial.println(F("%"));
			}
			if (cooler_tank == 100 && collector_valve < 100 && (currentTime - lastValveChangeTime >= valveChangeInterval) && (abs(collector_incoming_temp - collector_outgoing_temp) < 6)) {
				collector_valve += 5;
				if (collector_valve > 100) collector_valve = 100;
				lastValveChangeTime = currentTime;
				if (debug) Serial.print(F("Collector head overheated, increasing valve to "));
				if (debug) Serial.print(collector_valve);
				if (debug) Serial.println(F("%"));
			}
		} else if (heater_tank_temp >= 80 && hot_water_tank_temp < 80) {
			// Fűtési tartály túl meleg, szelep növel
			if (collector_valve < 100 && (currentTime - lastValveChangeTime >= valveChangeInterval) && (abs(collector_incoming_temp - collector_outgoing_temp) < 6)) {
				collector_valve += 5;
				if (collector_valve > 100) collector_valve = 100;
				lastValveChangeTime = currentTime;
				if (debug) Serial.println(F("Heater tank too hot, increasing valve"));
			}
		} else if (hot_water_tank_temp < 78 && (abs(collector_incoming_temp - collector_outgoing_temp) > 4) && (abs(collector_incoming_temp - collector_outgoing_temp) < 7) && (currentTime - pumpStartTime > DELAY_5_MINUTES) && currentTime - lastValveChangeTime >= valveChangeInterval) {
			// Erős napsütés, elsődleges a HMV, ha túl forró, akkor fűtési tartály
			if (collector_valve < 100) {
				collector_valve += 5;
				if (collector_valve > 100) collector_valve = 100;
				lastValveChangeTime = currentTime;
				if (debug) Serial.print(F("Strong sunshine, redirecting flow to hot water tank: "));
				if (debug) Serial.print(collector_valve);
				if (debug) Serial.println(F("%"));
			}
		}else if (coldHead && (currentTime - pumpStartTime > DELAY_15_MINUTES) && (abs(collector_incoming_temp - collector_outgoing_temp) < 6)) {
			// Leállítási feltételek késleltetéssel - melegebb tartályról hidegebbre váltás logika
			//bool tempDifferenceForChange = (collector_outgoing_temp + collector_stop_treshold <= collector_incoming_temp);
			
			target_collector_valve_position = cooler_tank;
			if(collector_valve != target_collector_valve_position && currentTime - lastValveChangeTime >= valveChangeInterval){
				collector_valve = (target_collector_valve_position > collector_valve) ? (collector_valve + 5) : (collector_valve - 5);
				if (collector_valve < 0) collector_valve = 0;
				if (collector_valve > 100) collector_valve = 100;
				lastValveChangeTime = currentTime;
				if (debug) Serial.print(F("Redirecting flow to cooler tank: "));
				if (debug) Serial.print(collector_valve);
				if (debug) Serial.println(F("%"));
			}
		}

		if (tempDifferenceForStop && cooler_tank == collector_valve && (currentTime - pumpStartTime > DELAY_15_MINUTES)) {
			if (debug) Serial.println(F("Temperatures equalized, stopping pump"));
			stopPump(currentTime);
			collector_starting_faults = 0;
		}
	}
}

void stopPump(unsigned long currentTime) {
  collector_pump = 0;
  pumpState = PUMP_WAIT_RESTART;
  lastPumpShutdownTime = currentTime;
  pumpWaitStartTime = currentTime;
  if (debug) {
    Serial.print(F("Collector pump stopped. Fault count: "));
    Serial.println(collector_starting_faults);
  }
  if (collector_starting_faults > unsuccesful_collector_pump_launch_limit) {
    collector_is = 0;
    if (debug) Serial.println(F("Collector system stopped due to repeated failures."));
  }
}

// Itt folytathatod a collectorManagementSlow() definíciójával, ami 30 mp-es ciklusban fut
void collectorManagementSlow() {
	// Ez lehet egy leegyszerűsített, de fontos feladatokat ellátó rutin (pl. hosszabb távú monitorozás, állapotfrissítés stb.)
	// A részletek az eredeti kódod alapján
	
	if(collector_pump == 1){
		collector_process_cycle_counter++;
		if (debug) Serial.print(F("Collector slow cycle running. "));
		if (debug) Serial.print(collector_process_cycle_counter);
		if (debug) Serial.println(F(". round."));
	}
	// Például a hibaszámláló resetelése, vagy más hosszabb távú ellenőrzések
}





// Víz keringetés menedzsment logika
void water_circulation_management(){
	if(emergency_mode == 0){
		if(water_circulation_is == 1){
			if(debug == 1) Serial.println(F("Water circulation mamagement started."));
			if(min_hot_water_temp < hot_water_tank_temp && hot_water_outgoing_temp < max_hot_water_outgoing_temp){
				if(hot_water_incoming_temp < hot_water_outgoing_temp - 2){
					if(water_pump == 0){
						water_pump = 1;
						if(debug == 1) Serial.println(F("Hot water pump started"));
					}
				}
			}else{
				if(water_pump == 1){
					water_pump = 0;
					if(debug == 1) Serial.println(F("Hot water pump stopped"));
				}
			}
		}
	}
}

// Státusz küldése soros porton (JSON formátumban)
void sendStatus(){
    // A CAN-BUS hálózatra való küldést itt is meg kell tartani
    floatToCAN(0x01, 0, current_temp);
    floatToCAN(0x02, 0, target_temp);
    intToCAN(0x03, 0, heating_is);
    intToCAN(0x04, 0, collector_is);
    intToCAN(0x05, 0, water_circulation_is);
    intToCAN(0x06, 0, gas_boiler);
    intToCAN(0x07, 0, heater_pump);
    intToCAN(0x08, 0, collector_pump);
    intToCAN(0x09, 0, water_pump);
    intToCAN(0x0A, 0, AC_incoming);
    intToCAN(0x0B, 0, AC_heating);
    intToCAN(0x0C, 0, bypass_valve);
    intToCAN(0x0D, 0, collector_valve);
    floatToCAN(0x0E, 0, outer_temp);
    floatToCAN(0x0F, 0, heater_pressure);
    floatToCAN(0x10, 0, heater_outgoing_temp);
    floatToCAN(0x11, 0, heater_incoming_temp);
    floatToCAN(0x12, 0, heater_incoming_temp1);
    floatToCAN(0x13, 0, heater_incoming_temp2);
    floatToCAN(0x14, 0, heater_incoming_temp3);
    floatToCAN(0x15, 0, heater_tank_temp);
    floatToCAN(0x16, 0, heater_wood_burning_temp);
    floatToCAN(0x17, 0, hot_water_tank_temp);
    floatToCAN(0x18, 0, collector_pressure_water);
    floatToCAN(0x19, 0, collector_outgoing_temp);
    floatToCAN(0x1A, 0, collector_incoming_temp);
    floatToCAN(0x1B, 0, collector_head_temp);
    floatToCAN(0x27, 0, water_pressure);
    floatToCAN(0x1C, 0, hot_water_outgoing_temp);
    floatToCAN(0x1D, 0, hot_water_incoming_temp);
    intToCAN(0x1E, 0, heating_mode);
    floatToCAN(0x1F, 0, max_outgoing_temp);
    intToCAN(0x20, 0, target_outgoing_temp);
    intToCAN(0x21, 0, system_error);
    floatToCAN(0x22, 0, collector_pressure_air);
    intToCAN(0x23, 0, collector_tank_level);
    floatToCAN(0x24, 0, dT);
    floatToCAN(0x25, 0, max_hot_water_temp);
    floatToCAN(0x26, 0, min_hot_water_temp);
    intToCAN(0x27, 0, AC_heating_element);

    // Soros kommunikáció
    String jsonString = "{";
    bool changed = false;

    // Ellenőrizzük, hogy eltelt-e egy perc
    if (millis() - lastFullSendTime >= fullSendInterval) {
        // Teljes adatsor küldése
		jsonString += "\"current_temp\": " + String(current_temp);
		jsonString += ", \"target_temp\": " + String(target_temp);
		jsonString += ", \"heating_is\": " + String(heating_is);
		jsonString += ", \"collector_is\": " + String(collector_is);
		jsonString += ", \"water_circulation_is\": " + String(water_circulation_is);
		jsonString += ", \"gas_boiler\": " + String(gas_boiler);
		jsonString += ", \"heater_pump\": " + String(heater_pump);
		jsonString += ", \"collector_pump\": " + String(collector_pump);
		jsonString += ", \"water_pump\": " + String(water_pump);
		jsonString += ", \"AC_incoming\": " + String(AC_incoming);
		jsonString += ", \"AC_heating\": " + String(AC_heating);
		jsonString += ", \"AC_remote\": " + String(AC_remote);
		jsonString += ", \"AC_heating_element\": " + String(AC_heating_element);
		jsonString += ", \"bypass_valve\": " + String(bypass_valve);
		jsonString += ", \"collector_valve\": " + String(collector_valve);
		jsonString += ", \"outer_temp\": " + String(outer_temp);
		jsonString += ", \"heater_pressure\": " + String(heater_pressure);
		jsonString += ", \"heater_outgoing_temp\": " + String(heater_outgoing_temp);
		jsonString += ", \"heater_incoming_temp\": " + String(heater_incoming_temp);
		jsonString += ", \"heater_incoming_temp1\": " + String(heater_incoming_temp1);
		jsonString += ", \"heater_incoming_temp2\": " + String(heater_incoming_temp2);
		jsonString += ", \"heater_incoming_temp3\": " + String(heater_incoming_temp3);
		jsonString += ", \"heater_tank_temp\": " + String(heater_tank_temp);
		jsonString += ", \"heater_wood_burning_temp\": " + String(heater_wood_burning_temp);
		jsonString += ", \"hot_water_tank_temp\": " + String(hot_water_tank_temp);
		jsonString += ", \"collector_pressure_air\": " + String(collector_pressure_air);
		jsonString += ", \"collector_pressure_water\": " + String(collector_pressure_water);
		jsonString += ", \"collector_outgoing_temp\": " + String(collector_outgoing_temp);
		jsonString += ", \"collector_incoming_temp\": " + String(collector_incoming_temp);
		jsonString += ", \"collector_head_temp\": " + String(collector_head_temp);
		jsonString += ", \"collector_tank_level\": " + String(collector_tank_level);
		jsonString += ", \"collector_starting_faults\": " + String(collector_starting_faults);
		jsonString += ", \"hot_water_outgoing_temp\": " + String(hot_water_outgoing_temp);
		jsonString += ", \"water_pressure\": " + String(water_pressure);
		jsonString += ", \"max_hot_water_temp\": " + String(max_hot_water_temp);
		jsonString += ", \"min_hot_water_temp\": " + String(min_hot_water_temp);
		jsonString += ", \"hot_water_incoming_temp\": " + String(hot_water_incoming_temp);
		jsonString += ", \"heating_mode\": " + String(heating_mode);
		jsonString += ", \"max_outgoing_temp\": " + String(max_outgoing_temp);
		jsonString += ", \"target_outgoing_temp\": " + String(target_outgoing_temp);
		jsonString += ", \"system_error\": " + String(error_message);
		jsonString += ", \"dT\": " + String(dT, 3);

        lastFullSendTime = millis();
    } else {
        // Csak a megváltozott értékek küldése
        if (current_temp != previousValues.current_temp) {
            jsonString += "\"current_temp\": " + String(current_temp);
            previousValues.current_temp = current_temp;
            changed = true;
        }

        if (target_temp != previousValues.target_temp) {
            if (changed) jsonString += ", ";
            jsonString += "\"target_temp\": " + String(target_temp);
            previousValues.target_temp = target_temp;
            changed = true;
        }
        // ... és így tovább minden változóra
    }

    if (changed || (millis() - lastFullSendTime < fullSendInterval)) {
        jsonString += "}";
        Serial.println(jsonString);
        Serial.flush();
    }
}

// A PC felől érkező vezérlő változókat felismeri és kezeli
void putVar(String json){
	int f = json.indexOf("{");
	int l = json.indexOf("}");
	if(f == 0 && l != -1){
		json.replace("'", "\"");
		json.replace(" ", "");
		int i = 0;
		do {
			int s = json.indexOf("\"") + 1;
			if(s == 0) break;
			int e = json.indexOf("\"", s);
			if(e == -1) break;
			String name = json.substring(s, e);
			
			int valStart = json.indexOf(":", e) + 1;
			if(valStart == 0) break;
			
			int valEnd = json.indexOf(",", valStart);
			int valEnd2 = json.indexOf("}", valStart);
			if(valEnd == -1 || (valEnd2 != -1 && valEnd2 < valEnd)) valEnd = valEnd2;
			if(valEnd == -1) valEnd = json.length();
			
			String val = json.substring(valStart, valEnd);
			
			json = json.substring(valEnd);
			
			// === MÓDOSÍTOTT RÉSZ: AZ EEPROM ÍRÁS HELYETT A STRUKTÚRÁT FRISSÍTJÜK ===
			bool shouldSave = false; // Jelző, ha menteni kell
			
			if(name == "target_temp"){
				target_temp = val.toFloat();
				shouldSave = true;
			}
			else if(name == "heating_is"){
				heating_is = val.toInt();
				if(heating_is == 0){
					gas_boiler = 1;
					heater_pump = 0;
				}
				shouldSave = true;
			}
			else if(name == "collector_is"){
				collector_is = val.toInt();
				if(collector_is == 0){
					collector_starting_faults = 0;
					pumpState = PUMP_OFF;
					collector_pump = 0;
				}
				shouldSave = true;
			}
			else if(name == "water_circulation_is"){
				water_circulation_is = val.toInt();
				shouldSave = true;
			}
			else if(name == "gas_boiler"){
				gas_boiler = val.toInt();
				shouldSave = true;
			}
			else if(name == "heater_pump"){
				heater_pump = val.toInt();
				heating_is = 0;
			}
			else if(name == "collector_pump"){
				collector_pump = val.toInt();
				collector_is = 0;
				collector_starting_faults = 0;
				shouldSave = true;
				lastHeatingManage = timeCounter;
			}
			else if(name == "water_pump"){
				water_pump = val.toInt();
			}
			else if(name == "AC_heating"){
				AC_heating = val.toInt();
				shouldSave = true;
			}
			else if(name == "AC_heating_element"){
				AC_heating_element = val.toInt();
				shouldSave = true;
			}
			else if(name == "bypass_valve"){
				bypass_valve = val.toInt();
				heating_is = 0;
				shouldSave = true;
			}
			else if(name == "collector_valve"){
				collector_valve = val.toInt();
				shouldSave = true;
			}
			else if(name == "heating_mode"){
				heating_mode = val.toInt();
				shouldSave = true;
			}
			else if(name == "max_outgoing_temp"){
				max_outgoing_temp = val.toFloat();
				shouldSave = true;
			}
			else if(name == "max_hot_water_temp"){
				max_hot_water_temp = val.toFloat();
				shouldSave = true;
			}
			else if(name == "min_hot_water_temp"){
				min_hot_water_temp = val.toFloat();
				shouldSave = true;
			}
			else if(name == "target_outgoing_temp"){
				target_outgoing_temp = val.toFloat();
				shouldSave = true;
			}
			else if(name == "release"){
				release = val.toInt();
			}
			
			if (shouldSave) {
				saveToEeprom();
			}

			i++;
		} while(i < 20 && json.indexOf("\"") != -1);
	}
}

void checkBypassValveStatus() {
    // Szelep működésének ellenőrzése csak normál üzemben
    if (heating_is == 1 && isGreenModeStabilized && emergency_mode == 0) {
        float minRequiredTemp = target_outgoing_temp - 2.0; // Hibaküszöb
        
        // Hibajelzés, ha a kimenő hőmérséklet túl alacsony
        if (heater_outgoing_temp < minRequiredTemp) {
            error_trigger = 9; 
            error_message = 18; // Új hibakód az LCD-re
            Serial.println(F("Bypass valve fault: cannot reach target outgoing temperature."));
            
            digitalWrite(system_error_pin, HIGH);
            bypass_valve = 50; // Szelep biztonságos pozícióba
            BYPASS.rotate(bypass_valve);
            
            AC_heating = 0; // Kikapcsoljuk az elektromos fűtést!
            saveToEeprom();
        }
    }
}

// Fűtésmenedzsment logika
// 1. Fűtési görbe alapja: a cél-előremenő hőmérséklet (külső hőmérséklettel korrigálva)
float get_avg_outgoing_temp(float t_target, float t_outer) {
    float t_comp;
    // t_target * 2.1 az alap, a + 2 az eltolás a nulla origóról 2 fokra. Ha t_outer negatív, az emeli a t_comp értékét, ha pozitív, csökkenti.
    t_comp = (t_target * 2.05) + 2 - t_outer;
    return t_comp;
}

// Fűtésmenedzsment logika
void heatManagement(){
	float avg_outgoing_temp;
    // Az előző ciklus target_outgoing_temp értékével inicializáljuk a lokális változót.
	float new_target_outgoing_temp = target_outgoing_temp; 

    // 1. ELŐKÉSZÍTÉS ÉS GYORS KILÉPÉS
    // Ha vészüzem van, vagy ha a fűtés nincs engedélyezve, kilépés.
	if(emergency_mode != 0 || heating_is != 1){ 
		return;
	}

    // Fűtési görbe alapjának kiszámítása
    avg_outgoing_temp = get_avg_outgoing_temp(target_temp, outer_temp);
	
	// 2. SZENZOR ÉRTÉKEK ALAPJÁN TÖRTÉNŐ HŐMÉRSÉKLETI CÉL BEÁLLÍTÁSA
    
    // 2A) Túlfűtés Elleni Védelem (Hűtés / Fűtés Leállítása)
	if(current_temp >= target_temp + 0.35){ 
        if(heater_pump != 0){
            heater_pump = 0; // Szivattyú azonnal leáll
            if(debug == 1) Serial.println(F("Túlfűtés >= 0.3°C. Szivattyú leállítva."));
        }
        // Gázkazán leállítás, mert a célhőmérséklet alacsonyabb, mint az aktuális hőmérséklet)
        if(gas_boiler == 1){ 
            gas_boiler = 0;
            if(debug == 1) Serial.println(F("Túlfűtés. Gázkazán leállítva."));
        }
		// Ha messze van a célhőmérséklettől, a biztonság kedvéért resetelhetjük az integrál tagot.
		integral_sum = 0.0;
        return; // Nincs szükség a további logikára
	}

    // 2B) Finomhangolás (Enyhe Túllövés: 0.25°C < Hőm. < 0.5°C)
    else if(current_temp > target_temp + 0.25 && heater_pump == 1){
        //float base_temp = target_temp + 8.0;
        // Külső hőmérséklet kompenzáció - ha hideg, csökkentjük a korrekció mértékét
        //if(outer_temp < 0.0) base_temp -= (outer_temp); 
		//new_target_outgoing_temp = min(base_temp, max_outgoing_temp);
		new_target_outgoing_temp = new_target_outgoing_temp - 0.9;
		if(target_outgoing_temp != new_target_outgoing_temp){
			if(debug == 1) Serial.print(F("Enyhe túllövés. Cél-előremenő csökkentve. Cél kimenő hőmérséklet: "));
			if(debug == 1) Serial.print(new_target_outgoing_temp);
			if(debug == 1) Serial.println(F("°C"));
		}
		// Ha messze van a célhőmérséklettől, a biztonság kedvéért resetelhetjük az integrál tagot.
		integral_sum = 0.0;
    }

    // 2C) Aktív Fűtés (current_temp <= target_temp + 0.2)
    else { 
        float temp_diff = target_temp - current_temp; // Negatív érték = túllövés. Pozitív érték = Alacsony hőmérséklet.

        // C1: Nagy Hiány (temp_diff >= 0.21°C) - Agresszív fűtés
        if(temp_diff >= 0.2 && heater_pump == 1){
			if(heater_tank_temp > 65 && heater_tank_temp_sensor.trend >= 0){ // Ha a tartály > 65 és a tartály hőmérséklete stagnál, vagy emelkedik. 
				new_target_outgoing_temp = min(heater_tank_temp - 1.0, max_outgoing_temp); // A lehető legmagasabb érték kiszámolása, összevetve a tartály és a max értéket.
				new_target_outgoing_temp = max(new_target_outgoing_temp, avg_outgoing_temp);
				if(bypass_valve <= 50){ // Tartály túlhűlés megakadályozása az agresszív hőkivétel közben
					bypass_valve = 50;
					new_target_outgoing_temp = max(avg_outgoing_temp, heater_outgoing_temp);
				}
				new_target_outgoing_temp = min(new_target_outgoing_temp, max_outgoing_temp);
				//new_target_outgoing_temp = max(new_target_outgoing_temp, avg_outgoing_temp); // A valós működési érték kiszámolása
				if(target_outgoing_temp != new_target_outgoing_temp){
					if(debug == 1) Serial.print(F("Nagy hőmérséklet hiány. Agresszív fűtési meredekség. Cél kimenő hőmérséklet: "));
					if(debug == 1) Serial.print(new_target_outgoing_temp);
					if(debug == 1) Serial.println(F(" °C"));
				}
			}else{
				new_target_outgoing_temp = min(avg_outgoing_temp, max_outgoing_temp);
				if(target_outgoing_temp != new_target_outgoing_temp){
					if(debug == 1) Serial.print(F("Nagy hőmérséklet hiány, de a tartály 65°C alatt van. Mérsékelt fűtési meredekség. Cél kimenő hőmérséklet: "));
					if(debug == 1) Serial.print(new_target_outgoing_temp);
					if(debug == 1) Serial.println(F(" °C"));
				}
			}
			// Ha messze van a célhőmérséklettől, a biztonság kedvéért resetelhetjük az integrál tagot.
			integral_sum = 0.0;
        }
        
        // C2: Közepes Hiány (0.22°C <= temp_diff < 2°C)
        else if(temp_diff >= 0.18 && heater_pump == 1){
             // Az eredeti kód szerint itt is a fűtési görbe (max_outgoing_temp-re korlátozva) a cél.
            new_target_outgoing_temp = min(avg_outgoing_temp, max_outgoing_temp);
			if(target_outgoing_temp != new_target_outgoing_temp){
				if(debug == 1) Serial.print(F("Közepes hiány. Mérsékelt fűtési meredekség. Cél kimenő hőmérséklet: "));
				if(debug == 1) Serial.print(new_target_outgoing_temp);
				if(debug == 1) Serial.println(F(" °C"));
			}
			// Ha messze van a célhőmérséklettől, a biztonság kedvéért resetelhetjük az integrál tagot.
			integral_sum = 0.0;
        }
        
        // C3: Célhőmérséklet közelében (-0.2°C <= temp_diff < 0.2°C)
		
		/*
		// Globális változók a PID-hez, a heatManagement hőmérsékletszabályozásához
		float Kp = 3.0; // Proporcionális tényező (maradhat 1.0)
		float Ki = 0.01; // Integráló tényező (nagyon kicsi, pl. 0.005)
		float Kd = 10.0; // Deriváló tényező (erősen csökkentve 10.0-ról 3.0-ra!)
		float integral_sum = 0.0;
		const float INTEGRAL_LIMIT = 50.0; // Limit az I-tag túlcsordulása ellen
		*/
		else if(temp_diff >= -0.25 && heater_pump == 1){ 
			if(dt_exe == 0){
				
				float correction = 0.0;
				// 1. INTEGRÁLÁS (I-tag)
				// Ha a rendszer nem a 0.0 +- 0.05°C tartományban van, gyűjtjük a hibát.
				// Csak a cél közelében integrálunk, és korlátozzuk (Anti-Windup).
				integral_sum += temp_diff;
				// Limitálás: Megakadályozza a túlcsordulást (Windup)
				if (integral_sum > INTEGRAL_LIMIT) integral_sum = INTEGRAL_LIMIT;
				if (integral_sum < -INTEGRAL_LIMIT) integral_sum = -INTEGRAL_LIMIT;
				
					
	
				// 2. PID KORREKCIÓ KISZÁMÍTÁSA
				float p_correction = Kp * temp_diff;
				float i_correction = Ki * integral_sum;
				float d_correction = Kd * dT;

				correction = p_correction + i_correction + d_correction;
				
				// Csak akkor módosítunk, ha van korrekció
				if(correction != 0.0){
					new_target_outgoing_temp += correction;
					
					new_target_outgoing_temp = min(new_target_outgoing_temp, avg_outgoing_temp);
					new_target_outgoing_temp = max(new_target_outgoing_temp, 28.0);
					new_target_outgoing_temp = min(new_target_outgoing_temp, max_outgoing_temp);

					//if(debug == 1){
					//	Serial.print(F("Delta T korrekció (")); Serial.print(correction); Serial.print(F("°C): ")); Serial.print(new_target_outgoing_temp); Serial.println(F("°C"));
					//}
					if(debug == 1){
						Serial.print(F("PID Korrekció (P:")); Serial.print(p_correction); Serial.print(F(" I:")); Serial.print(i_correction); Serial.print(F(" D:")); Serial.print(d_correction);
						Serial.print(F(") Össz:")); Serial.print(correction); Serial.print(F("°C -> Cél: ")); Serial.print(new_target_outgoing_temp); Serial.println(F("°C"));
					}
				} else if(debug == 1) {
					 //Serial.println(F("Delta T: Nincs műveletre szükség."));
				}
				dt_exe = 1; 
			} else if(debug == 1) {
				//Serial.println(F("Várakozás új dT értékre."));
			}
		}
    }
    
    // A cél-előremenő hőmérséklet beállítása
    target_outgoing_temp = new_target_outgoing_temp;

    // 3. HŐFORRÁS VEZÉRLÉS (A hiszterézis logikával)
    
    // A Gázkazán Üzemmód feltétele: csak akkor váltson, ha már a tartály már hideg ÉS a kimenő víz is hideg.
    if(heater_tank_temp < target_outgoing_temp && heater_outgoing_temp < target_outgoing_temp){
        // GÁZKAZÁN ÜZEMMÓD
        heater_pump = 0; // Szivattyú kikapcsol
        if(current_temp <= target_temp){
            if(gas_boiler != 1){
                gas_boiler = 1; // Gázkazán bekapcsol
                if(debug == 1) Serial.println(F("Gázkazán Üzem: Tartály és kimenő víz hideg. Gázkazán BE."));
            }
        }else{
            if(gas_boiler != 0){
                gas_boiler = 0; // Gázkazán kikapcsol
                if(debug == 1) Serial.println(F("Gázkazán Üzem: Cél elérve. Gázkazán KI."));
            }
        }
    }else{
        // ZÖLD ÜZEMMÓD (Fő tartály/Puffer meleg)
        if(heater_pump == 0){ // Ha a szivattyú ki volt kapcsolva, most visszakapcsolunk
            
            
			
            // Fűtés szivattyú csak akkor induljon, ha a gázkazán már legalább 2 perce kikapcsolt. (Hogy ne dolgozzanak egyszerre a szivattyúk)
			if(gas_boiler == 1){ // Először kikapcsoljuk a gázkazánt, hogy legyen friss gas_boiler_off_time értékünk.
				gas_boiler = 0;	 // Gázkazán kikapcsol
				gas_boiler_off_time = millis();
				if(debug == 1) Serial.println(F("Gázkazán KI."));
				// Keverőszelep beállítása a tartály hőmérséklete alapján
			}else{
				if(millis() - gas_boiler_off_time < DELAY_2_MINUTES){
					if(heater_tank_temp > 60) bypass_valve = 90;
					else if(heater_tank_temp > 40) bypass_valve = 80;
					else bypass_valve = 60;
					if(debug == 1) Serial.println(F("Bypass szelepállás előkészítése a Zöld Üzem indulásához."));
				}
				if(millis() - gas_boiler_off_time >= DELAY_2_MINUTES) {
					heater_pump = 1; // Fűtés szivattyú bekapcsol
					if(debug == 1) Serial.println(F("Zöld Üzem: Tartály elég meleg. Szivattyú BE."));		
					if(debug == 1) {
						Serial.print(F("Tartály hőm: ")); Serial.print(heater_tank_temp); 						
						Serial.print(F("°C > Cél előremenő: ")); Serial.print(target_outgoing_temp); Serial.println(F("°C"));
					}
				}else{
					if(debug == 1) Serial.println(F("Zöld Üzem: Várakozás a gázkazán teljes leállására, a fűtés szivattyú hamarosan indul."));
				}
			}
           
        }else{
			if(gas_boiler == 1){
				gas_boiler = 0;
				if(debug == 1) Serial.println(F("Zöld Üzem: Gázkazán kényszerített leállítása, mert a fűtésszivattyú üzemel."));
			}
		}
        // Ha a szivattyú már ment (heater_pump == 1), egyszerűen hagyjuk futni a zöld üzemmódot.
    }
}



// Bypass szelep vezérlési logika
void set_bypass_valve(){
	// Bypass szelep szabályok
	if(emergency_mode == 0){ // Csak ha nincs vészüzem
		if(heating_is == 1){ // Ha a fűtés engedélyezve van
			// Gázkazán üzemmód szelepállása
			if(gas_boiler == 1){
				if(heater_tank_temp >= heater_incoming_temp) bypass_valve = 100; // A tartály teljesen lezárva
			}
			// Szelepmozgatás sebességének adaptálása a hőmérséklet különbség alapján
			if(abs(heater_outgoing_temp - target_outgoing_temp) >= 5){
				valveDelay = 5000; // 5 másodperc
			}else if(abs(heater_outgoing_temp - target_outgoing_temp) < 5 && abs(heater_outgoing_temp - target_outgoing_temp) >= 2){
				valveDelay = 10000; // 10 másodperc
			}else if(abs(heater_outgoing_temp - target_outgoing_temp) < 2 && abs(heater_outgoing_temp - target_outgoing_temp) >= 1){
				valveDelay = 20000; // 20 másodperc
			}
			
			// Szelep pozíciójának finomhangolása (csak ha a fűtés szivattyú megy és eltelt a késleltetés)
			if(heater_pump == 1 && lastValveMove + valveDelay < timeCounter){
				if(heater_outgoing_temp > target_outgoing_temp + 1 && bypass_valve < 100){
					bypass_valve++; // Ha melegebb a kimenő, mint a cél, a szelepet a visszatérő cső felé állítja
				}
				if(heater_outgoing_temp < target_outgoing_temp - 1 && bypass_valve > 0){
					bypass_valve--; // Ha hidegebb a kimenő, mint a cél, a szelepet a tartály felé állítja
				}
			}
		}
	}
	lastValveMove = timeCounter; // Frissíti az utolsó szelepmozgatás idejét
}

// CAN üzenet küldése int adattal
void intToCAN(byte can_id, int isCommand, int i){
  canMsg.can_id = can_id;
  canMsg.can_dlc = 8; // Data Length Code
  canMsg.data[0] = isCommand; // 0 for data, 1 for command
  canMsg.data[1] = 0; // Type: 0 for int
  canMsg.data[2] = (i < 0) ? 1 : 0; // Sign: 1 for negative, 0 for positive
  canMsg.data[3] = abs(i); // Integer part
  // For integers, remaining bytes can be zero or used for larger integers if needed
  canMsg.data[4] = 0;
  canMsg.data[5] = 0;
  canMsg.data[6] = 0;
  canMsg.data[7] = 0;
  mcp2515.sendMessage(&canMsg);
  if(CANdebug == 1) {
    Serial.print(F("CAN Sent (int): ID=0x"));
    Serial.print(can_id, HEX);
    Serial.print(F(", Val="));
    Serial.println(i);
  }
}

// CAN üzenet küldése float adattal
void floatToCAN(byte can_id, int isCommand, float f){
  canMsg.can_id = can_id;
  canMsg.can_dlc = 8; // Data Length Code
  canMsg.data[0] = isCommand; // 0 for data, 1 for command
  canMsg.data[1] = 1; // Type: 1 for float
  canMsg.data[2] = (f < 0) ? 1 : 0; // Sign: 1 for negative, 0 for positive
  int intPart = (int)abs(f);
  int decPart = (int)((abs(f) - intPart) * 100); // Get two decimal places
  canMsg.data[3] = intPart; // Integer part
  canMsg.data[4] = decPart; // Decimal part (multiplied by 100)
  // For floats, remaining bytes can be zero or used for more precision if needed
  canMsg.data[5] = 0;
  canMsg.data[6] = 0;
  canMsg.data[7] = 0;
  mcp2515.sendMessage(&canMsg);
  if(CANdebug == 1) {
    Serial.print(F("CAN Sent (float): ID=0x"));
    Serial.print(can_id, HEX);
    Serial.print(F(", Val="));
    Serial.println(f, 2); // Print with 2 decimal places
  }
}

void antiAdhesion() {
    // A funkció csak akkor fut, ha nincs vészüzem, a szivattyú nincs üzemben és régebben áll, mint a letapadásgátló intervalluma.
    if (emergency_mode == 0) {
        if (anti_adhesion_process == 0) {
            // Ellenőrizzük, hogy eltelt-e az egy hetes intervallum az utolsó karbantartás óta.
            // A feltétel ellenőrzi, hogy a current_time - last_heater_pump_off >= interval.
            if (millis() - last_heater_pump_off >= PUMP_ANTI_ADHESION_INTERVAL) {

                // Ellenőrizzük a feltételeket a pumpa indításához.
                // (Nyomás > 0.5 bar és a pumpa jelenleg kikapcsolt állapotban van)
                if (heater_pressure > 0.5 && heater_pump != 1) {

                    if(debug == 1) Serial.println(F("Anti-adhesion process started."));

                    // Állítsuk az állapotot "folyamatban" módra.
                    anti_adhesion_process = 1;

                    // Ideiglenesen kapcsoljuk be a szivattyút a beállított időre.
                    // A fizikai kapcsolást a loop() végén lévő logikád végzi.
                    heater_pump = 1;

                    // Mentse az időpontot, amikor elindult a folyamat.
                    anti_adhesion_start_time = millis();
                }
            }
        }

        // Ha a pumpa fut a karbantartás miatt, ellenőrizzük, hogy eltelt-e a futási idő.
        else if (anti_adhesion_process == 1) {
            // Ha eltelt a futási idő
            if (millis() - anti_adhesion_start_time >= DELAY_10_SECONDS) {

                // Állítsuk vissza az állapotot "inaktív" módra.
                anti_adhesion_process = 0;

                // Állítsuk le a szivattyút.
                heater_pump = 0;

                if(debug == 1) Serial.println(F("Anti-adhesion process finished."));

                // Frissítsük az utolsó kikapcsolás időpontját az új karbantartás miatt.
                last_heater_pump_off = millis();
            }
        }
    } else {
        // Ha a fűtés be van kapcsolva, reseteljük a folyamat állapotát,
        // hogy ne zavarja meg a fő logikát.
        anti_adhesion_process = 0;
        // Ezzel a fűtési ciklus végén, ha a fűtés kikapcsol, a karbantartási időzítő is elindul.
        last_heater_pump_off = millis();
    }
}