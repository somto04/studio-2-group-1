#include <Arduino.h>
#include <WiFi.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "ZoneClassifier.h"
#include <HTTPClient.h>

// server wifi connection
const char *serverSSID = "Team_1";
const char *serverPassword = "123456789";

// Location API on the server pico
const char *locationURL = "http://192.168.4.169/location";

bool connectToServer()
{
    if (WiFi.status() == WL_CONNECTED)
    {
        return true;
    }

    Serial.println("Connecting to Team 1...");

    WiFi.begin(serverPassword, serverSSID);

    unsigned long startTime = millis();

    while (WiFi.status() != WL_CONNECTED && millis() - startTime < 10000)
    {
        delay(250);
    }

    if (WiFi.status() == WL_CONNECTED)
    {
        Serial.println("Connected to server WiFi");
        Serial.print("Mobile Pico IP: ");
        Serial.print(WiFi.localIP());
        return true;
    }

    Serial.println("Failed to connect to server WiFi");
    return false;
}

bool sendZoneToServer(int zone)
{
    if (zone < 0 || zone > 3)
    {
        Serial.println("Invalid zone - not sent");
        return false;
    }

    if (!connectToServer())
    {
        return false;
    }

    HTTPClient http;

    http.begin(locationURL);
    http.addHeader(
        "Content-Type",
        "application/x-www-form-urlencoded");

    String postData = "zone=" + String(zone);

    int responseCode = http.POST(postData);

    Serial.printf(
        "Location POST response: %d\n", responseCode);

    bool success = responseCode == 200;

    if (!success)
    {
        Serial.println("Location update failed");
    }

    http.end();
    return success;
}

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

// BSSIDs of the six lab access points
const char *targetBSSIDs[NUM_ACCESS_POINTS] = {
    "", // SATB074_1
    "", // SATB074_2
    "", // SATB074_3
    "", // SATB074_4
    "", // SATB074_5
    ""  // SATB074_6
};

// convert encryption type into text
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

bool collectFingerprint(RSSIFingerprint &fingerprint, int networkCount)
{
    bool found[NUM_ACCESS_POINTS] = {false};

    // default value for access points not detected
    for (int i = 0; i < NUM_ACCESS_POINTS; i++)
    {
        fingerprint.rssi[i] = -100;
    }

    // examine every detected network
    for (int i = 0; i < networkCount; i++)
    {
        uint8_t bssid[6];
        WiFi.BSSID(i, bssid);

        String scannedBSSID = macToString(bssid);

        for (int j = 0; j < NUM_ACCESS_POINTS; j++)
        {
            if (targetBSSIDs[j][0] != '\0' &&
                scannedBSSID.equalsIgnoreCase(targetBSSIDs[j]))
            {

                fingerprint.rssi[j] = WiFi.RSSI(i);
                found[j] = true;
                break;
            }
        }
    }

    // check whether all six access points were detected
    for (int i = 0; i < NUM_ACCESS_POINTS; i++)
    {
        if (!found[i])
        {
            return false;
        }
    }

    return true;
}

void testZoneClassifier()
{
    // test the zone classifier with example readings
    RSSIFingerprint testReadings[3] = {
        {{-45, -70, -85, -80, -65, -75}},
        {{-65, -48, -68, -65, -50, -70}},
        {{-82, -67, -43, -55, -75, -48}}};

    for (int i = 0; i < 3; i++)
    {
        int predictedZone = classifyZone(testReadings[i]);

        // send calculated zone to server
        sendZoneToServer(predictedZone);

        Serial.printf(
            "Expected zone: %d | Predicted Zone: %d\n",
            i + 1, predictedZone);
    }
}

// csv will record timestamp, six rssi readings and whether all access points were dtetcted
void logFingerprintCSV(
    const RSSIFingerprint &fingerprint,
    bool complete)
{
    Serial.print("CSV,");
    Serial.print(millis()); // in milliseconds

    for (int i = 0; i < NUM_ACCESS_POINTS; i++)
    {
        Serial.print(",");
        Serial.print(fingerprint.rssi[i]);
    }

    Serial.print(",");
    Serial.println(complete ? "COMPLETE" : "INCOMPLETE");
}

void setup()
{
    Serial.begin(115200);
    delay(2000);

    testZoneClassifier(); // simulated test runs once at the start now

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


    connectToServer();
    /*if (connectToServer())
    {
        sendZoneToServer(2);
    }*/

    Serial.println("S.3 WIFI RSSI Scanner started");
    delay(1000);
}

void loop()
{
    /*
    // test the zone classifier with example readings
    RSSIFingerprint testReadings[3] = {
        {{-45, -70, -85, -80, -65, -75}},
        {{-65, -48, -68, -65, -50, -70}},
        {{-82, -67, -43, -55, -75, -48}}
    };

    for (int i = 0; i < 3; i++)
    {
        int predictedZone = classifyZone(testReadings[i]);

        Serial.print("Expected zone: ");
        Serial.print(i + 1);
        Serial.print(" | Predicted zone: ");
        Serial.print(predictedZone);
        Serial.print("\n");
    }*/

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

    if (cnt > 0)
    {
        RSSIFingerprint liveReading;

        bool complete = collectFingerprint(liveReading, cnt);
        logFingerprintCSV(liveReading, complete);

        Serial.println(" --- Target WAP Readings ---");

        for (int i = 0; i < NUM_ACCESS_POINTS; i++)
        {
            Serial.printf(
                "AP%d: %d dBm\n",
                i + 1,
                liveReading.rssi[i]);
        }

        if (complete)
        {
            int predictedZone = classifyZone(liveReading);

            Serial.printf("Predicted Zone: %d\n", predictedZone);
        }
        else
        {
            Serial.println("Fingerprint incomplete - classification skipped");
        }
    }

    WiFi.scanDelete();
    delay(500);
}
