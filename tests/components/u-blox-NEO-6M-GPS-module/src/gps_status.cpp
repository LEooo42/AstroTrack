#include <Arduino.h>
#include <TinyGPSPlus.h>

/* Define GPS pins */
#define GPS_RX 16
#define GPS_BAUD 9600

/* Set up GPS data */
HardwareSerial gpsSerial(2);
TinyGPSPlus gps;
TinyGPSCustom satsInView(gps, "GPGSV", 3);
TinyGPSCustom gpsText(gps, "GPTXT", 4);
unsigned long gpsStartups = 0;
unsigned long lastStartupMs = 0;
unsigned long lastPrint = 0;

void setup()
{
    /* Initialize serial communication */
    Serial.begin(115200);
    gpsSerial.begin(GPS_BAUD, SERIAL_8N1, GPS_RX, -1);
    Serial.println("\n===== NEO-6M GPS TEST =====");
    Serial.println("Waiting for GPS data...");
}

void loop()
{   
    /* Read GPS data */
    while (gpsSerial.available())
    {
        /* If new GPS data is available */
        if (gps.encode(gpsSerial.read()) && gpsText.isUpdated() && strncmp(gpsText.value(), "u-blox ag", 9) == 0)
        {
            /* Increment startup counter and update last startup time */
            gpsStartups++;
            lastStartupMs = millis();
        }
    }

    /* Print GPS status every 2 seconds */
    if (millis() - lastPrint >= 2000)
    {
        /* Update last print time */
        lastPrint = millis(); 

        /* Print GPS status */
        Serial.println("\n==========================");
        if (gps.charsProcessed() == 0)
        {
            Serial.println("ERROR: No GPS data received!");
            Serial.println("Check wiring and power.");
            return;
        }
        Serial.println("UART: OK");
        Serial.printf("Bytes received: %lu\n", (unsigned long)gps.charsProcessed());
        Serial.printf("Satellites in view: %s\n", satsInView.isValid() ? satsInView.value() : "-");
        Serial.printf("Satellites used: %lu\n", (unsigned long)gps.satellites.value());
        Serial.printf("Checksum errors: %lu\n", (unsigned long)gps.failedChecksum());

        /* Print GPS startup information */
        if (gpsStartups == 0)
        {
            Serial.println("GPS startups: 0");
        }
        else
        {
            Serial.printf("GPS startups: %lu (last %lu s ago)\n", gpsStartups, (millis() - lastStartupMs) / 1000);
        }

        /* Print GPS fix information */
        if (gps.location.isValid() && gps.location.age() < 3000)
        {
            Serial.println("GPS FIX: OK");
            Serial.printf("Latitude:  %.6f\n", gps.location.lat());
            Serial.printf("Longitude: %.6f\n", gps.location.lng());

            /* Print altitude information */
            if (gps.altitude.isValid())
            {
                Serial.printf("Altitude:  %.2f m\n", gps.altitude.meters());
            }

            /* Print speed information */
            if (gps.speed.isValid())
            {
                Serial.printf("Speed: %.2f km/h\n", gps.speed.kmph());
            }

            /* Print HDOP information */
            if (gps.hdop.isValid())
            {
                Serial.printf("HDOP: %.2f\n", gps.hdop.hdop());
            }
        }
        else
        {
            Serial.println("GPS FIX: NOT ACQUIRED");
            Serial.println("Searching for satellites...");
        }

        /* Print date and time information */
        if (gps.date.isValid() && gps.date.value() != 0)
        {
            Serial.printf("Date: %02d/%02d/%04d\n", gps.date.day(), gps.date.month(), gps.date.year());
        }

        /* Print UTC time information */
        if (gps.time.isValid() && gps.date.value() != 0)
        {
            Serial.printf("UTC: %02d:%02d:%02d\n", gps.time.hour(), gps.time.minute(), gps.time.second());
        }
        Serial.println("==========================");
    }
}