#pragma once

class Valve {
  private:
    byte pin;
    int percent;
  public:
    Valve(byte pin) {
      // Use 'this->' to make the difference between the
      // 'pin' attribute of the class and the 
      // local variable 'pin' created from the parameter.
      this->pin = pin;
      init();
    }
    void init() {
      pinMode(pin, OUTPUT);
      rotate(0);
    }
    void rotate(int percent) {
	  if(percent < 0) percent = 0;
	  if(percent > 100) percent = 100;
      analogWrite(pin, percent * 2.55);
    }
 
};
