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

const char* ssid = "iPhone";
const char* password = "password";

//Adafruit stuff
const char* mqttBroker  = "io.adafruit.com";
const int mqttPort      = 1883;
const char* ioUsername  = "group1SLS";
const char* ioKey       = "aio_kxpe75cERGyGBHt5LT6M3JBp1Pa4"; 
const char* dataFeedPath = "group1SLS/feeds/data";
const char* busynessFeedPath = "group1SLS/feeds/busyness";
const char* localisationFeedPath = "group1SLS/feeds/localisation";

//Supabase stuff
const char* supabaseHost = "lgsrmipsgbjodfvnjjup.supabase.co";
const char* supabaseKey = "sb_publishable_qKWpOgT1zZpM7g4y0BvEWw_U2LMEkAt";

WiFiClient espClient;
PubSubClient client(espClient);

//function declarations
void mqttCallback(char*, byte*, unsigned int);
void setupWifi();
void reconnectMQTT();
void sendToDB(String);
void sendBusynessToDB(String);
void sendLocalisationToDB(String);

void setup(){
    Serial.begin(115200); // Serial port for debugging purposes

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

// Functions from here...

void mqttCallback(char *topic, byte *payload, unsigned int length)
{
    String message = "";

    for (unsigned int i = 0; i < length; i++)
    {
        message += (char)payload[i];
    }

    if (strcmp(topic, localisationFeedPath) == 0)
    {
        Serial.print("Localisation zone received: ");
        Serial.println(message);

        sendLocalisationToDB(message);
        return;
    }

    if (strcmp(topic, dataFeedPath) == 0)
    {
        Serial.print("Sensor data received: ");
        Serial.println(message);
        sendToDB(message);
    }

    if (strcmp(topic, busynessFeedPath) == 0)
    {
        Serial.print("Busyness data received: ");
        Serial.println(message);
        sendBusynessToDB(message);
    }
}

void setupWifi()
{
    delay(10);
    Serial.println();
    Serial.print("Connecting to ");
    Serial.println(ssid);

    WiFi.disconnect();
    WiFi.end();
    delay(2000);

    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, password);

    while (WiFi.status() != WL_CONNECTED)
    {
        delay(500);
        Serial.print(".");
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

    configTime(0, 0, "pool.ntp.org", "time.nist.gov");

    time_t now = time(nullptr);
    while (now < 60000)
    {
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
            client.subscribe(busynessFeedPath);
            client.subscribe(localisationFeedPath);
            Serial.println("Subscribed to all three Adafruit IO feeds.");
        } else {
          Serial.print("Failed, rc=");
          Serial.print(client.state());
          Serial.println(WiFi.localIP());
          Serial.println(" Retrying in 5 seconds...");
          delay(5000);
        }
    }
}

void sendToDB(String message)
{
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

    WiFiClientSecure secureClient;
    secureClient.setInsecure();
    secureClient.setBufferSizes(2048, 1024);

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