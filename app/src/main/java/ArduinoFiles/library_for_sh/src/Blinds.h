#ifndef BLINDS_H
#define BLINDS_H

#include <Arduino.h>
#include <EEPROM.h>
#include <RotaryEncoder.h>

#define DEFAULT_UP 0
#define DEFAULT_DOWN 40

class Blinds {
private:
  /*
    values of uint8_t that represents lower & upper bounds of fully closed & opened position of this respectevly
  */
  int down_value, up_value;

  uint16_t bindMemAddress;
  /*
    pins for RotaryEncoder
  */
  uint8_t DT_pin, CLK_pin;
  /*
    pins for motor Driver, down - that closes this, up - that opens this
  */
  uint8_t down_motor_pin, up_motor_pin;

  RotaryEncoder* encoder;
  /*
    method that writes this.current_pos to EEPROM by bindMemAddress
  */
  void writePosToMemory();
  /*
    method that reads byte value from EEPROM by bindMemAddress to this.current_pos
  */
  void readPosFromMemory();
public:
  Blinds();

  Blinds(int dtpin, int clkpin, int downMotorPin, int upMotorPin, int bindAddr);

  Blinds(int dtpin, int clkpin, int downMotorPin, int upMotorPin, int downPos, int upPos, int bindAddr);
  
  Blinds(int dtpin, int clkpin, int downMotorPin, int upMotorPin, int downPos, int upPos, int curPos, int bindAddr);

  void init();

  void moveUpUntil(int value);

  void moveDownUntil(int value);

  void moveToValue(int value);

  int getCurrentValue();

  int getUpBound();

  int getDownBound();
};

#endif