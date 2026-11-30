#include <Arduino.h>
#include "WiFi.h"
#include <WebServer.h>
#include <WiFiClient.h>
#include "LEAmDNS.h"
#include <W5100lwIP.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <lwip/dhcp.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

const char* ssid = "phone";
const char* password = "lelelele";

//Adafruit stuff
const char* mqttBroker  = "io.adafruit.com";
const int mqttPort      = 1883;
const char* ioUsername  = "group1SLS";
const char* ioKey       = "aio_nEqE790clGhfkqz00XUF8pynEbRV"; 
String dataFeedPath = "group1SLS/feeds/data";
const char* busynessFeedPath = "group1SLS/feeds/busyness";
const char* localisationFeedPath = "group1SLS/feeds/localisation";
const char* LEDFeedPath = "group1SLS/feeds/leds";

//Supabase stuff
const char* supabaseHost = "lgsrmipsgbjodfvnjjup.supabase.co";
const char* supabaseKey = "sb_publishable_qKWpOgT1zZpM7g4y0BvEWw_U2LMEkAt";

float prevVolume = 100.0;

WiFiClient espClient;
PubSubClient client(espClient);

//function declarations
void mqttCallback(char*, byte*, unsigned int);
void setupWifi();
void reconnectMQTT();
void sendToDB(String);
void processTiltData(String);
void sendTiltDataToDB(String, String);
void setDataFeed(String);
void sendBusynessToDB(String);
void sendLocalisationToDB(String);
void sendLEDSToDB(String);



void setup() {
    Serial.begin(115200);

    setupWifi();

    client.setServer(mqttBroker, mqttPort);
    client.setCallback(mqttCallback);
}

void loop(){
    if (WiFi.status() != WL_CONNECTED) setupWifi();
    if (!client.connected()) reconnectMQTT();

    client.loop();
    delay(10);
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
    String message = "";
    Serial.println(topic);
    String topicStr = String(topic);

    for (unsigned int i = 0; i < length; i++) {
        message += (char)payload[i];
    }

    if (topic == String(localisationFeedPath)) {
        Serial.println("1");
        Serial.print("Localisation zone received: ");
        Serial.println(message);

        sendLocalisationToDB(message);
        return;
    }

    if (topic == String(busynessFeedPath)) {
        Serial.println("2");
        Serial.print("Busyness data received: ");
        Serial.println(message);
        sendBusynessToDB(message);
        return;
    }

    if (topic == String(LEDFeedPath)) {
        Serial.println("3");

        sendLEDSToDB(message);
        return;
    }
    
    if (topic == String("group1SLS/feeds/data")) {
        Serial.println("4");
        setDataFeed("data");
        sendToDB(message);
        return;
    }

    if (topic == String("group1SLS/feeds/tilt")) {
        Serial.println("5");

        setDataFeed("tilt");
        processTiltData(message);
        return;
    }
}

void setupWifi()
{
    delay(10);
    Serial.println();
    Serial.print("Connecting to ");
    Serial.println(ssid);

    float wifiTimeout = millis();

    WiFi.disconnect();
    WiFi.end();
    delay(2000);

    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, password);

    while (WiFi.status() != WL_CONNECTED)
    {
        delay(500);
        Serial.print(".");
        if (millis() - wifiTimeout > 20000) {
            WiFi.disconnect();
            WiFi.end();
            WiFi.mode(WIFI_STA);
            WiFi.begin(ssid, password);
            delay(2000);
            wifiTimeout = millis();
        }
    }

    while (WiFi.localIP().toString() == "0.0.0.0")
    {
        delay(500);
        Serial.print(".");
    }

    IPAddress localIP = WiFi.localIP();
    IPAddress gateway = WiFi.gatewayIP();
    IPAddress subnet = WiFi.subnetMask();
    IPAddress dnsServer(8, 8, 8, 8);
    WiFi.config(localIP, gateway, subnet, dnsServer);
    delay(2000);

    Serial.println("");
    Serial.println("WiFi connected.");
    Serial.print("Local IP: ");
    Serial.println(WiFi.localIP());
}

void reconnectMQTT() {
    while (!client.connected()) {
        Serial.print("Connecting to Adafruit IO...");
        const char* serverID = "4";
        
        if (client.connect(serverID, ioUsername, ioKey)) {
            Serial.println("Connected.");

            if (client.subscribe("group1SLS/feeds/data")) Serial.println("data");
            if (client.subscribe("group1SLS/feeds/tilt")) Serial.println("tilt");
            if (client.subscribe(busynessFeedPath)) Serial.println("busyness");
            if (client.subscribe(localisationFeedPath)) Serial.println("localisation");
            if (client.subscribe(LEDFeedPath)) Serial.println("led");
            Serial.println("Subscribed to all 5 Adafruit IO feeds.");
        } else {
            Serial.print("Failed, rc=");
            Serial.println(client.state());
            Serial.println(WiFi.localIP());
            Serial.println("Retrying in 5 seconds...");
            delay(5000);
        }
    }
}

void sendToDB(String message) {
    WiFiClientSecure secureClient;
    secureClient.stop();
    secureClient.setInsecure();
    secureClient.setBufferSizes(2048, 1024);

    JsonDocument doc;
    String zone;

    // Parse the environmental sensor message.
    int queryStart = message.indexOf('?');
    String parameters = queryStart >= 0
        ? message.substring(queryStart + 1)
        : message;

    int pairStart = 0;

    while (pairStart < parameters.length())
    {
        int pairEnd = parameters.indexOf('&', pairStart);
        if (pairEnd < 0)
            pairEnd = parameters.length();

        String pair = parameters.substring(pairStart, pairEnd);
        int equals = pair.indexOf('=');

        if (equals > 0)
        {
            String key = pair.substring(0, equals);
            String value = pair.substring(equals + 1);

            if (key == "light")
            {
                int valueStart = 0;
                const char* lightKeys[] = {
                    "lightR", "lightG", "lightB", "lightC"
                };

                for (int i = 0; i < 4; i++)
                {
                    int valueEnd = value.indexOf(',', valueStart);
                    if (valueEnd < 0)
                        valueEnd = value.length();

                    String lightValue =
                        value.substring(valueStart, valueEnd);

                    if (lightValue.length() > 0)
                        doc[lightKeys[i]] = lightValue;

                    valueStart = valueEnd + 1;
                }
            }
            else if (key == "zone")
            {
                // Zone belongs in the ids table.
                zone = value;
            }
            else if (value.length() > 0)
            {
                doc[key.c_str()] = value;
            }
        }

        pairStart = pairEnd + 1;
    }

    zone.trim();

    bool validZone = zone.length() > 0;

    for (unsigned int i = 0; i < zone.length(); i++)
    {
        if (!isDigit(zone[i]))
        {
            validZone = false;
            break;
        }
    }

    if (!validZone)
    {
        Serial.println("Skipping sensor insert: invalid zone.");
        return;
    }

    HTTPClient https;

    // First insert the sensor zone into the ids table.
    String idsUrl = "https://" + String(supabaseHost)
                  + "/rest/v1/ids";

    JsonDocument zoneDoc;
    zoneDoc["sensorZone"] = zone.toInt();

    String zonePayload;
    serializeJson(zoneDoc, zonePayload);

    if (!https.begin(secureClient, idsUrl))
    {
        Serial.println("Could not initialise ids request.");
        return;
    }

    https.addHeader("Authorization",
                    "Bearer " + String(supabaseKey));
    https.addHeader("apikey", String(supabaseKey));
    https.addHeader("Content-Type", "application/json");
    https.addHeader("Prefer", "return=representation");

    int idsResponseCode = https.POST(zonePayload);
    String idsResponse = https.getString();

    Serial.print("IDs HTTP Code: ");
    Serial.println(idsResponseCode);
    Serial.println("IDs response: " + idsResponse);

    https.end();

    if (idsResponseCode != 201)
    {
        Serial.println("Skipping ClimateData: ids insert failed.");
        return;
    }

    JsonDocument responseDoc;

    if (deserializeJson(responseDoc, idsResponse)
            != DeserializationError::Ok ||
        !responseDoc.is<JsonArray>() ||
        responseDoc.size() == 0 ||
        responseDoc[0]["id"].isNull())
    {
        Serial.println("No generated ID returned.");
        return;
    }

    // Link environmental readings to the generated ID.
    doc["id"] = responseDoc[0]["id"];

    String jsonPayload;
    serializeJson(doc, jsonPayload);

    // Insert the environmental readings into ClimateData.
    String climateUrl = "https://" + String(supabaseHost)
                      + "/rest/v1/ClimateData";

    if (!https.begin(secureClient, climateUrl))
    {
        Serial.println("Could not initialise ClimateData request.");
        return;
    }
  
    https.addHeader("Authorization",
                    "Bearer " + String(supabaseKey));
    https.addHeader("apikey", String(supabaseKey));
    https.addHeader("Content-Type", "application/json");
    https.addHeader("Connection", "close");

    Serial.println("ClimateData payload: " + jsonPayload);

    int climateResponseCode = https.POST(jsonPayload);

    Serial.print("ClimateData HTTP Code: ");
    Serial.println(climateResponseCode);

    if (climateResponseCode > 0)
        Serial.println("Supabase body: " + https.getString());
    else
        Serial.println(https.errorToString(climateResponseCode));

    https.end();
}

void processTiltData(String tiltData) {
    if (tiltData == "-1") {
        prevVolume = 100.0;
        return;
    }

    const double pi = std::acos(-1.0);

    float data = tiltData.toFloat();
    float fixedData = abs(data - 90);

    float angleDeg = fixedData;
    float angleRad = angleDeg * (pi/180);
    int height = 15;                //inner cup height in cm
    int radius = 2.75;              //inner cup radius in cm
    float vol = 100.0;

    float criticalAngle = (atan(height/(2*radius)));

    if (angleDeg < 36.03) {
        vol = 100.0;
    } else if (angleDeg > 90) {
        vol = 0.0;
    } else if (0 <= angleRad && angleRad <= criticalAngle) {
        vol = (15/13)*(100*(1-((radius*tan(angleRad))/height)));
    } else if (criticalAngle < angleRad && angleRad < 90*(180/pi)) {
        float u = 1 - (height/(radius*tan(angleRad)));
        vol = (15/13)*((100/(pi*(1-u))) * ((((2+u*u)/3)*sqrt(1-u*u))-(u*acos(u))));
    }

    String volumePercentage = String(vol);

    if (vol < prevVolume) {
        sendTiltDataToDB(String(fixedData), volumePercentage);
        prevVolume = vol;
    } else {
        sendTiltDataToDB(String(fixedData), String(prevVolume));
    }
}

void sendTiltDataToDB(String tiltAngle, String fluidLevel) {
    WiFiClientSecure secureClient;
    secureClient.stop();
    secureClient.setInsecure();
    secureClient.setBufferSizes(2048, 1024);

    JsonDocument doc;
    doc["tiltAngle"] = tiltAngle;
    doc["fluidLevel"] = fluidLevel;
    String json_payload;
    serializeJson(doc, json_payload);

    HTTPClient https;
    String url = "https://" + String(supabaseHost) + "/rest/v1/tiltData";
    
    if (https.begin(secureClient, url)) {
        https.addHeader("Authorization", "Bearer " + String(supabaseKey));
        https.addHeader("apikey", String(supabaseKey));
        https.addHeader("Content-Type", "application/json");
        https.addHeader("Connection", "close");
        int respCode = https.POST(json_payload);

        if (respCode > 0) {
            Serial.print("HTTP Code: ");
            Serial.println(respCode);
            Serial.println("Supabase body: " + https.getString());
        } else {
            Serial.println(https.errorToString(respCode).c_str());
        }
        https.end();
    } else {
        Serial.println("HTTPS initialization structure failed");
    }
}

void setDataFeed(String feed) {
    dataFeedPath = "group1SLS/feeds/" + feed;
}

void sendBusynessToDB(String message)
{
    // Parse the incoming MQTT JSON.
    JsonDocument incomingDoc;
    DeserializationError error = deserializeJson(incomingDoc, message);

    if (error)
    {
        Serial.println("Invalid busyness JSON.");
        return;
    }

    if (incomingDoc["busyness"].isNull())
    {
        Serial.println("Busyness message is missing its classification.");
        return;
    }

    String classification = incomingDoc["busyness"].as<String>();

    if (classification.length() == 0)
    {
        Serial.println("Busyness classification is empty.");
        return;
    }

    // Prepare the row for the busyness table.
    JsonDocument insertDoc;
    insertDoc["busyness_rating"] = classification;

    String payload;
    serializeJson(insertDoc, payload);

    WiFiClientSecure secureClient;
    secureClient.setInsecure();

    HTTPClient https;

    String url = "https://" + String(supabaseHost) + "/rest/v1/busyness";

    if (!https.begin(secureClient, url))
    {
        Serial.println("Could not initialise busyness request.");
        return;
    }

    https.addHeader("Authorization", "Bearer " + String(supabaseKey));
    https.addHeader("apikey", String(supabaseKey));
    https.addHeader("Content-Type", "application/json");
    https.addHeader("Prefer", "return=minimal");

    Serial.println("Sending busyness to Supabase:");
    Serial.println(payload);

    int responseCode = https.POST(payload);

    Serial.print("Busyness HTTP code: ");
    Serial.println(responseCode);

    if (responseCode >= 200 && responseCode < 300)
    {
        Serial.println("Busyness successfully saved to Supabase.");
    }
    else if (responseCode > 0)
    {
        Serial.println(https.getString());
    }
    else
    {
        Serial.println(https.errorToString(responseCode));
    }

    https.end();
}

void sendLocalisationToDB(String zone)
{
    zone.trim();

    if (zone != "1" && zone != "2" && zone != "3")
    {
        Serial.println("Invalid localisation zone. Skipping.");
        return;
    }

    WiFiClientSecure secureClient;
    secureClient.setInsecure();

    HTTPClient https;

    String url = "https://" + String(supabaseHost) + "/rest/v1/LocalisationData";

    if (!https.begin(secureClient, url))
    {
        Serial.println("Supabase connection initialization failed.");
        return;
    }

    https.addHeader("apikey", String(supabaseKey));
    https.addHeader("Authorization", "Bearer " + String(supabaseKey));
    https.addHeader("Content-Type", "application/json");
    https.addHeader("Prefer", "return=minimal");

    JsonDocument doc;
    doc["sensorZone"] = zone.toInt();

    String payload;
    serializeJson(doc, payload);

    Serial.println("Sending localisation to Supabase:");
    Serial.println(payload);

    int responseCode = https.POST(payload);

    Serial.print("Localisation Supabase HTTP code: ");
    Serial.println(responseCode);

    if (responseCode >= 200 && responseCode < 300)
    {
        Serial.println("Localisation successfully saved.");
    }
    else if (responseCode > 0)
    {
        Serial.println(https.getString());
    }
    else
    {
        Serial.println(https.errorToString(responseCode));
    }

    https.end();
}

void sendLEDSToDB(String message) {
    Serial.println(message);
    message.trim();

    int firstComma = message.indexOf(',');
    int secondComma = message.indexOf(',', firstComma + 1);

    if (firstComma == -1 || secondComma == -1)
    {
        Serial.println("Invalid LED message. Expected zone,brightness,state.");
        return;
    }

    String zone = message.substring(0, firstComma);
    String brightness = message.substring(firstComma + 1, secondComma);
    String state = message.substring(secondComma + 1);

    zone.trim();
    brightness.trim();
    state.trim();

    if (zone != "0" && zone != "1" && zone != "2" && zone != "3")
    {
        Serial.println("Invalid LED zone. Skipping.");
        return;
    }

    float brightnessValue = brightness.toFloat();
    state.toLowerCase();
    bool ledOn = (state == "on" || state == "1" || state == "true");

    if (brightnessValue < 0 || brightnessValue > 255)
    {
        Serial.println("Invalid LED brightness. Skipping.");
        return;
    }

    WiFiClientSecure secureClient;
    secureClient.setInsecure();

    HTTPClient https;

    String url = "https://" + String(supabaseHost) + "/rest/v1/LEDInfo";

    if (!https.begin(secureClient, url))
    {
        Serial.println("Supabase connection initialization failed.");
        return;
    }

    https.addHeader("apikey", String(supabaseKey));
    https.addHeader("Authorization", "Bearer " + String(supabaseKey));
    https.addHeader("Content-Type", "application/json");
    https.addHeader("Prefer", "return=minimal");

    JsonDocument doc;
    doc["sensorZone"] = zone.toInt();
    doc["ledOn"] = ledOn;
    doc["brightness"] = brightnessValue;

    String payload;
    serializeJson(doc, payload);

    Serial.println("Sending LED data to Supabase:");
    Serial.println(payload);

    int responseCode = https.POST(payload);

    Serial.print("LEDInfo Supabase HTTP code: ");
    Serial.println(responseCode);

    if (responseCode >= 200 && responseCode < 300) {
        Serial.println("LEDInfo successfully saved.");
    } else if (responseCode > 0) {
        Serial.println(https.getString());
    }
    else {
        Serial.println(https.errorToString(responseCode));
    }

    https.end();
}
