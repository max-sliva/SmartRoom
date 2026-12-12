/**
  SECONDARY CONTROLLER: ISKRA ARDUINO MINI
  INCLUDES:
  LEDHANDLER, LOCKHANDLER, CUSTOMSERIAL, STVORKAELEMENT
*/

#define SMARTHOUSE_DEVICE_MINI
#include <library_for_sh.h>

char keymap[3][4] = {
  { '1', '4', '7', '*' },
  { '2', '5', '8', '0' },
  { '3', '6', '9', '#' }
};
boolean extPower = false;

CustomSerial mySerial(&Serial);

uint8_t mainLedPins[2] = {10,11}, 
        rows[3] = {4,9,12},
        columns[4] = {7,3,2,8},
        lockLeds[2] = {A2,A3};

uint8_t lockState = 0;  // 0b000  // Door open - closed / locked - unlocked / active request - static
uint16_t valueDoor;
uint32_t ms;

LedHandler myLeds(2, mainLedPins);
StvorkaElement myDoor(6,5,A6,140,500);
Keypad lockNumpad(makeKeymap(keymap),
                  rows, columns,
                  3, 4);
LockHandler myLocker(13, A0,
                    lockLeds,
                    &lockNumpad,
                    "1234", 4,
                    '#');

void packageHandler(uint8_t comma, uint8_t data) {
  uint8_t value = 0;
  switch (comma) {
    case 0:
      for (int i = 0; i < myLeds.getNumberOfConnetcion(); i++) {
        if (abs(myLeds.getValue(0) - data) > 13) {
          value = 1;
          break;
        }
      }
      if (value == 1) {
        myLeds.setValueAll(data,1000);
      } else {
        myLeds.setValueAll(data);
      }
      break;
    case 1:
      mySerial.sendPackage(4,lockState);
      break;
    case 10:
      if (data == 1) myDoor.openStvorka();
      else myDoor.closeStvorka();
      break;
    case 11:
      if (data == 1) myLocker.setLockedState(true);
      else myLocker.setLockedState(false);
      break;
    case 12:
      if (data == 1) myLocker.grantAccess();
      else myLocker.accessDenied();
      break;
    default:
      break;
  }
}

void packageExtraHandler(uint8_t comma, uint8_t length) {
  switch (comma) {
    case 0:
      for (uint8_t i = 0; i < length; i++) {
        myLeds.setValue(i,mySerial.getDataElem(i), 100);
      }
      break;
    case 1:
      if (abs(mySerial.getDataElem(1)-myLeds.getValue(mySerial.getDataElem(0)))> 13) {
        myLeds.setValue(mySerial.getDataElem(0), mySerial.getDataElem(1), 1000);
      } else {
        myLeds.setValue(mySerial.getDataElem(0), mySerial.getDataElem(1));
      }
      break;
    default:
      break;
  }
} 

void grantAccessFunc() {
  myDoor.openStvorka();
  lockState = 3; // 0b011
  mySerial.sendPackage(4, lockState);
}

void revokeAccessFunc() {
  myDoor.closeStvorka();
  lockState = 0; // 0b000
  mySerial.sendPackage(4, lockState);
}

void requestAccess() {
  lockState = 4; //0b100
  mySerial.sendPackage(4, lockState);
}

void requestAbort() {
  lockState = 0; //0b000
  mySerial.sendPackage(16, lockState);
}

void setup() {
  // object inits
  myDoor.init();
  myLocker.init();
  myLeds.init();
  // CUSTOM SERIAL
  mySerial.onPackage(packageHandler);
  mySerial.onPackageExtra(packageExtraHandler);
  mySerial.begin(115200);
  while (!Serial);
  //mySerial.sendPackage(0, 0);
  // Sending door & locker states
  mySerial.setDataElem(1, 0);
  mySerial.setDataElem(1, 1);
  mySerial.setDataElem(0, 2);
  mySerial.sendPackageExtra(0, 3);
  // setting action to LockHandler
  myLocker.onAction(grantAccessFunc, LockHandler::GRANTACCESS);
  myLocker.onAction(revokeAccessFunc, LockHandler::REVOKEACCESS);
  myLocker.onAction(requestAccess, LockHandler::REQUESTACCESS);
  myLocker.onAction(requestAbort, LockHandler::REQUESTABORT);
  // close door
  myDoor.closeStvorka();
  valueDoor = myDoor.updateValue();
  ms = millis();
}

void loop() {
  mySerial.serialListen();
  myLocker.lockListen();

  // checking for opening and closing Door Stvorka
  if ((ms + 1000) < millis()) {
    if (abs(valueDoor - myDoor.updateValue())>16) {
      valueDoor = myDoor.getCurrentValue();
      // TO DO DELETE THIS SERIAL.PRINTLN
      Serial.println(valueDoor);
      Serial.println(myDoor.getShortValue(10));
      Serial.println(lockState);
      if (valueDoor > myDoor.getShortValue(10)) {
        if ((lockState >> 1)%2==0) {
          myDoor.closeStvorka();
          valueDoor = myDoor.getCurrentValue();
        } else {
          lockState = lockState | 0b001;
        }
      } else {
        lockState = lockState & 0b110;
      }
      mySerial.sendPackage(4,lockState);
    }
    ms = millis();
  }
}
