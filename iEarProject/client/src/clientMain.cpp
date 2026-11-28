#include <Arduino.h>
#include "BH1745NUC.h"          //light measurement sensor library
#include <PDM.h>
#include "SPI.h"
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

#define RAD_TO_DEGREES 57.2957795131

//define PDM mic parameters
#define BIT_PER_SAMPLE 16

//-- defines OLED screen dimensions ---
#define SCREEN_WIDTH 128 // OLED display width, in pixels
#define SCREEN_HEIGHT 64 // OLED display height, in pixels
#define OLED_RESET    -1 // Reset pin # 
#define SCREEN_ADDRESS 0x3C //OLED I2C address
#define NEW_GAS_MEAS (BME68X_GASM_VALID_MSK | BME68X_HEAT_STAB_MSK | BME68X_NEW_DATA_MSK)
#define pin28 28

#define RED_BUTTON 12
#define BLACK_BUTTON 13

bool pressedRed   = true;
bool pressedBlack = false;
bool feedChangePending = false;
bool refillFlag = false;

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

const char* ssid      = "phone";
const char* password  = "lelelele";

// MQTT Broker Configuration
const char* mqttServer      = "io.adafruit.com"; 
const int mqttPort          = 1883;
const char* mqttUsername    = "group1SLS";
const char* mqttKey         = "aio_kxpe75cERGyGBHt5LT6M3JBp1Pa4";

String dataFeedPath = "group1SLS/feeds/data";
String mqttClientId;

WiFiClient espClient;
PubSubClient client(espClient);

String sensorData;                     //variable to hold sensor data for posting
String tiltData;

float  temp, sound;
unsigned short rgbc[4];
bool objectAccessed;

int ZoneNumber = 1; //Going to be found using localisation code

unsigned long int lastPush = millis();
int pushInterval = 4000;
unsigned long int lastTiltPush = millis();
int tiltPushInterval = 2000;
unsigned long int lastRefill = millis();
int refillCooldown= 2000;


//initialize gyroscope values
float gyroRateX = 0.0;
float gyroRateY = 0.0;
float gyroRateZ = 0.0;
float gyroRate = 0.0;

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
sfe_lsm_data_t accelData;
sfe_lsm_data_t gyroData;

//declare the functions implemented in program
void structureData();
void readLightMeasurements();
void readClimateValues();
void onPDMdata();
void getSoundSample();
void resetDisplay(int);
void initialiseSensors();
void calibrateGyro();
void display3DGyroValues();
void setupWifi();
void reconnectMQTT();
void sendClimateData();
void sendTiltData(String);
float getAccAngleX();
void readIMU();
void computeTiltAndGyro();
void redButtonPressed();
void blackButtonPressed();
void setDataFeed(String feed);

void setup() {
    Serial.begin(115200);
    Wire.begin();

    pinMode(RED_BUTTON, INPUT);
    pinMode(BLACK_BUTTON, INPUT);

    attachInterrupt(RED_BUTTON, redButtonPressed, CHANGE);
    attachInterrupt(BLACK_BUTTON, blackButtonPressed, CHANGE);
    
    Serial.println();
    delay(10);

    if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
        Serial.println(F("SSD1306 allocation failed; check wiring and I2C address."));
        while (true) {
            delay(1000);
        }
    }

    resetDisplay(0);
    delay(1000);
    display.clearDisplay();
    setupWifi();
    mqttClientId = WiFi.macAddress();
    mqttClientId.replace(":", "");
    mqttClientId = "studio2-" + mqttClientId;
    initialiseSensors();

    client.setServer(mqttServer, mqttPort);
    
    resetDisplay(0);
    readClimateValues();
    getSoundSample();
    readLightMeasurements();
    delay(2000);
}

void loop() {
    resetDisplay(0);
    String mode = pressedRed ? "Sensor" : "Cup";
    display.println("Current mode: " + mode);
    display.setCursor(0,15);
    display.println("Red: Sensor mode");
    display.setCursor(0,30);
    display.println("Black: Cup mode");
    display.setCursor(0,45);
    display.println("Black while in cup   mode: Refill");
    display.display();
    client.loop();
    if (feedChangePending) {
        noInterrupts();
        bool redMode = pressedRed;
        feedChangePending = false;
        interrupts();
        setDataFeed(redMode ? "data" : "tilt");
    }
    if (pressedRed) {
        readClimateValues();
        getSoundSample();
        readLightMeasurements();

        structureData();

        display3DGyroValues();
        display.display();
        sendClimateData();
    } else {
        computeTiltAndGyro();
        sendTiltData(tiltData);
    }
    delay(100);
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

    // Serial.print("GyroX: ");
    // Serial.print(gyroX);
    // Serial.println(" deg/s");
 
    // Serial.print("GyroY: ");
    // Serial.print(gyroY);
    // Serial.println(" deg/s");

    // Serial.print("GyroZ: ");
    // Serial.print(gyroZ);
    // Serial.println(" deg/s");

    // Serial.println();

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
  int i = 0;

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
        // Serial.print(String(temp) + ", ");
        prev_temp = data.temperature-4.49;
        // display.setCursor(0,0);
        // display.print("Temperature: ");
        // display.print(String(temp));
        // display.println(F("'C"));
      }
    }

    while (nFieldsLeft);
  }
//   else // If no data is found
//   {
//     if (prev_temp){
//         display.print("Temperature: ");
//         display.print(String(prev_temp));
//         display.println(F("'C"));
//     }
//     else {
//         display.setCursor(0,0);
//         display.println("Temperature: No data!");
//     }
//   }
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
    // Serial.write("Red = ");
    // Serial.print(rgbc[0]);
    // Serial.write(" Green = ");
    // Serial.print(rgbc[1]);
    // Serial.write(" Blue = ");
    // Serial.print(rgbc[2]);
    // Serial.write(" Clear = ");
    // Serial.println(rgbc[3]);  

    //display light values in OLED display
    // display.setCursor(0,20);
    // display.println(F("Light measurements.."));
    // display.print(F("Red:   "));
    // display.println(String(rgbc[0]));
    // display.print(F("Green: "));
    // display.println(String(rgbc[1]));
    // display.print(F("Blue:  "));
    // display.println(String(rgbc[2]));
    // display.print(F("Clear: "));
    // display.println(String(rgbc[3]));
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
        // display.setCursor(0, 10);
        // display.print(F("Sound level: "));
        // display.println(rmsValue);
    }
}

void structureData() {
//   Serial.println("Structuring data request");
  sensorData = "?zone=" + String(ZoneNumber);
  sensorData += "&temperatureC=" + String(temp);
  sensorData += "&soundLevel=" + String(sound);
  sensorData += "&light=" + String(rgbc[0]) + "," + String(rgbc[1]) + "," + String(rgbc[2]) + "," +  String(rgbc[3]);
  sensorData += "&objectAccessed=" + String(objectAccessed); //Remove objectAccessed

//   Serial.println("...Information to be posted: "+sensorData);
}

void resetDisplay(int cursor) {
  display.clearDisplay();                 //clear OLED screen
  display.setTextSize(1);                 //Normal 1:1 pixel scale
  display.setTextColor(SSD1306_WHITE);    //Draw white text
  display.setCursor(0,cursor);                 //Start at top-left corner (Col=0, Row=0)
}

void setupWifi() {
    delay(10);
    display.clearDisplay();
    display.setCursor(0,0);
    display.println("Connecting to WiFi...");
    display.display();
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

    Serial.println("");
    Serial.println("WiFi connected!");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
}

void reconnectMQTT() {
    while (!client.connected()) {
        Serial.print("MQTT disconnected, state=");
        Serial.print(client.state());
        Serial.print(", WiFi status=");
        Serial.println(WiFi.status());
        Serial.print("Attempting MQTT connection...");
        if (client.connect(mqttClientId.c_str(), mqttUsername, mqttKey)) {
            Serial.println("Connected to Adafruit");
        } else {
            Serial.print("Failed, rc=");
            Serial.print(client.state());
            Serial.println(" trying again in 5 seconds");
            delay(5000);
        }
    }
}

void sendClimateData() {
    if (WiFi.status() != WL_CONNECTED) setupWifi();
    if (!client.connected()) reconnectMQTT();

    if (millis() - lastPush > pushInterval) {
        String payload = String(sensorData);
        payload.trim();
        client.publish(dataFeedPath.c_str(), payload.c_str());
        lastPush = millis();
        Serial.println("Sent sensorData: " + sensorData);
    }
}

void sendTiltData(String data) {
    if (WiFi.status() != WL_CONNECTED) setupWifi();
    if (!client.connected()) reconnectMQTT();    

    if (millis() - lastTiltPush > tiltPushInterval) {
        if (refillFlag) {
            data = "-1";
            refillFlag = false;
        }
        String payload = String(data);
        payload.trim();
        client.publish(dataFeedPath.c_str(), payload.c_str());
        lastTiltPush = millis();
        Serial.println("Sent tiltData: " + data);
    }
}

void computeTiltAndGyro() {
    readIMU();
    gyroX = gyroData.xData - gOffX;
    gyroY = gyroData.yData - gOffY;
    gyroZ = gyroData.zData - gOffZ;

    gyroRateX = (gyroX/131.0)*0.01745329252;
    gyroRateY = (gyroY/131.0)*0.01745329252;
    gyroRateZ = (gyroZ/131.0)*0.01745329252;

    gyroRate = sqrt(sq(gyroRateX)+sq(gyroRateX)+sq(gyroRateX));

    float accelAngle = getAccAngleX()*RAD_TO_DEG + 180.0;
    float radAngle = (PI/180.0)*accelAngle;
    String angleStr = String(accelAngle, 1);
    String radStr = String(radAngle,2);

    tiltData = angleStr;

    // Serial.print("Tilt Angle: ");
    // Serial.print(angleStr);
    // Serial.print(" deg");
    // Serial.print(" = ");
    // Serial.print(radStr);
    // Serial.println(" radians");
    
    // Serial.print("GryoX: ");
    // Serial.print(gyroRateX);
    // Serial.print(" GryoY: ");
    // Serial.print(gyroRateY);
    // Serial.print(" GryoZ: ");
    // Serial.print(gyroRateZ);
    // Serial.print(" GryoVector: ");
    // Serial.println(gyroRate);

    // display.setCursor(0,0);
    // display.print(F("Tilt angle: "));
    // display.print(angleStr);
    // display.println(F(" deg"));
    // display.print(F("Tilt angle: "));
    // display.print(radStr);
    // display.println(F(" rad"));

    // display.setCursor(0,25);
    // display.print(F("GyroX: "));
    // display.println(String(gyroRateX));
    // display.print(F("GyroY: "));
    // display.println(String(gyroRateY));
    // display.print(F("GyroZ: "));
    // display.println(String(gyroRateZ));
    // display.println(F(""));
    // display.print(F("GyroVector: "));
    // display.println(String(gyroRate));

    // display.display();
}

float getAccAngleX() {
    float ang = atan2(accelData.yData,accelData.zData);
    return ang;
}

void readIMU() {
    if (myLSM.checkStatus()) {
        myLSM.getAccel(&accelData);
        myLSM.getGyro(&gyroData);
    }
}

//Sensor mode
void redButtonPressed() {
    if (!pressedRed) {
        pressedRed = true;
        pressedBlack = false;
        feedChangePending = true;
    }
}

//Cup mode
void blackButtonPressed() {
    if (!pressedBlack) {
        pressedRed = false;
        pressedBlack = true;
        feedChangePending = true;
        lastRefill = millis();
        return;
    } else if (millis() - lastRefill > refillCooldown) {
        refillFlag = true;
        lastRefill = millis();
    }
}

void setDataFeed(String feed) {
    dataFeedPath = "group1SLS/feeds/" + feed;
    Serial.println("Set feed path to: " + feed);
}
