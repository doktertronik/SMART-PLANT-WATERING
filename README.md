# SMART-PLANT-WATERING  
Arduino Nano-based automatic plant watering system  
A timer program based on the Arduino Nano and an RTC module, designed for automated plant watering at scheduled times—specifically in the morning, midday, and evening. The watering times are fully adjustable, and the system supports two languages.

DIAGRAM SKEMATIK :    

<img width="670" height="464" alt="SKEMATIK" src="https://github.com/user-attachments/assets/cf169559-a3ef-4744-b5b4-20bc7c16c4bc" />  

PIN CONNECTION SCHEME:  
---------------------------------------------------------------  
| Arduino Nano | Module | Description |  
| :--- | :---: | ---: | 
| A4 (SDA) | OLED SDA & RTC SDA | I2C Data (parallel)  
| A5 (SCL) | OLED SCL & RTC SCL	| I2C Clock (parallel)  
| 3.3V	| OLED VCC, RTC VCC | 3.3V Power  
| 5V/VIN  | Relay VCC  | Depends on module (5V)  
| GND	 | OLED GND, RTC GND	| Ground  
| D2	| MENU Button	| INPUT_PULLUP  
| D3 | UP Button	| INPUT_PULLUP  
| D4	| DOWN Button	| INPUT_PULLUP  
| D5	| Relay Module IN | Active LOW  
| GND | Relay GND	 | Ground  
---------------------------------------------------------------  




Complete Settings Menu:
-------------------------------------------
| No	| Menu	| Value |
| :--- | :---: | ---: | 
| 1	|Set RTC Hour | 00-23 |
| 2	|Set RTC Minute	| 00-59 |
| 3	|MORNING (Hour)	| 00-23 |
| 4	|MORNING (Minute) | 00-59 |
| 5	|AFTERNOON (Hour) | 00-23 |
| 6	|AFTERNOON (Minute) | 00-59 |
| 7	|EVENING (Hour)	| 00-23 |
| 8	|EVENING (Minute) | 00-59 |
| 9	|Watering Duration | 5-240 seconds |
| 10 |Display Off Time  | 1-60 minutes |
-------------------------------------------

HOW IT WORKS (BRIEF OVERVIEW):

At Boot — The Arduino displays the "AUTOMATIC PLANT WATERING" logo for 2.5 seconds → enters the dashboard → the relay turns ON automatically for 10 seconds (priming) → the relay turns OFF.

Dashboard — Displays the real-time clock (RTC), 3 schedules (MORNING/AFTERNOON/EVENING), and the pump status.

Automatic Watering — When the RTC time matches a set schedule, the pump turns on for a specified duration, then shuts off automatically.

Manual Watering — Press the UP button on the dashboard to turn the pump on; press it again to turn it off.

Settings Menu — Press MENU to access the settings:

Set RTC Hour → Set RTC Minute → MORNING Hour → MORNING Minute → AFTERNOON Hour → AFTERNOON Minute → EVENING Hour → EVENING Minute → Watering Duration → Display Off → Save & Exit

Auto Screen Off — The screen turns off automatically after a period of inactivity (default: 2 minutes). Press any button to wake it up.


✔️ Fully Offline — No internet/WiFi required; ideal for areas without network coverage.

✔️ High Precision — Uses the DS3231 RTC, accurate to within ±2 minutes per year.

✔️ User-Friendly — Intuitive OLED interface with 3 navigation buttons.

✔️ Power-Efficient — Auto screen-off feature extends the lifespan of the OLED display.

✔️ Persistent Settings — Configuration is stored permanently in the EEPROM.

✔️ Flexible — 3 schedules and watering durations can be adjusted at any time.

✔️ Affordable — Components are inexpensive and easy to source.

✔️ Open Source — The code can be further developed or customized.  
  
IMAGE :  
  
<img width="4160" height="3120" alt="1" src="https://github.com/user-attachments/assets/b335435c-0124-401b-9cb0-a8836a92106a" />  
  
<img width="4160" height="3120" alt="2" src="https://github.com/user-attachments/assets/e8b87e9e-9cbe-414e-9ac5-a3c10720db06" />  
 
<img width="4160" height="3120" alt="3" src="https://github.com/user-attachments/assets/89445487-f6fa-486f-94cb-af9b913dde12" />  

<img width="4160" height="3120" alt="4" src="https://github.com/user-attachments/assets/ae1c8880-e14d-4fad-875d-61fd23920702" />  

<img width="4160" height="3120" alt="5" src="https://github.com/user-attachments/assets/6ff1f5a2-9492-46d1-a514-7e3aaab06005" />  

<img width="4160" height="3120" alt="6" src="https://github.com/user-attachments/assets/114772af-af51-4603-ac2c-b2103f7409c2" />  

https://github.com/user-attachments/assets/43d0d7f5-006c-4cad-88dd-1aaf292d5614  
  

gunaka arduino ide untuk upload file .ino  
gunakan AVRdude,XLoader,atau yang lain untuk upload file .hex  


