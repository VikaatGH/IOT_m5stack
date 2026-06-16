# M5Stack MQTT Sensor Exchange Project

## Overview
This project implements the exchange of sensor data between two M5Stack devices using **WiFi** and the **MQTT protocol**. One M5Stack acts as a **sensor node**, while the other acts as a **gateway node**. The gateway node forwards the received data to **InfluxDB Cloud** for storage and analysis.

![scheme](src/scheme.png)

## Hardware
- 2 × M5Stack Fire (ESP32)
- CardKB Unit (keyboard input), connected via I2C
- Dual Button Unit, connected to port B

## Software & Technologies
- Platform: ESP32 (M5Stack Fire)
- Communication: WiFi, MQTT
- Database: InfluxDB Cloud
- Programming language: C++

### File Descriptions
- **`sensors.h`**  
  Contains class definitions for handling sensors:
  - Button class
  - Keyboard class

- **`comm.h`**  
  Declares the `Comm` class used for:
  - WiFi connection setup
  - MQTT client configuration and communication

- **`comm.cpp`**  
  Implements the methods of the `Comm` class, including:
  - WiFi connection handling
  - MQTT connect, reconnect, publish, and subscribe logic

- **`sensornode.cpp`**  
  Implements the functionality of the sensor node:
  - Reads input from buttons (pressed / not pressed) and keyboard (buffers containing last 10 chars)
  - Publishes sensor data to MQTT topics
  - Reads from the `gateway/control` topic to receive control messages
 Control messages from the gateway are of two types:
  - Keyboard input mode (`BOTH`, `ALPHA`, `DIGIT`)
  - MQTT data topic to which future data should be published

- **`gateway.cpp`**  
  Implements the functionality of the gateway node:
  - Receives data from the sensor node via MQTT data topics
  - Writes received data to InfluxDB Cloud
  - Maintains a list of predefined MQTT data topics
  - Reacts to button presses on the M5Stack device and defines current data topic
    - Button **A** selects the previous data topic
    - Button **C** selects the next data topic
  - Sends control messages to enforce the input mode and selected data topic

  The gateway implements a **Finite State Machine (FSM)** to manage keyboard input modes.
  State transitions are triggered by Dual Button Unit:

  **FSM States:**
  - **BOTH**  – accepts both alphabetic and numeric input
  - **ALPHA** – accepts alphabetic characters only
  - **DIGIT** – accepts numeric characters only

  **FSM Transitions:**
  - From **BOTH**:
    - Red button → **DIGIT**
    - Blue button → **ALPHA**
  - From **ALPHA**:
    - Red button → **BOTH**
  - From **DIGIT**:
    - Blue button → **BOTH**

### Test scenario
data topics[] ={"sensor/data1", "sensor/data2", "sensor/data3"}; (defined in gateway.cpp)

1.  sensornode -> gateway
  - STATE: BOTH<br>
    keyboard input : 'abcdf12345'<br>
    sensor node publishes 'abcdf12345' to sensor/data1<br>

2.  sensornode -> gateway
  - STATE: BOTH<br>
    buttons : red pressed<br>
    sensor node publishes 'Red pressed' to sensor/data1<br>

3.  gateway -> sensornode<br>
    gateway publishes 'digit' to gateway/control
  - STATE: DIGIT<br>

4. sensornode -> gateway
  - STATE: DIGIT<br>
    keyboard input : 'abcdfghijk'<br>
    sensor node doesn't publish it, because we'are in the STATE: DIGIT<br>

5.  sensornode -> gateway 
  - STATE: DIGIT<br>
    keyboard input : '1234567890'<br>
    sensor node publishes '1234567890' to sensor/data1<br>

6.  gateway -> sensornode<br>
    buttonC pressed<br>
    gateway publishes new data topic 'sensor/data2' to gateway/control<br>

7.  sensornode -> gateway
  - STATE: DIGIT<br>
    buttons : blue pressed<br>
    sensor node publishes 'Blue pressed' to sensor/data2<br>

8.  gateway -> sensornode<br>
    gateway publishes 'both' to gateway/control
  - STATE: BOTH<br>

9.  sensornode -> gateway
  - STATE: BOTH<br>
    buttons : blue pressed<br>
    sensor node publishes 'Blue pressed' to sensor/data2<br>

10. gateway -> sensornode<br>
    gateway publishes 'alpha' to gateway/control
  - STATE: ALPHA<br>

11. sensornode -> gateway
  - STATE: ALPHA<br>
    keyboard input : '1234567890'<br>
    sensor node doesn't publish it, because we'are in the STATE: ALPHA<br>

12. sensornode -> gateway 
  - STATE: ALPHA<br>
    keyboard input : 'abcdfghijk'<br>
    sensor node publishes 'abcdfghijk' to sensor/data2<br>

