void taskSensor1(void * parameter) {
  Serial.println("[TASK_SENSOR1] started");
  // Inisialisasi sensor 1 di sini (pinMode, I2C begin, dsb) jika perlu
  while (!particleSensor.begin()) {
    
    Serial.println("[ERROR] MAX30102 tidak terdeteksi, cek koneksi I2C!");
    delay(3000);
    ESP.restart();
  }
  Serial.println("[INFO] MAX30102 OK");
  particleSensor.sensorConfiguration(
    80,              // LED brightness
    SAMPLEAVG_4,     
    MODE_MULTILED,   
    SAMPLERATE_100,  
    PULSEWIDTH_411,  
    ADCRANGE_16384   
  );
  for (;;) {
    readHeartRateSpO2();
    vTaskDelay(pdMS_TO_TICKS(100));
  }
}

void taskSensor2(void * parameter) {
  Serial.println("[TASK_SENSOR2] started");
  // Inisialisasi sensor 2 di sini
  if (!mlx.begin()) {
    Serial.println("[ERROR] Sensor MLX90614 tidak terdeteksi, cek wiring!");
    delay(3000);
    ESP.restart();
  }
  Serial.println("[INFO] MLX90614 OK");
  Serial.println(F("Initializing MPU6050..."));
  mpu.initialize();
  devStatus = mpu.dmpInitialize();

  if (devStatus == 0) {
    mpu.CalibrateAccel(6);
    mpu.CalibrateGyro(6);
    mpu.setDMPEnabled(true);
    DMPReady = true;
    packetSize = mpu.dmpGetFIFOPacketSize();
    Serial.println(F("MPU Ready"));
  } else {
    Serial.println("MPU gagal");
  }

  for (;;) {
    readMPU();
    readTemperatureMLX();
    vTaskDelay(pdMS_TO_TICKS(50));
  }
}