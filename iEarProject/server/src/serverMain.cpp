#include <Arduino.h>
#include "WiFi.h"
#include <WebServer.h>
#include <WiFiClient.h>
// use domain name service library to enable you to worksaround changing IP addresses
#include "LEAmDNS.h"
#include <W5100lwIP.h>
#include <lwip/dhcp.h>
#include <iostream>
#include <string>

// configure parameters for Access Point

const char *ssid_ap = "Team_1";
const char *password_ap = "123456789";

IPAddress local_ip(192, 168, 4, 169); // arbitrary IP address (user-defined IP address).
                                      // You can change last digit so that it's not the same
                                      // as other teams, 192,168,4,5; 192,168,4,7; 192,168,4,17; etc. )

IPAddress gateway(192, 168, 4, 169); // same as local_ip
IPAddress subnet(255, 255, 255, 0);  // keep unchanged

// create a WebServer object on port 80
WebServer server(80);

// latest location received from the mobile pico
int currentZone = 0;

constexpr int MAX_MOVEMENT_EVENTS = 500;

// represents one recorded zone change
struct MovementEvent 
{
  unsigned long timestampMs;
  unsigned long eventId;
  int zone;
};

//array to store movement events
MovementEvent movementHistory[MAX_MOVEMENT_EVENTS];

// number of movement events recorded
int movementEventCount = 0;

unsigned long nextMovementEventId = 1;

String hourlyHistory[24][4];

// store up to 100 scans for calibration
constexpr int MAX_RSSI_SCANS = 100;

struct RSSIScan
{
  int zone;
  int readings[6];
};

RSSIScan rssiScans[MAX_RSSI_SCANS];

int rssiScanCount = 0;

// function declarations
void handleRoot();
void handleNotFound();
bool ReceivedAnySensor();
void handleSensors();
void handleHourlyReport();
void handleGetLocation();
void handlePostLocation();
void handlePostRSSI();
void handleGetRSSI();
void handleGetMovementHistory();
void handleGetMovementSync();

void setup()
{
  Serial.begin(115200); // Serial port for debugging purposes
  delay(3000);

  Serial.println("SERVER PICO STARTING");


  Serial.println("Setting Wi-Fi AP mode...");
  WiFi.mode(WIFI_AP);
  delay(10);

  Serial.println("Configuring AP address...");
  WiFi.softAPConfig(local_ip, gateway, subnet);


  //*uncomment if you are using Pico0 as Access Point
  //WiFi.mode(WIFI_AP);
  
  if (!WiFi.softAPConfig(local_ip, gateway, subnet))
  {
    Serial.println("Failed to configure AP address");
  }

  if (!WiFi.softAP(ssid_ap, password_ap))
  {
    Serial.println("Failed to start WiFi access point");

    while (true)
    {
      delay(1000);
    }
  }

  Serial.print("WiFi access point started: ");
  Serial.println(ssid_ap);
  Serial.print("IP address:\t");
  Serial.println(WiFi.softAPIP());
  Serial.println("");

  // server request commands
  server.on("/", handleRoot);
  server.on("/test", []()
            { server.send(200, "text/plain", "The server status is OK"); }); // test the server by giving a status response
  server.on("/location", HTTP_GET, handleGetLocation);
  server.on("/location", HTTP_POST, handlePostLocation);
  server.on("/sensor", handleSensors); // associate the handler function to the path, note /sensor only refreshes the data
  server.on("/rssi", HTTP_POST, handlePostRSSI);
  server.on("/rssi", HTTP_GET, handleGetRSSI);
  server.on("/movement-history", HTTP_GET, handleGetMovementHistory);
  server.on("/movement-sync", HTTP_GET, handleGetMovementSync);
  server.on("/uptime", HTTP_GET, []() {
    String response = "{\"uptimeMs\":" + String(millis()) + "}";
    server.send(200, "application/json", response);
  });
  server.onNotFound(handleNotFound); // handle when a client requests an unknown URI for example something other than "/")

  Serial.println("HTTP server started");
  server.begin();
}

void loop()
{
  server.handleClient(); // listen for client connections
  // MDNS.update();
}

// Functions from here...
void handleRoot()
{
  server.send(200, "text/plain", "hello from the ESP8266 Sensor Server");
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
    //handleHourlyReport();
    Serial.println(" ");
  }
  Serial.println();

  // Process the sensor data once per request
  handleHourlyReport();

  // Confirm that the request has been processed
  server.send(200, "text/plain", "Sensor data received");
}

void handleGetLocation()
{
  String response = "{\"zone\":" + String(currentZone) + "}";

  server.send(200, "application/json", response);
}

void handlePostLocation()
{
  if (!server.hasArg("zone"))
  {
    server.send(400, "application/json",
                "{\"error\":\"Missing zone parameter\"}");
    return;
  }

  String zoneInput = server.arg("zone");

  if (zoneInput != "0" &&
      zoneInput != "1" &&
      zoneInput != "2" &&
      zoneInput != "3")
  {
    server.send(400, "application/json",
                "{\"error\":\"Invalid zone\"}");

    return;
  }

  //currentZone = zoneInput.toInt();

  int newZone = zoneInput.toInt();

  // record only valid zone changes, not repeated readings
  if (newZone >= 1 && newZone <= 3 && newZone != currentZone) {
    unsigned long eventTime = millis();

    // keep the newest events if the array becomes full
    if (movementEventCount >= MAX_MOVEMENT_EVENTS) {
      for (int i = 1; i < MAX_MOVEMENT_EVENTS; i++) {
        movementHistory[i - 1] = movementHistory[i];
      }

      movementEventCount = MAX_MOVEMENT_EVENTS - 1;
    }

    movementHistory[movementEventCount].timestampMs = eventTime;
    movementHistory[movementEventCount].eventId = nextMovementEventId++;
    movementHistory[movementEventCount].zone = newZone;
    movementEventCount++;

    Serial.printf("Movement recorded: Zone %d at %lu ms\n", newZone, eventTime);
  }

  // preserve the existing location update
  currentZone = newZone;

  String response = "{\"zone\":" + String(currentZone) + "}";

  server.send(200, "application/json", response);
}

void handlePostRSSI()
{
  if(!server.hasArg("zone"))
  {
    server.send(400, "text/plain", "Missing zone");
    return;
  }

  String zoneInput = server.arg("zone");

  if(zoneInput != "1" &&
     zoneInput != "2" &&
     zoneInput != "3")
  {
    server.send(400, "text/plain", "Invalid zone");
    return;
  }

  if (rssiScanCount >= MAX_RSSI_SCANS)
  {
    server.send(507, "text/plain", "RSSI storage full, save calibration data");
    return;
  }

  int readings[6];

  for (int i = 0; i < 6; i++)
  {
    String parameter = "ap" + String(i + 1);

    if (!server.hasArg(parameter))
    {
      server.send(400, "text/plain", "Missing " + parameter);
      return;
    }

    String value = server.arg(parameter);

    // check that the rssi value is an integer
    if (value.length() == 0)
    {
      server.send(400, "text/plain", "Empty RSSi value");
      return;
    }

    int start = value[0] == '-' ? 1 : 0;

    if (start == value.length())
    {
      server.send(400, "text/plain", "Invalid RSSI value");
      return;
    }

    for (int j = start; j < value.length(); j++)
    {
      if (value[j] < '0' || value[j] > '9')
      {
        server.send(400, "text/plain", "Invalid RSSI value");
        return;
      }
    }

    readings[i] = value.toInt();

    if (readings[i] < -100 || readings[i] > 0)
    {
      server.send(400, "text/plain", "RSSI out of range");
      return;
    }
  }

  // save the scan
  rssiScans[rssiScanCount].zone = zoneInput.toInt();

  for (int i = 0; i < 6; i++)
  {
    rssiScans[rssiScanCount].readings[i] = readings[i];
  }
  rssiScanCount++;

  server.send(200, "text/plain", "RSSi scan saved");
}

void handleGetRSSI()
{
  String csv = "scan,zone,ap1,ap2,ap3,ap4,ap5,ap6\n";

  for (int i = 0; i < rssiScanCount; i++)
  {
    csv += String(i + 1);

    csv += ",";
    csv += String(rssiScans[i].zone);

    for (int j = 0; j < 6; j++)
    {
      csv += ",";
      csv += String(rssiScans[i].readings[j]);
    }

    csv += "\n";
  }

  server.send(200, "text/csv", csv);
}

void handleGetMovementHistory() {
  String json = "[";

  for (int i = 0; i < movementEventCount; i++) {
    if (i > 0) {
      json += ",";
    }
    json += "{\"timestampMs\":";
    json += String(movementHistory[i].timestampMs);
    json += ",\"zone\":";
    json += String(movementHistory[i].zone);
    json += "}";
  }

  json += "]";

  server.send(200, "application/json", json);
}

void handleGetMovementSync() {
  unsigned long currentUptime = millis();

  String json = "{\"uptimeMs\":";
  json += String(currentUptime);
  json += ",\"events\":[";

  for(int i = 0; i < movementEventCount; i++)
  {
    if (i > 0)
    {
      json += ",";
    }

    json += "{\"timestampMs\":";
    json += String(movementHistory[i].timestampMs);
    json += ",\"eventId\":";
    json += String(movementHistory[i].eventId);
    json += ",\"zone\":";
    json += String(movementHistory[i].zone);
    json += "}";
  }

  json += "]}";
  server.send(200, "application/json", json);
}





