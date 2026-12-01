#include "Blinds.h"

Blinds::Blinds()
  : Blinds(0,0,0,0,128,0,1024) {}

Blinds::Blinds(int dtpin, int clkpin, int downMotorPin, int upMotorPin, int bindAddr)
  : Blinds(dtpin,clkpin,downMotorPin,upMotorPin,bindAddr,DEFAULT_DOWN,DEFAULT_UP) {}

Blinds::Blinds(int dtpin, int clkpin, int downMotorPin, int upMotorPin, int downPos, int upPos, int bindAddr)
  : DT_pin(dtpin), CLK_pin(clkpin), up_motor_pin(upMotorPin), down_motor_pin(downMotorPin), bindMemAddress(bindAddr), down_value(downPos), up_value(upPos) {}

Blinds::Blinds(int dtpin, int clkpin, int downMotorPin, int upMotorPin, int downPos, int upPos, int curPos, int bindAddr)
  : Blinds(dtpin,clkpin,downMotorPin,upMotorPin,bindAddr,DEFAULT_DOWN,DEFAULT_UP) {
  EEPROM.update(bindAddr,curPos);
}

void Blinds::init() {
  long position_from_eeprom;
  EEPROM.get(bindMemAddress,position_from_eeprom);
  encoder = new RotaryEncoder(DT_pin,CLK_pin);
  encoder->setPosition(position_from_eeprom);
  pinMode(up_motor_pin,OUTPUT);
  pinMode(down_motor_pin,OUTPUT);
}

void Blinds::moveUpUntil(int value) {
  Serial.println("Move up...");
  if (value < ((int)encoder->getPosition())) {
    digitalWrite(up_motor_pin,HIGH);
    digitalWrite(down_motor_pin,LOW);
    int pos = (int)encoder->getPosition();
    int newPos;
    while (pos != value) {
      encoder->tick();
      newPos = encoder->getPosition();
      if (pos != newPos) {
        Serial.print("new pos = ");
        Serial.println(newPos);
        pos = newPos;
      } 
    }
    digitalWrite(up_motor_pin,LOW);
    writePosToMemory();
  }
}

void Blinds::moveDownUntil(int value) {
  Serial.println("Move down...");
  if (value > ((int)encoder->getPosition())) {
    digitalWrite(down_motor_pin,HIGH);
    digitalWrite(up_motor_pin,LOW);
    int pos = (int)encoder->getPosition();
    int newPos;
    while (pos != value) {
      encoder->tick();
      newPos = encoder->getPosition();
      if (pos != newPos) {
        Serial.print("new pos = ");
        Serial.println(newPos);
        pos = newPos;
      } 
    }
    digitalWrite(down_motor_pin,LOW);
    writePosToMemory();
  }
}

void Blinds::moveToValue(int value) {
  Serial.println(value);
  Serial.println((int)encoder->getPosition());
  if (value > ((int)encoder->getPosition())) {
    moveDownUntil(value);
  } else {
    moveUpUntil(value);
  }
}

int Blinds::getCurrentValue() {
  return encoder->getPosition();
}

int Blinds::getDownBound() {
  return down_value;
}

int Blinds::getUpBound() {
  return up_value;
}

void Blinds::writePosToMemory() {
  EEPROM.update(bindMemAddress,((int)encoder->getPosition()));
}

void Blinds::readPosFromMemory() {
  int buffer;
  EEPROM.get(bindMemAddress,buffer);
  encoder->setPosition((long)buffer);
}