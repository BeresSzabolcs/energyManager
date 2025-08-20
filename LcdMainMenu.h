#define ARRLENGTH(arg) ((unsigned int) (sizeof (arg) / sizeof (arg [0])))
#pragma once
#include <LiquidCrystal_I2C.h>

//LiquidCrystal_I2C lcd(0x27,20,4);
#include <Arduino.h>
extern LiquidCrystal_I2C lcd;
extern void saveToEeprom();
extern float current_temp;
extern float target_temp;
extern int heating_is;
extern int collector_is;
extern int water_circulation_is;
extern int gas_boiler;
extern int heater_pump;
extern int collector_pump;
extern int water_pump;
extern int AC_incoming;
extern int AC_heating;
extern int bypass_valve;
extern int collector_valve;
extern float outer_temp;
extern float heater_pressure;
extern float heater_outgoing_temp;
extern float heater_incoming_temp;
extern float heater_incoming_temp1;
extern float heater_incoming_temp2;
extern float heater_incoming_temp3;
extern float heater_tank_temp;
extern float heater_wood_burning_temp;
extern float hot_water_tank_temp;
extern float collector_pressure_water;
extern float collector_pressure_air;
extern float collector_outgoing_temp;
extern float collector_incoming_temp;
extern float collector_head_temp;
extern float hot_water_outgoing_temp;
extern float hot_water_incoming_temp;
extern int heating_mode;
extern int collector_tank_level;
extern float dT;
extern int emergency_mode;
extern int error_message;
extern float max_hot_water_temp;
extern float min_hot_water_temp;
extern float water_pressure;
/*
extern float outgoing_temp_multiplier;
extern float outgoing_temp_offset;
*/
extern float max_outgoing_temp;
extern float target_outgoing_temp;
extern int system_error;
extern int backLight;


/*
void writeStringToEEPROM(int addrOffset, const String &strToWrite)
{
  byte len = strToWrite.length()+1;
  EEPROM.write(addrOffset, len);
  unsigned int i = 0;
  while(i < len){
    EEPROM.write(addrOffset + i + 1, strToWrite[i]);
    i++;
  }
  uint8_t zero = 0;
  EEPROM.write(addrOffset + i + 1, "/0");
 
}

String readStringFromEEPROM(int addrOffset){
  int newStrLen = EEPROM.read(addrOffset);
  char data[newStrLen];
  if(newStrLen != NULL){
    for (int i = 0; i < newStrLen; i++)
    {
      data[i] = EEPROM.read(addrOffset + 1 + i);
    }
    return String(data);
  }else{
    return String("");
  }
}

*/

/**
 * Down arrow (↓)
 */
byte downArrow[8] = {
	0b00100,  //   *
	0b00100,  //   *
	0b00100,  //   *
	0b00100,  //   *
	0b00100,  //   *
	0b10101,  // * * *
	0b01110,  //  ***
	0b00100   //   *
};
/**
 * Up arrow (↑)
 */
byte upArrow[8] = {
	0b00100,  //   *
	0b01110,  //  ***
	0b10101,  // * * *
	0b00100,  //   *
	0b00100,  //   *
	0b00100,  //   *
	0b00100,  //   *
	0b00100   //   *
};


//char *rootMenu[] = {"Futes", "Kollektor", "Meleg viz"};
/*
String subMenu[][0] = {"Futes1", "Kollektor1", "Meleg viz1"};
String subMenu[][1] = {"Futes2", "Kollektor2", "Meleg viz2"};
*/
char *rootMenu[] = {"Futes", "Kollektor", "Meleg viz"};
int rootTypes[] = {0, 0, 0}; // 0 = none, 1 = int, 2 = float C, 3 = float bar, 4 percent

char *heaterRootMenu[] = {"Statusz", "Vezerles"};
int heaterRootTypes[] = {0, 0}; // 0 = none, 1 = int, 2 = float C, 3 = float bar, 4 percent

char *heaterStatusMenu[] = {"ON/OFF:", "Aktualis T:", "Tartaly T:", "Fatuzeles T:", "Gaz kazan:", "F.Szivattyu:", "Vez. aram:", "Elektro futes:", "MAX kimeno:", "Cel kimeno:", "Nyomas:", "Keveroszelep:", "F.Kimeno T:", "F.Vissza T:", "Vissza S1:", "Vissza S2:", "Vissza S3:", "Kulso T:", "Delta T:"};
int heaterStatusTypes[] = {1, 2, 2, 2, 1, 1, 1, 1, 5, 5, 3, 4, 1, 1, 1, 1, 1, 1, 2}; // 0 = none, 1 = int, 2 = float C, 3 = float bar, 4 percent, 5 float -

char *heaterCommandMenu[] = {"Cel T:", "ON/OFF:", "Gaz kazan:", "F.Szivattyu:", "Elektro futes:", "Keveroszelep:", "MAX kimeno:", "Cel kimeno:"};
int heaterCommandTypes[] =  {2, 1, 1, 1, 1, 4, 2, 2}; // 0 = none, 1 = int, 2 = float C, 3 = float bar, 4 percent

char *collectorRootMenu[] = {"Statusz", "Vezerles"};
int collectorRootTypes[] = {0, 0}; // 0 = none, 1 = int, 2 = float C, 3 = float bar, 4 percent

char *collectorStatusMenu[] = {"K.ON/OFF:", "K.Szivattyu:", "Vizszint:", "K.Fej T:", "K.Kimeno T:", "K.Visszat T:", "Fviz tartaly:", "Mviz tartaly:", "Max mviz T:", "Min mviz T:", "Valtoszelep:",  "K.nyomas:", "Levego:"};
int collectorStatusTypes[] = {1, 1, 2, 2, 2, 2, 4, 2, 2, 3, 3, 4, 2};

char *collectorCommandMenu[] = {"K.ON/OFF:", "K.Szivattyu:", "Max mviz T:", "Min mviz T:", "Valtoszelep:"};
int collectorCommandTypes[] = {1, 1, 2, 2, 4};

char *waterRootMenu[] = {"Statusz", "Vezerles"};
int waterRootTypes[] = {0, 0}; // 0 = none, 1 = int, 2 = float C, 3 = float bar, 4 percent

char *waterStatusMenu[] = {"V.ON/OFF:", "V.Szivattyu:", "Mviz tartaly T:", "Viznyomas:", "V.Kimeno T:", "V.Visszat T:", "Max mviz T:"};
int waterStatusTypes[] = {2, 2, 2, 2, 2};

char *waterCommandMenu[] = {"V.ON/OFF:", "V.Szivattyu:", "Max mviz T:"};
int waterCommandTypes[] = {1, 1, 2};

class lcdMenu{
	private:
		int activemenu = 0;
		int length = 0;
		int index = -1;
		int indexOffset = -1;
		int cursorLevel = 0;
		char cursor = 62;
		char* *menuItems;
		int* type;
		int isRoot;
		int writable;
		int loop;
		int parent = 0;
	public:
		void update(){
			switch (activemenu){
				case 0: 
					menuItems = rootMenu;
					length = ARRLENGTH(rootMenu);
					type = rootTypes;
					isRoot = 1;
					writable = 0;
					parent = 0;
					break;
				case 1: 
					menuItems = heaterRootMenu;
					length = ARRLENGTH(heaterRootMenu);
					type = heaterRootTypes;
					isRoot = 0;
					writable = 0;
					parent = 0;
					break;
				case 2: 
					menuItems = heaterStatusMenu;
					length = ARRLENGTH(heaterStatusMenu);
					type = heaterStatusTypes;
					isRoot = 0;
					writable = 0;
					parent = 1;
					break;
				case 3: 
					menuItems = heaterCommandMenu;
					length = ARRLENGTH(heaterCommandMenu);
					type = heaterCommandTypes;
					isRoot = 0;
					writable = 1;
					parent = 1;
					break;
				case 4: 
					menuItems = collectorRootMenu;
					length = ARRLENGTH(collectorRootMenu);
					type = collectorRootTypes;
					isRoot = 0;
					writable = 0;
					parent = 0;
					break;
				case 5: 
					menuItems = collectorStatusMenu;
					length = ARRLENGTH(collectorStatusMenu);
					type = collectorStatusTypes;
					isRoot = 0;
					writable = 0;
					parent = 4;
					break;
				case 6: 
					menuItems = collectorCommandMenu;
					length = ARRLENGTH(collectorCommandMenu);
					type = collectorCommandTypes;
					isRoot = 0;
					writable = 1;
					parent = 4;
					break;
				case 7: 
					menuItems = waterRootMenu;
					length = ARRLENGTH(waterRootMenu);
					type = waterRootTypes;
					isRoot = 0;
					writable = 0;
					parent = 0;
					break;
				case 8: 
					menuItems = waterStatusMenu;
					length = ARRLENGTH(waterStatusMenu);
					type = waterStatusTypes;
					isRoot = 0;
					writable = 0;
					parent = 7;
					break;
				case 9: 
					menuItems = waterCommandMenu;
					length = ARRLENGTH(waterCommandMenu);
					type = waterCommandTypes;
					isRoot = 0;
					writable = 1;
					parent = 7;
					break;

			}
			
			lcd.clear();
			// cursor rajzolasa
			if(isRoot == 1){
				index = (index < 0) ? 0 : index;
				cursorLevel = (cursorLevel < 1) ? 1 : cursorLevel;
			}
			lcd.setCursor(0, cursorLevel);
			lcd.print(cursor);
		
			
			// menupontok kiiratasa
			loop = (length >= 4) ? 4 : length + 1;	
			for(int a = 0; a < loop; a++){
				lcd.setCursor(1, a);
				if(indexOffset + a == -1){
					if(isRoot == 1){
						if(error_message > 0){
							switch (error_message){
								case 1:
									lcd.print("Teljes leallas");
									break;
								case 2:
									lcd.print("Futes kimeno hiba");
									break;
								case 3:
									lcd.print("Futestartaly hiba");
									break;
								case 4:
									lcd.print("Nappali homero hiba");
									break;
								case 5:
									lcd.print("Futes nyomas hiba");
									break;
								case 6:
									lcd.print("Ftartaly tulhevult");
									break;
								case 7:
									lcd.print("K. bejovo hiba");
									break;
								case 8:
									lcd.print("K. viznyomas hiba");
									break;
								case 9:
									lcd.print("K.vizszint alacsony");
									break;
								case 10:
									lcd.print("Futestartaly hiba");
									break;
								case 11:
									lcd.print("Mviz tartaly hiba");
									break;
								case 12:
									lcd.print("Mviz tulhevult");
									break;
								case 13:
									lcd.print("CAN-BUS hiba");
									break;
								case 14:
									lcd.print("Mviz tartaly hiba");
									break;
								case 15:
									lcd.print("Rndszr tulmelegedes");
									break;
								case 16:
									lcd.print("Fagyveszely");
									break;
								case 17:
									lcd.print("Kazan tulmelegedes");
									break;
								case 18:
									lcd.print("Keveroszelep hiba");
									break;
							}
						}else{
							lcd.print("Futesvezerlo v1.2");
						}
					}else{
						lcd.print("Vissza");
					}
				}else{
					String name = menuItems[indexOffset + a];
					lcd.setCursor(1, a);
					lcd.print(name);
					lcd.setCursor(14, a);
					
					if(name == "Futes"){
						int value = heating_is;
						//lcd.print(value, 1);
						if(value == 0){
							lcd.setCursor(17, a);
							lcd.print("OFF");
						}
						if(value == 1){
							lcd.setCursor(18, a);
							lcd.print("ON");
						}
					}
					if(name == "Kollektor"){
						int value = collector_is;
						//lcd.print(value, 1);
						if(value == 0){
							lcd.setCursor(17, a);
							lcd.print("OFF");
						}
						if(value == 1){
							lcd.setCursor(18, a);
							lcd.print("ON");
						}
					}
					if(name == "Meleg viz"){
						int value = water_circulation_is;
						//lcd.print(value, 1);
						if(value == 0){
							lcd.setCursor(17, a);
							lcd.print("OFF");
						}
						if(value == 1){
							lcd.setCursor(18, a);
							lcd.print("ON");
						}
					}
					if(name == "Cel T:"){
						float value = target_temp;
						lcd.print(value, 1);
						lcd.setCursor(19, a);
						lcd.print("C");
					}
					if(name == "ON/OFF:"){
						int value = heating_is;
						//lcd.print(value);
						if(value == 0){
							lcd.setCursor(17, a);
							lcd.print("OFF");
						}
						if(value == 1){
							lcd.setCursor(18, a);
							lcd.print("ON");
						}
					}
					if(name == "Aktualis T:"){
						float value = current_temp;
						lcd.print(value, 1);
						lcd.setCursor(19, a);
						lcd.print("C");
					}
					if(name == "Tartaly T:"){
						float value = heater_tank_temp;
						lcd.print(value, 1);
						lcd.setCursor(19, a);
						lcd.print("C");
					}
					if(name == "Fatuzeles T:"){
						float value = heater_wood_burning_temp;
						lcd.print(value, 1);
						lcd.setCursor(19, a);
						lcd.print("C");
					}
					if(name == "Gaz kazan:"){
						int value = gas_boiler;
						if(value == 0){
							lcd.setCursor(17, a);
							lcd.print("OFF");
						}
						if(value == 1){
							lcd.setCursor(18, a);
							lcd.print("ON");
						}
					}
					if(name == "F.Szivattyu:"){
						lcd.setCursor(1, a);
						lcd.print("Szivattyu:  ");
						int value = heater_pump;
						lcd.setCursor(19, a);
						if(value == 0){
							lcd.setCursor(17, a);
							lcd.print("OFF");
						}
						if(value == 1){
							lcd.setCursor(18, a);
							lcd.print("ON");
						}
					}
					if(name == "Vez. aram:"){
						int value = AC_incoming;
						lcd.setCursor(19, a);
						lcd.print(value);
					}
					if(name == "Elektro futes:"){
						int value = AC_heating;
						//lcd.setCursor(19, a);
						//lcd.print(value);
						if(value == 0){
							lcd.setCursor(17, a);
							lcd.print("OFF");
						}
						if(value == 1){
							lcd.setCursor(18, a);
							lcd.print("ON");
						}
					}
					/*
					if(name == "Futesi mod:"){
						int value = heating_mode;
						//lcd.print(value);
						if(value == 0){
							lcd.setCursor(14, a);
							lcd.print("Vegyes");
						}
						if(value == 1){
							lcd.setCursor(13, a);
							lcd.print("Foldgaz");
						}
					}
					*/
					if(name == "MAX kimeno:"){
						float value = max_outgoing_temp;
						lcd.setCursor(16, a);
						lcd.print(value, 1);
					}
					if(name == "Cel kimeno:"){
						float value = target_outgoing_temp;
						lcd.setCursor(16, a);
						lcd.print(value, 1);
					}
					if(name == "Nyomas:"){
						float value = heater_pressure;
						lcd.setCursor(13, a);
						lcd.print(value, 1);
						lcd.setCursor(17, a);
						lcd.print("bar");
					}
					if(name == "Keveroszelep:"){
						int value = bypass_valve;
						if(value == 100){
							lcd.setCursor(16, a);
						}else if(value < 10){
							lcd.setCursor(18, a);
						}else{
							lcd.setCursor(17, a);
						}
						lcd.print(value);
						lcd.print("%");
					}
					if(name == "F.Kimeno T:"){
						float value = heater_outgoing_temp;
						lcd.print(value, 1);
						lcd.setCursor(19, a);
						lcd.print("C");
					}
					if(name == "F.Vissza T:"){
						float value = heater_incoming_temp;
						lcd.print(value, 1);
						lcd.setCursor(19, a);
						lcd.print("C");
					}
					if(name == "Vissza S1:"){
						float value = heater_incoming_temp1;
						lcd.print(value, 1);
						lcd.setCursor(19, a);
						lcd.print("C");
					}
					if(name == "Vissza S2:"){
						float value = heater_incoming_temp2;
						lcd.print(value, 1);
						lcd.setCursor(19, a);
						lcd.print("C");
					}
					if(name == "Vissza S3:"){
						float value = heater_incoming_temp3;
						lcd.print(value, 1);
						lcd.setCursor(19, a);
						lcd.print("C");
					}
					if(name == "Kulso T:"){
						float value = outer_temp;
						lcd.print(value, 1);
						lcd.setCursor(19, a);
						lcd.print("C");
					}
					if(name == "Delta T:"){
						float value = dT;
						if(dT >= 10){
							lcd.setCursor(12, a);
						}else if(dT <= -10){
							lcd.setCursor(11, a);
						}else if(dT < 0 && dT > -10){
							lcd.setCursor(12, a);
						}else{
							lcd.setCursor(13, a);
						}
						lcd.print(value, 3);
						lcd.setCursor(19, a);
						lcd.print("C");
					}
					if(name == "K.ON/OFF:"){
						lcd.setCursor(1, a);
						lcd.print("ON/OFF:  ");
						int value = collector_is;
						//lcd.print(value);
						if(value == 0){
							lcd.setCursor(17, a);
							lcd.print("OFF");
						}
						if(value == 1){
							lcd.setCursor(18, a);
							lcd.print("ON");
						}
					}
					if(name == "K.Szivattyu:"){
						lcd.setCursor(1, a);
						lcd.print("Szivattyu:  ");
						int value = collector_pump;
						lcd.setCursor(19, a);
						if(value == 0){
							lcd.setCursor(17, a);
							lcd.print("OFF");
						}
						if(value == 1){
							lcd.setCursor(18, a);
							lcd.print("ON");
						}
					}
			
					if(name == "Fviz tartaly:"){
						float value = heater_tank_temp;
						lcd.setCursor(15, a);
						lcd.print(value, 1);
						lcd.setCursor(19, a);
						lcd.print("C");
					}
					if(name == "Mviz tartaly:"){
						float value = hot_water_tank_temp;
						lcd.setCursor(15, a);
						lcd.print(value, 1);
						lcd.setCursor(19, a);
						lcd.print("C");
					}
					if(name == "Max mviz T:"){
						float value = max_hot_water_temp;
						lcd.setCursor(15, a);
						lcd.print(value, 0);
						lcd.setCursor(19, a);
						lcd.print("C");
					}
					if(name == "Min mviz T:"){
						float value = min_hot_water_temp;
						lcd.setCursor(15, a);
						lcd.print(value, 0);
						lcd.setCursor(19, a);
						lcd.print("C");
					}
					if(name == "Valtoszelep:"){
						int value = collector_valve;
						if(value == 100){
							lcd.setCursor(16, a);
						}else if(value < 10){
							lcd.setCursor(18, a);
						}else{
							lcd.setCursor(17, a);
						}
						lcd.print(value);
						lcd.print("%");
					}
					if(name == "K.Kimeno T:"){
						lcd.setCursor(1, a);
						lcd.print("Kimeno:    ");
						float value = collector_outgoing_temp;
						lcd.setCursor(15, a);
						lcd.print(value, 1);
						lcd.print("C");
					}
					if(name == "K.Visszat T:"){
						lcd.setCursor(1, a);
						lcd.print("Visszatero: ");
						float value = collector_incoming_temp;
						lcd.setCursor(15, a);
						lcd.print(value, 1);						
						lcd.print("C");
					}
					if(name == "Mviz tartaly T:"){
						lcd.setCursor(1, a);
						lcd.print("Mviz tartaly:  ");
						lcd.setCursor(15, a);
						float value = hot_water_tank_temp;
						lcd.print(value, 1);
						lcd.print("C");
					}
					if(name == "K.nyomas:"){
						float value = collector_pressure_water;
						lcd.setCursor(14, a);
						lcd.print(value, 1);
						lcd.setCursor(17, a);
						lcd.print("bar");
					}
					if(name == "Levego:"){
						float value = collector_pressure_air;
						lcd.setCursor(14, a);
						lcd.print(value, 1);
						lcd.setCursor(17, a);
						lcd.print("bar");
					}
					if(name == "K.Fej T:"){
						float value = collector_head_temp;
						if(value >= 100){
							lcd.setCursor(14, a);
						}else if(value >= 10 && value < 100){
							lcd.setCursor(15, a);
						}else if(value < 10 && value >= 0){
							lcd.setCursor(16, a);
						}else if(value < 0 && value > -10){
							lcd.setCursor(15, a);
						}else if(value < -10){
							lcd.setCursor(14, a);
						}
						lcd.print(value, 1);						
						lcd.print("C");
					}
					if(name == "Vizszint:"){
						int value = collector_tank_level;
						/*
						if(value >= 100){
							lcd.setCursor(16, a);
						}else if(value < 10 && value >= 0){
							lcd.setCursor(18, a);
						}else{
							lcd.setCursor(17, a);
						}
						*/
						if(value == 0){
							lcd.setCursor(16, a);
							lcd.print("Ures");
						}
						else if(value == 1){
							lcd.setCursor(18, a);
							lcd.print("--");
						}
						else if(value == 2){
							lcd.setCursor(19, a);
							lcd.print("-");
						}
						else if(value == 3){
							lcd.setCursor(18, a);
							lcd.print("OK");
						}
						else if(value == 4){
							lcd.setCursor(19, a);
							lcd.print("+");
						}
						else if(value == 5){
							lcd.setCursor(18, a);
							lcd.print("++");
						}
						else{
							lcd.setCursor(17, a);
							lcd.print("n/a");
						}
						/*
						switch(value){
							case 0:
								lcd.setCursor(16, a);
								lcd.print("ures");
								break;
							case 1:
								lcd.setCursor(18, a);
								lcd.print("--");
								break;
							case 2:
								lcd.setCursor(19, a);
								lcd.print("-");
								break;
							case 3:
								lcd.setCursor(18, a);
								lcd.print("OK");
								break;
							case 4:
								lcd.setCursor(19, a);
								lcd.print("+");
								break;
							case 5:
								lcd.setCursor(18, a);
								lcd.print("++");
								break;
							default:
								lcd.setCursor(17, a);
								lcd.print("n/a");
								break;
						}
						*/
						/*
						lcd.print(value);
						lcd.print("%");
						*/
					}
					if(name == "V.ON/OFF:"){
						lcd.setCursor(1, a);
						lcd.print("ON/OFF:  ");
						int value = water_circulation_is;
						if(value == 0){
							lcd.setCursor(17, a);
							lcd.print("OFF");
						}
						if(value == 1){
							lcd.setCursor(18, a);
							lcd.print("ON");
						}
					}
					if(name == "V.Szivattyu:"){
						lcd.setCursor(1, a);
						lcd.print("Szivattyu:  ");
						int value = water_pump;
						lcd.setCursor(19, a);
						if(value == 0){
							lcd.setCursor(17, a);
							lcd.print("OFF");
						}
						if(value == 1){
							lcd.setCursor(18, a);
							lcd.print("ON");
						}
					}
					if(name == "Viznyomas:"){
						float value = water_pressure;
						lcd.setCursor(14, a);
						lcd.print(value, 1);
						lcd.setCursor(17, a);
						lcd.print("bar");
					}
					if(name == "V.Kimeno T:"){
						lcd.setCursor(1, a);
						lcd.print("Kimeno:    ");
						float value = hot_water_outgoing_temp;
						lcd.setCursor(15, a);
						lcd.print(value, 1);
						lcd.print("C");
					}
					if(name == "V.Visszat T:"){
						lcd.setCursor(1, a);
						lcd.print("Visszatero: ");
						float value = hot_water_incoming_temp;
						lcd.setCursor(15, a);
						lcd.print(value, 1);
						lcd.print("C");
					}
					
				}
				/*
				Serial.print(F("activemenu: "));
				Serial.println(activemenu);
				Serial.print(F("Index: "));
				Serial.println(index);
				Serial.print(F("IndexOffset: "));
				Serial.println(indexOffset);
				Serial.print(F("cursorLevel: "));
				Serial.println(cursorLevel);
				Serial.println(F(""));
				*/
			}
		}
		
		void up(){
			
			if(cursorLevel > 0){
				cursorLevel--;		
				index--;
			}else{
				if(index > -1){
					indexOffset--;
					if(indexOffset < -1) indexOffset = -1;
					index--;
				}
			}
			update();
		}
		void down(){
			if(length >	index + 1){
				index++;
				if(cursorLevel < 3){
					cursorLevel++;
				}else{
					indexOffset++;
				}
			}
			update();
		}
		void left(){
			
			//root menu
			if(activemenu == 0){				
				if(index == 0) changeMenu(1);
				if(index == 1) changeMenu(4);
				if(index == 2) changeMenu(7);
			}
			else if(activemenu == 1){				
				if(index == 0) changeMenu(2);
				if(index == 1) changeMenu(3);
			}
			else if(activemenu == 2){				
				
			}
			else if(activemenu == 3){
				//"Cel T:", "Futes:", "Futesi mod:", "Gaz kazan:", "Szivattyu:", "Ejszakai:", "Keveroszelep:, "DT szorzo:", "DT eltolas:""
				if(index == 0){
					target_temp = target_temp - 0.1;
					if(target_temp < 15) target_temp = 15;
					if(target_temp > 25) target_temp = 25;
					saveToEeprom();
					Serial.print("{\"target_temp\": ");
					Serial.print(target_temp);
					Serial.println(F("}"));
					update();
				}
				if(index == 1){
					heating_is = heating_is == 1 ? 0 : 1;
					if(heating_is == 1) heater_pump = 0;
					saveToEeprom();
					Serial.print("{\"heating_is\": ");
					Serial.print(heating_is);
					Serial.println(F("}"));
					update();
				}
				/*
				if(index == 2){
					heating_mode = heating_mode == 1 ? 0 : 1;
					saveToEeprom();
					Serial.print("{\"heating_mode\": ");
					Serial.print(heating_mode);
					Serial.println(F("}"));
					update();
				}
				*/
				if(index == 2){
					gas_boiler = gas_boiler == 1 ? 0 : 1;
					saveToEeprom();
					Serial.print("{\"gas_boiler\": ");
					Serial.print(gas_boiler);
					Serial.println(F("}"));
					update();
				}
				if(index == 3){
					heater_pump = heater_pump == 1 ? 0 : 1;
					heating_is = 0;
					Serial.print("{\"heater_pump\": ");
				    Serial.print(heater_pump);
				    Serial.println(F("}"));
					update();
				}
				if(index == 4){
					AC_heating = AC_heating == 1 ? 0 : 1;
					saveToEeprom();
					Serial.print("{\"AC_heating\": ");
					Serial.print(AC_heating);
					Serial.println(F("}"));
					update();
				}
				if(index == 5){
					if(bypass_valve > 0) bypass_valve--;
					heating_is = 0;
					saveToEeprom();
					Serial.print("{\"bypass_valve\": ");
					Serial.print(bypass_valve);
					Serial.println(F("}"));
					update();
				}
				if(index == 6){
					max_outgoing_temp = max_outgoing_temp - 1;
					Serial.print("{\"max_outgoing_temp\": ");
					Serial.print(max_outgoing_temp, 2);
					Serial.println(F("}"));
					update();
				}
				if(index == 7){
					target_outgoing_temp = target_outgoing_temp - 0.1;
					Serial.print("{\"target_outgoing_temp\": ");
					Serial.print(target_outgoing_temp, 2);
					Serial.println(F("}"));
					update();
				}
			}else if(activemenu == 4){
				//collectorRootMenu
				if(index == 0) changeMenu(5);
				if(index == 1) changeMenu(6);
			}
			else if(activemenu == 5){
				//collectorStatusMenu
				
			}else if(activemenu == 6){
				//collectorCommandMenu "ON/OFF:", "K.Szivattyu:", "Max mviz T:", "Valtoszelep:"
				if(index == 0){
					collector_is = collector_is == 0 ? 1 : 0;
					saveToEeprom();
					Serial.print("{\"collector_is\": ");
					Serial.print(collector_is);
					Serial.println(F("}"));
					update();
				}
				if(index == 1){
					collector_pump = collector_pump == 1 ? 0 : 1;
					if(collector_pump == 1) collector_is = 0;
					saveToEeprom();
					Serial.print("{\"collector_is\": ");
					Serial.print(collector_is);
					Serial.println(F("}"));
					update();
				}
				if(index == 2){
					max_hot_water_temp = max_hot_water_temp - 1;
					if(max_hot_water_temp < 51) max_hot_water_temp = 51;
					if(max_hot_water_temp > 95) max_hot_water_temp = 95;
					saveToEeprom();
					Serial.print("{\"max_hot_water_temp\": ");
					Serial.print(max_hot_water_temp);
					Serial.println(F("}"));
					update();
				}
				if(index == 3){
					min_hot_water_temp = min_hot_water_temp - 1;
					if(min_hot_water_temp < 51) min_hot_water_temp = 51;
					if(min_hot_water_temp > 80) min_hot_water_temp = 80;
					saveToEeprom();
					Serial.print("{\"min_hot_water_temp\": ");
					Serial.print(min_hot_water_temp);
					Serial.println(F("}"));
					update();
				}
				if(index == 4){
					if(collector_valve > 0) collector_valve--;
					saveToEeprom();
					collector_is = 0;
					Serial.print("{\"collector_valve\": ");
					Serial.print(collector_valve);
					Serial.println(F("}"));
					update();
				}
				
			}else if(activemenu == 7){
				//waterRootMenu
				if(index == 0) changeMenu(8);
				if(index == 1) changeMenu(9);
				
			}else if(activemenu == 8){
				//waterStatusMenu
				
			}else if(activemenu == 9){
				//waterCommandMenu "ON/OFF:", "V.Szivattyu:"
				if(index == 0){
					water_circulation_is = water_circulation_is == 0 ? 1 : 0;
					saveToEeprom();
					Serial.print("{\"water_circulation_is\": ");
					Serial.print(water_circulation_is);
					Serial.println(F("}"));
					update();
				}
				if(index == 1){
					water_pump = water_pump == 1 ? 0 : 1;
					if(water_pump == 1) water_circulation_is = 0;
					saveToEeprom();
					Serial.print("{\"water_pump\": ");
					Serial.print(water_pump);
					Serial.println(F("}"));
					update();
				}
				if(index == 2){
					max_hot_water_temp = max_hot_water_temp - 1;
					if(max_hot_water_temp < 51) max_hot_water_temp = 51;
					if(max_hot_water_temp > 95) max_hot_water_temp = 95;
					saveToEeprom();
					Serial.print("{\"max_hot_water_temp\": ");
					Serial.print(max_hot_water_temp);
					Serial.println(F("}"));
					update();
				}
				if(index == 3){
					min_hot_water_temp = min_hot_water_temp - 1;
					if(min_hot_water_temp < 51) min_hot_water_temp = 51;
					if(min_hot_water_temp > 80) min_hot_water_temp = 80;
					saveToEeprom();
					Serial.print("{\"min_hot_water_temp\": ");
					Serial.print(min_hot_water_temp);
					Serial.println(F("}"));
					update();
				}
				
			}			
			
			if(index == -1){
				activemenu = parent;
				index = -1;
				indexOffset = -1;
				cursorLevel = 0;
			}
			update();
		}
		void right(){
			
			//root menu
			if(activemenu == 0){				
				if(index == 0) changeMenu(1);
				if(index == 1) changeMenu(4);
				if(index == 2) changeMenu(7);
			}
			else if(activemenu == 1){				
				if(index == 0) changeMenu(2);
				if(index == 1) changeMenu(3);
			}
			else if(activemenu == 2){				
				
			}
			else if(activemenu == 3){
				//"Cel T:", "Futes:", "Futesi mod:", "Gaz kazan:", "Szivattyu:", "Ejszakai:", "Keveroszelep:, "DT szorzo:", "DT eltolas:""
				if(index == 0){
					target_temp = target_temp + 0.1;
					if(target_temp < 15) target_temp = 15;
					if(target_temp > 25) target_temp = 25;
					saveToEeprom();
					Serial.print("{\"target_temp\": ");
					Serial.print(target_temp);
					Serial.println(F("}"));
					update();
				}
				if(index == 1){
					heating_is = heating_is == 1 ? 0 : 1;
					if(heating_is == 1) heater_pump = 0;
					saveToEeprom();
					Serial.print("{\"heating_is\": ");
					Serial.print(heating_is);
					Serial.println(F("}"));
					update();
				}
				/*
				if(index == 2){
					heating_mode = heating_mode == 1 ? 0 : 1;
					saveToEeprom();
					Serial.print("{\"heating_mode\": ");
					Serial.print(heating_mode);
					Serial.println(F("}"));
					update();
				}
				*/
				if(index == 2){
					gas_boiler = gas_boiler == 1 ? 0 : 1;
					saveToEeprom();
					Serial.print("{\"gas_boiler\": ");
					Serial.print(gas_boiler);
					Serial.println(F("}"));
					update();
				}
				if(index == 3){
					heater_pump = heater_pump == 1 ? 0 : 1;
					heating_is = 0;
					Serial.print("{\"heater_pump\": ");
				    Serial.print(heater_pump);
				    Serial.println(F("}"));
					update();
				}
				if(index == 4){
					AC_heating = AC_heating == 1 ? 0 : 1;
					saveToEeprom();
					Serial.print("{\"AC_heating\": ");
					Serial.print(AC_heating);
					Serial.println(F("}"));
					update();
				}
				if(index == 5){
					if(bypass_valve < 100) bypass_valve++;
					heating_is = 0;
					saveToEeprom();
					Serial.print("{\"bypass_valve\": ");
					Serial.print(bypass_valve);
					Serial.println(F("}"));
					update();
				}
				if(index == 6){
					max_outgoing_temp = max_outgoing_temp + 1;
					Serial.print("{\"max_outgoing_temp\": ");
					Serial.print(max_outgoing_temp, 2);
					Serial.println(F("}"));
					update();
				}
				if(index == 7){
					target_outgoing_temp = target_outgoing_temp + 0.1;
					Serial.print("{\"target_outgoing_temp\": ");
					Serial.print(target_outgoing_temp, 2);
					Serial.println(F("}"));
					update();
				}
			}else if(activemenu == 4){
				//collectorRootMenu
				if(index == 0) changeMenu(5);
				if(index == 1) changeMenu(6);
			}
			else if(activemenu == 5){
				//collectorStatusMenu
				
			}else if(activemenu == 6){
				//collectorCommandMenu "ON/OFF:", "K.Szivattyu:", "Max mviz T:", "Valtoszelep:"
				if(index == 0){
					collector_is = collector_is == 0 ? 1 : 0;
					saveToEeprom();
					Serial.print("{\"collector_is\": ");
					Serial.print(collector_is);
					Serial.println(F("}"));
					update();
				}
				if(index == 1){
					collector_pump = collector_pump == 1 ? 0 : 1;
					if(collector_pump == 1) collector_is = 0;
					saveToEeprom();
					Serial.print("{\"collector_is\": ");
					Serial.print(collector_is);
					Serial.println(F("}"));
					update();
				}
				if(index == 2){
					max_hot_water_temp = max_hot_water_temp + 1;
					if(max_hot_water_temp < 51) max_hot_water_temp = 51;
					if(max_hot_water_temp > 95) max_hot_water_temp = 95;
					saveToEeprom();
					Serial.print("{\"max_hot_water_temp\": ");
					Serial.print(max_hot_water_temp);
					Serial.println(F("}"));
					update();
				}
				if(index == 3){
					min_hot_water_temp = min_hot_water_temp + 1;
					if(min_hot_water_temp < 51) min_hot_water_temp = 51;
					if(min_hot_water_temp > 80) min_hot_water_temp = 80;
					saveToEeprom();
					Serial.print("{\"min_hot_water_temp\": ");
					Serial.print(min_hot_water_temp);
					Serial.println(F("}"));
					update();
				}
				if(index == 4){
					if(collector_valve < 100) collector_valve++;
					saveToEeprom();
					collector_is = 0;
					Serial.print("{\"collector_valve\": ");
					Serial.print(collector_valve);
					Serial.println(F("}"));
					update();
				}
				
			}else if(activemenu == 7){
				//waterRootMenu
				if(index == 0) changeMenu(8);
				if(index == 1) changeMenu(9);
				
			}else if(activemenu == 8){
				//waterStatusMenu
				
			}else if(activemenu == 9){
				//waterCommandMenu "ON/OFF:", "V.Szivattyu:"
				if(index == 0){
					water_circulation_is = water_circulation_is == 0 ? 1 : 0;
					saveToEeprom();
					Serial.print("{\"water_circulation_is\": ");
					Serial.print(water_circulation_is);
					Serial.println(F("}"));
					update();
				}
				if(index == 1){
					water_pump = water_pump == 1 ? 0 : 1;
					if(water_pump == 1) water_circulation_is = 0;
					saveToEeprom();
					Serial.print("{\"water_pump\": ");
					Serial.print(water_pump);
					Serial.println(F("}"));
					update();
				}
				if(index == 2){
					max_hot_water_temp = max_hot_water_temp + 1;
					if(max_hot_water_temp < 51) max_hot_water_temp = 51;
					if(max_hot_water_temp > 95) max_hot_water_temp = 95;
					saveToEeprom();
					Serial.print("{\"max_hot_water_temp\": ");
					Serial.print(max_hot_water_temp);
					Serial.println(F("}"));
					update();
				}
				if(index == 3){
					min_hot_water_temp = min_hot_water_temp + 1;
					if(min_hot_water_temp < 51) min_hot_water_temp = 51;
					if(min_hot_water_temp > 80) min_hot_water_temp = 80;
					saveToEeprom();
					Serial.print("{\"min_hot_water_temp\": ");
					Serial.print(min_hot_water_temp);
					Serial.println(F("}"));
					update();
				}
				
			}			
			
			if(index == -1){
				activemenu = parent;
				index = -1;
				indexOffset = -1;
				cursorLevel = 0;
			}
			update();
		}
		
		void changeMenu(int target){
			activemenu = target;
			index = 0;
			indexOffset = -1;
			cursorLevel = 1;
			update();
		}
		
		void noBacklight(){
			if(isRoot == 1){
				lcd.noBacklight();
				lcd.noDisplay();
			}
		}
		void backlight(){
			lcd.backlight();
			lcd.display();
		}
		
};