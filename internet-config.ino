void handleWiFi() {
  static unsigned long lastWiFiCheck = 0;
  if (millis() - lastWiFiCheck < 5000) return; // cek WiFi tiap 5 detik
  lastWiFiCheck = millis();

  if (WiFi.status() != WL_CONNECTED) {
    if (!hasTriedReconnect) {
      digitalWrite(LED_READY, LOW);
      Serial.println("\n======= STATUS WIFI: TERPUTUS =======");
      Serial.println("[INFO] WiFi terputus. Mencoba reconnect...");

      if (!connectToWiFi()) {
        digitalWrite(LED_READY, LOW);
        Serial.println("[INFO] Reconnect gagal. Mengaktifkan mode Access Point...");
        setupAPMode();
      } else {
        Serial.println("[INFO] WiFi berhasil reconnect.");
      }

      wifiStartTime = millis();
      server.on("/", handleRoot);
      server.on("/update", handleUpdate);
      server.begin();

      Serial.print("IP Address: ");
      Serial.println(WiFi.localIP());
      Serial.println("=====================================");
      hasTriedReconnect = true;
    }
  } else {
    // WiFi tersambung
    if (hasTriedReconnect) {
      Serial.println("\n======= STATUS WIFI: TERSAMBUNG =======");
      Serial.print("IP Address: ");
      Serial.println(WiFi.localIP());
      Serial.println("======================================");
      wifiStartTime = millis();
      hasTriedReconnect = false;
    }
  }
}

void handleWiFiTimeout() {
  if (!isAPMode && WiFi.status() != WL_CONNECTED && !restartScheduled) {
    if (millis() - wifiStartTime >= 3600000) {
      Serial.println("\n======= PERINGATAN WIFI TIMEOUT =======");
      Serial.println("WiFi tidak tersambung > 1 jam. Restart ESP...");
      restartScheduled = true;
      ESP.restart();
    }
  }

  // Reset timer jika WiFi kembali
  if (!isAPMode && WiFi.status() == WL_CONNECTED) {
    wifiStartTime = millis();
    restartScheduled = false;
  }
}

void handleFirebaseToken() {
  static unsigned long lastTokenCheck = 0;
  if (millis() - lastTokenCheck < 60000) return; // cek token tiap 1 menit
  lastTokenCheck = millis();

  if (Firebase.isTokenExpired()) {
    Firebase.refreshToken(&config);
    Serial.println("\n======= TOKEN FIREBASE =======");
    Serial.println("Token Firebase diperbarui.");
    Serial.println("==============================");
  }
}

void handleMainCode() {
  if (WiFi.status() == WL_CONNECTED && !Firebase.isTokenExpired()) {
    mainCode();
    digitalWrite(LED_READY, HIGH);
  } else {
    digitalWrite(LED_READY, LOW);
  }
}

bool updateDateTime(String &pathTanggal, String &pathJam) {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) return false;

  char tanggalBuffer[11];
  strftime(tanggalBuffer, sizeof(tanggalBuffer), "%d-%m-%Y", &timeinfo);
  pathTanggal = String(tanggalBuffer);

  char jamBuffer[9];
  strftime(jamBuffer, sizeof(jamBuffer), "%H:%M:%S", &timeinfo);
  pathJam = String(jamBuffer);
  return true;
}

// Cek dan proses update WiFi
void checkWifiUpdate() {
  if (getWifiUpdate()) {
    Serial.println("🔁 Wi-Fi update, restart 3 detik...");
    vTaskDelay(3000 / portTICK_PERIOD_MS);
    ESP.restart();
  }
}

// Kirim data ke Firebase tiap interval
void sendFirebaseIfDue(unsigned long currMillis) {
  if (currMillis - prevSendMillis >= sendInterval) {
    prevSendMillis = currMillis;
    sendDataToFirebase(
      String(ambientTemp, 2),
      String(objectTemp, 2),
      String(speed, 2),
      String(heartRateValid ? hrFiltered : 0),
      String(SPO2Valid ? spo2Filtered : 0)
    );
  }
}

// Event tombol START
void handleButtonEvent(const String &pathTanggal, const String &pathJam) {
  if (startPressed && !isActive && isReady) {
    beepBuzzer(1, 1000, 0);
    timeStartRun = pathTanggal + " " + pathJam;
    startPressed = false;
    digitalWrite(LED_RUN, HIGH);
    isActive  = true;
    wasActive = true;
    resetData();
    Serial.println("▶️ MULAI BERLARI");
  }else if (startPressed && isActive && isReady){
    
    beepBuzzer(2, 100, 100);
    startPressed = false;
    digitalWrite(LED_RUN, LOW);
    timeStopRun = pathTanggal + " " + pathJam;
    isActive = false;
    isReady  = false;
    Serial.println("⏹️ BERHENTI BERLARI");
    
    if (wasActive) {
      hitungRata();
      wasActive = false;
    }
    resetReadyToFalse();
  }
}

void hitungRata() {
  float avgHeartRate = (countHeartRate > 0) ? (sumHeartRate / countHeartRate) : 0;
  float avgSpo2      = (countSpo2 > 0) ? (sumSpo2 / countSpo2) : 0;
  float avgAmbient   = (countAmbient > 0) ? (sumAmbient / countAmbient) : 0;
  float avgObject    = (countObject > 0) ? (sumObject / countObject) : 0;
  float avgSpeedMs   = (countSpeedMs > 0) ? (sumSpeedMs / countSpeedMs) : 0;
  float avgSpeedKmh  = (countSpeedKmh > 0) ? (sumSpeedKmh / countSpeedKmh) : 0;

  // Tampilkan hasil
  Serial.println("=== HASIL RATA-RATA ===");
  Serial.print("Heart Rate: "); Serial.print(avgHeartRate, 2); Serial.println(" bpm");
  Serial.print("SpO2: "); Serial.print(avgSpo2, 2); Serial.println(" %");
  Serial.print("Ambient: "); Serial.print(avgAmbient, 2); Serial.print(" °C | ");
  Serial.print("Object: "); Serial.print(avgObject, 2); Serial.println(" °C");
  Serial.print("Kecepatan: "); Serial.print(avgSpeedMs, 2); Serial.print(" m/s | ");
    
  sendDataRecordToFirebase(
    String(avgAmbient, 2),
    String(avgObject, 2),
    String(avgSpeedMs, 2),
    String(avgHeartRate, 2),
    String(avgSpo2, 2)
  );

  Serial.println("=======================");
}

// Akumulasi data sensor saat aktif
void accumulateData() {
  if (!isActive) return;

  if (heartRate >= 60 && heartRate <= 130) { sumHeartRate += heartRate; countHeartRate++; }
  if (spo2 >= 60 && spo2 <= 100)          { sumSpo2      += spo2;       countSpo2++; }
  if (ambientTemp != 0)                   { sumAmbient   += ambientTemp; countAmbient++; }
  if (objectTemp  != 0)                   { sumObject    += objectTemp;  countObject++; }
  if (speed       != 0)                   { sumSpeedMs   += speed;       countSpeedMs++; }
}

void mainCode() {
  unsigned long currMillis = millis();
  String pathTanggal, pathJam;

  // Update waktu
  if (!updateDateTime(pathTanggal, pathJam)) {
    Serial.println("❌ Gagal NTP, restart 3 detik...");
    vTaskDelay(3000 / portTICK_PERIOD_MS);
    ESP.restart();
  }

  // Simpan global path
  fullPath       = "/data/history/" + pathTanggal + "/" + pathJam;
  fullPathRecord = "/data/record/history-run/" + pathTanggal + "/" + pathJam;
  timeWifiConnectedReport = pathTanggal + " " + pathJam;
  sendActiveWifi(timeWifiConnectedReport);

  // 1. Cek update WiFi
  checkWifiUpdate();

  if(!isActive){
    getReadyToRun();
  }
  
  sendFirebaseIfDue(currMillis);

  handleButtonEvent(pathTanggal, pathJam);

  // 5. Akumulasi data
  accumulateData();
}


void resetData() {
  sumHeartRate = sumSpo2 = sumAmbient = sumObject = sumSpeedMs = sumSpeedKmh  = 0;
  countHeartRate = countSpo2 = countAmbient = countObject = countSpeedMs = countSpeedKmh  = 0;
}

void beepBuzzer(int count, int duration, int gap) {
  for (int i = 0; i < count; i++) {
    digitalWrite(BUZZER, HIGH);
    vTaskDelay(duration / portTICK_PERIOD_MS);
    digitalWrite(BUZZER, LOW);
    if (i < count - 1) vTaskDelay(gap / portTICK_PERIOD_MS);
  }
}
