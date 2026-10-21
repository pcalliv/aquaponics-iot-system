#include <Arduino.h>

//For RTC
#include <uRTCLib.h>

//For Float Switch
int FloatSwitchMA = 4;
int FloatSwitchAA = 2;
int StateMA = 0;
int StateAA = 0;

//For Relays
int RelayMAP = 8;
int RelayAAP = 6;
int RelayGrow1 = 12;
int RelayGrow2 = 10;

//For Time
int hour;
int lastTime;
uRTCLib rtc(0x68);
char daysOfTheWeek[7][12] = { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" };

void setup() {
  pinMode(FloatSwitchMA, INPUT_PULLUP);
  pinMode(FloatSwitchAA, INPUT_PULLUP);

  pinMode(RelayMAP, OUTPUT);
  pinMode(RelayAAP, OUTPUT);
  pinMode(RelayGrow1, OUTPUT);
  pinMode(RelayGrow2, OUTPUT);

  rtc.set(0,24,12,0,8,6,25); //Sets initial date/time on the RTC module (sec,min,hr,dow,day,mo,yr)
  
  Serial.begin(9600);
  URTCLIB_WIRE.begin();
}

void loop() {
  rtc.refresh();
  digitalWrite(RelayGrow1, HIGH);
  digitalWrite(RelayGrow2, HIGH);
  hour = rtc.hour(); //Extract and convert hour

  //Control the relay based on the time
  if (hour > 6 &&  hour < 13) { //Turn on the grow light at 7:00 AM (Normally Closed)
    digitalWrite(RelayGrow1, LOW);
    digitalWrite(RelayGrow2, LOW);
  } else if (hour == 13) { //Turn off the grow light at 1:00 PM
    digitalWrite(RelayGrow1, HIGH);
    digitalWrite(RelayGrow2, HIGH);
  } else {
    digitalWrite(RelayGrow1, HIGH);
    digitalWrite(RelayGrow2, HIGH);
  }

  //For Main Aquarium Pump
  StateMA = digitalRead(FloatSwitchMA); //Normally Open
  if (StateMA == HIGH) { //Water below float switch, keep pump running
    digitalWrite(RelayMAP, LOW);
  } else { //Water reached float switch, stop pump
    digitalWrite(RelayMAP, HIGH);
  }

  //For Auxiliary Aquarium Pump
  StateAA = digitalRead(FloatSwitchAA); //Normally Open
  if (StateAA == HIGH) { //Water below float switch, keep pump running
    digitalWrite(RelayAAP, LOW);
  } else { //Water reached float switch, stop pump
    digitalWrite(RelayAAP, HIGH);
  }

  delay(2000);  
}
