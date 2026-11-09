#include <Arduino.h>
#include <Arduino.h>
#include "WiFi.h"
#include <WebServer.h>      
#include <WiFiClient.h>   
//use domain name service library to enable you to worksaround changing IP addresses
#include "LEAmDNS.h"
#include <W5100lwIP.h>   
#include <PubSubClient.h>
#include <lwip/dhcp.h> 
#include <iostream>
#include <string>

//configure parameters for Access Point

const char* ssid = "phone";
const char* password = "lelelele";

//Adafruit stuff
const char* mqttBroker  = "io.adafruit.com";
const int mqttPort      = 1883;
const char* ioUsername  = "styx_2026";
const char* ioKey       = "aio_kxpe75cERGyGBHt5LT6M3JBp1Pa4"; 
const char* dataFeedPath = "styx_2026/feeds/data";

//Supabase stuff
// const char* supabaseHost = ;
// const char* supabaseKey = ;

WiFiClient espClient;
PubSubClient client(espClient);

int clientCount = 1;
int zoneCount = 1;
String configData;

IPAddress local_ip(192,168,4,169); // arbitrary IP address (user-defined IP address). 
                                 // You can change last digit so that it's not the same 
                                 // as other teams, 192,168,4,5; 192,168,4,7; 192,168,4,17; etc. )

IPAddress gateway(192,168,4,169);  // same as local_ip
IPAddress subnet(255,255,255,0); // keep unchanged

//create a WebServer object on port 80
WebServer server(80);

String hourlyHistory[24][4];

//function declarations
void handleRoot();
void handleNotFound();
bool ReceivedAnySensor();
void handleSensors();
void handleHourlyReport();
void mqttCallback(char*, byte*, unsigned int);
void setupWifi();
void reconnectMQTT();

void setup(){
    Serial.begin(115200); // Serial port for debugging purposes
  
  //server request commands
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

void loop(){
//   server.handleClient();   //listen for client connections
  //MDNS.update();

    if (WiFi.status() != WL_CONNECTED) setupWifi();
    if (!client.connected()) reconnectMQTT();

    client.loop();
    delay(10);
}

// Functions from here...
void handleRoot() {
  configData = "Sensor=" + String(clientCount);
  configData += "&Zone=" + String(zoneCount);
  server.send(200, "text/plain", configData);
  clientCount ++;
  zoneCount ++;

  // keeps the lab to only having 3 zones regardless of how many sensors it has 
  if (zoneCount > 3) zoneCount = 1;
}

void handleNotFound(){
  server.send(404, "text/plain", "404: Not found"); //send HTTP status 404 (Not Found) when there's no handler for the URI in the request
}

void handleHourlyReport() {
  String thisTime = server.arg("time");
  int hour = thisTime.substring(0,2).toInt();

  if (thisTime.substring(3,5) == "00" && thisTime.substring(6,8) == "00") {

    hourlyHistory[hour][0] = server.arg("temp");
    hourlyHistory[hour][1] = server.arg("sound");
    hourlyHistory[hour][2] = server.arg("light");
    hourlyHistory[hour][3] = server.arg("accessed");
  }
}

//Server request handler
void handleSensors() { 
  //webpage = "";
  Serial.print("Received from: ");
  for (int i = 0; i < server.args(); i++) {
    Serial.print(server.argName(i)+" "+server.arg(i)+" ") ;
    handleHourlyReport();
    Serial.println(" ");
  }
  Serial.println();
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
    Serial.print("Data updated on Adafruit Feed: ");
    
    String message = "";
    for (unsigned int i = 0; i < length; i++) {
        message += (char)payload[i];
    }
    Serial.println(message);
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

    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }

    Serial.println("");
    Serial.println("WiFi connected!");
    Serial.print("IP address: ");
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