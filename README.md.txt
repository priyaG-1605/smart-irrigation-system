# Smart Irrigation System Using ESP32

An IoT-based automated irrigation system that monitors soil moisture and controls water pumping based on predefined moisture thresholds. The system uses ESP32, a soil moisture sensor, a relay module and ThingSpeak cloud monitoring.

## 1. Project Overview

The Smart Irrigation System is designed to automate the watering process by continuously monitoring soil moisture levels.

The ESP32 reads sensor values, calculates soil moisture percentages and determines whether irrigation is required. A relay module controls the water pump, while ThingSpeak provides remote monitoring of sensor readings and pump status.

## 2. Objectives

- Monitor soil moisture in real time.
- Automate irrigation using an ESP32.
- Reduce unnecessary water usage through threshold-based control.
- Implement hysteresis to avoid frequent pump switching.
- Protect the pump using runtime and cooldown mechanisms.
- Monitor system data through a cloud platform.

## 3. Hardware Components

- ESP32 development board
- Soil moisture sensor
- Relay module
- Water pump
- Power supply
- Connecting wires
- Breadboard or suitable prototype connections

## 4. Software and Technologies

- Arduino IDE
- Embedded C/C++
- ESP32 Wi-Fi
- ThingSpeak IoT Cloud
- HTTPClient
- WiFiClientSecure

## 5. Pin Configuration

| Component | ESP32 Pin |
|---|---|
| Soil moisture sensor | GPIO 33 |
| Relay module | GPIO 26 |

## 6. Soil Moisture Calibration

The system uses the following calibration values:

| Parameter | ADC Value |
|---|---:|
| Dry soil | 4095 |
| Wet soil | 1500 |

The analog readings are converted into moisture percentages using the Arduino `map()` function and constrained between 0% and 100%.

## 7. Irrigation Control Mechanism

The system uses two moisture thresholds to implement hysteresis.

| Soil Moisture | Pump Behaviour |
|---|---|
| Below 30% | Pump ON |
| 30%–59% | Maintain previous pump state |
| 60% and above | Pump OFF |

This mechanism reduces frequent relay switching when moisture readings fluctuate.

## 8. Pump Safety Mechanism

The system includes two safety settings:

- Maximum continuous pump runtime: 5 minutes.
- Pump cooldown duration: 10 minutes.

When the maximum runtime is reached, the pump is switched OFF and a cooldown period is activated.

## 9. ThingSpeak Cloud Monitoring

Sensor information is transmitted to ThingSpeak every 20 seconds.

| ThingSpeak Field | Description |
|---|---|
| Field 1 | Soil Moisture Percentage |
| Field 2 | Raw Soil ADC Reading |
| Field 7 | Pump Status (0 = OFF, 1 = ON) |

This enables remote visualization of soil moisture trends and pump operation.

## 10. Project Images

Project photographs, hardware setup, circuit connections and ThingSpeak dashboard screenshots are available in the `images/` directory.

## 11. Repository Structure

```text
smart-irrigation-system/
│
├── src/
│   └── smart_irrigation.ino
│
├── images/
│
├── documentation/
│
├── README.md
└── .gitignore
```

## 12. How to Run

1. Install Arduino IDE.
2. Install ESP32 board support.
3. Connect the ESP32 to your computer.
4. Configure Wi-Fi and ThingSpeak credentials in a private configuration file.
5. Select the appropriate ESP32 board and COM port.
6. Upload the sketch.
7. Open Serial Monitor at 115200 baud.
8. Monitor the readings and pump status through ThingSpeak.

**Security:** Never upload Wi-Fi passwords or ThingSpeak Write API keys to a public repository.

## 13. Future Enhancements

- Weather-based irrigation control.
- Mobile application integration.
- Historical sensor data analysis.
- Improved sensor calibration.
- Remote irrigation monitoring and control.

## 14. Project Domain

Internet of Things (IoT) | Embedded Systems | Automation

**Project:** Smart Irrigation System Using ESP32