# IoT-Based Automatic Nutrient Film Technique Aquaponics System

An aquaponics system based on the Nutrient Film Technique that integrated sensors, relays, and image processing to control and monitor the environment. The system used Arduino microcontrollers to track oxygen, water level, pH, light, and temperature, and sent alerts to the user through a SIM800L GSM module. It also controlled relays to prevent water overflow, regulate oxygenation, and manage grow lights according to time. A Raspberry Pi microcontroller with a Python program handled image processing, hosted a Flask server with Ngrok for live camera feed, displayed values on an LCD with buzzer alerts, and connected to Adafruit IO for environmental data monitoring. Adafruit IO served as the remote platform where system values could be viewed and email notifications were automatically sent when deviations occurred.

## Overview

Built as an undergraduate thesis project. The system runs an Arduino UNO, an Arduino Mega, and a Raspberry Pi 4 Model B together. The Mega reads sensor data (temperature, pH, dissolved oxygen, water level, light) and sends SMS alerts through the SIM800L module. The Arduino UNO controls relays for the water pumps and grow lights, using float switches and a DS3231 RTC module for timing. The Raspberry Pi handles image based plant health prediction, hosts a live camera feed through Flask and Ngrok, displays local readings on an LCD with buzzer alerts, and pushes all sensor data to Adafruit IO for remote monitoring and email notifications.

The system was tested for accuracy, compatibility, effectiveness, and reliability with real users, scoring a composite mean of 4.54 out of 5.

## Hardware

- Arduino UNO
- Arduino Mega 2560
- Raspberry Pi 4 Model B + Camera Module
- DS18B20 waterproof temperature sensor
- PH-4502C pH sensor
- DFRobot analog dissolved oxygen sensor
- Water level sensors + float switches
- Light dependent resistor (LDR)
- DS3231 RTC module
- SIM800L V2 GSM module
- 1-channel and 2-channel relay modules (air pump, water pumps, grow lights)
- 20x4 I2C LCD, buzzer
- Uninterruptible power supply (UPS) for backup power

## Features

- Real time monitoring of:
    - pH, dissolved oxygen, and water temperature - Main Tank
    - Plant health, light level, and water level in pipes - Grow Bed
    - Water level - Filter Tanks
- Automatic relay control for grow lights (7 AM to 1 PM, via RTC) and aquarium pumps (float switch based)
- Automatic aeration control based on dissolved oxygen thresholds
- SMS alerts through the SIM800L module for pH, temperature, oxygen, water flow, plant sickness, and power loss, with debounce logic to avoid repeat alerts and a follow up message once resolved
- Email alerts through Adafruit IO for the same conditions
- Live video streaming from the Pi camera, both locally through Flask and publicly through Ngrok
- On device plant health classification using a Teachable Machine model, logged to the dashboard
- LCD display cycling through live sensor readings on site

## Tech Stack

- **Languages:** Arduino (C++), Python
- **Machine Learning:** Teachable Machine (plant health classification)
- **Cloud/IoT:** Adafruit IO (dashboard, data storage, email alerts)
- **Web:** Flask, Ngrok (live camera feed)

## Repository Structure

```
aquaponics-iot-system/
├── Arduino/
│   ├── relays/
│   │   └── relays.ino            # Relay control: grow lights (time based) + pumps (float switch), runs on the Arduino UNO
│   └── sensors/
│       └── sensors.ino           # Sensor reading, SMS alerts, serial reporting to the Pi, runs on the Arduino Mega
├── Raspberry Pi/
│   ├── raspberry_pi_main.py      # Flask server, Adafruit IO sync, image processing, LCD/buzzer control
│   ├── requirements.txt          # Python dependencies for the Pi
│   └── .env.example              # Environment variables the script reads, no real values
├── images/                       # Photos and schematics used in the README
│   ├── Pi.png
│   ├── Relay Power.png
│   ├── RelaySchematic.png
│   ├── Relays.png
│   ├── SensorSchematic.png
│   ├── Sensors.png
│   └── System.jpg
├── model/
│   ├── labels.txt                # Class labels for the plant health model
│   └── model_unquant.tflite      # Teachable Machine model
├── .gitignore
├── LICENSE
├── pin-assignments.md            # Pins and connections for both Arduinos and the Pi
├── serial-protocol.md            # Messages exchanged between the Mega and the Pi
└── README.md
```

## How to Run

### Arduino
1. Open `Arduino/relays/relays.ino` on the Arduino UNO and `Arduino/sensors/sensors.ino` on the Arduino Mega.
2. Install the required libraries: `uRTCLib`, `OneWire`, `DallasTemperature`, `AltSoftSerial`.
3. Wire up sensors, relays, and modules per the pin assignments in the comments at the top of each file.
4. Upload each sketch to its Arduino.

### Raspberry Pi
1. Copy `.env.example` to `.env` and fill in your own Adafruit IO key/username and Flask auth credentials.
2. Install dependencies: `pip install -r requirements.txt`
3. Place your trained plant health model and labels file in the path set by `MODEL_PATH` and `LABELS_PATH`.
4. Run: `python main.py`

## What I Learned / Challenges

The system initially ran on two Arduino UNOs. After extended testing, the load on the sensor Arduino led to some components not working properly or losing power, so we decided to use an Arduino Mega for the sensors, since it has more memory.

Getting two Arduinos and a Raspberry Pi to work together in real time meant being careful about serial message framing and timing, since a dropped or malformed message could throw off both the sensor readings and the relay logic downstream. Balancing alert sensitivity against false positives led to a debounce counter pattern for every SMS and email alert, so a single noisy reading never triggers a false warning. Long term testing also surfaced real hardware issues that don't show up in a quick demo, like relay fatigue on the water pump relay and voltage fluctuations on the LDR after extended use. 

In addition, the system needs to be in regular use and maintained, because the oxygen sensor eventually stopped working. Doing maintenance every 2 to 3 months and replacing parts that stop working would keep the system reliable.

Setting up the Flask server and viewing the camera remotely also caused problems. In the end, we were only able to access the live feed once, and the cause is unclear.

We also tried other services along the way. For video streaming, we looked at YouTube and Twitch, but both needed more setup. YouTube required phone number verification, and the code was never sent after many tries. The same kind of setup problems came up with the email service, where we tried several other sites, and with the IoT server, which was originally ThingSpeak. We ended up using Flask for the stream and Adafruit IO for the IoT server and email alerts.


## Status

Working prototype, tested over multiple weeks with live fish and plants. User acceptability testing gave a composite mean score of 4.54 out of 5. Known limitations: the water pump relay can occasionally fail to switch off after prolonged use, and sensor readings can briefly disconnect during voltage fluctuations. Recommendations for future work: watchdog timer, solar power, and dedicated voltage regulation.

## License

MIT
