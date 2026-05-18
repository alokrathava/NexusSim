# ESP32 Smart Distance Gate

Example NexusSim project demonstrating a complete hardware-software system.

## What It Does

A servo-controlled gate that opens/closes based on ultrasonic distance sensor input:

1. **HC-SR04** detects objects approaching
2. **ESP32** reads distance and decides gate action
3. **SG90 Servo** rotates to open/close gate
4. **LED** indicates gate status
5. **Battery** powers everything

## Hardware

### Components

| Component | ID | Purpose |
|-----------|----|----|
| ESP32 DevKit | esp32_1 | Main controller (C/C++ code) |
| HC-SR04 | sensor_1 | Ultrasonic distance measurement |
| SG90 Servo | servo_1 | Gate actuation |
| Generic LED | led_1 | Status indicator |
| 7.4V Battery | battery_1 | Power source |
| Buck Converter | buck_1 | Step down 7.4V → 5V |

### Wiring

See `nexus.project.json` for complete connections.

**Key wiring notes:**

- HC-SR04 ECHO outputs 5V → needs voltage divider for ESP32 GPIO (3.3V tolerant)
- Servo powered from battery (5V supply), signal from ESP32 GPIO13 (PWM)
- LED requires current-limiting resistor (~330Ω)
- All grounds must be common

### Physical Layout

```
Front View (side):
  ┌─────────────────┐
  │   HC-SR04       │  (sensor detects approaching objects)
  └─────────────────┘
  ┌─────────────────┐
  │   SG90 Servo    │  (gate actuator, top layer)
  └─────────────────┘
  ┌─────────────────┐
  │  ESP32, Power   │  (electronics, middle layer)
  │  Battery        │  (power, bottom layer)
  └─────────────────┘
```

## Software (Pseudocode)

```cpp
const int TRIG_PIN = 5;
const int ECHO_PIN = 18;
const int SERVO_PIN = 13;
const int LED_PIN = 0;

void setup() {
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(SERVO_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  servo.attach(SERVO_PIN);
}

void loop() {
  int distance = measureDistance();
  
  if (distance < 30) {  // 30cm threshold
    servo.write(90);    // Open gate
    digitalWrite(LED_PIN, HIGH);
  } else {
    servo.write(0);     // Close gate
    digitalWrite(LED_PIN, LOW);
  }
  
  delay(100);
}
```

## Expected NexusSim Diagnostics

When you open this project in NexusSim, you should see:

### Warnings

- **[warning]** HC-SR04 ECHO outputs 5V but ESP32 GPIO 18 is 3.3V tolerant
  - Reason: Direct connection may damage GPIO
  - Fix: Add voltage divider or logic level shifter

- **[info]** LED requires current-limiting resistor
  - Suggested resistor: 330Ω for 3.3V, 20mA

### Notes

- Battery capacity adequate for all components
- Servo current supplied from battery (not GPIO)
- Thermal margins acceptable
- Center of gravity should be checked when assembled

## Simulation

When you run simulation, you can:

1. Adjust distance slider to simulate HC-SR04 input
2. Watch servo angle change (0-90 degrees)
3. Watch LED turn on/off based on distance threshold
4. View UART serial output (simulated)

## What This Example Proves

- **Hardware design:** Correct wiring, power, pin assignments
- **Validation:** NexusSim detects 5V output issue
- **Physical layout:** Component arrangement and zones
- **Simulation:** GPIO/PWM simulation with visual feedback
- **Developer productivity:** Project in minutes, not hours

## Future Enhancements

- Add button to manually toggle gate
- Add temperature sensor for thermal monitoring
- Add motor driver for higher-torque gate
- Add WiFi control via MQTT
- Add mechanical limit switches
- Add battery level monitoring

## Files

- `nexus.project.json` — Complete project definition
- `README.md` — This file

## Status

✓ Project structure valid
✓ Hardware defined
✓ Connections defined
✓ Physical layout defined
⏳ Simulation code (future)
⏳ Firmware code (future)
