#include <Arduino.h>

/* Define GPS pins */
#define GPS_RX 16
#define GPS_BAUD 9600

/* Set up GPS data */
HardwareSerial GPS(2);

void setup() 
{
    /* Initialize serial communication */
    Serial.begin(115200);
    GPS.begin(GPS_BAUD, SERIAL_8N1, GPS_RX, -1);
    Serial.println("GPS test started!");
}

void loop()
{   
    /* Read available GPS data and write it to the serial monitor */
    while (GPS.available()) 
    {
        Serial.write(GPS.read());
    }
}