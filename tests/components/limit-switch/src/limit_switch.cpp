#include <Arduino.h>

/* Define limit switch pin */
#define LIMIT_SWITCH 27

void setup()
{   
    /* Initialize serial communication and the limit switch pin */
    Serial.begin(115200);
    pinMode(LIMIT_SWITCH, INPUT_PULLUP);
}

void loop()
{
    /* Read the limit switch state and print it to the serial monitor */
    Serial.println(digitalRead(LIMIT_SWITCH));
    delay(200);
}