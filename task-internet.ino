void taskWifi(void * parameter) {
  Serial.println("[TASK_WIFI] started");
  if (!connectToWiFi()) {
    Serial.println("[WARNING] Gagal terhubung ke WiFi. Beralih ke Mode AP...");
    setupAPMode();
    Serial.println("[INFO] Mode AP Aktif. SSID: Nama_AP");
  } else {
    Serial.println("[INFO] WiFi Terhubung!");
    
    // Sinkronisasi waktu NTP
    configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
    Serial.print("[INFO] Sinkronisasi waktu...");
    struct tm timeinfo;
    while (!getLocalTime(&timeinfo)) {
      Serial.print(".");
      delay(500);
    }
    Serial.println(" OK");
    Serial.print("[INFO] IP Address: ");
    Serial.println(WiFi.localIP());
  }
  // Inisialisasi Web Server
  server.on("/", handleRoot);
  server.on("/update", handleUpdate);
  server.begin();
  Serial.println("[INFO] 🌐 Web server berjalan.");
  Serial.println("Web Server Aktif");

  for (;;) {
    server.handleClient();
    // loop: cek koneksi dan reconnect sederhana
    if (WiFi.status() != WL_CONNECTED) WiFi.reconnect();
    handleWiFi();
    handleWiFiTimeout();
    handleFirebaseToken();
    handleMainCode();

    vTaskDelay(pdMS_TO_TICKS(2000));
  }
}
