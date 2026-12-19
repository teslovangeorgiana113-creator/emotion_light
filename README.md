# Emotion Light

An interactive Arduino project that expresses user-selected emotions through light, sound, and movement.

<p align="center">
  <img src="docs/cover.webp"
       alt="Emotion Light project cover illustration"
       width="380">
</p>

Developed individually for the Electrical Measurements and Sensors course at the Technical University of Cluj-Napoca.

## Project Idea

Emotion Light explores how a physical interface can help users express an emotion through a combination of visual, audio, and mechanical feedback.

Using a joystick, the user selects one of five emotions: happiness, sadness, anger, calm, or anxiety. The system responds with an LED expression, a short melody, servo movement, and RGB lighting effects.

Temperature, humidity, and ambient-light readings influence selected visual effects. An OLED screen provides guidance, supportive messages, and environmental readings.

Emotions are selected by the user; the device does not automatically detect them.

## Features

- Joystick navigation on an 8 × 8 LED matrix.
- Five selectable emotions with distinct visual and audio responses.
- Emotion-specific servo movement.
- Animated effects on a 64-pixel RGB matrix.
- Temperature and humidity sensing with a DHT11.
- Ambient-light sensing with an LDR.
- OLED guidance, messages, and sensor readings.
- Serial output for observing environmental values.

## Hardware

| Component | Purpose |
| --- | --- |
| Arduino Uno | Main controller |
| MAX7219-controlled 8 × 8 LED matrix | Emotion selection and facial expressions |
| 8 × 8 NeoPixel RGB matrix | Animated lighting effects |
| SSD1306 OLED, 128 × 32 | Instructions, messages, and readings |
| Analog joystick with push button | Navigation and selection |
| DHT11 | Temperature and humidity sensing |
| LDR photoresistor | Ambient-light sensing |
| SG90 servo motor | Mechanical feedback |
| Passive buzzer | Emotion-specific melodies |
| Potentiometer | Hardware adjustment of buzzer volume |
| Breadboard, resistors, and jumper wires | Circuit assembly |

## Pin Connections

| Component signal | Arduino Uno pin |
| --- | --- |
| MAX7219 DIN | D13 |
| MAX7219 CLK | D11 |
| MAX7219 CS | D12 |
| Joystick X | A1 |
| Joystick Y | A2 |
| Joystick button | D2 |
| NeoPixel data input | D6 |
| DHT11 data | D4 |
| LDR voltage-divider output | A0 |
| Servo signal | D3 |
| Buzzer signal | D9 |
| OLED SDA | A4 |
| OLED SCL | A5 |

The OLED address is configured as `0x3C`.

The joystick button uses `INPUT_PULLUP`. All connected modules must share a common ground.

Use a suitably rated power supply for the RGB matrix and servo. Their combined current requirements should be checked before powering the complete assembly.

## Interaction

1. Power on the device and wait for the welcome screen.
2. Move the joystick to navigate the cursor on the LED matrix.
3. Position the cursor on an emotion marker.
4. Press the joystick button to confirm.
5. Observe the corresponding expression, sound, movement, and lighting effects.
6. Press the joystick button again to return to emotion selection.

The five selection markers are defined in the sketch as follows:

| Emotion | Cursor coordinates `(X, Y)` |
| --- | --- |
| Happiness | `(3, 0)` |
| Sadness | `(3, 7)` |
| Anger | `(7, 3)` |
| Calm | `(0, 3)` |
| Anxiety | `(3, 3)` |

Their physical orientation depends on how the LED matrix is mounted.

## Software Design

The sketch separates navigation, display updates, sensor acquisition, sound, servo control, and RGB effects into dedicated functions.

Selection and servo-state flags control the interaction sequence. Elapsed-time checks using `millis()` manage cursor movement, scheduled display updates, and servo stepping.

The implementation also uses blocking `delay()` calls in melodies, lighting effects, and some transitions. It therefore combines timed updates with sequential effects rather than providing fully non-blocking execution.

Environmental inputs modify selected animation parameters, including brightness, speed, pulse count, and flicker behaviour.

## Libraries

Install the following libraries through the Arduino IDE Library Manager:

- **Adafruit NeoPixel**
- **LedControl**
- **DHT sensor library by Adafruit**
- **Adafruit GFX Library**
- **Adafruit SSD1306**
- **Servo**

Install any dependencies requested by the library installer.

`Wire` is supplied with the Arduino board platform. The local `pitches.h` file contains the note-frequency definitions and must remain beside the sketch.

## Getting Started

1. Clone or download this repository.
2. Open `Emotion_Light/Emotion_Light.ino` in Arduino IDE.
3. Confirm that `pitches.h` is in the same folder.
4. Install the required libraries.
5. Select the Arduino Uno board and the correct serial port.
6. Assemble and check the circuit using the project documentation.
7. Click **Verify**, then **Upload**.
8. Optionally open Serial Monitor at **9600 baud** to inspect diagnostic output.

## Documentation

[Read the project documentation — Romanian](docs/Emotion_Light.pdf)

The documentation describes the concept, components, circuit, implementation challenges, and possible extensions.

## Current Limitations

- Blocking effects can delay input handling and sensor updates.
- The small OLED screen alternates information instead of displaying everything simultaneously.
- Sensor thresholds and light-response mappings may need adjustment for different environments.
- This is an educational interaction prototype; therapeutic applications are possible future directions, not validated outcomes.

## Author and Learning Resources

Developed by **Alexandra-Georgiana Teslovan**.

The project involved learning Arduino programming, integrating sensors and actuators, assembling the circuit, and soldering component connections.

Learning resources included Arduino and Adafruit documentation, Elegoo starter-kit materials, and Arduino tutorials from freeCodeCamp and Rachel De Barros. Further references are included in the project documentation.
