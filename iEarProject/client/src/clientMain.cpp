#include <Arduino.h>
#include "BH1745NUC.h"          //light measurement sensor library
#include <PDM.h>
#include "SPI.h"
#include <stdio.h>
#include "Wire.h"
#include <Adafruit_GFX.h>       //OLED display support library
#include <Adafruit_SSD1306.h>   //OLED display library
#include "bme68xLibrary.h"
#include <WiFiClient.h>         
#include <WiFi.h>            
#include "LEAmDNS.h" 
#include "SparkFun_LSM6DSV16X.h" //inertial sensor library not available in PlatformIO libraries.
#include <ctime>
#include <string>
#include <WiFiNTP.h>
#include <PubSubClient.h>
#include <BTstackLib.h>
#include <cmath>

//define PDM mic parameters
#define BIT_PER_SAMPLE 16

//-- defines OLED screen dimensions ---
#define SCREEN_WIDTH 128 // OLED display width, in pixels
#define SCREEN_HEIGHT 64 // OLED display height, in pixels
#define OLED_RESET    -1 // Reset pin # 
#define SCREEN_ADDRESS 0x3C //OLED I2C address
#define NEW_GAS_MEAS (BME68X_GASM_VALID_MSK | BME68X_HEAT_STAB_MSK | BME68X_NEW_DATA_MSK)
#define pin28 28

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

//default number of output channels
static const char channels = 1;

//default PCM output frequency or sample rate
static const int frequency = 16000; //24000; 32000; 41200;

//Buffer to read samples into, each sample is 16-bits
short sampleBuffer[256]; //[512]

//Number of audio samples read
volatile int samplesRead;

//track recording status
int recordingStatus = 0;

//create PDM microphone object with pin GP2 as data input and pin GP3 as clock output
PDMClass PDM(2,3);

//----defines light light measurement sensor parameters
#define BH1745NUC_DEVICE_ADDRESS_38 0x38    //light measurement sensor I2C address
BH1745NUC bh1745nuc = BH1745NUC();

double prev_temp = 0;

// climate sensor variable
Bme68x bme;  

// The same mobile Pico sends sensor measurements and zone updates to separate feeds.
const char* WIFI_SSID = "tiolu’s iPhone";
const char* WIFI_PASSWORD = "00000000";
const char* MQTT_USERNAME = "group1SLS";
const char* MQTT_KEY = "aio_kxpe75cERGyGBHt5LT6M3JBp1Pa4";

// Keep the original environmental feed and add a separate localisation feed.
const char* mqttServer = "io.adafruit.com";
const int mqttPort = 1883;
const char* dataFeedPath = "group1SLS/feeds/Data";
const char* locationFeedPath = "group1SLS/feeds/localisation";

WiFiClient espClient;
PubSubClient client(espClient);

// WiFiClient client;
String sensorData;                     //variable to hold sensor data for posting

float  temp, sound;
unsigned short rgbc[4];
bool objectAccessed;

String SensorNumber = "1";                //enables you to identify devices uniquely
int ZoneNumber = 0; // 0 means no confirmed location

unsigned long int lastPush = 0;

//initialize gyroscope values
float gyroX = 0.0;
float gyroY = 0.0;
float gyroZ = 0.0;
float gOffX = 0.0;
float gOffY = 0.0;
float gOffZ = 0.0;

float prevGyroX = 0.0;
float prevGyroY = 0.0;
float prevGyroZ = 0.0;

SparkFun_LSM6DSV16X myLSM;  //creates inertial sensor object

// Structs for X,Y,Z data
sfe_lsm_data_t gyroData;

//declare the functions implemented in program
void initializeSensor();
// void connectToServer();
void readSensorMeasurement();     
void structureSensorData();
// void sendHTTPSensorData();
void readLightMeasurements();
void readClimateValues();
void onPDMdata();
void getSoundSample();
void resetDisplay(int);
void initialiseSensors();
void calibrateGyro();
void display3DGyroValues();
void syncClock();
// void getConfigDetails();
String getTimeString();
void setupWifi();
void reconnectMQTT();
void maintainConnectivity();
void updateLocalisation();
void publishLocalisation();
float foo(); //GET RID OF THIS
void sendDataToServer();

// These are the six iBeacons installed in B076.
// Keeping their order consistent matters because each RSSI value must match
// the correct column in the calibration fingerprints below.
const char* beaconUUIDs[6] = {
    "E2C56DB5-DFFB-48D2-B060-D0F5A71096A1",
    "E2C56DB5-DFFB-48D2-B060-D0F5A71096A2",
    "E2C56DB5-DFFB-48D2-B060-D0F5A71096A3",
    "E2C56DB5-DFFB-48D2-B060-D0F5A71096A4",
    "E2C56DB5-DFFB-48D2-B060-D0F5A71096A5",
    "E2C56DB5-DFFB-48D2-B060-D0F5A71096A6"
};
// Average RSSI measurements recorded during calibration in each zone.
// Each row represents a zone and each column represents one beacon.
const float zoneFingerprints[3][6] = {
    {-70.67f, -67.58f, -79.37f, -80.28f, -77.86f, -68.05f},
    {-75.24f, -68.34f, -72.92f, -75.41f, -70.44f, -73.31f},
    {-77.41f, -74.93f, -64.92f, -68.77f, -68.46f, -77.58f}
};

const unsigned long SAMPLE_WINDOW_MS = 10000;
const unsigned long LOCATION_PUBLISH_MS = 15000;
const unsigned long MQTT_RETRY_MS = 5000;
const unsigned long WIFI_RETRY_MS = 10000;
const int REQUIRED_CONSECUTIVE = 2;
long rssiSum[6] = {0};
int sampleCount[6] = {0};
unsigned long windowStart = 0;
unsigned long lastLocationPublish = 0;
unsigned long lastCompleteScan = 0;
unsigned long lastMQTTAttempt = 0;
unsigned long lastWiFiAttempt = 0;
int candidateZone = 0;
int consecutiveCount = 0;
bool locationNeedsPublish = false;

// BTstack calls this whenever it receives a BLE advertisement.
// Ignore unrelated devices so they cannot affect our zone prediction.
void advertisementCallback(BLEAdvertisement* adv) {
    if (!adv->isIBeacon()) return;
    String uuid = adv->getIBeaconUUID()->getUuidString();
    for (int i = 0; i < 6; i++) {
        if (uuid.equalsIgnoreCase(beaconUUIDs[i])) {
            rssiSum[i] += adv->getRssi();
            sampleCount[i]++;
            break;
        }
    }
}

// Find the closest reference fingerprint using Manhattan distance.
// This sums the absolute RSSI differences across all six beacons;
// the reference with the lowest total determines the predicted zone.
int classifyZone(const float currentRSSI[6]) {
    float smallestDistance = 1000000.0f;
    int predictedZone = 0;
    for (int zone = 0; zone < 3; zone++) {
        float distance = 0;
        for (int beacon = 0; beacon < 6; beacon++) {
            distance += fabsf(currentRSSI[beacon] - zoneFingerprints[zone][beacon]);
        }
        if (distance < smallestDistance) {
            smallestDistance = distance;
            predictedZone = zone + 1;
        }
    }
    return predictedZone;
}

// Collect readings for ten seconds before predicting a location.
// Averaging reduces short-lived RSSI fluctuations caused by interference.
void updateLocalisation() {
    if (millis() - windowStart < SAMPLE_WINDOW_MS) return;
    windowStart = millis();
    float currentRSSI[6];
    bool complete = true;
    Serial.print("RSSI CSV");
    for (int i = 0; i < 6; i++) {
        Serial.print(",");
        if (sampleCount[i] > 0) {
            currentRSSI[i] = (float)rssiSum[i] / sampleCount[i];
            Serial.print(currentRSSI[i], 1);
        } else {
            currentRSSI[i] = 0;
            complete = false;
            Serial.print("NA");
        }
        rssiSum[i] = 0;
        sampleCount[i] = 0;
    }
    Serial.println();
    // A missing beacon makes the fingerprint incomplete, so skip this window
    // rather than compare zero values against the calibrated references.
    if (!complete) {
        candidateZone = 0;
        consecutiveCount = 0;
        Serial.println("Localisation skipped: missing beacon readings");
        return;
    }
    lastCompleteScan = millis();
    int predicted = classifyZone(currentRSSI);
    Serial.print("Predicted zone: ");
    Serial.println(predicted);
    // Two matching predictions are required before changing the displayed
    // zone, reducing rapid switching caused by a single noisy scan.
    if (predicted == candidateZone) consecutiveCount++;
    else { candidateZone = predicted; consecutiveCount = 1; }
    if (consecutiveCount >= REQUIRED_CONSECUTIVE && predicted != ZoneNumber) {
        ZoneNumber = predicted;
        locationNeedsPublish = true;
        Serial.print("Confirmed zone: ");
        Serial.println(ZoneNumber);
    }
}

// Publish a new confirmed zone immediately, then refresh it periodically.
// The refresh lets Supabase distinguish a stationary Pico from a disconnected one.
void publishLocalisation() {
    if (ZoneNumber == 0 || !client.connected()) return;
    // Do not refresh the frontend with a stale zone if BLE readings stop.
    if (lastCompleteScan == 0 || millis() - lastCompleteScan > 30000) return;
    if (!locationNeedsPublish && millis() - lastLocationPublish < LOCATION_PUBLISH_MS) return;
    String payload = String(ZoneNumber);
    if (client.publish(locationFeedPath, payload.c_str())) {
        lastLocationPublish = millis();
        locationNeedsPublish = false;
        Serial.print("Localisation published: ");
        Serial.println(payload);
    } else {
        Serial.println("Localisation MQTT publish failed");
    }
}

void setup() {
    Serial.begin(115200);
    Wire.begin();
    delay(10);
    if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
        Serial.println(F("SSD1306 allocation failed; check wiring and I2C address."));
        while (true) delay(1000);
    }
    resetDisplay(0);
    delay(1000);
    display.clearDisplay();
    setupWifi();
    initialiseSensors();
    syncClock();
    client.setServer(mqttServer, mqttPort);
    BTstack.setup();
    BTstack.setBLEAdvertisementCallback(advertisementCallback);
    BTstack.bleStartScanning();
    windowStart = millis();
    Serial.println("BLE scanning and environmental sensing started");
}

// Run BLE processing alongside the existing environmental sensor tasks.
// Wi-Fi/MQTT reconnection is retried rather than waiting forever in a loop.
void loop() {
    BTstack.loop();
    maintainConnectivity();
    updateLocalisation();
    resetDisplay(0);
    readClimateValues();
    getSoundSample();
    readLightMeasurements();
    structureSensorData();
    display3DGyroValues();
    display.display();
    sendDataToServer();
    publishLocalisation();
    delay(10);
}

void syncClock() { // for getting accurate time 
  NTP.begin("pool.ntp.org", "time.nist.gov");
  if (!NTP.waitSet(15000)) {
      Serial.println("NTP time sync failed");
  }

  // UK time, including daylight saving time
  setenv("TZ", "GMT0BST,M3.5.0/1,M10.5.0/2", 1);
  tzset();
}

void initialiseSensors() {
  //start light level measurements
    bh1745nuc.begin(BH1745NUC_DEVICE_ADDRESS_38);
    bh1745nuc.startMeasurement();

    // sound
    // Configure the data receive callback
    PDM.onReceive(onPDMdata);
    //Initialize PDM with:
    //- one channel (mono mode) and 16 kHz sample rate 
    if (!PDM.begin(channels, frequency)) {
        Serial.println("Failed to start PDM!");
        display.print(F("Failed to start PDM!"));
        display.display();
    while (1);
    }
    PDM.setGain(1);

    // temperature
    bme.begin(0x76, Wire);

    if (bme.checkStatus()) {
    if (bme.checkStatus() == BME68X_ERROR) {
        Serial.println("Sensor error: " + bme.statusString());
        return;
    }
    else if (bme.checkStatus() == BME68X_WARNING) {
        Serial.println("Sensor Warning: " + bme.statusString());
    }
    }

    //sets the default configuration for temperature, pressure and humidity
    bme.setTPH();

    //sets sensor heater temperature in degree Celsius 
    uint16_t tempProf[10] = { 100, 200, 320 };
    //sets heating duration in milliseconds 
    uint16_t durProf[10] = { 150, 150, 150 };

    bme.setSeqSleep(BME68X_ODR_250_MS);
    bme.setHeaterProf(tempProf, durProf, 3);
    bme.setOpMode(BME68X_SEQUENTIAL_MODE);

    // gyroscope
        if (!myLSM.begin()) //starts inertial measurement sensor
    {
        Serial.println("Did not begin, check your wiring and/or I2C address!");
        while (1);
    }

    // Reset the device to default settings. This if helpful is you're doing multiple
    // uploads testing different settings.
    myLSM.deviceReset();

    // Wait for it to finish resetting
    while (!myLSM.getDeviceReset())
    {
        delay(1);
    }

    // Accelerometer and Gyroscope registers will not be updated
    // until read.
    myLSM.enableBlockDataUpdate();

    // Sets the output data rate and precision of the accelerometer
    myLSM.setAccelDataRate(LSM6DSV16X_ODR_AT_7Hz5);
    myLSM.setAccelFullScale(LSM6DSV16X_16g);

    // Sets the output data rate and precision of the gyroscope
    myLSM.setGyroDataRate(LSM6DSV16X_ODR_AT_15Hz);
    myLSM.setGyroFullScale(LSM6DSV16X_2000dps);

    // Enables filter settling.
    myLSM.enableFilterSettling();

    // Turns on the accelerometer's filter and apply settings.
    myLSM.enableAccelLP2Filter();
    myLSM.setAccelLP2Bandwidth(LSM6DSV16X_XL_STRONG);

    // Turns on the gyroscope's filter and apply settings.
    myLSM.enableGyroLP1Filter();
    myLSM.setGyroLP1Bandwidth(LSM6DSV16X_GY_ULTRA_LIGHT);
    
    //calibrate gyroscope
    calibrateGyro(); 
}

void display3DGyroValues()
{
  if (myLSM.checkStatus())
  {
    objectAccessed = false;
    myLSM.getGyro(&gyroData);
    gyroX = gyroData.xData - gOffX;
    gyroY = gyroData.yData - gOffY;
    gyroZ = gyroData.zData - gOffZ;

    // if there is a substantial different not just a bump
    if (abs(gyroX - prevGyroX) > 300 || abs(gyroY - prevGyroY) > 300 || abs(gyroZ - prevGyroZ) > 300) objectAccessed = true;

    Serial.print("GyroX: ");
    Serial.print(gyroX);
    Serial.println(" deg/s");
 
    Serial.print("GyroY: ");
    Serial.print(gyroY);
    Serial.println(" deg/s");

    Serial.print("GyroZ: ");
    Serial.print(gyroZ);
    Serial.println(" deg/s");

    Serial.println();

    prevGyroX = gyroX;
    prevGyroY = gyroY;
    prevGyroZ = gyroZ;
  }
}

void calibrateGyro()
{
  float gTempX = 0.0;
  float gTempY = 0.0;
  float gTempZ = 0.0;
  int i =0;

  display.clearDisplay();                 //clears OLED screen
  display.setTextSize(1);                 //Normal 1:1 pixel scale
  display.setTextColor(SSD1306_WHITE);    //Draw white text
  
  display.setCursor(0,0); 
  display.println(F("Calibrating gyroscope"));
  display.setCursor(0,20);
  display.println(F("Please wait ...."));
  display.setCursor(0,40); 
  display.println(F("Keep device STILL"));
  display.println(F("& on a FLAT surface")); 
  display.display();

  while(i<200)
  {
    if (myLSM.checkStatus())
    {
      myLSM.getGyro(&gyroData);
      gTempX += gyroData.xData;
      gTempY += gyroData.yData;
      gTempZ += gyroData.zData;
      i += 1;
    }
  }
    gOffX = gTempX/200.0;
    gOffY = gTempY/200.0;
    gOffZ = gTempZ/200.0;
}

void readClimateValues() {
  bme68xData data;
  uint8_t nFieldsLeft = 0;

  if (bme.fetchData()) {
    do {
      nFieldsLeft = bme.getData(data);

      if (data.status == NEW_GAS_MEAS) {
        temp = data.temperature - 4.49;
        Serial.print(String(temp) + ", ");
        prev_temp = data.temperature-4.49;
        // if (data.gas_index == 2) delay(250);
        display.setCursor(0,0);
        display.print("Temperature: ");
        display.print(String(temp));
        display.println(F("'C"));
      }
    }

    while (nFieldsLeft);
  }
  else // If no data is found
  {
    if (prev_temp){
        display.print("Temperature: ");
        display.print(String(prev_temp));
        display.println(F("'C"));
    }
    else {
        display.setCursor(0,0);
        display.println("Temperature: No data!");
    }
  }
}

void readLightMeasurements() {
    if (!bh1745nuc.read()) {
        Serial.println("Light sensor failed to read measurement values!");
        delay(500);
        return;
    }

    rgbc[0] = bh1745nuc.red;
    rgbc[1] = bh1745nuc.green;
    rgbc[2] = bh1745nuc.blue;
    rgbc[3] = bh1745nuc.clear;

    //print light values on the serial monitor
    Serial.write("Red = ");
    Serial.print(rgbc[0]);
    Serial.write(" Green = ");
    Serial.print(rgbc[1]);
    Serial.write(" Blue = ");
    Serial.print(rgbc[2]);
    Serial.write(" Clear = ");
    Serial.println(rgbc[3]);  

    //display light values in OLED display
    display.setCursor(0,20);
    display.println(F("Light measurements.."));
    display.print(F("Red:   "));
    display.println(String(rgbc[0]));
    display.print(F("Green: "));
    display.println(String(rgbc[1]));
    display.print(F("Blue:  "));
    display.println(String(rgbc[2]));
    display.print(F("Clear: "));
    display.println(String(rgbc[3]));
}

//Callback function to process the data from the PDM microphone.
//NOTE: This callback is executed as part of an ISR.
//Therefore using `Serial` to print messages inside this function isn't supported.
void onPDMdata() {
    // Query the number of available bytes
    int bytesAvailable = PDM.available();

    // Read into the sample buffer
    PDM.read(sampleBuffer, bytesAvailable);
    // 16-bit, 2 bytes per sample
    samplesRead = bytesAvailable / 2;
}

//get sound sample
void getSoundSample() {
    //wait for audio samples to be read
    if (samplesRead) {
        long sumSquare = 0;
        int peakValue = 0;

        for (int i=0; i<samplesRead; i++) {
            int sample = sampleBuffer[i];

            int absSample = abs(sample);
            if (absSample > peakValue) {
                peakValue = absSample;
            }
            sumSquare += long(sample) * sample;
        }
        float rmsValue = sqrt((float)sumSquare / samplesRead);
        sound = rmsValue;
        samplesRead = 0;  //clear the read count
        display.setCursor(0, 10);
        display.print(F("Sound level: "));
        display.println(rmsValue);
    }
}

//Get config details from server pico
// void getConfigDetails() {
//   if (!client.connect(host, 80)) {
//     Serial.println("Could not connect to get config");
//     return;
//   }

//   client.println("GET / HTTP/1.1");
//   client.print("Host: ");
//   client.println(host);
//   client.println("Connection: close");
//   client.println();

//   while (client.connected()) {
//     if (client.readStringUntil('\n') == "\r") break;
//   }

//   String config = client.readStringUntil('\n');
//   config.trim();
//   client.stop();

//   int zonePosition = config.indexOf("&Zone=");
//   SensorNumber = config.substring(config.indexOf("Sensor=") + 7, zonePosition).toInt();
//   ZoneNumber = config.substring(zonePosition + 6).toInt();
// }

//Connecting to server pico
// void connectToServer(){
  
//   while(WiFi.status() != WL_CONNECTED) {
//     Serial.println("Attempting to connect to Server");
//     display.clearDisplay();                 //clears OLED screen 
//     display.setCursor(0,20);
//     display.println("Attempting to connect");
//      display.setCursor(0,30);
//     display.println("to server ...."); 
//     display.display();
//     delay(500);
//   }
//   Serial.println();
//   Serial.print("Connected to server IP Address (AP): "); 
//   Serial.println(WiFi.localIP());

//   getConfigDetails();

//   display.clearDisplay();                 //clears OLED screen 
//   display.setCursor(0,5);
//   display.print("Sensor No: ");
//   display.println(String(SensorNumber));
//   display.print("Zone No: ");
//   display.println(String(ZoneNumber));
//   display.setCursor(0,15);

//   display.setCursor(0,35);
//   display.println("Connected to server");
//   display.setCursor(0,45);
//   display.print("@IP: ");
//   display.println(F(host));
//   display.display();
// }

String getTimeString() {
  time_t currentTime = time(NULL);
  struct tm *timeInfo = localtime(&currentTime);

  char timeString[9];
  strftime(timeString, sizeof(timeString), "%H:%M:%S", timeInfo);

  return String(timeString);
}

// void sendHTTPSensorData() {
//   //if disconnected loop until reconnected
//   while (!client.connected()) {
//     Serial.print("Attempting connection...");
//     if (client.connect(host,80)) {
//       Serial.println("connected");
//     } else {
//       Serial.println(" try again in 500 ms");
//       delay(500); //wait 5ms before trying again
//     }
//   }
//   client.print("GET /");
//   client.print(sensorData);
//   client.println(" HTTP/1.1");
//   client.print("Host: ");
//   client.println(host);
//   client.println("Connection: close");
//   client.println();
//   delay(500);
//   client.stop();                             //stop client
// }

void structureSensorData() {
  Serial.println("Structuring data request");
  sensorData  = "sensor?Sensor=" + String(SensorNumber);
  sensorData += "&zone=" + String(ZoneNumber);
  sensorData += "&temp=" + String(temp);
  sensorData += "&sound=" + String(sound);
  sensorData += "&light=" + String(rgbc[0]) + "," + String(rgbc[1]) + "," + String(rgbc[2]) + "," +  String(rgbc[3]);
  sensorData += "&accessed=" + String(objectAccessed);
  sensorData += "&time=" + getTimeString();

  Serial.println("...Information to be posted: "+sensorData);
}

void resetDisplay(int cursor) {
  display.clearDisplay();                 //clear OLED screen
  display.setTextSize(1);                 //Normal 1:1 pixel scale
  display.setTextColor(SSD1306_WHITE);    //Draw white text
  display.setCursor(0,cursor);                 //Start at top-left corner (Col=0, Row=0)
}

void setupWifi() {
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    lastWiFiAttempt = millis();
    Serial.println("Wi-Fi connection started");
}

// Keep the network connection alive without an endless reconnect loop.
// MQTT library calls can still block briefly during an individual attempt.
void maintainConnectivity() {
    if (WiFi.status() != WL_CONNECTED) {
        if (millis() - lastWiFiAttempt >= WIFI_RETRY_MS) {
            lastWiFiAttempt = millis();
            Serial.println("Retrying Wi-Fi...");
            WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
        }
        return;
    }
    if (client.connected()) {
        client.loop();
        return;
    }
    if (millis() - lastMQTTAttempt < MQTT_RETRY_MS) return;
    lastMQTTAttempt = millis();
    Serial.println("Attempting MQTT connection...");
    if (client.connect("Team1-CombinedMobilePico", MQTT_USERNAME, MQTT_KEY)) {
        Serial.println("MQTT connected");
        locationNeedsPublish = true;
    } else {
        Serial.print("MQTT connection failed: ");
        Serial.println(client.state());
    }
}

void reconnectMQTT() {
    // Retained as a compatibility wrapper; retries are now handled in loop().
    maintainConnectivity();
}

// Preserve the original environmental payload and its two-second publish rate.
// Localisation is sent separately, so the existing sensor format stays intact.
void sendDataToServer() {
    if (millis() - lastPush < 2000) return;
    if (!client.connected()) return;
    String payload = sensorData;
    payload.trim();
    if (client.publish(dataFeedPath, payload.c_str())) {
        lastPush = millis();
    } else {
        Serial.println("Environmental MQTT publish failed");
    }
}
