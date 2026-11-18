#include <Arduino.h>
#include <BTstackLib.h>
#include <WiFi.h>
#include <PubSubClient.h>

// The six iBeacon UUID endings detected in B076
const char *beaconUUIDs[6] = {
    "E2C56DB5-DFFB-48D2-B060-D0F5A71096A1",
    "E2C56DB5-DFFB-48D2-B060-D0F5A71096A2",
    "E2C56DB5-DFFB-48D2-B060-D0F5A71096A3",
    "E2C56DB5-DFFB-48D2-B060-D0F5A71096A4",
    "E2C56DB5-DFFB-48D2-B060-D0F5A71096A5",
    "E2C56DB5-DFFB-48D2-B060-D0F5A71096A6"};

const float zoneFingerprints[3][6] = {
    {-70.67, -67.58, -79.37, -80.28, -77.86, -68.05},
    {-75.24, -68.34, -72.92, -75.41, -70.44, -73.31},
    {-77.41, -74.93, -64.92, -68.77, -68.46, -77.58}};

// wi-fi configuration
const char *WIFI_SSID = "tiolu’s iPhone";
const char *WIFI_PASSWORD = "00000000";

// MQTT configuration
const char *MQTT_SERVER = "io.adafruit.com";
const int MQTT_PORT = 1883;

const char *MQTT_USERNAME = "group1SLS";
const char *MQTT_KEY = "aio_kxpe75cERGyGBHt5LT6M3JBp1Pa4";

const char *MQTT_CLIENT_ID = "Team1-MobilePico";
const char *LOCATION_FEED = "group1SLS/feeds/localisation";

// MQTT client
WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);

// MQTT reconnection settings
unsigned long lastMQTTAttempt = 0;
const unsigned long MQTT_RETRY_MS = 5000;

// const unsigned long HEARTBEAT_INTERVAL = 10000;
// unsigned long lastHeartbeatAttempt = 0;

int lastSentZone = 0;
int confirmedZone = 0;

int candidateZone = 0;
int consecutiveCount = 0;

// Controls how often failed zone updates are retried
unsigned long lastSendAttempt = 0;
const unsigned long SEND_RETRY_MS = 3000;

bool wasWiFiConnected = false;
// Temporary test mode for testing outside the lab
const bool TEST_MODE = true;

unsigned long lastTestChange = 0;
const unsigned long TEST_INTERVAL = 15000;

const int REQUIRED_CONSECUTIVE = 2;

unsigned long lastWiFiAttempt = 0;
const unsigned long WIFI_RETRY_MS = 10000;

// Publish the confirmed zone to Adafruit IO
void sendZoneToServer(int zone)
{
    if (!mqttClient.connected())
    {
        Serial.println("Cannot send zone: MQTT disconnected");
        return;
    }

    String payload = String(zone);

    if (mqttClient.publish(LOCATION_FEED, payload.c_str()))
    {
        lastSentZone = zone;

        Serial.print("Zone published successfully: ");
        Serial.println(zone);
    }
    else
    {
        Serial.println("Failed to publish zone");
    }
}

const unsigned long SAMPLE_WINDOW_MS = 10000;

long rssiSum[6] = {0};
int sampleCount[6] = {0};

unsigned long windowStart = 0;

// Runs whenever a Bluetooth advertisement arrives
void advertisementCallback(BLEAdvertisement *adv)
{

    if (!adv->isIBeacon())
    {
        return;
    }

    String uuid = adv->getIBeaconUUID()->getUuidString();

    for (int i = 0; i < 6; i++)
    {

        if (uuid.equalsIgnoreCase(beaconUUIDs[i]))
        {
            rssiSum[i] += adv->getRssi();
            sampleCount[i]++;
            break;
        }
    }
}

int classifyZone(const float currentRSSI[6])
{
    float smallestDistance = 1000000.0f;
    int predictedZone = 0;

    for (int zone = 0; zone < 3; zone++)
    {
        float distance = 0;

        for (int beacon = 0; beacon < 6; beacon++)
        {
            distance += fabsf(
                currentRSSI[beacon] -
                zoneFingerprints[zone][beacon]);
        }

        if (distance < smallestDistance)
        {
            smallestDistance = distance;
            predictedZone = zone + 1;
        }
    }

    return predictedZone;
}

void connectWiFi()
{
    Serial.println();
    Serial.print("Connecting to Wi-Fi: ");
    Serial.println(WIFI_SSID);

    WiFi.mode(WIFI_STA);
    WiFi.disconnect();
    delay(500);

    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    unsigned long startTime = millis();

    while (WiFi.status() != WL_CONNECTED &&
           millis() - startTime < 20000)
    {
        delay(500);
        Serial.print(".");
    }

    Serial.println();

    int status = WiFi.status();

    Serial.print("Wi-Fi status code: ");
    Serial.println(status);

    if (status == WL_CONNECTED)
    {
        Serial.println("Wi-Fi connected!");
        Serial.print("IP address: ");
        Serial.println(WiFi.localIP());
    }
    else
    {
        Serial.println("Wi-Fi connection failed.");

        if (status == WL_NO_SSID_AVAIL)
        {
            Serial.println("Network not found.");
        }
        else if (status == WL_CONNECT_FAILED)
        {
            Serial.println("Connection failed. Check hotspot password and settings.");
        }
        else if (status == WL_DISCONNECTED)
        {
            Serial.println("Wi-Fi disconnected.");
        }
        else
        {
            Serial.println("Connection unsuccessful; further diagnosis needed.");
        }
    }
}

void maintainWiFi()
{
    bool connected = WiFi.status() == WL_CONNECTED;

    if (connected)
    {
        if (!wasWiFiConnected)
        {
            Serial.println("Wi-Fi connection established");
            Serial.print("IP address: ");
            Serial.println(WiFi.localIP());

            // Resend the confirmed location after reconnecting
            lastSentZone = 0;
        }

        wasWiFiConnected = true;
        return;
    }

    if (wasWiFiConnected)
    {
        Serial.println("Wi-Fi connection lost");
    }

    wasWiFiConnected = false;

    if (millis() - lastWiFiAttempt >= WIFI_RETRY_MS)
    {
        lastWiFiAttempt = millis();

        Serial.println("Attempting Wi-Fi reconnection...");
        WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    }
}

// Maintain the connection to the MQTT broker
void maintainMQTT()
{
    // MQTT requires an active Wi-Fi connection
    if (WiFi.status() != WL_CONNECTED)
    {
        return;
    }

    // Maintain an existing MQTT connection
    if (mqttClient.connected())
    {
        mqttClient.loop();
        return;
    }

    // Limit how often reconnection is attempted
    if (millis() - lastMQTTAttempt < MQTT_RETRY_MS)
    {
        return;
    }

    lastMQTTAttempt = millis();

    Serial.println("Attempting MQTT connection...");

    if (mqttClient.connect(
            MQTT_CLIENT_ID,
            MQTT_USERNAME,
            MQTT_KEY))
    {
        Serial.println("MQTT connected!");

        // Resend the latest confirmed zone after reconnecting
        lastSentZone = 0;
    }
    else
    {
        Serial.print("MQTT connection failed: ");
        Serial.println(mqttClient.state());
    }
}

/*void sendHeartbeat()
{
    if (WiFi.status() != WL_CONNECTED)
    {
        return;
    }

    WiFiClient client;

    if (!client.connect("192.168.4.169", 80))
    {
        Serial.println("Heartbeat connection failed");
        return;
    }

    client.print(
        "POST /heartbeat HTTP/1.1\r\n"
        "Host: 192.168.4.169\r\n"
        "Content-Length: 0\r\n"
        "Connection: close\r\n"
        "\r\n");

    client.stop();

    Serial.println("Heartbeat sent");
}*/

void setup()
{
    Serial.begin(115200);
    delay(2000);

    connectWiFi();

    // Configure the MQTT broker
    mqttClient.setServer(MQTT_SERVER, MQTT_PORT);

    Serial.println("Starting six-beacon RSSI collector...");

    Serial.println("Starting six-beacon RSSI collector...");
    Serial.println("CSV,B1,B2,B3,B4,B5,B6");

    BTstack.setup();
    BTstack.setBLEAdvertisementCallback(advertisementCallback);
    BTstack.bleStartScanning();

    windowStart = millis();
}

void loop()
{
    BTstack.loop();
    maintainWiFi();
    maintainMQTT();

    // Simulate movement when testing outside the lab
    if (TEST_MODE &&
        millis() - lastTestChange >= TEST_INTERVAL)
    {
        lastTestChange = millis();

        confirmedZone++;

        if (confirmedZone > 3)
        {
            confirmedZone = 1;
        }

        Serial.print("TEST MODE - Zone: ");
        Serial.println(confirmedZone);
    }

    /*if (millis() - lastHeartbeatAttempt >= HEARTBEAT_INTERVAL)
    {
        lastHeartbeatAttempt = millis();
        sendHeartbeat();
    }*/

    if (!TEST_MODE && millis() - windowStart >= SAMPLE_WINDOW_MS)
    {
        Serial.print("Wi-Fi status: ");

        if (WiFi.status() == WL_CONNECTED)
        {
            Serial.println("CONNECTED");
        }
        else
        {
            Serial.println("DISCONNECTED");
        }

        float currentRSSI[6];
        bool complete = true;

        Serial.print("CSV");

        for (int i = 0; i < 6; i++)
        {
            Serial.print(",");

            if (sampleCount[i] > 0)
            {
                currentRSSI[i] =
                    (float)rssiSum[i] / sampleCount[i];

                Serial.print(currentRSSI[i], 1);
            }
            else
            {
                currentRSSI[i] = 0;
                complete = false;
                Serial.print("NA");
            }

            rssiSum[i] = 0;
            sampleCount[i] = 0;
        }

        Serial.println();

        if (complete)
        {
            int zone = classifyZone(currentRSSI);

            Serial.print("Predicted Zone: ");
            Serial.println(zone);

            // Track consecutive predictions
            if (zone == candidateZone)
            {
                consecutiveCount++;
            }
            else
            {
                candidateZone = zone;
                consecutiveCount = 1;
            }

            // Confirm the location after consecutive matching predictions
            if (consecutiveCount >= REQUIRED_CONSECUTIVE &&
                zone != confirmedZone)
            {
                confirmedZone = zone;

                Serial.print("Stable zone confirmed: ");
                Serial.println(confirmedZone);
            }
        }
        else
        {
            Serial.println(
                "Classification skipped: missing beacon readings");

            // Require consecutive complete predictions
            candidateZone = 0;
            consecutiveCount = 0;
        }

        windowStart = millis();
    }

    // Send any confirmed location that has not reached the server
    if (confirmedZone != 0 &&
        confirmedZone != lastSentZone &&
        mqttClient.connected() &&
        millis() - lastSendAttempt >= SEND_RETRY_MS)
    {
        lastSendAttempt = millis();

        sendZoneToServer(confirmedZone);
    }
}
