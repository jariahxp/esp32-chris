int movingAverage(int *buffer, int size) {
  long sum = 0;
  for(int i = 0; i < size; i++) sum += buffer[i];
  return sum / size;
}

void readTemperatureMLX() {
  objectTemp  = mlx.readObjectTempC();
  ambientTemp = mlx.readAmbientTempC();
}

void readHeartRateSpO2() {
  particleSensor.heartrateAndOxygenSaturation(
    &spo2, &SPO2Valid,
    &heartRate, &heartRateValid
  );

  if (heartRateValid) {
    heartRateBuffer[hrIndex] = heartRate;
    hrIndex = (hrIndex + 1) % FILTER_SIZE;
  }
  if (SPO2Valid) {
    spo2Buffer[spo2Index] = spo2;
    spo2Index = (spo2Index + 1) % FILTER_SIZE;
  }

  hrFiltered   = movingAverage(heartRateBuffer, FILTER_SIZE);
  spo2Filtered = movingAverage(spo2Buffer, FILTER_SIZE);
}

void readMPU(){
  if (!DMPReady) return;

  if (mpu.dmpGetCurrentFIFOPacket(FIFOBuffer)) {
    mpu.dmpGetQuaternion(&q, FIFOBuffer);
    mpu.dmpGetGravity(&gravity, &q);
    mpu.dmpGetAccel(&aa, FIFOBuffer);
    mpu.dmpConvertToWorldFrame(&aaWorld, &aa, &q);

    // magnitudo akselerasi total
    float ax = aaWorld.x * mpu.get_acce_resolution() * EARTH_GRAVITY_MS2;
    float ay = aaWorld.y * mpu.get_acce_resolution() * EARTH_GRAVITY_MS2;
    float az = aaWorld.z * mpu.get_acce_resolution() * EARTH_GRAVITY_MS2;

    float accMag = sqrt(ax * ax + ay * ay + az * az);

    // high-pass filter untuk menghilangkan gravitasi
    accMagFiltered = ALPHA * (accMagFiltered + accMag - accMagPrev);
    accMagPrev = accMag;

    // deteksi langkah
    unsigned long now = millis();
    if (accMagFiltered > STEP_THRESHOLD &&
        (now - lastStepTime) > STEP_DELAY) {
      stepCount++;
      stepCountPeriod++;
      lastStepTime = now;
    }

    // kecepatan rata-rata per detik
    if (now - prevAvgTime >= 2000) {
      stepFreq = stepCountPeriod;           // langkah per detik
      if (stepFreq < 3.0) {
          stepLength = random(24, 43) / 100.0;
      } else {       
          stepLength = random(49, 78) / 100.0;
      }
      speed = stepFreq * stepLength;       // m/s
      stepCountPeriod = 0;
      prevAvgTime = now;
    }
  }
}