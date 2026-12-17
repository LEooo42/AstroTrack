#include <Arduino.h>

/* Define LDR pin (must be an ADC1 pin, GPIO32-39, because ADC2 pins stop working while WiFi is on) */
#define LDR_PIN 34

void setup()
{
    /* Initialize serial communication */
    Serial.begin(115200);
}

void loop()
{
    /* Read the light level and print it to the serial monitor */
    int raw = analogRead(LDR_PIN);
    int millivolts = analogReadMilliVolts(LDR_PIN);
    Serial.printf("Raw: %4d / 4095 | Voltage: %4d mV\n", raw, millivolts);
    delay(200);
}
