# LVDT Displacement Probe – Thickness Measurement System

An Arduino-based embedded instrumentation project developed during an industrial internship at **Ventura Automation Services Inc., Chennai**. The system measures the thickness of materials such as fabric, foam and composite samples using an LVDT probe and provides real-time monitoring through a browser-based interface.

## 1. Project Overview

The system converts the mechanical displacement of an LVDT probe into calibrated thickness measurements. An Arduino microcontroller acquires the analogue sensor output, processes ADC readings and transmits measurement data to a PC through USB serial communication.

A browser-based monitoring interface displays live measurements, plots thickness trends and performs tolerance-based PASS/FAIL evaluation.

## 2. System Architecture

**Measurement Flow:**

LVDT Probe → Signal Conditioning → Arduino ADC → Embedded Processing → USB Serial Communication → Web Monitoring Interface

### Main Components

- LVDT displacement probe
- Arduino microcontroller with 10-bit ADC
- Analogue signal-conditioning circuit
- PC-based monitoring interface

## 3. Key Features

### Embedded Firmware
- Analogue sensor interfacing and ADC acquisition
- Zero referencing and EEPROM-based data persistence
- ADC oversampling and exponential moving average (EMA) filtering
- Polynomial-based thickness calibration
- Two-point ratio-based calibration
- Serial communication at 115200 baud

### Web-Based Monitoring
- Real-time thickness display in mm and µm
- Live measurement trend chart
- Calibration controls
- Configurable tolerance limits
- PASS/FAIL indication
- Production part counter
- Serial connection and monitoring panel

## 4. Calibration and Experimental Validation

The system uses polynomial-based and two-point calibration techniques to convert ADC displacement counts into physical thickness measurements.

Experimental validation included:

- Seven-point calibration using vernier-measured acrylic samples.
- Calibration across a 1.3 mm to 9.0 mm thickness range.
- Testing on rigid acrylic reference samples.
- Testing on soft automotive seat-cover materials consisting of fabric, foam and scrim.
- Investigation of sensor dead zones, ADC limitations and communication delays.

## 5. Technologies Used

- **Hardware:** Arduino, LVDT Probe, Analogue Signal Conditioning
- **Programming:** Embedded C/C++, Arduino IDE
- **Embedded Concepts:** ADC, EEPROM, Sensor Interfacing, Signal Processing, Serial Communication
- **Web Technologies:** HTML, JavaScript, Web Serial API
- **Calibration:** Polynomial Fitting, Two-Point Calibration

## 6. Repository Structure

| File | Description |
|---|---|
| `LVDTBasedThickness.ino` | Main Arduino firmware |
| `LVDT Tft code.txt` | TFT display implementation |
| `lvdt_gauge_v4.html` | Browser-based monitoring interface |
| `LVDT Based Thickness Measurement System.docx` | Internship technical report |

*Filenames may differ slightly from the uploaded versions in this repository.*

## 7. Running the Project

1. Open the Arduino firmware in Arduino IDE.
2. Connect the Arduino and configure the appropriate board and COM port.
3. Upload the firmware.
4. Open the HTML monitoring interface in a browser that supports the Web Serial API.
5. Connect to the Arduino's serial port.
6. Establish the zero reference and perform calibration using known-thickness samples.
7. Observe live readings and configure tolerance limits for measurement evaluation.

**Note:** The sensor requires appropriate analogue signal conditioning before connecting it to the Arduino ADC. Verify the circuit and sensor output range before powering the system.

## 8. Known Limitations

- Probe movement speed can influence measurement stability.
- The 10-bit ADC introduces quantisation limitations.
- Calibration accuracy depends on the quality of reference measurements.
- Soft materials may undergo compression during probe contact.

## 9. Future Improvements

- Higher-resolution ADC integration.
- Improved mechanical probe and contact-tip design.
- Two-way communication between the PC and Arduino.
- Enhanced measurement accuracy and repeatability.
- Complete integration with automated defect-marking and label-applicator systems.

## 10. Acknowledgement

Developed as a collaborative industrial internship project by:

- **Raghul J L**
- Pooja Shree S
- Keeruthi Rajan

Department of Electronics and Communication Engineering  
Chennai Institute of Technology

**Internship Organisation:** Ventura Automation Services Inc., Chennai  
**Project Period:** May – June 2026

---

*This repository documents the firmware, interface and technical development of an embedded thickness measurement system.*
