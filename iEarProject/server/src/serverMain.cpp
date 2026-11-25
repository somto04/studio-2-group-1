#include <Arduino.h>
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
#include <math.h>

//configure parameters for Access Point
const char* ssid = "phone";
const char* password = "lelelele";

//Adafruit stuff
const char* mqttBroker  = "io.adafruit.com";
const int mqttPort      = 1883;
const char* ioUsername  = "group1SLS";
const char* ioKey       = "aio_kxpe75cERGyGBHt5LT6M3JBp1Pa4"; 
const char* dataFeedPath = "styx_2026/feeds/data";

//Supabase stuff
const char* supabaseHost = "lgsrmipsgbjodfvnjjup.supabase.co";
const char* supabaseKey = "sb_publishable_qKWpOgT1zZpM7g4y0BvEWw_U2LMEkAt";

WiFiClient espClient;
PubSubClient client(espClient);
WiFiClient espClient1;
PubSubClient client1(espClient1);

//function declarations
void mqttCallback(char*, byte*, unsigned int);
void setupWifi();
void reconnectMQTT();
void sendClimateDataToDB(String);
void processTiltData(String);

void setup(){
    Serial.begin(115200); // Serial port for debugging purposes

    setupWifi();

    client.setServer(mqttBroker, mqttPort);
    client.setCallback(mqttCallback);
    client1.setServer(mqttBroker, mqttPort);
    client1.setCallback(mqttCallback);
}

void loop(){
    if (WiFi.status() != WL_CONNECTED) setupWifi();
    if (!client.connected()) reconnectMQTT();
    if (!client1.connected()) reconnectMQTT();

    client.loop();
    client1.loop();
    delay(10);
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
    Serial.print("Data updated on Adafruit Feed: ");
    
    String message = "";
    for (unsigned int i = 0; i < length; i++) {
        message += (char)payload[i];
    }

    Serial.print("Data fetched from Adafruit: ");
    Serial.println(message);

    if (message.indexOf("?") != -1) {
        processTiltData(message);
    } else {
        sendClimateDataToDB(message);
    }    
}

void setupWifi() {
    delay(10);
    Serial.println();
    Serial.print("Connecting to ");
    Serial.println(ssid);

    WiFi.disconnect();
    WiFi.end();
    delay(2000);

    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, password);

    double timeoutStart = millis();

    while (WiFi.status() != WL_CONNECTED) {
        if (millis() - timeoutStart < 20000) {
            delay(500);
            Serial.print(".");
        } else {
            WiFi.disconnect();
            WiFi.end();
            Serial.println("\nConnection timeout, retrying in 3 seconds.");
            delay(3000);
            WiFi.mode(WIFI_STA);
            WiFi.begin(ssid, password);
            timeoutStart = millis();
        }
    }

    while (WiFi.localIP().toString() == "0.0.0.0") {
        delay(500);
        Serial.print(".");
    }

    IPAddress localIP = WiFi.localIP();
    IPAddress gateway = WiFi.gatewayIP();
    IPAddress subnet  = WiFi.subnetMask();
    IPAddress dnsServer(8, 8, 8, 8);
    WiFi.config(localIP, gateway, subnet, dnsServer);
    delay(2000);

    configTime(0, 0, "pool.ntp.org", "time.nist.gov");

    time_t now = time(nullptr);
    while (now < 60000) {
        delay(500);
        Serial.print(".");
        now = time(nullptr);
    }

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

            client.subscribe(dataFeedPath); 
        } else {
            Serial.print("Failed, rc=");
            Serial.print(client.state());
            Serial.println(" Retrying in 5 seconds...");
            delay(5000);
        }
    }
}

void sendClimateDataToDB(String message) {
    WiFiClientSecure secureClient;
    secureClient.stop();
    secureClient.setInsecure();
    secureClient.setBufferSizes(2048, 1024);

    JsonDocument doc;
    String zone;
    int queryStart = message.indexOf('?');
    String parameters = queryStart >= 0 ? message.substring(queryStart + 1) : message;
    int pairStart = 0;
    while (pairStart < parameters.length()) {
        int pairEnd = parameters.indexOf('&', pairStart);
        if (pairEnd < 0) pairEnd = parameters.length();

        String pair = parameters.substring(pairStart, pairEnd);
        int equals = pair.indexOf('=');
        if (equals > 0) {
            String key = pair.substring(0, equals);
            String value = pair.substring(equals + 1);
            if (key == "light") {
                int valueStart = 0;
                const char* lightKeys[] = {"lightR", "lightG", "lightB", "lightC"};
                for (int i = 0; i < 4; i++) {
                    int valueEnd = value.indexOf(',', valueStart);
                    if (valueEnd < 0) valueEnd = value.length();
                    String lightValue = value.substring(valueStart, valueEnd);
                    if (lightValue.length() > 0) {
                        doc[lightKeys[i]] = lightValue;
                    }
                    valueStart = valueEnd + 1;
                }
            } else if (key == "zone") {
                zone = value;
            } else if (value.length() > 0) {
                doc[key.c_str()] = value;
            }
        }
        pairStart = pairEnd + 1;
    }

    HTTPClient https;
    String idsUrl = "https://" + String(supabaseHost) + "/rest/v1/ids";
    bool generatedIdReceived = false;
    JsonDocument zoneDoc;
    zone.trim();
    bool validZone = zone.length() > 0;
    for (unsigned int i = 0; i < zone.length(); i++) {
        if (!isDigit(zone[i])) {
            validZone = false;
            break;
        }
    }
    if (validZone) {
        zoneDoc["sensorZone"] = zone.toInt();
    }
    String zonePayload;
    serializeJson(zoneDoc, zonePayload);

    if (!validZone) {
        Serial.println("Skipping IDs table insert: zone must be a non-empty integer; received '" + zone + "'");
    } else if (https.begin(secureClient, idsUrl)) {
        Serial.println("IDs table request: " + zonePayload);
        https.addHeader("Authorization", "Bearer " + String(supabaseKey));
        https.addHeader("apikey", String(supabaseKey));
        https.addHeader("Content-Type", "application/json");
        https.addHeader("Prefer", "return=representation");
        int respCode = https.POST(zonePayload);
        if (respCode > 0) {
            String response = https.getString();
            JsonDocument responseDoc;
            if (deserializeJson(responseDoc, response) == DeserializationError::Ok &&
                responseDoc.is<JsonArray>() && responseDoc.size() > 0 &&
                !responseDoc[0]["id"].isNull()) {
                doc["id"] = responseDoc[0]["id"];
                generatedIdReceived = true;
            }
            Serial.println("IDs table response: " + response);
        } else {
            Serial.println(https.errorToString(respCode).c_str());
        }
        https.end();
    } else {
        Serial.println("Could not initialize IDs table request");
    }

    if (!generatedIdReceived) {
        Serial.println("Skipping ClimateData insert: no generated ID was returned from the IDs table");
        return;
    }

    String json_payload;
    serializeJson(doc, json_payload);
    String climateUrl = "https://" + String(supabaseHost) + "/rest/v1/ClimateData";
    if (https.begin(secureClient, climateUrl)) {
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

void processTiltData(String tiltData) {
    float tilt = tiltData.toFloat();

    //Process tiltdata and send to db

}

void sendTiltDataToDB(int tiltData) {
    WiFiClientSecure secureClient;
    secureClient.stop();
    secureClient.setInsecure();
    secureClient.setBufferSizes(2048, 1024);

    JsonDocument doc;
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
