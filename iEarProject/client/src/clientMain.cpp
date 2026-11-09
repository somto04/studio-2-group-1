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
#include <bsec2.h>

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

const char* ssid      = "iPhone";
const char* password  = "password";

// MQTT Broker Configuration
const char* mqttServer   = "io.adafruit.com"; 
const int mqttPort       = 1883;
const char* mqttUsername = "group1SLS";
const char* mqttKey = "aio_kxpe75cERGyGBHt5LT6M3JBp1Pa4";

const char* dataFeedPath = "group1SLS/feeds/data";

WiFiClient espClient;
PubSubClient client(espClient);

String sensorData;                     //variable to hold sensor data for posting

float  temp, sound;
String co2Eqv;
Bsec2 envSensor;
bool bsecReady = false;
unsigned short rgbc[4];
bool objectAccessed;

String SensorNumber = "1"; //Change this to random int generation then .c_str()
int ZoneNumber = 1; //Going to be found using localisation code

unsigned long int lastPush = 0;
int pushInterval = 5000; //Push interval (ms)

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
void setupWifi();
void reconnectMQTT();
void sendDataToServer();
void newDataCallback(const bme68xData data, const bsecOutputs outputs, const Bsec2 bsec);
void checkBsecStatus(Bsec2 bsec);

void setup() {
    Serial.begin(115200);
    Wire.begin();
    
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
    readClimateValues();
    getSoundSample();
    readLightMeasurements();

    structureSensorData();
    // sendHTTPSensorData();
    
    display3DGyroValues(); 
    display.display();  

    sendDataToServer();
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

    // Let BSEC configure and read the BME68x so its CO2-equivalent output is available.
    Serial.println("Initializing BME68x/BSEC...");
    if (envSensor.begin(BME68X_I2C_ADDR_LOW, Wire)) {
        bsecSensor sensorList[] = {
            BSEC_OUTPUT_RAW_TEMPERATURE,
            BSEC_OUTPUT_CO2_EQUIVALENT
        };
        if (envSensor.updateSubscription(sensorList, ARRAY_LEN(sensorList), BSEC_SAMPLE_RATE_ULP)) {
            envSensor.attachCallback(newDataCallback);
            bsecReady = true;
            Serial.println("BME68x/BSEC initialized.");
        } else {
            Serial.println("BSEC output subscription failed.");
            checkBsecStatus(envSensor);
        }
    } else {
        Serial.println("BME68x/BSEC initialization failed.");
        checkBsecStatus(envSensor);
    }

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
  if (bsecReady && !envSensor.run()) {
    checkBsecStatus(envSensor);
    bsecReady = false;
  }

  display.setCursor(0,0);
  if (prev_temp) {
    display.print("Temperature: ");
    display.print(String(prev_temp));
    display.println(F("'C"));
  } else {
    display.println("Temperature: No data!");
  }
}

void newDataCallback(const bme68xData data, const bsecOutputs outputs, const Bsec2 bsec){
    if (!outputs.nOutputs){
        return;
    }
    
    Serial.println("BSEC outputs:\n\tTime stamp = " + String((int) (outputs.output[0].time_stamp / INT64_C(1000000))));
    for (uint8_t i = 0; i < outputs.nOutputs; i++){
        const bsecData output  = outputs.output[i];
        switch (output.sensor_id) {
            case BSEC_OUTPUT_RAW_TEMPERATURE:
                temp = output.signal - 4.49f;
                prev_temp = temp;
                Serial.println("\tTemperature = " + String(temp));
                break;
            case BSEC_OUTPUT_CO2_EQUIVALENT:
                co2Eqv = String(output.signal, 1);
                Serial.println("\tCO2 Equivalent = " + co2Eqv);
                break;
            default:
                break;
        }
    }
}

// Print BSEC and BME68x errors without stopping the other sensor readings.
void checkBsecStatus(Bsec2 bsec){
    if (bsec.status < BSEC_OK){
        Serial.println("BSEC error code : " + String(bsec.status));
    }
    else if (bsec.status > BSEC_OK){
        Serial.println("BSEC warning code : " + String(bsec.status));
    }
    if (bsec.sensor.status < BME68X_OK){
        Serial.println("BME68X error code : " + String(bsec.sensor.status));
    }
    else if (bsec.sensor.status > BME68X_OK){
        Serial.println("BME68X warning code : " + String(bsec.sensor.status));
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

void structureData() {
  Serial.println("Structuring data request");
  sensorData = "?zone=" + String(ZoneNumber);
  sensorData += "&temperatureC=" + String(temp);
  sensorData += "&CO2Level=" + String(co2Eqv);
  sensorData += "&soundLevel=" + String(sound);
  sensorData += "&light=" + String(rgbc[0]) + "," + String(rgbc[1]) + "," + String(rgbc[2]) + "," +  String(rgbc[3]);
  sensorData += "&objectAccessed=" + String(objectAccessed); //Remove objectAccessed

  Serial.println("...Information to be posted: "+sensorData);
}

void resetDisplay(int cursor) {
  display.clearDisplay();                 //clear OLED screen
  display.setTextSize(1);                 //Normal 1:1 pixel scale
  display.setTextColor(SSD1306_WHITE);    //Draw white text
  display.setCursor(0,cursor);                 //Start at top-left corner (Col=0, Row=0)
}

//Needs to be changed to include timeout loop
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
        Serial.print("Attempting MQTT connection...");
        
        if (client.connect(SensorNumber.c_str(), mqttUsername, mqttKey)) {
            Serial.println("Connected to Adafruit");
        } else {
            Serial.print("Failed, rc=");
            Serial.print(client.state());
            Serial.println(" trying again in 5 seconds");
            delay(5000);
        }
    }
}

void sendDataToServer() {
    if (millis() - lastPush < pushInterval) return;
    if (WiFi.status() != WL_CONNECTED) setupWifi();
    if (!client.connected()) reconnectMQTT();

    client.loop();
    String payload = String(sensorData);
    payload.trim();
    client.publish(dataFeedPath, payload.c_str());
    lastPush = millis();
}