# Spray Alarm

An alarm clock that sprays you with water until you get out of bed.

There is no snooze. The only way to stop it is a button across the room, too far to reach from your bed.

> **Status:** the design and code are done, and the alarm logic passes its 12 tests. The physical version hasn't been built yet.

## What happens in the morning

1. **It beeps for 10 seconds.** Get up now and you stay dry.
2. **It sprays you.** A motor pulls the trigger on a spray bottle every 5 seconds.
3. **It keeps going** until you walk over and hit the button.

After 30 sprays it only beeps. That way it can't soak the bed if you're not home.

## Parts

| Part | Notes |
|---|---|
| ESP32 dev board | Gets the time over Wi-Fi |
| MG996R servo motor | Small blue SG90 servos are too weak to pull a trigger |
| Spray bottle | New and clean, filled with plain water |
| Big push button | Plus enough two-wire cable to cross the room |
| Active buzzer module | One that works at 3.3V and beeps when its signal is HIGH |
| SSD1306 screen, 128x64, I2C | Optional, the alarm works without it |
| 1000 µF capacitor, 10V or higher | Stops the motor from resetting the ESP32 |
| 5V 3A power supply | The motor needs far more power than the ESP32 can give |

## Wiring

![Wiring diagram](docs/wiring.png)

| ESP32 pin | Goes to |
|---|---|
| VIN (5V) | 5V supply + |
| GND | 5V supply – |
| 3V3 | Screen VCC, buzzer VCC |
| 21 | Screen SDA |
| 22 | Screen SCL |
| 25 | Buzzer I/O |
| 18 | Servo signal wire |
| 4 | Button, with its other side to ground |

The servo's power wires go straight to the 5V supply, not through the ESP32. The capacitor goes across the 5V supply near the servo, with its striped side to ground.

To pull the trigger, zip-tie the servo to the bottle and loop strong string from its arm around the trigger.

## Safety

- Use plain water only, and don't aim at your face.
- Keep the electronics behind and above the bottle. Keep outlets, chargers and your phone out of the spray.
- Tape the button cable along the wall so you don't trip on it.
- Only connect one power source at a time. Disconnect the 5V supply before plugging the ESP32 into a computer.
- Don't make it your only alarm for anything important.

## Setup

1. In the [Arduino IDE](https://www.arduino.cc/en/software), install the **esp32** boards by Espressif.
2. Install these libraries: **ESP32Servo**, **Adafruit SSD1306** and **Adafruit GFX Library**.
3. In the `spray_alarm` folder, copy `secrets.example.h`, name the copy `secrets.h`, and put your Wi-Fi details in it.
4. Open `spray_alarm.ino` and set `ALARM_HOUR` and `ALARM_MINUTE` at the top.
5. Choose **ESP32 Dev Module** and your port, then click **Upload**.

Test it with an empty bottle first. If the trigger doesn't pull far enough, change `PULL_ANGLE` a little at a time.

**Never upload `secrets.h`.** It has your Wi-Fi password in it.

## Tests

```bash
g++ -std=c++11 -Wall -o test_alarm tests/test_alarm.cpp
./test_alarm
```

## If something goes wrong

| Problem | Try this |
|---|---|
| The ESP32 restarts when it sprays | Use a stronger 5V supply and check the capacitor |
| The alarm stops by itself | The long button wire is picking up noise. Add a 4.7 kΩ resistor between pin 4 and 3V3 |
| The screen shows `--:--` | It can't get the time. Check your Wi-Fi details. The ESP32 needs 2.4 GHz Wi-Fi |
| The buzzer never stops | Change `BUZZER_ON` to `LOW` |

## Credits

Idea, code, design by Sean Mathew Santosh. Tests, diagram and README made with Claude (AI).

## License

[MIT](LICENSE)
