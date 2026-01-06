void saveWiFiToEEPROM(String ssid, String pass) {
  Serial.println("💾 Menyimpan SSID & Password ke EEPROM...");
  Serial.print("📶 SSID    : ");
  Serial.println(ssid);
  Serial.print("🔑 Password: ");
  Serial.println(pass);

  for (int i = 0; i < maxLen; i++) {
    EEPROM.write(SSID_ADDR + i, i < ssid.length() ? ssid[i] : 0);
    EEPROM.write(PASS_ADDR + i, i < pass.length() ? pass[i] : 0);
  }
  EEPROM.commit();
  Serial.println("✅ Penyimpanan EEPROM berhasil.");
}

void loadWiFiFromEEPROM() {
  for (int i = 0; i < maxLen; i++) {
    ssidStored[i] = EEPROM.read(SSID_ADDR + i);
    passStored[i] = EEPROM.read(PASS_ADDR + i);
  }
  ssidStored[maxLen - 1] = 0;  // Null-terminate
  passStored[maxLen - 1] = 0;
  
  Serial.println();
  Serial.println("📥 Memuat SSID & Password dari EEPROM...");
  Serial.print("📶 SSID tersimpan    : ");
  Serial.println(ssidStored);
  Serial.print("🔑 Password tersimpan: ");
  Serial.println(passStored);
}

bool connectToWiFi() {
  Serial.println();
  Serial.println("=========== MENGHUBUNGKAN KE WIFI ===========");
  Serial.print("📶 SSID : ");
  Serial.println(ssidStored);
  Serial.print("🔑 Password : ");
  Serial.println(passStored);

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssidStored, passStored);

  int attempts = 0;
  Serial.print("🔄 Menghubungkan");
  while (WiFi.status() != WL_CONNECTED && attempts < 60) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    wifiConnected = true;
    Serial.println("\n✅ Terhubung ke WiFi!");
    Serial.print("🌐 IP Address: ");
    Serial.println(WiFi.localIP());
    String ipStr = WiFi.localIP().toString();
    connectFirebase(String(ssidStored), String(passStored), ipStr);  // Lanjut koneksi Firebase
    return true;
  } else {
    Serial.println("\n❌ Gagal terhubung ke WiFi.");
    Serial.println("⚠️  Mengaktifkan Mode AP...");
    wifiConnected = false;
    return false;
  }
}


void setupAPMode() {
  isAPMode = true;
  WiFi.mode(WIFI_AP);
  WiFi.softAP("ESP32-Setup", "12345678");

  Serial.println();
  Serial.println("========== MODE ACCESS POINT ==========");
  Serial.println("📶 Mode Access Point aktif.");
  Serial.print("🔐 SSID       : ");
  Serial.println("ESP32-Setup");
  Serial.print("🔑 Password   : ");
  Serial.println("12345678");
  Serial.print("🌐 Alamat IP  : ");
  Serial.println(WiFi.softAPIP());

  Serial.println("=========== AP MODE AKTIF ============");
  Serial.println();
}
