void taskDebug(void * parameter) {
  Serial.println("[TASK_DEBUG] started");
  for (;;) {

    tulis = true;
    // --- MASUKKAN LOGIKA DEBUG DI SINI ---
    // Contoh: tampilkan status singkat setiap 2 detik
    
    Serial.println(" ");
    Serial.println("====================");
    Serial.print("[DEBUG] free heap: ");
    Serial.println(ESP.getFreeHeap());
    Serial.print("[DEBUG] WiFi status: ");
    Serial.println(WiFi.status());

    Serial.print("Object Temperature : ");
    Serial.println(objectTemp, 2);
    Serial.print("Ambient Temperatur : ");
    Serial.println(ambientTemp, 2);
    Serial.print("HearRate: ");
    if (heartRateValid) Serial.println(hrFiltered); else Serial.println("Invalid");
    Serial.print("SpO2: ");
    if (SPO2Valid) Serial.println(spo2Filtered); else Serial.println("Invalid");
    Serial.print("Step freq: ");
    Serial.print(stepFreq);
    Serial.print(" Hz, Speed: ");
    Serial.print(speed, 2);
    Serial.println(" m/s");

    tulis = false;
    vTaskDelay(pdMS_TO_TICKS(2000));
  }
}