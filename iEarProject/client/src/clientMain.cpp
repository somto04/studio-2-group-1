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
#include <BTstackLib.h>
#include <cmath>
#include <bsec2.h>

// Edge Impulse configuration
#define EIDSP_QUANTIZE_FILTERBANK 0
#define EI_CLASSIFIER_SLICES_PER_MODEL_WINDOW 2

#include <somto04-pico_inferencing.h>

// Microphone inference slice size
#define EI_CLASSIFIER_SLICE_SIZE (EI_CLASSIFIER_RAW_SAMPLE_COUNT / EI_CLASSIFIER_SLICES_PER_MODEL_WINDOW)

// Check that the selected model is designed for a microphone
#if !defined(EI_CLASSIFIER_SENSOR) || EI_CLASSIFIER_SENSOR != EI_CLASSIFIER_SENSOR_MICROPHONE
#error "Invalid model: this Edge Impulse model must use a microphone."
#endif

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

// LED control for C4 a)
// reading; tune these thresholds for the sensor enclosure and room.
const unsigned short AMBIENT_LIGHT_ON_THRESHOLD = 1000;
const float SOUND_ON_THRESHOLD = 100.0f;
const float TILT_ON_ANGLE_DEGREES = 25.0f;
const int LED_MIN_BRIGHTNESS = 20;
const int LED_MAX_BRIGHTNESS = 255;
// Temporary test bypass for C.4 a) leds stuff, make sure this is on true for actual use in the lab when the devices have a zone, however if testing with no zone initialised
// then just set it to false ty :D
const bool LED_REQUIRE_LOCALIZED_ZONE = true;
const int CONTROLLED_ZONE_COUNT = 3;
const int controlledZones[CONTROLLED_ZONE_COUNT] = {1, 2, 3};
#define RED_BUTTON 12
#define BLACK_BUTTON 13

bool pressedRed   = true;
bool pressedBlack = false;
bool feedChangePending = false;
bool refillFlag = false;

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Edge Impulse double-buffer audio recording
typedef struct {
    int16_t *buffers[2];
    uint8_t buf_select;
    volatile uint8_t buf_ready;
    uint32_t buf_count;
    uint32_t n_samples;
} inference_t;

static inference_t inference;

static volatile bool record_ready = false;

static bool debug_nn = false;

static int print_results = -EI_CLASSIFIER_SLICES_PER_MODEL_WINDOW;

String busynessLabel = "Waiting";
float busynessConfidence = 0.0f;
String finalBusyness = "Waiting";

float co2Value = 0.0f;
bool co2Available = false;

const float CO2_BUSY_THRESHOLD = 800.0f;
const float CO2_MID_BUSY_THRESHOLD = 400.0f;

//default number of output channels
static const char channels = 1;

//default PCM output frequency or sample rate
static const int frequency = EI_CLASSIFIER_FREQUENCY;

//Buffer to read samples into, each sample is 16-bits
short sampleBuffer[1024]; //[512]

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

bool tiltLedEnabled = false;
float tiltBrightness = 1.0f;
float rollDegrees = 0.0f;
bool ledMotionDetected = false;
bool ledSoundDetected = false;
bool ledInitialized = false;
unsigned long lastLedSoundMs = 0;
unsigned long lastLedDebugMs = 0;

const char* ssid      = "phone";
const char* password  = "lelelele";

// MQTT Broker Configuration
const char* mqttServer   = "io.adafruit.com"; 
const int mqttPort       = 1883;
const char* mqttUsername = "group1SLS";
const char* mqttKey = "aio_nEqE790clGhfkqz00XUF8pynEbRV";
const char* busynessFeedPath = "group1SLS/feeds/busyness";
String dataFeedPath = "group1SLS/feeds/data";
const char* locationFeedPath = "group1SLS/feeds/localisation";

WiFiClient espClient;
PubSubClient client(espClient);

String sensorData;                     //variable to hold sensor data for posting
String tiltData;

float  temp, sound;
String co2Eqv;
Bsec2 envSensor;
bool bsecReady = false;
unsigned short rgbc[4];
bool objectAccessed;

String mqttClientId;
int ZoneNumber = 0; // No confirmed zone until BLE localisation succeeds

unsigned long int lastPush = millis();
int pushInterval = 8000;
unsigned long int lastTiltPush = millis();
int tiltPushInterval = 2000;
unsigned long int lastRefill = millis();
int refillCooldown= 2000;


// Prevent continuous retry loops from interrupting BLE scanning.
const unsigned long WIFI_RETRY_MS = 10000;
const unsigned long MQTT_RETRY_MS = 5000;
unsigned long lastMQTTAttempt = 0;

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
// UUIDs of  six iBeacons  in B076
const char* beaconUUIDs[6] = {
    "E2C56DB5-DFFB-48D2-B060-D0F5A71096A1",
    "E2C56DB5-DFFB-48D2-B060-D0F5A71096A2",
    "E2C56DB5-DFFB-48D2-B060-D0F5A71096A3",
    "E2C56DB5-DFFB-48D2-B060-D0F5A71096A4",
    "E2C56DB5-DFFB-48D2-B060-D0F5A71096A5",
    "E2C56DB5-DFFB-48D2-B060-D0F5A71096A6"
};

// Average RSSI fingerprints collected during calibration.
// Rows = Zones 1–3; columns = six beacons
const float zoneFingerprints[3][6] = {
    {-70.67f, -67.58f, -79.37f, -80.28f, -77.86f, -68.05f},
    {-75.24f, -68.34f, -72.92f, -75.41f, -70.44f, -73.31f},
    {-77.41f, -74.93f, -64.92f, -68.77f, -68.46f, -77.58f}
};

const unsigned long SAMPLE_WINDOW_MS = 10000;
const unsigned long LOCATION_PUBLISH_MS = 15000;
const int REQUIRED_CONSECUTIVE = 2;

// accumulate RSSI readings from each of the beacons
long rssiSum[6] = {0};
int sampleCount[6] = {0};

unsigned long windowStart = 0;
unsigned long lastLocationPublish = 0;
unsigned long lastCompleteScan = 0;

// Require two consecutive matching predictions before changing zones
int candidateZone = 0;
int consecutiveCount = 0;
bool locationNeedsPublish = false;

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
void updateLedControl();
bool isControlledZone(int zone);
void setupWifi();
void reconnectMQTT();
void sendDataToServer();
void sendTiltData(String);
float getAccAngleX();
void readIMU();
void computeTiltAndGyro();
void redButtonPressed();
void blackButtonPressed();
void setDataFeed(String feed);
void newDataCallback(const bme68xData data, const bsecOutputs outputs, const Bsec2 bsec);
void checkBsecStatus(Bsec2 bsec);
void updateLocalisation();
void publishLocalisation();
int classifyZone(const float currentRSSI[6]);
void advertisementCallback(BLEAdvertisement* adv);
// Edge Impulse functions
void initialiseBusyness();
void processBusyness();
void classifyFinalBusyness();
static int microphoneAudioSignalGetData(size_t offset, size_t length, float *out_ptr);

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

// Compare the current six-beacon fingerprint against the calibrated reference fingerprints using Manhattan distance.
int classifyZone(const float currentRSSI[6]) {
    float smallestDistance = 1000000.0f;
    int predictedZone = 0;

    for (int zone = 0; zone < 3; zone++) {
        float distance = 0;

        for (int beacon = 0; beacon < 6; beacon++) {
            distance += fabsf(
                currentRSSI[beacon] - zoneFingerprints[zone][beacon]
            );
        }

        if (distance < smallestDistance) {
            smallestDistance = distance;
            predictedZone = zone + 1;
        }
    }

    return predictedZone;
}

// Average each beacon's readings before classifying the zone.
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

    // Skip incomplete fingerprints instead of treating missing beacon readings as valid RSSI values.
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

    // Confirm a zone only after two matching predictions.
    if (predicted == candidateZone) {
        consecutiveCount++;
    } else {
        candidateZone = predicted;
        consecutiveCount = 1;
    }

    if (consecutiveCount >= REQUIRED_CONSECUTIVE &&
        predicted != ZoneNumber) {

        ZoneNumber = predicted;
        locationNeedsPublish = true;

        Serial.print("Confirmed zone: ");
        Serial.println(ZoneNumber);
    }
}

// Uses the existing MQTT client and a separate localisation feed.
void publishLocalisation() {
    if (ZoneNumber == 0 || !client.connected()) return;

    if (lastCompleteScan == 0 ||
        millis() - lastCompleteScan > 30000) {
        return;
    }

    if (!locationNeedsPublish &&
        millis() - lastLocationPublish < LOCATION_PUBLISH_MS) {
        return;
    }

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

    pinMode(pin28, OUTPUT);
    analogWrite(pin28, LED_MAX_BRIGHTNESS);
    // The Pico 2 W's built-in status LED is controlled through its wireless chip
    
    pinMode(LED_BUILTIN, OUTPUT);
    digitalWrite(LED_BUILTIN, HIGH);
    delay(300);  // the connected LED should flash at boot. -> tested this and it works :D
    analogWrite(pin28, 0);
    digitalWrite(LED_BUILTIN, LOW);
    ledInitialized = true;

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
    initialiseBusyness();

    client.setServer(mqttServer, mqttPort);
    
    resetDisplay(0);
    readClimateValues();
    getSoundSample();
    readLightMeasurements();
    delay(2000);

    BTstack.setup();
    BTstack.setBLEAdvertisementCallback(advertisementCallback);
    BTstack.bleStartScanning();

    windowStart = millis();

    Serial.println("BLE localisation scanning started");
}

void loop() {
    BTstack.loop();
    updateLocalisation();
    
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

        processBusyness();
        classifyFinalBusyness();
      
        structureData();

        display3DGyroValues();
        display.display();
      
        sendDataToServer();
      
        publishLocalisation();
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

    // A substantial gyro change is treated as motion for the led stuff
    if (abs(gyroX - prevGyroX) > 300 || abs(gyroY - prevGyroY) > 300 || abs(gyroZ - prevGyroZ) > 300) objectAccessed = true;
    ledMotionDetected = objectAccessed;

    // Use gravity direction from the accelerometer as a stable tilt angle.
    sfe_lsm_data_t accelData;
    if (myLSM.getAccel(&accelData)) { // Continue only if the accelerometer returned a reading.
      const float radiansToDegrees = 57.2957795f; // Convert radians to degrees 
      rollDegrees = atan2f(accelData.yData, accelData.zData) * radiansToDegrees; // Calculate roll from the Y and Z acceleration, then convert it to degrees.
      const float absoluteTilt = fabsf(rollDegrees); // Use the tilt magnitude so either direction counts.
      if (absoluteTilt >= TILT_ON_ANGLE_DEGREES) { // Check whether the tilt reached the activation angle (we should tune this in lab if needed)
        tiltLedEnabled = true; // Mark tilt as requesting the LED on.
      } else { // when tilt is below activation angle
        tiltLedEnabled = false; // Clear the tilt request so tilt alone will not turn the LED on.
      } // Finish choosing whether tilt requests the LED on.
      tiltBrightness = constrain( // Calculate tilt brightness and clamp it to the permitted range.
          (absoluteTilt - TILT_ON_ANGLE_DEGREES) / (90.0f - TILT_ON_ANGLE_DEGREES), // Scale the angle above the threshold into a 0-to-1 value, reaching 1 at 90 degrees.
          0.0f, 
          255.0f); // Set the mmin and max allowed brightness scale
    } // Finish processing this accelerometer reading.

    tiltBrightness *= 100;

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
  if (bsecReady && !envSensor.run()) {
    checkBsecStatus(envSensor);
    bsecReady = false;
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
                co2Value = output.signal;
                co2Available = true;
                co2Eqv = String(co2Value, 1);
                Serial.println("\tCO2 Equivalent = " + co2Eqv);
                break;
            default:
                break;
        }
    }
}

void classifyFinalBusyness()
{
    String newClassification = "Waiting";

    if (busynessLabel == "busy")
    {
        newClassification = "Busy";
    }
    else if (busynessLabel == "mid busy")
    {
        if (co2Available && co2Value >= CO2_BUSY_THRESHOLD)
            newClassification = "Busy";
        else
            newClassification = "Moderately busy";
    }
    else if (busynessLabel == "not busy")
    {
        if (!co2Available)
        {
            newClassification = "Not busy";
        }
        else if (co2Value >= CO2_MID_BUSY_THRESHOLD)
        {
            newClassification = "Moderately busy";
        }
        else if (co2Value >= CO2_BUSY_THRESHOLD)
        {
            newClassification = "Busy but quiet";
        }
        else
        {
            newClassification = "Not busy";
        }
    }


    if (newClassification != finalBusyness)
    {
        finalBusyness = newClassification;

        Serial.println("Sound prediction: " + busynessLabel);
        Serial.println("CO2 equivalent: " +
                       (co2Available ? String(co2Value, 1) : "Not available"));
        Serial.println("Final busyness: " + finalBusyness);
    }
}

// Initialise Edge Impulse inference
void initialiseBusyness() {
    Serial.println("Initialising Edge Impulse...");

    run_classifier_init();

    inference.buffers[0] = (int16_t *)malloc(
        EI_CLASSIFIER_SLICE_SIZE * sizeof(int16_t)
    );

    if (inference.buffers[0] == nullptr) {
        Serial.println("Failed to allocate first audio buffer!");
        return;
    }

    inference.buffers[1] = (int16_t *)malloc(
        EI_CLASSIFIER_SLICE_SIZE * sizeof(int16_t)
    );

    if (inference.buffers[1] == nullptr) {
        Serial.println("Failed to allocate second audio buffer!");
        free(inference.buffers[0]);
        inference.buffers[0] = nullptr;
        return;
    }

    inference.buf_select = 0;
    inference.buf_count = 0;
    inference.buf_ready = 0;
    inference.n_samples = EI_CLASSIFIER_SLICE_SIZE;

    record_ready = true;

    Serial.println("Edge Impulse initialised successfully.");
    Serial.print("Model sample frequency: ");
    Serial.println(EI_CLASSIFIER_FREQUENCY);
    Serial.print("Audio slice size: ");
    Serial.println(EI_CLASSIFIER_SLICE_SIZE);
}
// Read audio data from the completed Edge Impulse buffer
static int microphoneAudioSignalGetData(
    size_t offset,
    size_t length,
    float *out_ptr
) {
    numpy::int16_to_float(
        &inference.buffers[inference.buf_select ^ 1][offset],
        out_ptr,
        length
    );

    return 0;
}

// Process a completed audio slice
void processBusyness() {

    // Wait until a complete audio slice is ready
    if (inference.buf_ready == 0) {
        return;
    }

    signal_t signal;

    signal.total_length = EI_CLASSIFIER_SLICE_SIZE;
    signal.get_data = &microphoneAudioSignalGetData;

    ei_impulse_result_t result = {0};

    EI_IMPULSE_ERROR res = run_classifier_continuous(
        &signal,
        &result,
        debug_nn
    );

    if (res != EI_IMPULSE_OK) {
        Serial.print("Edge Impulse error: ");
        Serial.println(res);
    }
    else {

        // Only update the published prediction after a full model window
        if (++print_results >= EI_CLASSIFIER_SLICES_PER_MODEL_WINDOW) {

            float highestConfidence = 0.0f;
            String highestLabel = "Unknown";

            Serial.println("Busyness predictions:");

            for (size_t i = 0; i < EI_CLASSIFIER_LABEL_COUNT; i++) {

                float confidence = result.classification[i].value;

                Serial.print(result.classification[i].label);
                Serial.print(": ");
                Serial.println(confidence * 100.0f);

                if (confidence > highestConfidence) {
                    highestConfidence = confidence;
                    highestLabel = result.classification[i].label;
                }
            }

            busynessLabel = highestLabel;
            busynessConfidence = highestConfidence;

            Serial.print("Detected activity: ");
            Serial.println(busynessLabel);

            Serial.print("Confidence: ");
            Serial.println(busynessConfidence * 100.0f);

            print_results = 0;
        }
    }

    // Allow the next audio slice to be collected
    noInterrupts();
    inference.buf_ready = 0;
    interrupts();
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
}

//Callback function to process the data from the PDM microphone.
//NOTE: This callback is executed as part of an ISR.
//Therefore using `Serial` to print messages inside this function isn't supported.
void onPDMdata() {
    int bytesAvailable = PDM.available();

    if (bytesAvailable <= 0) {
        return;
    }

    if (bytesAvailable > sizeof(sampleBuffer)) {
        bytesAvailable = sizeof(sampleBuffer);
    }

    int bytesRead = PDM.read(
        (char *)&sampleBuffer[0],
        bytesAvailable
    );

    if (bytesRead <= 0) {
        return;
    }

    // Keep the original RMS sound measurement
    samplesRead = bytesRead / sizeof(int16_t);

    // Also collect audio for Edge Impulse
    if (record_ready && inference.buf_ready == 0) {
        for (int i = 0; i < samplesRead; i++) {

            inference.buffers[inference.buf_select][inference.buf_count++] =
                sampleBuffer[i];

            if (inference.buf_count >= inference.n_samples) {

                inference.buf_select ^= 1;
                inference.buf_count = 0;
                inference.buf_ready = 1;

                break;
            }
        }
    }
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
        ledSoundDetected = rmsValue >= SOUND_ON_THRESHOLD;
        lastLedSoundMs = millis();
        samplesRead = 0;  //clear the read count
    }
}

bool isControlledZone(int zone) {
    for (int i = 0; i < CONTROLLED_ZONE_COUNT; ++i) {
        if (controlledZones[i] == zone) return true;
    }
    return false;
}

void updateLedControl() {
    if (!ledInitialized) return;

    if (millis() - lastLedSoundMs > 1000) {
        ledSoundDetected = false;
    }

    const bool zoneSelected = !LED_REQUIRE_LOCALIZED_ZONE || isControlledZone(ZoneNumber);
    const bool dimRoom = rgbc[3] < AMBIENT_LIGHT_ON_THRESHOLD;
    const bool autoTurnOn = dimRoom && (ledMotionDetected || ledSoundDetected);
    const bool ledOn = zoneSelected && (tiltLedEnabled || autoTurnOn);

    // Ambient light dims the output as the room approaches the configured
    // turn-on threshold; tilt sets the requested level when tilt is active.
    int brightness = LED_MAX_BRIGHTNESS;
    if (dimRoom) {
        brightness = map(rgbc[3], 0, AMBIENT_LIGHT_ON_THRESHOLD, LED_MAX_BRIGHTNESS, LED_MIN_BRIGHTNESS);
    } else {
        brightness = LED_MIN_BRIGHTNESS;
    }
    if (tiltLedEnabled) {
        brightness = (int)(LED_MIN_BRIGHTNESS + tiltBrightness * (brightness - LED_MIN_BRIGHTNESS));
    }

    analogWrite(pin28, ledOn ? constrain(brightness, 0, LED_MAX_BRIGHTNESS) : 0);
   
    digitalWrite(LED_BUILTIN, ledOn ? HIGH : LOW);

    // Report the inputs and final output once per second to help tune thresholds.
    if (millis() - lastLedDebugMs >= 1000) {
        lastLedDebugMs = millis();
        Serial.print("LED zone=");
        Serial.print(ZoneNumber);
        Serial.print(" clear=");
        Serial.print(rgbc[3]);
        Serial.print(" soundRMS=");
        Serial.print(sound);
        Serial.print(" motion=");
        Serial.print(ledMotionDetected);
        Serial.print(" tilt=");
        Serial.print(tiltLedEnabled);
        Serial.print(" soundTrigger=");
        Serial.print(ledSoundDetected);
        Serial.print(" on=");
        Serial.print(ledOn);
        Serial.print(" pwm=");
        Serial.println(ledOn ? constrain(brightness, 0, LED_MAX_BRIGHTNESS) : 0);
    }
}

void structureData() {
  sensorData = "?zone=" + String(ZoneNumber);
  sensorData += "&temperatureC=" + String(temp);
  sensorData += "&soundLevel=" + String(sound);
  sensorData += "&light=" + String(rgbc[0]) + "," + String(rgbc[1]) + "," + String(rgbc[2]) + "," +  String(rgbc[3]);
  sensorData += "&objectAccessed=" + String(objectAccessed);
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

    Serial.println("WiFi connection initiated.");
}

void reconnectMQTT() {
    // Only attempt MQTT when Wi-Fi is available.
    if (WiFi.status() != WL_CONNECTED) return;
    if (client.connected()) return;

    // Retry every five seconds instead  of blocking BLE scanning.
    if (millis() - lastMQTTAttempt < MQTT_RETRY_MS) return;

    lastMQTTAttempt = millis();

    Serial.print("Attempting MQTT connection...");

    if (client.connect(mqttClientId.c_str(), mqttUsername, mqttKey)) {
        Serial.println("Connected to Adafruit");

        // Refresh localisation after reconnecting.
        locationNeedsPublish = true;
    } else {
        Serial.print("Failed, rc=");
        Serial.print(client.state());
        Serial.println(" trying again in 5 seconds");
    }
}

void sendDataToServer() {
    if (WiFi.status() != WL_CONNECTED) setupWifi();
    if (!client.connected()) reconnectMQTT();

    if (millis() - lastPush > pushInterval) {
        String payload = String(sensorData);
        payload.trim();
        client.publish(dataFeedPath.c_str(), payload.c_str());
        if (finalBusyness != "Waiting") {
            String busynessPayload = "{";
            busynessPayload += "\"busyness\":\"" + finalBusyness + "\",";
            busynessPayload += "\"confidence\":" + String(busynessConfidence, 3);
            busynessPayload += "}";

            if (client.publish(busynessFeedPath, busynessPayload.c_str())) {
                Serial.println("Final busyness published: " + finalBusyness);
            } else {
                Serial.println("Busyness publishing failed.");
            }
        }
        String zone = String(ZoneNumber);
        String brightness = String(tiltBrightness);
        String state = String(tiltLedEnabled);
        payload = zone + "," + brightness + "," + state;
        client.publish("group1SLS/feeds/leds", payload.c_str());
        lastPush = millis();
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
    lastPush = millis();
    lastRefill = millis();
    lastTiltPush = millis();
}
