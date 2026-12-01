#include "LedHandlerOld.h"
#include "LedHandler.h"

LedHandler new_led(1, new uint8_t[1] {6}, 219);
LedHandlerOld old_led(1, new uint8_t[1] {5});

char input;
uint32_t ms = 1000;
uint8_t new_led_state = 0xFF;
uint8_t old_led_state = 0xFF;


void setup() {
  // put your setup code here, to run once:
  Serial.begin(9600);
  while(!Serial);
  Serial.println("Serial Started");

  pinMode(2,OUTPUT);
  digitalWrite(2,LOW);

  pinMode(5,OUTPUT);
  old_led.setValue(0,new_led_state);
  
  new_led.init();
}

void turn_old_led() {
  digitalWrite(2,HIGH);
  delay(500);
  digitalWrite(2,LOW);
  old_led_state = old_led_state ^ 0xFF;
  old_led.setValue(0, old_led_state, ms);
}

void turn_new_led() {
  digitalWrite(2,HIGH);
  delay(500);
  digitalWrite(2,LOW);
  new_led_state = new_led_state ^ 0xFF;
  new_led.setValue(0, new_led_state, ms);
}

void loop() {
  if (Serial.available() > 0) {
    input = Serial.read();
    if (input == 'a') {
      Serial.print("Switching both leds: ");
      turn_old_led();
      turn_new_led();
      Serial.println("Done");
    }
    if (input == 'b') {
      Serial.print("Switching new led: ");
      turn_new_led();
      Serial.println("Done");
    }
    if (input == 'c') {
      Serial.print("Switching old led: ");
      turn_old_led();
      Serial.println("Done");
    }
  }
}
