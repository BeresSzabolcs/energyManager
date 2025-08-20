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
extern int dt_exe;
/*
extern float outgoing_temp_multiplier;
extern float outgoing_temp_offset;
*/
extern float max_outgoing_temp;
extern float target_outgoing_temp;

extern int debug;

float avg_outgoing_temp;

void heatManagement(){
	
	if(emergency_mode == 0){
		if(heating_is == 1){
			if(debug == 1) Serial.println(F("Heat management in process..."));
			
			if(current_temp <= target_temp + 0.2){
				if(target_temp - current_temp >= 2){
					if(debug == 1) Serial.println(F("**************************************"));
					if(debug == 1) Serial.println(F("target_temp > current-temp + 2°C -> "));
					if(debug == 1) Serial.println(F("Calculate maximum target_outgoing temp: "));
					
					if(heater_tank_temp < max_outgoing_temp){
						target_outgoing_temp = heater_tank_temp;
						if(debug == 1) Serial.print(F("heater_tank_temp colder than max_outgoing_temp -> target_outgoing_temp == heater_tank_temp == "));
						if(debug == 1) Serial.print(target_outgoing_temp);
						if(debug == 1) Serial.println(F("°C"));
					}else{
						target_outgoing_temp = max_outgoing_temp;
						if(debug == 1) Serial.print(F("heater_tank_temp warmer than max_outgoing_temp -> target_outgoing_temp == max_outgoing_temp =="));
						if(debug == 1) Serial.print(target_outgoing_temp);
						if(debug == 1) Serial.println(F("°C"));
					}
					
					if(debug == 1) Serial.println(F("Calculate minimum target_outgoing temp: "));
					
					if(outer_temp > 0.0){
						avg_outgoing_temp = target_temp * 2.1;
						if(debug == 1) Serial.print(F("outer_temp > 0°C -> target_temp("));
						if(debug == 1) Serial.print(target_temp);
						if(debug == 1) Serial.print(F("°C) * 2 = avg_outgoing_temp = "));
						if(debug == 1) Serial.print(avg_outgoing_temp);
						if(debug == 1) Serial.println(F("°C"));
					}else{
						avg_outgoing_temp = (target_temp * 2.1) - (outer_temp * 1.1);
						if(debug == 1) Serial.print(F("outer_temp < 0°C -> target_temp("));
						if(debug == 1) Serial.print(target_temp);
						if(debug == 1) Serial.print(F("°C) * 2 + abs(outer_temp("));
						if(debug == 1) Serial.print(outer_temp);
						if(debug == 1) Serial.print(F(")) = avg_outgoing_temp = "));
						if(debug == 1) Serial.print(avg_outgoing_temp);
						if(debug == 1) Serial.println(F("°C"));
					}
					if(target_outgoing_temp < avg_outgoing_temp){
						target_outgoing_temp = avg_outgoing_temp;
						if(debug == 1) Serial.print(F("if target_outgoing_temp < avg_outgoing_temp -> target_outgoing temp == avg_outgoing_temp, so "));
					}
					if(debug == 1) Serial.print(F("target_outgoing_temp: "));
					if(debug == 1) Serial.print(target_outgoing_temp);
					if(debug == 1) Serial.println(F("°C"));
					if(debug == 1) Serial.println(F("**************************************"));



					
				}else if(target_temp - current_temp < 2 && target_temp - current_temp >= 0.2 && heater_pump == 1){
					if(debug == 1) Serial.println(F("***************************************************************************"));
					if(debug == 1) Serial.println(F("target_temp > current-temp - 2 AND ((target_temp < current_temp - 0.3) OR (heater_wood_burning_temp > heater_tank_temp + 1 && target_temp > current_temp)) -->"));
					if(debug == 1) Serial.println(F(""));
					if(outer_temp > 0.0){
						target_outgoing_temp = target_temp * 2.1;
						if(target_outgoing_temp > max_outgoing_temp) target_outgoing_temp = max_outgoing_temp;
						if(debug == 1) Serial.print(F("outer_temp > 0°C -> target_temp("));
						if(debug == 1) Serial.print(target_temp);
						if(debug == 1) Serial.print(F("°C) * 2.1 = target_outgoing_temp = "));
						if(debug == 1) Serial.print(target_outgoing_temp);
						if(debug == 1) Serial.println(F("°C"));
					}else{
						target_outgoing_temp = (target_temp * 2.1) - (outer_temp * 1.1);
						if(target_outgoing_temp > max_outgoing_temp) target_outgoing_temp = max_outgoing_temp;
						if(debug == 1) Serial.print(F("outer_temp < 0°C -> target_temp("));
						if(debug == 1) Serial.print(target_temp);
						if(debug == 1) Serial.print(F("°C) * 2.1 + abs(outer_temp("));
						if(debug == 1) Serial.print(outer_temp);
						if(debug == 1) Serial.print(F(") * 1.1) = target_outgoing_temp = "));
						if(debug == 1) Serial.print(target_outgoing_temp);
						if(debug == 1) Serial.println(F("°C"));
					}
					if(debug == 1) Serial.println(F("***************************************************************************"));
				}else if(target_temp - current_temp < 0.2 && target_temp - current_temp >= -0.2 && heater_pump == 1){
					
					if(dt_exe == 0){
						if(debug == 1) Serial.println(F("***********************************************************"));
						if(debug == 1) Serial.println(F("target_temp = current-temp -> deltaT compensation active ->"));
						
						if(outer_temp > 0.0){
							avg_outgoing_temp = target_temp * 2.1;
						}else{
							avg_outgoing_temp = (target_temp * 2.1) - (outer_temp * 1.1);
						}
						
						if(dT > 0.2 && current_temp > target_temp){
							target_outgoing_temp = target_outgoing_temp - 5;
							if(target_outgoing_temp < heater_incoming_temp) target_outgoing_temp = target_temp + 8;
							if(target_outgoing_temp > max_outgoing_temp) target_outgoing_temp = max_outgoing_temp;
							if(debug == 1) Serial.print(F("target_outgoing_temp compensation: - 5°C = "));
							if(debug == 1) Serial.print(target_outgoing_temp);
							if(debug == 1) Serial.println(F("°C"));
						}
						else if(dT < 0.2 && dT >= 0.1 && current_temp >= target_temp){
							target_outgoing_temp = target_outgoing_temp - 3;
							if(target_outgoing_temp < heater_incoming_temp) target_outgoing_temp = target_temp + 8;
							if(target_outgoing_temp > max_outgoing_temp) target_outgoing_temp = max_outgoing_temp;
							if(debug == 1) Serial.print(F("target_outgoing_temp compensation: - 3°C = "));
							if(debug == 1) Serial.print(target_outgoing_temp);
							if(debug == 1) Serial.println(F("°C"));
						}
						else if(dT < 0.1 && dT >= 0.075 && current_temp >= target_temp){
							target_outgoing_temp = target_outgoing_temp - 2;
							if(target_outgoing_temp < heater_incoming_temp) target_outgoing_temp = target_temp + 8;
							if(target_outgoing_temp > max_outgoing_temp) target_outgoing_temp = max_outgoing_temp;
							if(debug == 1) Serial.print(F("target_outgoing_temp compensation: - 2°C = "));
							if(debug == 1) Serial.print(target_outgoing_temp);
							if(debug == 1) Serial.println(F("°C"));
						}
						else if(dT < 0.075 && dT >= 0.05 && current_temp >= target_temp){
							target_outgoing_temp = target_outgoing_temp - 1;
							if(target_outgoing_temp < heater_incoming_temp) target_outgoing_temp = target_temp + 8;
							if(target_outgoing_temp > max_outgoing_temp) target_outgoing_temp = max_outgoing_temp;
							if(debug == 1) Serial.print(F("target_outgoing_temp compensation: - 1°C = "));
							if(debug == 1) Serial.print(target_outgoing_temp);
							if(debug == 1) Serial.println(F("°C"));
						}
						else if(dT < -0.05 && dT >= -0.075 && current_temp < target_temp){
							target_outgoing_temp = target_outgoing_temp + 1;
							if(target_outgoing_temp > avg_outgoing_temp - 5) target_outgoing_temp = avg_outgoing_temp - 4;
							if(target_outgoing_temp > max_outgoing_temp) target_outgoing_temp = max_outgoing_temp;
							if(debug == 1) Serial.print(F("target_outgoing_temp compensation: + 1°C = "));
							if(debug == 1) Serial.print(target_outgoing_temp);
							if(debug == 1) Serial.println(F("°C"));
						}
						else if(dT < -0.075 && dT >= -0.1 && current_temp < target_temp){
							target_outgoing_temp = target_outgoing_temp + 3;
							if(target_outgoing_temp > avg_outgoing_temp - 5) target_outgoing_temp = avg_outgoing_temp - 4;
							if(target_outgoing_temp > max_outgoing_temp) target_outgoing_temp = max_outgoing_temp;
							if(debug == 1) Serial.print(F("target_outgoing_temp compensation: + 3°C = "));
							if(debug == 1) Serial.print(target_outgoing_temp);
							if(debug == 1) Serial.println(F("°C"));
						}
						else if(dT < -0.1 && dT >= -0.2 && current_temp < target_temp){
							target_outgoing_temp = target_outgoing_temp + 5;
							if(target_outgoing_temp > avg_outgoing_temp - 5) target_outgoing_temp = avg_outgoing_temp - 4;
							if(target_outgoing_temp > max_outgoing_temp) target_outgoing_temp = max_outgoing_temp;
							if(debug == 1) Serial.print(F("target_outgoing_temp compensation: + 5°C = "));
							if(debug == 1) Serial.print(target_outgoing_temp);
							if(debug == 1) Serial.println(F("°C"));
						}
						else if(dT < -0.2 && current_temp < target_temp){
							target_outgoing_temp = target_outgoing_temp + 8;
							if(target_outgoing_temp > avg_outgoing_temp - 5) target_outgoing_temp = avg_outgoing_temp - 4;
							if(target_outgoing_temp > max_outgoing_temp) target_outgoing_temp = max_outgoing_temp;
							if(debug == 1) Serial.print(F("target_outgoing_temp compensation: + 8°C"));
							if(debug == 1) Serial.print(target_outgoing_temp);
							if(debug == 1) Serial.println(F("°C"));
						}
						else{
							Serial.println(F("Operations are not necessary"));
							if(debug == 1) Serial.print(F("target_outgoing_temp: "));
							if(debug == 1) Serial.print(target_outgoing_temp);
							if(debug == 1) Serial.println(F("°C"));
						}
						if(debug == 1) Serial.println(F("***********************************************************"));
						dt_exe = 1;
					}else{
						if(debug == 1) Serial.println(F("*****************************************"));
						if(debug == 1) Serial.println(F("*       Waiting for new dT value.       *"));
						if(debug == 1) Serial.println(F("*****************************************"));
					}
					
				}
				
				if(heater_tank_temp < target_outgoing_temp && heater_outgoing_temp < target_outgoing_temp){
					heater_pump = 0;
					if(debug == 1) Serial.println(F("Heater tank colder than target outgoing temp. Gas boiler mode active."));
					if(current_temp <= target_temp){
						gas_boiler = 1;
						if(debug == 1) Serial.println(F("Current temp lower than target temp. Gas boiler ON"));
					}else{
						gas_boiler = 0;
						if(debug == 1) Serial.println(F("Current temp higher than target temp. Gas boiler OFF"));
					}
				}else{
					if(heater_pump == 0){
						if(heater_tank_temp > 60) bypass_valve = 90;
						if(heater_tank_temp <= 60 && heater_tank_temp > 40) bypass_valve = 80;
						if(heater_tank_temp <= 40) bypass_valve = 60;
						heater_pump = 1;
						gas_boiler = 0;	
						if(debug == 1) Serial.println(F("Heater tank warmer than target outgoing temp. Green power mode active. (heater_tank_temp < target_outgoing_temp - 2.5)"));		
						if(debug == 1) Serial.print(F("Heater tank temp: "));						
						if(debug == 1) Serial.print(heater_tank_temp);					
						if(debug == 1) Serial.print(F("°C > Target outgoing temp: "));
						if(debug == 1) Serial.print(target_outgoing_temp);
						if(debug == 1) Serial.println(F("°C"));
					}
				}
			}else if(current_temp > target_temp + 0.3  && current_temp < target_temp + 0.5 && heater_pump == 1){
				if(outer_temp < 0){
					target_outgoing_temp = target_temp + 6 - (outer_temp / 2);
					if(target_outgoing_temp > max_outgoing_temp) target_outgoing_temp = max_outgoing_temp;
				}else{
					target_outgoing_temp = target_temp + 6;
					if(target_outgoing_temp > max_outgoing_temp) target_outgoing_temp = max_outgoing_temp;
				}
				if(debug == 1) Serial.print(F("Current temp higher than "));
				if(debug == 1) Serial.print(target_temp);
				if(debug == 1) Serial.print(F("°C. Target_outgoing_temp compensation to: "));
				if(debug == 1) Serial.print(target_outgoing_temp);
				if(debug == 1) Serial.println(F("°C"));
			}else if(current_temp >= target_temp + 0.5 && heater_pump == 1){
				heater_pump = 0;
				if(debug == 1) Serial.print(F("Current temp higher, than target temp. Heater pump stopped. "));						
				if(debug == 1) Serial.print(F("Target temp: "));
				if(debug == 1) Serial.print(target_temp);
				if(debug == 1) Serial.println(F("°C"));
			}else{
				if(gas_boiler == 1 && heater_tank_temp > 50) gas_boiler = 0;
				if(heater_pump == 1) heater_pump = 0;
				if(debug == 1) Serial.println(F("Current temp higher, than target temp."));						
				if(debug == 1) Serial.print(F("Target temp: "));
				if(debug == 1) Serial.print(target_temp);
				if(debug == 1) Serial.println(F("°C"));
			}
		}			
	}
}