# 🤖 INTELLIGENT SURVEILLANCE ROVER

### Autonomous Navigation • Thermal Human Detection • Air Quality Monitoring • IoT Data Logging

<p align="center">

  <img src="https://img.shields.io/badge/Platform-ESP32-blue?style=for-the-badge&logo=espressif" />
  <img src="https://img.shields.io/badge/Controller-Arduino%20Nano-orange?style=for-the-badge&logo=arduino" />
  <img src="https://img.shields.io/badge/Thermal-AMG8833-red?style=for-the-badge" />
  <img src="https://img.shields.io/badge/Environment-BME688-green?style=for-the-badge" />
  <img src="https://img.shields.io/badge/IoT-ThingSpeak-purple?style=for-the-badge" />
  <img src="https://img.shields.io/badge/Data-CSV-yellow?style=for-the-badge" />

</p>

---

## 📌 Project Overview

The **Intelligent Surveillance Rover** is an autonomous six-wheel robotic platform designed to monitor hazardous or inaccessible environments while simultaneously providing thermal, environmental, and air-quality information.

The system uses a **dual-microcontroller architecture**:

- 🟠 **Arduino Nano** → Autonomous navigation and obstacle avoidance
- 🔵 **ESP32** → Thermal sensing, environmental monitoring, data processing, display, Wi-Fi and cloud communication

The rover combines an **AMG8833 infrared thermal camera**, **BME688 environmental sensor**, **ST7735 TFT display**, **HC-SR04 ultrasonic sensor**, **SG90 servo**, **six DC geared motors**, and **two L298N motor drivers** into a single mobile monitoring platform.

The AMG8833 captures an **8×8 thermal matrix**, which is processed using **bilinear interpolation** to generate a smoother **32×32 thermal heat map** for visualization. Human presence is estimated using thermal blob-size analysis, maximum temperature and adaptive thresholding.

At the same time, the BME688 measures:

- Temperature
- Humidity
- Atmospheric pressure
- Gas resistance

The processed data is displayed locally on the TFT screen, served through a Wi-Fi web dashboard, uploaded periodically to **ThingSpeak**, and recorded locally using a **Python-based CSV data logger**.

---

# 🎯 Main Objectives

The project was developed with the following objectives:

- 🤖 Develop an autonomous six-wheel surveillance rover.
- 🚧 Detect and avoid obstacles automatically.
- 🌡️ Detect human thermal signatures.
- 🔥 Identify hot objects separately from possible humans.
- 📊 Convert raw 8×8 thermal data into a 32×32 interpolated heat map.
- 🧠 Perform blob-size-based human classification.
- 🌡️ Monitor environmental temperature.
- 💧 Monitor humidity.
- 🌬️ Monitor atmospheric pressure.
- 🫁 Monitor gas resistance for air-quality indication.
- 📺 Provide real-time local monitoring using a TFT display.
- 🌐 Provide a browser-based monitoring dashboard.
- ☁️ Upload monitoring data to ThingSpeak.
- 💾 Store monitoring sessions in CSV format.
- 📈 Enable long-term experimental analysis and documentation.

---

# 🏗️ System Architecture

```text
                         INTELLIGENT
                       SURVEILLANCE ROVER
                              │
                ┌─────────────┴─────────────┐
                │                           │
                ▼                           ▼
        ┌───────────────┐           ┌───────────────┐
        │ Arduino Nano  │           │     ESP32      │
        │ Navigation    │           │ Sensing + IoT  │
        └───────┬───────┘           └───────┬───────┘
                │                           │
       ┌────────┼─────────┐       ┌─────────┼──────────┐
       │        │         │       │         │          │
       ▼        ▼         ▼       ▼         ▼          ▼
    HC-SR04   SG90      L298N   AMG8833   BME688     ST7735
    Ultrasonic Servo    Drivers Thermal   Env.       TFT
                       │        Camera    Sensor     Display
                       │
                       ▼
                 6 DC Motors


                         ESP32
                           │
            ┌──────────────┼───────────────┐
            │              │               │
            ▼              ▼               ▼
       Web Dashboard   ThingSpeak      CSV Logger
            │              │               │
            ▼              ▼               ▼
       Live Display     Cloud Data     Local Dataset
