FreeRTOS Light Tracking System

A real time embedded system built with a STM32 nucleo board that takes values from phototransistors and compares the amount of light that two phototransistors are receiving, with a servo pointing at the one getting more light. A potentimeter was used to change the sensitivity of the values so that the values stay at a certain threshold. Live data of the values were displayed on the OLED screen and streamed with bluetooth.

https://drive.google.com/file/d/1h16MuIaKA1B7D8eFU1ec05G5_h9l3cxx/view?usp=sharing

Hardware:
STM32F446RE Nucleo Board
SSD1306 Oled display (I2C)
2 phototransistors (ADC)
Servo motor (PWM)
Potentiometer (ADC)
HC05 Bluetooth module (UART)

Development Environment:
PlatformIO and VScode
Arduino framework for STM32
STM32duino FreeRTOS library
Adafruit SSD1306/GFX libraries
