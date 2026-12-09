Programming 3 (243-CD3-HR) — Smart Authentication System

1. Student Information
Field	Details
Student Name	Mathew Paquette
Course & Semester	Programming 3 (243-CD3-HR) — Fall 2026
Board & Framework	ESP32-S3-DevKitC-1 (ESP-IDF in VS Code, C / FreeRTOS)
2. Project Overview
(Write 3–4 concise sentences describing what your system does: 4-digit keypad authentication, RGB LED indicators, shared I²C bus on GPIO 38/37 with MPU-6050 and 5 V LCD1602 using a 2N7000 MOSFET level shifter, and multi-file HAL firmware.)

In this project, I built a smart authentication system that prompts the user to enter a password. A blue LED indicates that the system is in idle mode. If the correct password is entered, a green LED turns on for 5 seconds, allowing the user to view the room's acceleration, gyroscope, and temperature data. If an incorrect password is entered, access is denied, and a red LED lights up for 2 seconds to indicate the failed authentication attempt. We use the 2N7000 MOSFET to power multiple devices that require different voltage levels. For example, the LCD screen operates at 5 V, while the MPU-6500 sensor requires only 3.3 V. By connecting both voltage levels through the 2N7000, it can act as a level shifter between the devices. This allows communication between components operating at different voltages, reducing the number of connections required.

3. Hardware Components & GPIO Pinout
Fill in the exact GPIO pins you used on your ESP32-S3-DevKitC-1:

Component	Pin / Signal	ESP32-S3 GPIO	Power / Notes
Shared I²C Bus	SDA (3.3 V side)	GPIO 38	Shared by MPU-6050 (0x68) & 2N7000 Level Shifter (SDA_3V3)
Shared I²C Bus	SCL (3.3 V side)	GPIO 37	Shared by MPU-6050 (0x68) & 2N7000 Level Shifter (SCL_3V3)
MPU-6050 (I²C)	VCC / GND	—	3.3 V / GND (Address: 0x68, AD0 → GND)
LCD1602 (I²C)	VCC / GND / SDA_5V / SCL_5V	via 2N7000	5 V / GND (Address: [0x27 or 0x3F])
2N7000 Level Shifter	2× 2N7000 + 4× 10 kΩ	GPIO 38 / 37	Gate → 3.3 V, Source → 3.3 V side, Drain → 5 V side
RGB LED	Red	GPIO 5	220–330 Ω resistor (Common Anode)
RGB LED	Green	GPIO 4	220–330 Ω resistor
RGB LED	Blue	GPIO 6	220–330 Ω resistor
4×4 Keypad	Row 1 – Row 4	GPIO 15,16,17,18	
4×4 Keypad	Col 1 – Col 4	GPIO 11,12,13,14
4. Firmware Architecture (Multi-File HAL)
Briefly list the .h and .c files inside your main/ folder and what each module handles:

main/main.c — Main application for PIN entry and MPU-6050 sensor readings
main/i2c_devices.c — I2C drivers for MPU-6050 sensor and LCD1602 display configuration
main/i2c_devices.h — I2C sensor and LCD1602 functions
main/io_hal.c — GPIO keypad and RGB LED configuration
main/io_hal.h — Keypad and RGB LED GPIO functions
main/CMakeLists.txt — Registers all .c source files for ESP-IDF compilation.
5. Circuit Photo
Upload a clear, well-lit photo of your wired breadboard (showing the ESP32-S3, 2N7000 level shifter, LCD1602, MPU-6050, RGB LED, and Keypad) into an images/ folder in your repo and update the filename below.
<img width="3023" height="4031" alt="Image (1)" src="https://github.com/user-attachments/assets/e1e69bec-df15-4ad4-9ca1-1f97e3fec7c5" />
Working Breadboard Circuit
6. Working Project Demo Video
Record a short 30–60 second working video showing:

Power-up prompt on the bright 5 V LCD (RGB Blue = Ready)
Incorrect PIN (Red LED + LCD "Access Denied!")
Correct PIN (Green LED + LCD "Access Granted!" + MPU-6050 Accel, Gyro, and Temp readings on LCD & Serial Monitor)
Clean reset back to "Enter Key Code:"
How to add your video: Either drag-and-drop a short .mp4 (≤ 10 MB) straight into the GitHub README.md editor, OR upload it to your Cégep OneDrive (set sharing to "People in Cégep Heritage College with the link can view") / Unlisted YouTube and paste the link below:

Demo Video Link: https: //youtube.com/shorts/1xDZ4A3woI0?si=UzB6Fmj6MJfUmO6E
7. How to Build & Flash
Open this project folder in VS Code with the ESP-IDF Extension.
Set target to esp32s3.
Run Build, Flash, and Monitor (idf.py build flash monitor).
8. Quick Test Summary & Reflection
Tests Passed:
<img width="685" height="613" alt="image" src="https://github.com/user-attachments/assets/f678cc04-fdaf-4ef4-ba42-d8c0d3cc922d" />
Biggest Challenge Solved: The biggest challenge I solved was getting the LCD screen to print and display text correctly. I had to figure out how to send strings to the LCD and make them appear properly on the screen.
Key Takeaway: Integrating a multi-file HAL taught me how modular code improves readability, debugging, and reuse by separating hardware-specific functions from the main application logic. Working with a shared I2C bus and MOSFET level shifting also showed me the importance of proper communication protocols and voltage compatibility when connecting 3.3 V and 5 V devices in the same embedded system.
