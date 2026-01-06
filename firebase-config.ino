void connectFirebase( String ssid, String password, String ip) {
  Serial.println();
  Serial.println("========== MENGHUBUNGKAN KE FIREBASE ==========");

  config.api_key = API_KEY;
  auth.user.email = USER_EMAIL;
  auth.user.password = USER_PASSWORD;
  config.database_url = DATABASE_URL;
  config.token_status_callback = tokenStatusCallback;
  config.max_token_generation_retry = 5;
  config.timeout.serverResponse = 10 * 1000; // default 10 detik, bisa diperpanjang

  fbdo.setResponseSize(4096);
  Firebase.reconnectWiFi(true);
  Firebase.begin(&config, &auth);

  Serial.println("[INFO] Autentikasi Firebase dimulai...");

  Serial.print("[INFO] Menunggu UID pengguna dari token");
  while (auth.token.uid == "") {
    Serial.print(".");
    delay(1000);
  }

  String uid = auth.token.uid.c_str();
  Serial.println();
  Serial.println("[INFO] User UID berhasil diperoleh:");
  Serial.println("User UID : " + uid);
  Serial.println("[INFO] Firebase siap digunakan.");
  sendWifiConfig(ssid, password, ip);
  Serial.println("===============================================");
  Serial.println();
}

bool getWifiUpdate() {
  // Ambil SSID dari Firebase
  if (Firebase.RTDB.getString(&fbdo, "/wifi/config/ssid")) {
    String ssidFromFb = fbdo.stringData();

    // Ambil Password dari Firebase
    if (Firebase.RTDB.getString(&fbdo, "/wifi/config/password")) {
      String passFromFb = fbdo.stringData();

      // Bandingkan dengan yang tersimpan
      if (ssidFromFb != String(ssidStored) || passFromFb != String(passStored)) {
        saveWiFiToEEPROM(ssidFromFb, passFromFb);
        return true;  // Ada perbedaan
      } else {
        return false; // Sama persis
      }
    }
  }
  // Kalau gagal ambil data Firebase
  return false;
}

void sendActiveWifi(String timeActime) {
  String pathConfigWifi = "/wifi/config/LastReportWifiConnected";

  if (Firebase.RTDB.setString(&fbdo, pathConfigWifi, timeActime)) {
    //Serial.println("✅ Wi-Fi Connected updated.");
  } else {
    Serial.println("❌ Failed to update Wi-Fi Connected: " + fbdo.errorReason());
  }
}

void sendWifiConfig(String Ssid, String Password, String LocalIP){
  String pathConfigWifi = "/wifi/config";
  FirebaseJson jsonWifi;
  jsonWifi.set("ssid", Ssid);
  jsonWifi.set("password", Password);
  jsonWifi.set("address", LocalIP);

  if (Firebase.RTDB.setJSON(&fbdo, pathConfigWifi, &jsonWifi)) {
    Serial.println("Wi-Fi Config updated.");
  } else {
    Serial.println("Failed to update Wi-Fi Config : " + fbdo.errorReason());
  }
}

void sendDataRecordToFirebase(String T_Ambient, String T_Object, String SpeedKm, String Heart, String Spo2){
  String pathRecord = "/data/record/realtime-average";
  String pathRecordHistory = fullPathRecord;
  FirebaseJson jsonRecord;
  jsonRecord.set("ambient", T_Ambient);
  jsonRecord.set("object", T_Object);
  jsonRecord.set("speed", SpeedKm);
  jsonRecord.set("heartRate", Heart);
  jsonRecord.set("spo2", Spo2);
  jsonRecord.set("last-update", timeWifiConnectedReport);
  jsonRecord.set("start-run-time", timeStartRun);
  jsonRecord.set("stop-tun-time", timeStopRun);

  // Fungsi retry
  for (int attempt = 1; attempt <= 3; attempt++) {
    if (Firebase.RTDB.setJSON(&fbdo, pathRecord, &jsonRecord)) {
      Serial.println("Record Average Data Updated.");
      break; // Berhasil, keluar dari loop
    } else {
      Serial.println("Attempt " + String(attempt) + " failed to update Record Average Data: " + fbdo.errorReason());
      if (attempt == 3) Serial.println("Giving up after 3 attempts.");
      delay(500); // Delay sebelum retry, bisa disesuaikan
    }
  }

  for (int attempt = 1; attempt <= 3; attempt++) {
    if (Firebase.RTDB.setJSON(&fbdo, pathRecordHistory, &jsonRecord)) {
      Serial.println("Record Average History Data Updated.");
      break; // Berhasil, keluar dari loop
    } else {
      Serial.println("Attempt " + String(attempt) + " failed to update Record Average History Data: " + fbdo.errorReason());
      if (attempt == 3) Serial.println("Giving up after 3 attempts.");
      delay(500); // Delay sebelum retry
    }
  }
}

void sendDataToFirebase(String T_Ambient, String T_Object, String SpeedKm, String Heart, String Spo2) {
  String pathRealtime = "/data/realtime";  // untuk data realtime
  String pathHistory  = fullPath;          // untuk data history (harus ada variabel fullPath global)

  // ------- Buat JSON untuk Realtime -------
  FirebaseJson jsonRealtime;
  jsonRealtime.set("ambient", T_Ambient);
  jsonRealtime.set("object", T_Object);
  jsonRealtime.set("speed", SpeedKm);
  jsonRealtime.set("heartRate", Heart);
  jsonRealtime.set("spo2", Spo2);
  jsonRealtime.set("last-update", timeWifiConnectedReport);

  if (Firebase.RTDB.setJSON(&fbdo, pathRealtime, &jsonRealtime)) {
    Serial.println("Realtime data updated.");
    sendRealtime = false;
  } else {
    Serial.println("Failed to update Realtime: " + fbdo.errorReason());
  }
  countSendData++;

  if (countSendData >= 60){
    // ------- Buat JSON untuk History -------
    FirebaseJson jsonHistory;
    jsonHistory.set("ambient", T_Ambient);
    jsonHistory.set("object", T_Object);
    jsonHistory.set("speed", SpeedKm);
    jsonHistory.set("heartRate", Heart);
    jsonHistory.set("spo2", Spo2);
    jsonHistory.set("last-update", timeWifiConnectedReport);
    if (Firebase.RTDB.setJSON(&fbdo, pathHistory, &jsonHistory)) {
      countSendData = 0;
      //Serial.println("History data saved at: " + pathHistory);
    } else {
      Serial.println("Failed to save History: " + fbdo.errorReason());
    }
  }
}

void resetReadyToFalse() {
  String pathReady = "/action/ready-to-run";

  if (Firebase.RTDB.setBool(&fbdo, pathReady, false)) {
    //Serial.println("✅ Wi-Fi Connected updated.");
  } else {
    Serial.println("❌ Failed to reset: " + fbdo.errorReason());
  }
}

void getReadyToRun() {
  String pathReady = "/action/ready-to-run";

  if (Firebase.RTDB.getBool(&fbdo, pathReady)) {
    if (fbdo.boolData()) {
      isReady = true;
      digitalWrite(BUZZER, HIGH); delay(50); digitalWrite(BUZZER, LOW);
      delay(50);
      digitalWrite(BUZZER, HIGH); delay(50); digitalWrite(BUZZER, LOW);
      delay(50);
      digitalWrite(BUZZER, HIGH); delay(50); digitalWrite(BUZZER, LOW);
      delay(50);
      digitalWrite(BUZZER, HIGH); delay(50); digitalWrite(BUZZER, LOW);
    }else{
      isReady = false;
      startPressed = false;
    }
  } else {
    Serial.print("Gagal membaca ready: ");
    Serial.println(fbdo.errorReason());
  }
}
