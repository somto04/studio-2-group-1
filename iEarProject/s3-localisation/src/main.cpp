#include <Arduino.h>
#include <WiFi.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "ZoneClassifier.h"

// display settings
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C

Adafruit_SSD1306 display(
    SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Convert a Wi-Fi access point's MAC address to text
const char *macToString(uint8_t mac[6])
{
    static char s[20];

    sprintf(s, "%02X:%02X:%02X:%02X:%02X:%02X",
            mac[0], mac[1], mac[2],
            mac[3], mac[4], mac[5]);

    return s;
}

// convert encryption type into readable text
const char *encToString(uint8_t enc)
{
    switch (enc)
    {
    case ENC_TYPE_NONE:
        return "NONE";
    case ENC_TYPE_TKIP:
        return "WPA";
    case ENC_TYPE_CCMP:
        return "WPA2";
    case ENC_TYPE_AUTO:
        return "AUTO";
    default:
        return "UNKN";
    }
}

void setup()
{
    Serial.begin(115200);
    delay(2000);

    /*
    // test the zone classifier with example readings
    RSSIFingerprint testReading = {-63, -50, -70};

    int testZone = classifyZone(testReading);

    Serial.print("Test zone: ");
    Serial.println(testZone);
    */

    Wire.begin();

    if (!display.begin(
            SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS))
    {
        Serial.println("OLED initialisation failed");
        while (true)
        {
            delay(1000);
        }
    }

    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setTextWrap(false);
    display.setCursor(0, 0);
    display.println("S.3 Localisation");
    display.println("WiFi RSSI Scanner");
    display.display();

    WiFi.mode(WIFI_STA);

    Serial.println("S.3 WIFI RSSI Scanner started");
    delay(1000);
}

void loop()
{
    // test the zone classifier with example readings
    RSSIFingerprint testReading = {-63, -50, -70};

    int testZone = classifyZone(testReading);

    Serial.print("Test zone: ");
    Serial.println(testZone);
    delay(1000);

    Serial.printf("Beginning scan at %lu\n", millis());

    int cnt = WiFi.scanNetworks();

    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("S.3 WiFi Scanner");
    display.println("-----------------");

    if (cnt < 0)
    {
        Serial.println("WiFi scan failed");
        display.println("Scan failed");
    }

    else if (cnt == 0)
    {
        Serial.println("No networks found");
        display.println("No networks found");
    }
    else
    {
        Serial.printf("Found %d networks\n\n", cnt);

        Serial.printf("%32s %5s %17s %2s %4s\n",
                      "SSID", "ENC", "BSSID", "CH", "RSSI");
        display.print("Networks: ");
        display.println(cnt);
        display.println();

        for (int i = 0; i < cnt; i++)
        {
            uint8_t bssid[6];
            WiFi.BSSID(i, bssid);

            Serial.printf("%32s %5s %17s %2d %4ld\n",
                          WiFi.SSID(i),
                          encToString(WiFi.encryptionType(i)),
                          macToString(bssid),
                          WiFi.channel(i),
                          (long)WiFi.RSSI(i));

            // show a small sample of access points on the OlED
            if (i < 3)
            {
                String networkName = WiFi.SSID(i);

                if (networkName.length() > 12)
                {
                    networkName = networkName.substring(0, 12);
                }

                display.print(networkName + " " + String(WiFi.RSSI(i)) + "\n");
            }
        }
    }

    display.display();

    Serial.println("\n--- Sleeping ---\n");

    WiFi.scanDelete();
    delay(500);
}
