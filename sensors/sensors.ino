//For water temp
#include <OneWire.h>
#include <DallasTemperature.h>
#include <Arduino.h>

//For SIM module
#include <AltSoftSerial.h>
AltSoftSerial sim; //Pins 8, 9
int _timeout;
String _buffer;
String number = "your_number"; //Change with your number

//Counters (debounce: require several bad readings in a row before alerting, to avoid false positives from sensor noise)
byte plantSickCounter = 0;     bool plantSickAlertSent = false;
byte pHLowCounter = 0;         bool pHLowAlertSent = false;
byte pHHighCounter = 0;        bool pHHighAlertSent = false;
byte tempLowCounter = 0;       bool tempLowAlertSent = false;
byte tempHighCounter = 0;      bool tempHighAlertSent = false;
byte lightOffCounter = 0;      bool lightOffAlertSent = false;
byte oxyLowCounter = 0;        bool oxyLowAlertSent = false;
byte waterLowCounter = 0;      bool waterLowAlertSent = false;
byte waterFlowCounter = 0;     bool waterFlowAlertSent = false;
byte powerOffCounter = 0;      bool powerOffAlertSent = false;

const byte threshold = 5; //Number of consecutive bad readings before an SMS alert fires

//For prediction
String plantState;
float accuPred = 0;

//For power
byte PowerInt = 1; // 1 = power on, 0 = power off

//For water temp
#define ONE_WIRE_BUS 7
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);
int temp = 0;

//For water level
int topWater = A5;
int botWater = A10;
float topVal = 0;
float botVal = 0;
float topValCM = 0;
float botValCM = 0;

//For relays
int RelayAir = 4;

//For pH
int pHSensor = A15;
float rawpH = 0;
double pHVolt = 0;
float pHVal = 0;

//For oxygen
int DisOxy = A3;
byte oxyVal = 0;
#define VREF 5000 //VREF (mv)
#define ADC_RES 1024 //ADC Resolution
//Single point calibration needs to be filled CAL1_V and CAL1_T
#define CAL1_V (820) //mv
#define CAL1_T (26) //℃
//Two-point calibration needs to be filled CAL2_V and CAL2_T
//CAL1 High temperature point, CAL2 Low temperature point
#define CAL2_V (781) //mv
#define CAL2_T (17) //℃

//Lookup table for dissolved oxygen saturation vs temperature (from sensor datasheet)
const uint16_t DO_Table[41] = {
    14460, 14220, 13820, 13440, 13090, 12740, 12420, 12110, 11810, 11530,
    11260, 11010, 10770, 10530, 10300, 10080, 9860, 9660, 9460, 9270,
    9080, 8900, 8730, 8570, 8410, 8250, 8110, 7960, 7820, 7690,
    7560, 7430, 7300, 7180, 7070, 6950, 6840, 6730, 6630, 6530, 6410};

uint8_t Temperaturet;
uint16_t ADC_Raw;
uint16_t ADC_Voltage;
uint16_t DO;

//Converts sensor voltage + temperature into a dissolved oxygen reading, using the calibration table
int16_t readDO(uint32_t voltage_mv, uint8_t temperature_c)
{
  uint16_t V_saturation = (int16_t)((int8_t)temperature_c - CAL2_T) * ((uint16_t)CAL1_V - CAL2_V) / ((uint8_t)CAL1_T - CAL2_T) + CAL2_V;
  return (voltage_mv * DO_Table[temperature_c] / V_saturation);
}

//For LDR
int LDR = A1;
byte lightState = 0;

//Calibration points for converting raw LDR reading to distance (used for water level sensors)
const float refVoltage1 = 180.0; //Voltage at 1.5 cm (in analogRead units)
const float refVoltage2 = 315.0; //Voltage at 3 cm (in analogRead units)
const float refDistance1 = 1.5;  //Distance at 180 analogRead units
const float refDistance2 = 3.0;  //Distance at 315 analogRead units

//Function to calculate distance using linear interpolation
float voltDis(float voltage) {
    //Linear interpolation formula
    float distance = refDistance1 + (voltage - refVoltage1) * (refDistance2 - refDistance1) / (refVoltage2 - refVoltage1);
    return distance;
}

void setup() {
  sensors.begin(); //For water temp

  pinMode(RelayAir, OUTPUT);

  Serial.begin(9600);
  _buffer.reserve(50);
  sim.begin(9600);
  URTCLIB_WIRE.begin();
}

void loop() {
  rtc.refresh();

  //Read prediction/internet status messages sent over Serial from the Raspberry Pi
  if (Serial.available() > 0) {
    String receivedString = Serial.readStringUntil('\n'); //Read the received string
    //Check if the received string is a plant health message
    if (receivedString.startsWith("Prediction:")) {
      int openParen = receivedString.indexOf('(');
      int closeParen = receivedString.indexOf(')');
      if (openParen != -1 && closeParen != -1) {
        plantState = receivedString.substring(11, openParen);
        plantState.trim();
        accuPred = receivedString.substring(openParen + 1, closeParen).toFloat();
      }
    }
    //Check if the received string is an internet status message
    else if (receivedString.startsWith("Internet:")) {
      PowerInt = receivedString.substring(9).toInt();
    }
  }

  //For water temp
  sensors.requestTemperatures();

  //Print the temperature in Celsius
  Serial.print(F("Temperature:"));
  temp = sensors.getTempCByIndex(0);
  Serial.print(temp);

  //For Water Level
  topVal = analogRead(topWater);
  botVal = analogRead(botWater);
  topValCM = ((voltDis(topVal)) + 1);
  botValCM = ((voltDis(botVal)) + 1);

  Serial.print(F(",WaterLevelRight:"));
  Serial.print(topValCM);
  Serial.print(F(",WaterLevelLeft:"));
  Serial.print(botValCM);

  //For pH
  rawpH = analogRead(pHSensor);
  pHVolt = rawpH*5/1024;
  //PH_step (Voltage/pH Unit) = (Voltage@PH7-Voltage@PH4)/(PH7 - PH4)
  pHVal = 7+((2.797 - pHVolt)/0.1810); //PH_probe = PH7-((Voltage@PH7-Voltage@probe)/PH_step)
  Serial.print(F(",pH:"));
  Serial.print(pHVal);

  //For Oxygen
  Temperaturet = (uint8_t)temp;
  ADC_Raw = analogRead(DisOxy);
  ADC_Voltage = uint32_t(VREF) * ADC_Raw / ADC_RES;
  oxyVal = (readDO(ADC_Voltage, Temperaturet))/1000;
  Serial.print(F(", Oxygen:"));
  Serial.print(oxyVal);

  //For LDR
  Serial.print(F(", Light:"));
  lightState = analogRead(LDR);
  if (lightState > 250) {
    Serial.println(F("ON"));
  } else {
    Serial.println(F("OFF: "));
  }

  //Oxygen pump relay: turn off if oxygen is sufficient, turn on if it drops too low (Normally Closed)
  if (oxyVal > 8) {
    digitalWrite(RelayAir, LOW);
  } else if (oxyVal < 6) {
    digitalWrite(RelayAir, HIGH);
  }

  //For SMS: each block below follows the same pattern
  //Count consecutive bad readings, alert once threshold is hit, send a follow-up "resolved" message when it clears
  //Values are based on ideal conditions for tilapia and lettuce

  if (plantState.indexOf("Sick") != -1 && accuPred > 75) { //Only alert if prediction confidence is above 75%
  plantSickCounter++;
  if (plantSickCounter >= threshold && !plantSickAlertSent) {
    sendSMS(F("Warning! Your plant is sick, it may have downy mildew or may be lacking in nutrients. Please check on the plant once available."));
    plantSickAlertSent = true;
  }
  } else {
    if (plantSickAlertSent) sendSMS(F("Info: Your plant is back to a healthy state."));
    plantSickCounter = 0;
    plantSickAlertSent = false;
  }

  if (pHVal < 6) { //pH too acidic
    pHLowCounter++;
    if (pHLowCounter >= threshold && !pHLowAlertSent) {
      sendSMS(F("Warning! Your aquarium's pH level is less than pH 6. Use crushed coral or dolomite gravel for substrate, decorate your aquarium with limestone or coral rock, or fill a mesh media bag with crushed coral or dolomite gravel and place it in your filter."));
      pHLowAlertSent = true;
    }
  } else {
    if (pHLowAlertSent) sendSMS(F("Info: Aquarium pH has returned to safe levels."));
    pHLowCounter = 0;
    pHLowAlertSent = false;
  }

  if (pHVal > 9) { //pH too alkaline
    pHHighCounter++;
    if (pHHighCounter >= threshold && !pHHighAlertSent) {
      sendSMS(F("Warning! Your aquarium's pH level is greater than pH 9. Add driftwood or moss peat."));
      pHHighAlertSent = true;
    }
  } else {
    if (pHHighAlertSent) sendSMS(F("Info: Aquarium pH has returned to safe levels."));
    pHHighCounter = 0;
    pHHighAlertSent = false;
  }

  if (temp < 23) { //Temperature under ideal conditions
    tempLowCounter++;
    if (tempLowCounter >= threshold && !tempLowAlertSent) {
      sendSMS(F("Warning! Your aquarium's temperature is lower than 23 degrees Celsius!"));
      tempLowAlertSent = true;
    }
  } else {
    if (tempLowAlertSent) sendSMS(F("Info: Aquarium temperature is back to normal."));
    tempLowCounter = 0;
    tempLowAlertSent = false;
  }

  if (temp > 30) { //Temperature over ideal conditions
    tempHighCounter++;
    if (tempHighCounter >= threshold && !tempHighAlertSent) {
      sendSMS(F("Warning! Your aquarium's temperature is higher than 30 degrees Celsius!"));
      tempHighAlertSent = true;
    }
  } else {
    if (tempHighAlertSent) sendSMS(F("Info: Aquarium temperature is back to normal."));
    tempHighCounter = 0;
    tempHighAlertSent = false;
  }

  if (lightState < 250) { //Light conditions too dark, doesn't account for nighttime (this is accounted for in Adafruit IO but not SMS)
    lightOffCounter++;
    if (lightOffCounter >= threshold && !lightOffAlertSent) {
      sendSMS(F("Warning! The light seems to be turned off. Consider checking the grow lights' condition."));
      lightOffAlertSent = true;
    }
  } else {
    if (lightOffAlertSent) sendSMS(F("Info: Light levels are back to normal."));
    lightOffCounter = 0;
    lightOffAlertSent = false;
  }

  if (oxyVal < 4) { //Oxygen too low
    oxyLowCounter++;
    if (oxyLowCounter >= threshold && !oxyLowAlertSent) {
      sendSMS(F("Warning! The oxygen is less than 4 mg/L. There may be a problem with the air pump or air stones!"));
      oxyLowAlertSent = true;
    }
  } else {
    if (oxyLowAlertSent) sendSMS(F("Info: Oxygen levels have stabilized."));
    oxyLowCounter = 0;
    oxyLowAlertSent = false;
  }

  if (botValCM < 1.5 && topValCM >= 1.5) { //Only lower pipe is low, likely a leak/clog in the inner pipe
    waterLowCounter++;
    if (waterLowCounter >= threshold && !waterLowAlertSent) {
      sendSMS(F("Warning! There is a problem with the lower part of the pipe! Consider checking the inner pipe."));
      waterLowAlertSent = true;
    }
  } else {
    if (waterLowAlertSent) sendSMS(F("Info: Lower water flow has normalized."));
    waterLowCounter = 0;
    waterLowAlertSent = false;
  }

  if (botValCM < 1.5 && topValCM < 1.5) { //Both pipes low, likely a pump or upstream flow issue
    waterFlowCounter++;
    if (waterFlowCounter >= threshold && !waterFlowAlertSent) {
      sendSMS(F("Warning! There is a problem with the water flow! Consider checking the water pumps or the top part of the pipe."));
      waterFlowAlertSent = true;
    }
  } else {
    if (waterFlowAlertSent) sendSMS(F("Info: Water flow is back to normal."));
    waterFlowCounter = 0;
    waterFlowAlertSent = false;
  }

  if (PowerInt == 0) { //No internet on the Pi, may indicate a power outage
    powerOffCounter++;
    if (powerOffCounter >= threshold && !powerOffAlertSent) {
      sendSMS(F("Warning! There may be a blackout in the area or a problem with the power."));
      powerOffAlertSent = true;
    }
  } else {
    if (powerOffAlertSent) sendSMS(F("Info: Power has been restored."));
    powerOffCounter = 0;
    powerOffAlertSent = false;
  }

  delay(2000);  
}

//Sends an SMS through the GSM module using AT commands
void sendSMS(const __FlashStringHelper* message) {
  sim.println("AT+CMGF=1");
  delay(100);
  sim.println("AT+CMGS=\"" + number + "\"");
  delay(100);
  sim.println(message);
  sim.write(26); //ASCII code for CTRL+Z
  delay(2000);
}

//Passes data between Serial monitor and SIM module
void updateSerial() {
  delay(500);
  while (Serial.available()) {
    sim.write(Serial.read());
  }
  while (sim.available()) {
    Serial.write(sim.read());
  }
}
