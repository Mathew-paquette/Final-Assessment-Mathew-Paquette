<img width="3023" height="4031" alt="Image (1)" src="https://github.com/user-attachments/assets/e1e69bec-df15-4ad4-9ca1-1f97e3fec7c5" />
<img width="3023" height="4031" alt="Image (1)" src="https://github.com/user-attachments/assets/5d115652-421f-455c-aff3-e566c5a5b305" />
<img width="3023" height="4031" alt="Image (1) (1)" src="https://github.com/user-attachments/assets/fb480dba-0c0d-4d18-b8aa-918f7e83ecdc" />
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

Working Breadboard Circuit
6. Working Project Demo Video
Record a short 30–60 second working video showing:

Power-up prompt on the bright 5 V LCD (RGB Blue = Ready)
Incorrect PIN (Red LED + LCD "Access Denied!")
Correct PIN (Green LED + LCD "Access Granted!" + MPU-6050 Accel, Gyro, and Temp readings on LCD & Serial Monitor)
Clean reset back to "Enter Key Code:"
How to add your video: Either drag-and-drop a short .mp4 (≤ 10 MB) straight into the GitHub README.md editor, OR upload it to your Cégep OneDrive (set sharing to "People in Cégep Heritage College with the link can view") / Unlisted YouTube and paste the link below:

Demo Video Link: [Paste video link here (set permission properly)]
7. How to Build & Flash
Open this project folder in VS Code with the ESP-IDF Extension.
Set target to esp32s3.
Run Build, Flash, and Monitor (idf.py build flash monitor).
8. Quick Test Summary & Reflection
Tests Passed:

TC-01 

2N7000 Level Shifter 
(Partial — Dec 9) 

Power ESP32 via USB (idle). Measure SDA & SCL on both sides with a multimeter. 

SDA_3V3 & SCL_3V3 ≈ 3.3 V. 
SDA_5V & SCL_5V ≈ 5.0 V. 

On the LCD1602 it is 4.72V 

On the MPU-6050 is 3.29V 

[x ] P 
[ ] F 

TC-02 

Shared I²C Bus 
(Partial — Dec 9) 

Initialize I²C on GPIO 38/37; read MPU-6050 WHO_AM_I & print test text on LCD1602. 

MPU-6050 responds (0x68); bright 5 V LCD displays clear text (0x27 or 0x3F). 

MPU-6050 responds (0x68); bright 5 V LCD displays clear text 0x27. 

[ x] P 
[ ] F 

TC-03 

Keypad & RGB Check 
(Partial — Dec 9) 

Press keys 0–9 and '*' on keypad; test RGB Red, Green, and Blue functions. 

Serial prints exact pressed keys; RGB clearly lights Red, Green, and Blue. 

Serial prints exact pressed keys; RGB clearly lights Red, Green, and Blue 

[ x] P 
[ ] F 

TC-04 

Power-Up & Idle 
(Partial — Dec 9) 

Reset/power on ESP32-S3 and do not press any keys. 

RGB = BLUE (Ready); LCD shows "Enter Key Code:"; Serial prints "System running...". 

RGB = BLUE (Ready); LCD shows "Enter Key Code:"; Serial prints "System starting...". 

 

[ x] P 
[ ] F 

TC-05 

Correct 4-Digit PIN 
(Final — Dec 14) 

Enter your correct 4-digit PIN on the keypad. 

RGB = GREEN (5 s); LCD shows "Access Granted!" then Accel (3 s), Gyro (3 s), Temp (3 s); Serial prints matching values; returns to Idle. 

RGB = GREEN (5 s); LCD shows "Access Granted!" then Accel (3 s), Gyro (3 s), Temp (3 s); Serial prints matching values; returns to Idle. 

[x ] P 
[ ] F 

TC-06 

Incorrect 4-Digit PIN 
(Final — Dec 14) 

Enter an incorrect 4-digit PIN on the keypad. 

RGB = RED (2 s); LCD shows "Access Denied!"; Serial prints "Access Denied"; buffer clears & returns to Idle (Blue). 

RGB = RED (2 s); LCD shows "Access Denied!"; Serial prints "Access Denied"; buffer clears & returns to Idle (Blue). 

[ x] P 
[ ] F 

TC-07 

Clear Key ('*') & 
No-Input Idle 
(Final — Dec 14) 

Enter 2 digits, press '*', then wait 10 seconds with no input. 

LCD shows "Cleared!" (1 s) then resets to "Enter Key Code:"; RGB stays BLUE; Serial prints "System running..." with no false triggers. 

LCD shows "Cleared!" (1 s) then resets to "Enter Key Code:"; RGB stays BLUE; Serial prints "System running..." with no false triggers. 

[x ] P 
[ ] F 

TC-08 

HAL Build & 
Repeatability 
(Final — Dec 14) 

Clean-build multi-file project; run Wrong PIN → Clear ('*') → Correct PIN back-to-back. 

Compiles cleanly from .h/.c/main.c; every cycle resets cleanly with no freeze or stuck LED/LCD. 

Compiles cleanly from .h/.c/main.c; every cycle resets cleanly with no freeze or stuck LED/LCD. 

[x ] P 
[ ] F 

Biggest Challenge Solved: [1–2 sentences on one real hardware or software bug you fixed]
Key Takeaway: [1–2 sentences on what you learned from integrating multi-file HAL, shared I2C, and MOSFET level shifting]
