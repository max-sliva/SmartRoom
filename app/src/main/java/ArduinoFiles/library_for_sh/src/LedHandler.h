#ifndef LEDHANDLER_H
#define LEDHANDLER_H

#include <math.h>
#include <stdint.h>
#include <Arduino.h>

// CHANGE THIS CONSTVAR IF NUMBER OF LEDS GREATER THEN 8
#define MAXNUMBEROFLEDS 8

class LedHandler {
private:

  // buffers for change led value overtime
  int16_t bufferArray[MAXNUMBEROFLEDS*2] = {0};
  // uint8_t number of posible connetcion Led Lines
  uint8_t numberOfConnections;
  // uint8_t array of pins, made dinamicly in constructor. Length array corresponds with numberOfConnections
  uint8_t arrayOfPins[MAXNUMBEROFLEDS];
  // uint8_t array of data which used in OUTPUT on pins, needed to request current brightness of leds
  uint8_t arrayOfData[MAXNUMBEROFLEDS];

  uint8_t bufferedValues[256] = {0};

  /**
    Sets output of 1 lep pin by ledId AND 'indexed' value from bufferedValues[256]
    returns the value that was written to output pin
  */
  uint8_t setPWM(uint8_t ledId, uint8_t value) {
    analogWrite(arrayOfPins[ledId], bufferedValues[value]);
    return bufferedValues[value];
  }

  /**
    Sets value of ALL leds to 'specific value' (first actually) that changing it over time 'ms'
    used if all led values are equal
    NOT USED AND MUST NOT BE USED OUTSIDE OF setValueAll(newValue, ms)
  */
  uint8_t setValueAllSync(uint8_t newValue, uint32_t ms) {
    for (uint8_t index = 1; index < numberOfConnections; index++) {
      arrayOfData[index] = arrayOfData[0];
    }
    int16_t differenceValue = static_cast<int16_t>(newValue) - static_cast<int16_t>(arrayOfData[0]);
    int16_t absDifference = abs(differenceValue);
    uint8_t value_dx = absDifference / differenceValue;
    uint16_t ms_dx = ms / absDifference;
    for (uint16_t i = 0; i < absDifference; i++) {
      delay(ms_dx);
      for (uint8_t index = 0; index < numberOfConnections; index++) {
        arrayOfData[index] += value_dx;
        setPWM(index, arrayOfData[index]);
      }
    }
    return 0;
  }

  /**
    Sets value of ALL leds from any 'value' to 'newValue' by changing it over time 'ms'
    used if all led values are different
    NOT USED AND MUST NOT BE USED OUTSIDE OF setValueAll(newValue, ms)
  */
  uint8_t setValueAllAsync(uint8_t newValue, uint32_t ms) {
    int16_t buffer, maxLastDelay = 1;
    for (uint8_t i = 0; i < numberOfConnections; i++) {
      buffer = newValue - arrayOfData[i];
      if (buffer < 0) {
        bufferArray[2 * i] = -1;
      } else {
        bufferArray[2 * i] = 1;
      }
      bufferArray[2 * i + 1] = ms / abs(buffer);
      if (maxLastDelay < (ms % bufferArray[2 * i + 1])) maxLastDelay = ms % bufferArray[2 * i + 1];
    }
    for (uint32_t i = 0; i < ms; i++) {
      for (buffer = 0; buffer < numberOfConnections; buffer++) {
        if ((i % bufferArray[2 * buffer + 1]) == 0) {
          if (((arrayOfData[buffer] + bufferArray[2 * buffer]) >= 255) || ((arrayOfData[buffer] + bufferArray[2 * buffer]) < 0)) {
            continue;
          } else {
            arrayOfData[buffer] += bufferArray[2 * buffer];
            setPWM(buffer, arrayOfData[buffer]);
          }
        }
      }
      delay(1);
    }
    delay(maxLastDelay);
    setValueAll(newValue);
    return 0;
  }

public:

  static uint8_t getPowedValue(uint8_t x, uint8_t f_const) {
    if (x == 0) return 0;
    if (x == 255) return 255;
    
    uint16_t x2 = ((uint16_t)x * x + 127) / 255;    // x^2
    uint16_t x3 = (x2 * x + 127) / 255;             // x^3

    // linear transformation between x2 & x3 by f_const value that mapped by 0 .. 255
    return (uint8_t)((x2 * (256 - f_const) + x3 * f_const + 128) >> 8);   
  }

  // Default constructor
  LedHandler() 
    : LedHandler(0,nullptr,0) {
  }

  // constructor with pins
  LedHandler(uint8_t newNumberOfPins, uint8_t* newPins)
    : LedHandler(newNumberOfPins, newPins, 0) {
  }

  // Constructor with All fields
  LedHandler(uint8_t newNumberOfPins, uint8_t* newPins, uint8_t roughness) {
    if (newNumberOfPins > MAXNUMBEROFLEDS) {
      numberOfConnections = MAXNUMBEROFLEDS;
    } else {
      numberOfConnections = newNumberOfPins;
    }
    for (uint8_t i = 0; i < numberOfConnections; i++) {
      arrayOfPins[i] = newPins[i];
    }
    setBufferedArray(roughness);
  }

  /// initilisates pinModes, needed to call in begin() before using
  void init() {
    for (uint8_t i = 0; i < numberOfConnections; i++) {
      pinMode(arrayOfPins[i], OUTPUT);
      setValue(i, 0xFF);
    }
  }

  /// buffers an array to look up output values to leds pwm
  void setBufferedArray(uint8_t roughness) {
    for (int i = 0; i < 256; i++) {
      bufferedValues[i] = getPowedValue(i, roughness);
    }
  }

  uint8_t getNumberOfConnetcion() {
    return numberOfConnections;
  }

  /**
    Returns value of arrayOfData[ledId] if ledId between 0 or numberOfConnections 
  */
  uint8_t getValue(uint8_t ledId) {
    if ((ledId < 0) || (ledId >= numberOfConnections)) {
      return 0;
    }
    return arrayOfData[ledId];
  }

  /**
    Sets newValue to Output on pin ledId corresponds in array, return 0 if succesful, 1 otherwise
  */
  uint8_t setValue(uint8_t ledId, uint8_t newValue) {
    if ((ledId < 0) || (ledId >= numberOfConnections)) {
      return 1;
    }
    arrayOfData[ledId] = newValue;
    setPWM(ledId, newValue);
    return 0;
  }

  uint8_t setValue(uint8_t ledId, uint8_t newValue, uint32_t ms) {
    if ((ledId < 0) || (ledId >= numberOfConnections)) {
      return 1;
    }
    int16_t differenceValue = static_cast<int16_t>(newValue) - static_cast<int16_t>(arrayOfData[ledId]);
    int16_t absDifference = abs(differenceValue);
    int8_t value_dx = absDifference / differenceValue;
    uint16_t ms_dx = ms / absDifference;
    for (uint16_t i = 0; i < absDifference; i++) {
      delay(ms_dx);
      arrayOfData[ledId] += value_dx;
      setPWM(ledId, arrayOfData[ledId]);
    }
    return 0;
  }
  /**
        Function setting newValue to Output on ALL pin ledId corresponds in array, return 0 if succesful, 1 otherwise
    */
  uint8_t setValueAll(uint8_t newValue) {
    for (uint16_t i = 0; i < numberOfConnections; i++) {
      arrayOfData[i] = newValue;
      setPWM(i, arrayOfData[i]);
    }
    return 0;
  }
  uint8_t setValueAll(uint8_t newValue, uint32_t ms) {
    if (bufferArray == nullptr) {
      return 1;
    }
    if (numberOfConnections == 1) {
      return setValue(0, newValue, ms);
    }
    if (ms == 0) {
      return setValueAll(newValue);
    }
    if (allEqual()) {
      return setValueAllSync(newValue, ms);
    } else {
      return setValueAllAsync(newValue,ms);
    }
  }

  boolean allEqual() {
    if (bufferArray == nullptr) {
      return true;
    }
    if (numberOfConnections <= 1) {
      return true;
    }
    for (uint8_t index = 1; index < numberOfConnections; index++) {
      if (arrayOfData[0] != arrayOfData[index]) {
        return false;
      }
    }
    return true;
  }
};

#endif