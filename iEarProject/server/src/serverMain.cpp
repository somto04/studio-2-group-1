#include <Arduino.h>
#include <Arduino.h>
#include "WiFi.h"
#include <WebServer.h>
#include <WiFiClient.h>
// use domain name service library to enable you to worksaround changing IP addresses
#include "LEAmDNS.h"
#include <W5100lwIP.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <lwip/dhcp.h>
#include <HTTPClient.h>

// configure parameters for Access Point

const char *ssid = "tiolu’s iPhone";
const char *password = "00000000";

// Adafruit stuff
const char *mqttBroker = "io.adafruit.com";
const int mqttPort = 1883;
const char *ioUsername = "group1SLS";
const char *ioKey = "aio_kxpe75cERGyGBHt5LT6M3JBp1Pa4";
const char *dataFeedPath = "group1SLS/feeds/data";
const char *localisationFeedPath = "group1SLS/feeds/localisation";

// Supabase stuff
const char *supabaseHost = "lgsrmipsgbjodfvnjjup.supabase.co";
const char *supabaseKey = "sb_publishable_qKWpOgT1zZpM7g4y0BvEWw_U2LMEkAt";

WiFiClient espClient;
PubSubClient client(espClient);

int clientCount = 1;
int zoneCount = 1;
String configData;

IPAddress local_ip(192, 168, 4, 169); // arbitrary IP address (user-defined IP address).
                                      // You can change last digit so that it's not the same
                                      // as other teams, 192,168,4,5; 192,168,4,7; 192,168,4,17; etc. )

IPAddress gateway(192, 168, 4, 169); // same as local_ip
IPAddress subnet(255, 255, 255, 0);  // keep unchanged

// create a WebServer object on port 80
WebServer server(80);

String hourlyHistory[24][4];

// function declarations
void handleRoot();
void handleNotFound();
bool ReceivedAnySensor();
void handleSensors();
void handleHourlyReport();
void mqttCallback(char *, byte *, unsigned int);
void setupWifi();
void reconnectMQTT();
void sendToDB(String);
void sendLocalisationToDB(String zone);

void setup()
{
    Serial.begin(115200); // Serial port for debugging purposes

    // server request commands
    //   server.on("/", handleRoot);
    //   server.on("/test", [](){ server.send(200, "text/plain", "The server status is OK"); }); //test the server by giving a status response
    //   server.on("/sensor", handleSensors);   //associate the handler function to the path, note /sensor only refreshes the data
    //   server.onNotFound(handleNotFound);     //handle when a client requests an unknown URI for example something other than "/")

    //   Serial.println("HTTP server started");
    //   server.begin();

    setupWifi();

    client.setServer(mqttBroker, mqttPort);
    client.setCallback(mqttCallback);
}

void loop()
{
    //   server.handleClient();   //listen for client connections
    // MDNS.update();

    if (WiFi.status() != WL_CONNECTED)
        setupWifi();
    if (!client.connected())
        reconnectMQTT();

    client.loop();
    delay(10);
}

// Functions from here...
void handleRoot()
{
    configData = "Sensor=" + String(clientCount);
    configData += "&Zone=" + String(zoneCount);
    server.send(200, "text/plain", configData);
    clientCount++;
    zoneCount++;
}

void handleNotFound()
{
    server.send(404, "text/plain", "404: Not found"); // send HTTP status 404 (Not Found) when there's no handler for the URI in the request
}

void handleHourlyReport()
{
    String thisTime = server.arg("time");
    int hour = thisTime.substring(0, 2).toInt();

    if (thisTime.substring(3, 5) == "00" && thisTime.substring(6, 8) == "00")
    {

        hourlyHistory[hour][0] = server.arg("temp");
        hourlyHistory[hour][1] = server.arg("sound");
        hourlyHistory[hour][2] = server.arg("light");
        hourlyHistory[hour][3] = server.arg("accessed");
    }
}

// Server request handler
void handleSensors()
{
    // webpage = "";
    Serial.print("Received from: ");
    for (int i = 0; i < server.args(); i++)
    {
        Serial.print(server.argName(i) + " " + server.arg(i) + " ");
        handleHourlyReport();
        Serial.println(" ");
    }
    Serial.println();
}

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

void reconnectMQTT()
{
    while (!client.connected())
    {
        Serial.print("Connecting to Adafruit IO...");
        const char *serverID = "4";

        if (client.connect(serverID, ioUsername, ioKey))
        {
            Serial.println("Connected.");

            client.subscribe(dataFeedPath);
            client.subscribe(localisationFeedPath);
        }
        else
        {
            Serial.print("Failed, rc=");
            Serial.print(client.state());
            Serial.println(" Retrying in 5 seconds...");
            delay(5000);
        }
    }
}

void sendToDB(String message)
{
    WiFiClientSecure secureClient;
    secureClient.stop();
    secureClient.setInsecure();
    secureClient.setBufferSizes(2048, 1024);

    HTTPClient https;
    String url = "https://" + String(supabaseHost) + "/rest/v1/ClimateData";
    Serial.println("Connecting to supabase API");

    if (https.begin(secureClient, url))
    {
        https.addHeader("Authorization", "Bearer " + String(supabaseKey));
        https.addHeader("apikey", String(supabaseKey));
        https.addHeader("Content-Type", "application/json");
        https.addHeader("Connection", "close");
        Serial.println("Connected");
        JsonDocument doc;

        int queryStart = message.indexOf('?');
        String parameters = queryStart >= 0 ? message.substring(queryStart + 1) : message;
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
                    const char *lightKeys[] = {"lightR", "lightG", "lightB", "lightC"};
                    for (int i = 0; i < 4; i++)
                    {
                        int valueEnd = value.indexOf(',', valueStart);
                        if (valueEnd < 0)
                            valueEnd = value.length();
                        doc[lightKeys[i]] = value.substring(valueStart, valueEnd);
                        valueStart = valueEnd + 1;
                    }
                }
                else
                {
                    doc[key.c_str()] = value;
                }
            }
            pairStart = pairEnd + 1;
        }

        String json_payload;
        serializeJson(doc, json_payload);

    String json_payload;
    serializeJson(doc, json_payload);
    String climateUrl = "https://" + String(supabaseHost) + "/rest/v1/ClimateData";
    if (https.begin(secureClient, climateUrl)) {
        https.addHeader("Authorization", "Bearer " + String(supabaseKey));
        https.addHeader("apikey", String(supabaseKey));
        https.addHeader("Content-Type", "application/json");
        https.addHeader("Connection", "close");
        Serial.println("climateData payload: " + json_payload);
        int respCode = https.POST(json_payload);

        if (respCode > 0)
        {
            Serial.print("HTTP Code: ");
            Serial.println(respCode);
            String response = https.getString();
            Serial.println("Supabase body: " + response);
        }
        else
        {
            Serial.print("BearSSL Handshake Error: ");
            Serial.println(https.errorToString(respCode).c_str());
        }

        https.end();
    }
    else
    {
        Serial.println("HTTPS initialization structure failed");
    }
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

    JsonDocument doc;
    doc["sensorZone"] = zone.toInt();

    String payload;
    serializeJson(doc, payload);

    int responseCode = https.POST(payload);

    Serial.print("Localisation Supabase HTTP code: ");
    Serial.println(responseCode);

    if (responseCode > 0)
    {
        Serial.println(https.getString());
    }
    else
    {
        Serial.println(https.errorToString(responseCode));
    }

    https.end();
}