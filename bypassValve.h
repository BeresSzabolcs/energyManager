#pragma once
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
extern float max_tank_temp;
/*
extern float outgoing_temp_multiplier;
extern float outgoing_temp_offset;
*/
extern float max_outgoing_temp;
extern float target_outgoing_temp;

extern int debug;
extern unsigned long timeCounter;
extern unsigned long valveDelay;
extern unsigned long lastValveMove;

void set_bypass_valve(){
	//Bypass valve rules
	if(emergency_mode == 0){
		if(heating_is == 1){
			/*
			if(gas_boiler == 1){	//Ha a gazkazan uzemel
				if(heater_tank_temp >= heater_incoming_temp){ //ha a tartalyban melegebb van, mint a visszateroben
					bypass_valve = 0;
				}else{
					bypass_valve = 100;
				}
			}
			*/
			if(gas_boiler == 1){
				if(heater_tank_temp >= heater_incoming_temp){ //ha a tartalyban melegebb van, mint a visszateroben
					bypass_valve = 100;
				}else{
					bypass_valve = 0;
				}
			}
			if(abs(heater_outgoing_temp - target_outgoing_temp) >= 5){
				valveDelay = 5000; //5 sec
			}else if(abs(heater_outgoing_temp - target_outgoing_temp) < 5 && abs(heater_outgoing_temp - target_outgoing_temp) >= 2){
				valveDelay = 10000; //10 sec
			}else if(abs(heater_outgoing_temp - target_outgoing_temp) < 2 && abs(heater_outgoing_temp - target_outgoing_temp) >= 1){
				valveDelay = 20000; //20 sec
			}
			/*
			//Kalkulalt szelepallas, meg nem eles
			int valvePercent = 100 - (heater_outgoing_temp - heater_incoming_temp) / ((heater_tank_temp - heater_incoming_temp) / 100);
			Serial.print("Calculated valve position: ");
			Serial.println(valvePercent);
			*/
			
			if(heater_pump == 1 && lastValveMove + valveDelay < timeCounter){
				if(heater_outgoing_temp > target_outgoing_temp + 1 && bypass_valve < 100){
					bypass_valve++; //ha melegebb a kimeno, mint a cel, a szelepet a visszatero cso fele allitja
				}
				if(heater_outgoing_temp < target_outgoing_temp - 1 && bypass_valve > 0){
					bypass_valve--; //ha hidegebb a kimeno, mint a cel, a szelepet a tartaly fele allitja
				}
			}
			
			
			//if(debug == 1) Serial.print("Bypass valve: ");
			//if(debug == 1) Serial.println(bypass_valve);
		}
	}
	lastValveMove = timeCounter;
}