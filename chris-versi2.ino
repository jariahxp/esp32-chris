/*
  ESP32 RTOS skeleton
  - 4 tasks: taskWifi, taskSensor1, taskSensor2, taskDebug
  - Tasks kosong (placeholder) — tambahkan logika Anda di bagian yang diberi komentar
  - Compile dengan board ESP32 (Arduino core)
*/

#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include "addons/TokenHelper.h"
#include "addons/RTDBHelper.h"
#include <DFRobot_MAX30102.h>
#include <Adafruit_MLX90614.h>
#include "I2Cdev.h"
#include "MPU6050_6Axis_MotionApps20.h"
#include <WebServer.h>
#include <EEPROM.h>
#include "time.h"

#define API_KEY "AIzaSyD5DdsJ_hluqt3aWzwBICtU4VElZDsXMGw"
#define USER_EMAIL "perangkat@gmail.com"
#define USER_PASSWORD "12345678"
#define DATABASE_URL "https://chris-d78bb-default-rtdb.firebaseio.com/"

#define FILTER_SIZE 8
#define EEPROM_SIZE 100
#define SSID_ADDR 0
#define PASS_ADDR 50
#define FILTER_SIZE 8
#define BTN_STOP 39 
#define BTN_START 36  
#define BUZZER 32  
#define LED_READY 33  
#define LED_RUN 25  

// Objek
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

Adafruit_MLX90614 mlx = Adafruit_MLX90614();
DFRobot_MAX30102 particleSensor;
MPU6050 mpu;

WebServer server(80);

// --- CONFIG ---
const char* WIFI_SSID = "shynapp";
const char* WIFI_PASS = "cakiruloye";

// --- Task handles (jika ingin referensi nanti) ---
TaskHandle_t wifiTaskHandle    = NULL;
TaskHandle_t sensor1TaskHandle = NULL;
TaskHandle_t sensor2TaskHandle = NULL;
TaskHandle_t debugTaskHandle   = NULL;

// sensor
double ambientTemp = 0;
double objectTemp  = 0;
int8_t SPO2Valid;       
int8_t heartRateValid;
int32_t heartRate ;  
int32_t spo2;    
int hrFiltered   = 0;
int spo2Filtered = 0;
int heartRateBuffer[FILTER_SIZE] = {0};
int spo2Buffer[FILTER_SIZE] = {0};
int hrIndex = 0;
int spo2Index = 0;
#define EARTH_GRAVITY_MS2 9.80665
bool DMPReady = false;
uint8_t devStatus;
uint16_t packetSize;
uint8_t FIFOBuffer[128];
bool tulis = true;
float speed = 0;
float stepFreq = 0 ;
Quaternion q;
VectorInt16 aa;
VectorInt16 aaWorld;
VectorFloat gravity;
float accMagFiltered = 0;
float accMagPrev = EARTH_GRAVITY_MS2;
#define ALPHA 0.8 
#define STEP_THRESHOLD 0.15   
#define STEP_DELAY 250        
unsigned long lastStepTime = 0;
int stepCount = 0;
unsigned long prevAvgTime = 0;
int stepCountPeriod = 0;
float stepLength = 0.75;  
String basePath = "";
String fullPath = "";
String fullPathRecord = "";
String timeWifiConnectedReport = "";
String timeStartRun = "";
String timeStopRun = "";
bool isActive = false;
bool wasActive  = false; 
bool sendRealtime = false;
bool isReady = false;
float sumHeartRate = 0, sumSpo2 = 0, sumAmbient = 0, sumObject = 0, sumSpeedMs = 0, sumSpeedKmh = 0, sumDistX = 0;
int countHeartRate = 0, countSpo2 = 0, countAmbient = 0, countObject = 0, countSpeedMs = 0, countSpeedKmh = 0, countDistX = 0, countSendData = 0;
const int maxLen = 50;
char ssidStored[maxLen];
char passStored[maxLen];
bool wifiConnected = false;
bool isAPMode = false;
bool hasTriedReconnect = false;
unsigned long wifiStartTime = 0;
bool restartScheduled = false;
unsigned long lastSendTime = 0;

const char* ntpServer = "pool.ntp.org";
const long gmtOffset_sec = 7 * 3600; 
const int daylightOffset_sec = 0;    

const unsigned long interval = 10000;
volatile bool startPressed = false;
volatile bool stopPressed  = false;

unsigned long prevMainMillis = 0;
unsigned long prevSendMillis = 0;
const unsigned long mainInterval = 5;    // 50 ms → sensor & kalkulasi
const unsigned long sendInterval = 1000;  // 1000 ms → kirim Firebase

void taskWifi(void * parameter);
void taskSensor1(void * parameter);
void taskSensor2(void * parameter);
void taskDebug(void * parameter);

void IRAM_ATTR handleStart() {
  if (digitalRead(BTN_START) == LOW) { 
      startPressed = true;
  }
}

void setup() {
  Serial.begin(115200);
  while (!Serial) { delay(10); } // tunggu serial kalau perlu
  Wire.setClock(100000);
  Wire.begin(21, 22);
  Serial.println();
  Serial.println("ESP32 RTOS skeleton starting...");
  pinMode(BTN_STOP, INPUT);   
  pinMode(BTN_START, INPUT); 
  pinMode(BUZZER, OUTPUT);
  pinMode(LED_RUN, OUTPUT);
  pinMode(LED_READY, OUTPUT);
  digitalWrite(LED_RUN, LOW);
  digitalWrite(LED_READY, LOW);
  digitalWrite(BUZZER, LOW);
  EEPROM.begin(EEPROM_SIZE);
  loadWiFiFromEEPROM();
  // Attach Interrupt untuk tombol
  attachInterrupt(digitalPinToInterrupt(BTN_START), handleStart, FALLING);
  // (Optional) Inisialisasi WiFi di setup (bisa juga di dalam taskWifi)
  //WiFi.disconnect(true); // pastikan bersih
  delay(100);

  // --- Buat task FreeRTOS ---
  // Parameter: fungsi, nama task (untuk debug), stack size (kata), priority, handle, core id (-1 = any core)
  xTaskCreatePinnedToCore(
    taskWifi,         // task function
    "TASK_WIFI",      // name
    16384,             // stack size (bytes dikira oleh Arduino core, 4096 cukup untuk WiFi)
    NULL,             // parameter
    1,                // priority (1.. configMAX_PRIORITIES-1)
    &wifiTaskHandle,  // handle
    1                 // core (1 atau 0). Ubah -1 jika tidak ingin pinning
  );

  xTaskCreatePinnedToCore(
    taskSensor1,
    "TASK_SENSOR1",
    8192,
    NULL,
    1,
    &sensor1TaskHandle,
    0
  );

  xTaskCreatePinnedToCore(
    taskSensor2,
    "TASK_SENSOR2",
    8192 ,
    NULL,
    1,
    &sensor2TaskHandle,
    0
  );

  xTaskCreatePinnedToCore(
    taskDebug,
    "TASK_DEBUG",
    2048,
    NULL,
    1,
    &debugTaskHandle,
    1
  );

  Serial.println("Semua task telah dibuat.");
}

void loop() {
  // Kosong — semua kerja dilakukan di tasks (atau boleh gunakan loop jika perlu)
  vTaskDelay(pdMS_TO_TICKS(1000));
}
