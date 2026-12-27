# Serial Protocol

The sensors Arduino and the Raspberry Pi exchange plain text lines over USB serial.

- **Port on the Pi:** `/dev/ttyACM0`
- **Baud rate:** 9600
- **Framing:** one message per line, ending in `\n`

The relay Arduino is not connected to the Pi and does not use this protocol.

## Arduino to Pi

The Arduino sends one line of sensor readings per loop, roughly every 2 seconds.

```
Temperature:27,WaterLevelRight:2.31,WaterLevelLeft:2.05,pH:6.84, Oxygen:7, Light:ON
```

| Key | Type | Unit | Source |
|---|---|---|---|
| `Temperature` | integer | °C | DS18B20 |
| `WaterLevelRight` | float | cm | Upper pipe sensor |
| `WaterLevelLeft` | float | cm | Lower pipe sensor |
| `pH` | float | pH | PH-4502C |
| `Oxygen` | integer | mg/L | Dissolved oxygen sensor |
| `Light` | text | none | `ON` or `OFF: ` from the LDR |

The Pi splits the line on commas, splits each pair on the colon, and converts the value to a float. It then pushes each value to its Adafruit IO feed:

| Key | Adafruit IO feed |
|---|---|
| `pH` | `aquathesis.ph` |
| `Oxygen` | `aquathesis.oxygen` |
| `Temperature` | `aquathesis.temperature` |
| `Light` | `aquathesis.light` |
| `WaterLevelLeft` | `aquathesis.water-level-lower` |
| `WaterLevelRight` | `aquathesis.water-level-upper` |

## Pi to Arduino

| Message | Example | When sent | What the Arduino does with it |
|---|---|---|---|
| `Time:<hour>` | `Time:14` | Every Pi loop | Nothing. `sensors.ino` does not parse it. |
| `Internet:<0 or 1>` | `Internet:1` | Every Pi loop | Stores the value. If it stays 0 for 5 consecutive Arduino loops, an SMS reports a possible power loss. |
| `Prediction: <label> (<confidence>)` | `Prediction: Sick (0.93)` | See known issues | If the label contains `Sick` and confidence is above 75 for 5 consecutive loops, an SMS reports a sick plant. |

The Pi checks internet access by opening a TCP connection to `8.8.8.8:53` with a 3 second timeout. A failed check is used as a stand-in for a blackout, since the router loses power along with everything else.

## Alert debounce

Every SMS alert uses a counter that increases once per Arduino loop (about 2 seconds) while a condition is true. The alert fires when the counter reaches 5 and has not already been sent. A follow up "Info" message is sent once the condition clears.
