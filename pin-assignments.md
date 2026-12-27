# Pin Assignments

The system uses an Arduino Uno, Arduino Mega, and a Raspberry Pi. Only the sensors Arduino is connected to the Pi.

## Sensors Arduino (`firmware/sensors/sensors.ino`)

| Component | Pin | Notes |
|---|---|---|
| DS18B20 water temperature sensor | D7 | OneWire bus |
| Upper pipe water level sensor | A5 | Analog |
| Lower pipe water level sensor | A10 | Analog |
| pH sensor (PH-4502C) | A15 | Analog |
| Dissolved oxygen sensor | A3 | Analog |
| Light dependent resistor (LDR) | A1 | Analog |
| Air pump relay | D4 | HIGH when oxygen is below 6 mg/L, LOW when above 8 mg/L, unchanged in between |
| SIM800L GSM module | D8 (RX), D9 (TX) | AltSoftSerial, 9600 baud |
| Raspberry Pi link | USB | Hardware serial, 9600 baud |

## Relay Arduino (`firmware/relays/relays.ino`)

| Component | Pin | Notes |
|---|---|---|
| Main aquarium float switch | D4 | INPUT_PULLUP, normally open |
| Auxiliary aquarium float switch | D2 | INPUT_PULLUP, normally open |
| Main aquarium pump relay | D8 | LOW = pump runs |
| Auxiliary aquarium pump relay | D6 | LOW = pump runs |
| Grow light relay 1 | D12 | LOW = lights on |
| Grow light relay 2 | D10 | LOW = lights on |
| DS3231 RTC module | SDA / SCL | I2C address 0x68 |

Switch logic: with the switch open (pin reads HIGH) the relay is driven LOW and the pump runs. With the switch closed (pin reads LOW) the relay is driven HIGH and the pump stops.

Grow light schedule: lights are on from 7:00 AM until 12:59 PM and off from 1:00 PM.

## Raspberry Pi 4 (`raspberry-pi/main.py`)

| Component | Connection | Notes |
|---|---|---|
| 20x4 LCD with PCF8574 backpack | I2C bus 1, address 0x27 | SDA is GPIO2 (physical pin 3), SCL is GPIO3 (physical pin 5) |
| Buzzer | GPIO18 (physical pin 12) | BCM numbering, driven through gpiozero |
| Pi Camera Module | CSI port | Read through picamera2 |
| Sensors Arduino | USB, `/dev/ttyACM0` | 9600 baud, see `serial-protocol.md` |
| Live stream | TCP port 5000 | Flask server, exposed publicly through Ngrok |
