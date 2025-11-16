# Embedded Battery & Cycle Monitoring System

## Overview
This project involves the design and implementation of an **embedded system** for monitoring the **battery level** and **cycle time** of a portable device. It measures voltage via a voltage divider, calibrates it to display an accurate battery percentage, and manages a countdown timer for the device's operation cycle with real-time display.

## Features
- Accurate **battery monitoring** with voltage measurement and calibration.  
- **Cycle countdown timer** with real-time display.  
- **Alert buzzer** to notify when necessary.  
- **User-friendly button control** for starting or managing cycles.  
- Developed in two stages:  
  1. Prototype on Arduino Nano  
  2. Migration to a standalone **ATmega328P** with custom electronic schematics.  

## Technologies & Tools
- **Microcontroller**: ATmega328P / Arduino Nano (for prototype)  
- **Programming Languages**: C / C++  
- **Electronics Components**: Voltage divider, buzzer, push button, display module  
- **Development Tools**: Arduino IDE  
- **Other**: Calibration logic for battery percentage, real-time countdown display  

## Installation / Usage
1. Clone the repository:
   ```bash
   git clone https://github.com/yourusername/BatteryCycleMonitor.git

2. Open the project in Arduino IDE.
3. Connect the hardware according to the provided schematic.
4. Upload the code to the ATmega328P microcontroller.
5. Use the button to start/manage cycles and monitor battery level in real time.

## Author
Eya hjaij
- GitHub: [https://github.com/SCUFF02](https://github.com/SCUFF02)  
- Email: hjeya06@gmail.com