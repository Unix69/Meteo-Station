# 🏗️ Hardware Architecture

The system utilizes an ATmega328P microcontroller with the following peripheral configuration:

| Component | Arduino Pin | Description |
| :--- | :--- | :--- |
| **7-Segment Display** | D2-D13 | Multiplexed output (A-G, DP, D1-D4) |
| **DHT11 Sensor** | A1 | Digital protocol (with 10kΩ pull-up) |
| **Mode Button** | A0 | Input with internal pull-up |

> **Note:** The DHT11 is emulated via a DHT22 component on the Wokwi simulation platform.
