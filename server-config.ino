void handleRoot() {
  String html = R"rawliteral(
    <!DOCTYPE html>
    <html lang="id">
    <head>
      <meta charset="UTF-8">
      <meta name="viewport" content="width=device-width, initial-scale=1.0">
      <title>Dashboard WiFi Setup</title>
      <style>
        :root {
          --primary: #007bff;
          --dark: #1e2a38;
          --success: #28a745;
          --danger: #dc3545;
          --warning: #fd7e14;
          --bg: #f0f2f5;
          --white: #ffffff;
        }
        body {
          margin: 0;
          font-family: 'Segoe UI', sans-serif;
          background-color: var(--bg);
          color: var(--dark);
        }
        .dashboard {
          max-width: 600px;
          margin: 50px auto;
          background: var(--white);
          border-radius: 12px;
          padding: 30px;
          box-shadow: 0 4px 12px rgba(0,0,0,0.1);
        }
        h1 {
          text-align: center;
          color: var(--dark);
          margin-bottom: 20px;
        }
        .status-box {
          padding: 15px 20px;
          border-radius: 10px;
          margin-bottom: 25px;
          font-size: 1rem;
          font-weight: 500;
        }
        .connected {
          background-color: #e9f9ee;
          color: var(--success);
          border-left: 5px solid var(--success);
        }
        .disconnected {
          background-color: #fdecea;
          color: var(--danger);
          border-left: 5px solid var(--danger);
        }
        .apmode {
          background-color: #fff3e3;
          color: var(--warning);
          border-left: 5px solid var(--warning);
        }
        form {
          display: flex;
          flex-direction: column;
        }
        label {
          font-weight: 600;
          margin-top: 10px;
        }
        input[type="text"],
        input[type="password"] {
          padding: 12px;
          margin-top: 5px;
          border-radius: 8px;
          border: 1px solid #ccc;
          font-size: 1rem;
        }
        input[type="submit"] {
          background-color: var(--primary);
          color: white;
          font-weight: bold;
          border: none;
          padding: 14px;
          margin-top: 20px;
          border-radius: 8px;
          cursor: pointer;
          transition: background-color 0.3s;
        }
        input[type="submit"]:hover {
          background-color: #0069d9;
        }
        .info-line {
          margin-top: 8px;
          font-size: 0.95rem;
        }
      </style>
    </head>
    <body>
      <div class="dashboard">
        <h1>Dashboard WiFi Setup</h1>
  )rawliteral";

  if (wifiConnected) {
    html += "<div class='status-box connected'>✅ Terhubung ke SSID <strong>" + String(ssidStored) + "</strong><br><div class='info-line'>IP: <strong>" + WiFi.localIP().toString() + "</strong></div></div>";
  } else if (isAPMode) {
    html += "<div class='status-box apmode'>📡 Mode AP Aktif<br><div class='info-line'>SSID: <strong>ESP32-Setup</strong>, Password: <strong>12345678</strong><br>IP: <strong>" + WiFi.softAPIP().toString() + "</strong></div></div>";
  } else {
    html += "<div class='status-box disconnected'>❌ Tidak Terhubung ke Jaringan WiFi</div>";
  }

  html += R"rawliteral(
        <form method='POST' action='/update'>
          <label for='ssid'>SSID Baru</label>
          <input type='text' id='ssid' name='ssid' placeholder='Masukkan SSID' required>
          <label for='password'>Password WiFi</label>
          <input type='password' id='password' name='password' placeholder='Masukkan Password' required>
          <input type='submit' value='Update dan Restart'>
        </form>
      </div>
    </body>
    </html>
  )rawliteral";

  server.send(200, "text/html", html);
}

void handleUpdate() {
  Serial.println();
  Serial.println("========= HANDLE UPDATE WIFI =========");

  if (server.method() == HTTP_POST) {
    String newSSID = server.arg("ssid");
    String newPASS = server.arg("password");

    Serial.println("[INFO] Permintaan POST diterima.");
    Serial.println("[INFO] SSID Baru     : " + newSSID);
    Serial.println("[INFO] Password Baru : " + newPASS);

    saveWiFiToEEPROM(newSSID, newPASS);

    server.send(200, "text/html", "<p>SSID dan Password diperbarui. Restarting...</p>");
    Serial.println("[INFO] Data WiFi disimpan ke EEPROM. ESP akan restart...");
    
    delay(1000);
    ESP.restart();

  } else {
    Serial.println("[WARNING] Method tidak diizinkan: Bukan POST.");
    server.send(405, "text/plain", "Method Not Allowed");
  }

  Serial.println("======================================");
  Serial.println();
}
