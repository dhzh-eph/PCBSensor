# PCBSensor

## MAX30102
The MAX30102 is an integrated pulse oximetry (checks for oxygen levels) and heart rate monitor, often used in wearable electronics and fitness trackers. The sensor works through shining infrared LED and red LED into the skin, and a photodetector measures the amount of light reflected. This works because blood flow changes with every heartbeat, and in this case would absorb different amounts of light depending on oxygen, and the sensor can hence calculate heart rate and blood oxygen levels.

## SSD1306
The SSD1306 is a OLED display, mainly used to display information to the user when communicating with the interface. It communicates using the I2C protocol, which means only 4 connections are needed, generally as GND, VCC or VDD, SCL, and SDA. The one being used is 128x64.

## What is GND, VCC, SCL and SDA?
GND is the reference point for the vast majority of circuits and electronic designs, often as 0V. This is generally to keep circuits consistent and prevent uneven voltage points throughout circuit designs. VCC is generally the voltage potential of a source, often a battery of sorts. SCL is serial clock line, which mainly works as a clock or pulse in sending signals. Lastly, SDA is serial data access, which carries data bits.

## What is I2C?
I2C also known as Inter-Integrated Circuit, is a communication protocol used for microcontrollers to sensors, displays and other peripheral devices.
In particular, I2C uses just two wires for data transfer between devices. These two wires are SDA and SCL, SDA transmits data back and forth and SCL is the clock signal from the master device to synchronize data transmission.

Devices are also often designed as Master-Slave architecture, the Master often as a microcontroller like an ESP32 or an Arduino in this case. The slave is the peripheral devices, like temperature sensors or OLED displays that listen for their address and act accordingly. Slave devices each have unique addressing, so one master can control multiple peripheral devices. Data is also sent one bit after another, synchronized accordingly to the clock pulses by the master.

https://docs.arduino.cc/learn/communication/wire/ <-- reference for I2C with Arduino
https://www.youtube.com/watch?v=CAvawEcxoPU <-- video that explains I2C

<img width="3840" height="2160" alt="image" src="https://github.com/user-attachments/assets/80423a2c-23f5-4528-898b-a0c1c4301c4e" /> general reference for order of data or commands sent. Here, it can be seen that the 7-bit address is sent first, with 1 marking the part in which reading/writing is to occur, 0 as to acknowledge the command, and the following is data sent along with each acknowledge. </br>

<img width="1784" height="412" alt="image" src="https://github.com/user-attachments/assets/ca7d9fcb-4a0b-4301-a772-7b481a21cb87" /> <-- interior with bytes would look like this


## PCB Design
Here is the image of the PCB on KiCad. 
<img width="850" height="550" alt="image" src="https://github.com/user-attachments/assets/a9421447-65b7-452d-8884-12a277ccc24a" />

Here as such, is the wiring of the PCB. It is quite straightforward, mainly having the Arduino Nano power the other two embedded devices, and connected to their four core terminals. <br/>
<img width="600" height="400" alt="image" src="https://github.com/user-attachments/assets/649e0f7c-1678-4fcc-9877-82ba442761fb" /> 

Using this as reference for Arduino Code https://lastminuteengineers.com/arduino-nano-pinout/ we can then code for communication to the other two embedded systems. One thing to note is that the Arduino Nano being used here only works with ATega328P (Old Bootloader). This depends on whether the Arduino Nano's being used are older and cheaper or newer.

One thing to note is that a data transfer USB cable is required. Regular DC USB's for charging phones and such do not work for arduino nano.

sources <br/>
https://www.youtube.com/@HTMWorkshop <-- PCB design <br/>
https://www.youtube.com/watch?v=V5UvNVQsUsY <-- explanation for MAX30102 <br/>
https://www.youtube.com/watch?v=8AvvRYcrOrE <-- explanation for SSD1306 <br/>

good to know
https://www.youtube.com/watch?v=ICXznCN3NOI <-- sources for I2C and SPI <br/>
