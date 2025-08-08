#include <WiFi.h>
#include <WebServer.h>
#include <DHT.h>

// Pin Definitions
#define DHTPIN 4
#define DHTTYPE DHT11
#define MOISTURE_PIN 32
#define RELAY_PIN 5

// Global Variables
DHT dht(DHTPIN, DHTTYPE);
WebServer server(80);

const char* ssid = "TECNO CAMON 30S";
const char* password = "100@shanny";

// Login Credentials
const char* loginUser = "Shanny";
const char* loginPass = "@shanny1";

// Sensor Variables
float temperature = 0;
float humidity = 0;
int moisturePercent = 0;
bool autoMode = true;
bool pumpState = false;
bool isAuthenticated = false;
unsigned long lastSensorUpdate = 0;
const long sensorUpdateInterval = 2000; // Update every 2 seconds

void handleRoot();
void handleLogin();
void handleLoginSubmit();
void handleToggle();
void handleAuto();
void handleManual();
void handleStatus();
void handleLogicJS();
void handleDashboard();
void updateSensorData();

void setup() {
  Serial.begin(115200);
  
  // Initialize pins
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW);
  
  // Start DHT sensor
  dht.begin();

  // Connect to WiFi
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
  delay(10000);

  // Setup server routes
  server.on("/", handleRoot);
  server.on("/login", handleLogin);
  server.on("/login-submit", handleLoginSubmit);
  server.on("/dashboard", handleDashboard);
  server.on("/toggle", handleToggle);
  server.on("/auto", handleAuto);
  server.on("/manual", handleManual);
  server.on("/status", handleStatus);
  server.on("/logic.js", handleLogicJS);
  server.begin();
}

void loop() {
  server.handleClient();
  
  // Update sensors at regular intervals
  if (millis() - lastSensorUpdate >= sensorUpdateInterval) {
    updateSensorData();
    lastSensorUpdate = millis();
  }

  // Auto irrigation logic
  if (autoMode && moisturePercent < 30 && !pumpState) {
    digitalWrite(RELAY_PIN, HIGH);
    pumpState = true;
    delay(5000);
    digitalWrite(RELAY_PIN, LOW);
    pumpState = false;
  }
}

void updateSensorData() {
  moisturePercent = map(analogRead(MOISTURE_PIN), 0, 4095, 0, 100);
  temperature = dht.readTemperature();
  humidity = dht.readHumidity();
  
  Serial.print("Moisture: ");
  Serial.print(moisturePercent);
  Serial.print("%, Temp: ");
  Serial.print(temperature);
  Serial.print("°C, Humidity: ");
  Serial.print(humidity);
  Serial.println("%");
}

void handleRoot() {
  if (isAuthenticated) {
    handleDashboard();
  } else {
    handleLogin();
  }
}

void handleLogin() {
  String html = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <title>Login - Adaptive Irrigation</title>
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <style>
        :root {
            --primary: #4a6fa5;
            --primary-light: #6b8cce;
            --danger: #e74c3c;
            --light: #f8f9fa;
            --dark: #343a40;
        }
        
        body {
            font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
            background-color: #f1f5f9;
            display: flex;
            justify-content: center;
            align-items: center;
            height: 100vh;
            margin: 0;
        }
        
        .login-container {
            background: white;
            padding: 2.5rem;
            border-radius: 12px;
            box-shadow: 0 10px 25px rgba(0,0,0,0.1);
            width: 100%;
            max-width: 420px;
        }
        
        h1 {
            color: var(--primary);
            text-align: center;
            margin-bottom: 1.8rem;
            font-size: 1.8rem;
        }
        
        .form-group {
            margin-bottom: 1.5rem;
        }
        
        label {
            display: block;
            margin-bottom: 0.8rem;
            font-weight: 500;
            color: var(--dark);
        }
        
        input {
            width: 100%;
            padding: 0.8rem;
            border: 1px solid #ddd;
            border-radius: 6px;
            font-size: 1rem;
            box-sizing: border-box;
            transition: border-color 0.3s;
        }
        
        input:focus {
            outline: none;
            border-color: var(--primary);
        }
        
        button {
            background-color: var(--primary);
            color: white;
            border: none;
            padding: 0.8rem;
            border-radius: 6px;
            cursor: pointer;
            font-size: 1rem;
            font-weight: 500;
            width: 100%;
            transition: all 0.3s;
        }
        
        button:hover {
            background-color: var(--primary-light);
            transform: translateY(-2px);
        }
        
        .error {
            color: var(--danger);
            text-align: center;
            margin-top: 1.2rem;
            font-weight: 500;
        }
    </style>
</head>
<body>
    <div class="login-container">
        <h1>Adaptive Irrigation System</h1>
        <form id="loginForm" action="/login-submit" method="POST">
            <div class="form-group">
                <label for="username">Username</label>
                <input type="text" id="username" name="username" required>
            </div>
            <div class="form-group">
                <label for="password">Password</label>
                <input type="password" id="password" name="password" required>
            </div>
            <button type="submit">Login</button>
        </form>
        <div id="error" class="error"></div>
    </div>
    <script>
        document.getElementById('loginForm').addEventListener('submit', function(e) {
            e.preventDefault();
            const formData = new FormData(this);
            
            fetch('/login-submit', {
                method: 'POST',
                body: formData
            })
            .then(response => response.text())
            .then(text => {
                if (text === 'success') {
                    window.location.href = '/dashboard';
                } else {
                    document.getElementById('error').textContent = 'Invalid username or password';
                }
            })
            .catch(error => {
                document.getElementById('error').textContent = 'Login failed. Please try again.';
            });
        });
    </script>
</body>
</html>
)rawliteral";
  server.send(200, "text/html", html);
}

void handleLoginSubmit() {
  if (server.hasArg("username") && server.hasArg("password")) {
    String username = server.arg("username");
    String password = server.arg("password");
    
    if (username == loginUser && password == loginPass) {
      isAuthenticated = true;
      server.send(200, "text/plain", "success");
    } else {
      isAuthenticated = false;
      server.send(200, "text/plain", "failure");
    }
  } else {
    server.send(400, "text/plain", "Bad Request");
  }
}

void handleDashboard() {
  if (!isAuthenticated) {
    server.sendHeader("Location", "/login");
    server.send(303);
    return;
  }

  String html = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <title>ESP32 Adaptive Irrigation</title>
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <style>
        :root {
            --primary: #4a6fa5;
            --primary-light: #6b8cce;
            --danger: #e74c3c;
            --success: #2ecc71;
            --light: #f8f9fa;
            --dark: #343a40;
            --gray: #6c757d;
            --white: #ffffff;
        }
        
        body {
            font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
            margin: 0;
            padding: 0;
            background-color: #f1f5f9;
            color: var(--dark);
        }
        
        .header {
            display: flex;
            justify-content: space-between;
            align-items: center;
            padding: 1rem 2rem;
            background-color: var(--white);
            box-shadow: 0 2px 10px rgba(0,0,0,0.1);
            margin-bottom: 2rem;
        }
        
        .logout-btn {
            background-color: var(--danger);
            color: white;
            border: none;
            padding: 0.5rem 1rem;
            border-radius: 5px;
            cursor: pointer;
            text-decoration: none;
            font-weight: 500;
            transition: all 0.3s ease;
        }
        
        .logout-btn:hover {
            background-color: #c0392b;
            transform: translateY(-2px);
        }
        
        .dashboard {
            max-width: 1200px;
            margin: 0 auto;
            padding: 0 1rem;
        }
        
        h1 {
            color: var(--primary);
            margin: 0;
            font-size: 1.8rem;
        }
        
        .cards-container {
            display: grid;
            grid-template-columns: repeat(auto-fit, minmax(300px, 1fr));
            gap: 1.5rem;
            margin-bottom: 2rem;
        }
        
        .card {
            background: var(--white);
            border-radius: 10px;
            padding: 1.5rem;
            box-shadow: 0 4px 6px rgba(0,0,0,0.05);
            transition: transform 0.3s ease, box-shadow 0.3s ease;
        }
        
        .card:hover {
            transform: translateY(-5px);
            box-shadow: 0 10px 20px rgba(0,0,0,0.1);
        }
        
        .card h2 {
            color: var(--primary);
            margin-top: 0;
            margin-bottom: 1.5rem;
            font-size: 1.3rem;
            border-bottom: 2px solid var(--primary-light);
            padding-bottom: 0.5rem;
        }
        
        .sensor-row {
            display: flex;
            justify-content: space-between;
            align-items: center;
            margin-bottom: 1rem;
        }
        
        .sensor-label {
            font-size: 1rem;
            color: var(--gray);
        }
        
        .sensor-value {
            font-size: 1.5rem;
            font-weight: 600;
            color: var(--dark);
        }
        
        .indicator {
            display: inline-block;
            width: 15px;
            height: 15px;
            border-radius: 50%;
            margin-left: 0.5rem;
        }
        
        .indicator.on {
            background-color: var(--success);
            box-shadow: 0 0 10px rgba(46, 204, 113, 0.5);
        }
        
        .indicator.off {
            background-color: var(--danger);
        }
        
        .control-panel {
            display: grid;
            grid-template-columns: 1fr 1fr;
            gap: 1rem;
            margin-top: 1.5rem;
        }
        
        button {
            background-color: var(--primary);
            color: white;
            border: none;
            padding: 0.8rem;
            border-radius: 8px;
            cursor: pointer;
            font-size: 1rem;
            font-weight: 500;
            transition: all 0.3s ease;
        }
        
        button:hover {
            background-color: var(--primary-light);
            transform: translateY(-2px);
        }
        
        button:active {
            transform: translateY(0);
        }
        
        button:disabled {
            background-color: var(--gray);
            cursor: not-allowed;
            transform: none;
        }
        
        .mode-indicator {
            padding: 0.8rem;
            border-radius: 8px;
            text-align: center;
            font-weight: 600;
            margin: 1rem 0;
            color: white;
        }
        
        .auto-mode {
            background-color: var(--success);
        }
        
        .manual-mode {
            background-color: var(--danger);
        }
        
        @media (max-width: 768px) {
            .control-panel {
                grid-template-columns: 1fr;
            }
            
            .header {
                flex-direction: column;
                align-items: flex-start;
                padding: 1rem;
            }
            
            .logout-btn {
                margin-top: 1rem;
            }
        }
    </style>
</head>
<body>
    <div class="dashboard">
        <div class="header">
            <h1>Adaptive Irrigation Dashboard</h1>
            <a href="/login" class="logout-btn">Logout</a>
        </div>
        
        <div class="cards-container">
            <div class="card">
                <h2>Sensor Readings</h2>
                <div class="sensor-row">
                    <span class="sensor-label">Soil Moisture</span>
                    <span class="sensor-value" id="moisture">--</span>%
                </div>
                <div class="sensor-row">
                    <span class="sensor-label">Temperature</span>
                    <span class="sensor-value" id="temperature">--</span>°C
                </div>
                <div class="sensor-row">
                    <span class="sensor-label">Humidity</span>
                    <span class="sensor-value" id="humidity">--</span>%
                </div>
            </div>
            
            <div class="card">
                <h2>Pump Control</h2>
                <div class="sensor-row">
                    <span class="sensor-label">Pump Status</span>
                    <div class="indicator off" id="pump-indicator"></div>
                    <span class="sensor-value" id="pump-status">OFF</span>
                </div>
                <button id="toggle-pump">TOGGLE PUMP</button>
            </div>
            
            <div class="card">
                <h2>Operation Mode</h2>
                <div id="mode-indicator" class="mode-indicator manual-mode">MANUAL MODE</div>
                <div class="control-panel">
                    <button id="auto-mode">AUTO MODE</button>
                    <button id="manual-mode">MANUAL MODE</button>
                </div>
            </div>
        </div>
    </div>
    <script src="/logic.js"></script>
</body>
</html>
)rawliteral";
  server.send(200, "text/html", html);
}

void handleLogicJS() {
  String js = R"rawliteral(
document.addEventListener('DOMContentLoaded', function() {
    // DOM Elements
    const moistureElement = document.getElementById('moisture');
    const temperatureElement = document.getElementById('temperature');
    const humidityElement = document.getElementById('humidity');
    const pumpStatusElement = document.getElementById('pump-status');
    const pumpIndicator = document.getElementById('pump-indicator');
    const togglePumpButton = document.getElementById('toggle-pump');
    const modeIndicator = document.getElementById('mode-indicator');
    const autoModeButton = document.getElementById('auto-mode');
    const manualModeButton = document.getElementById('manual-mode');

    // Update all sensor data
    function updateAllData() {
        fetch('/status')
            .then(response => {
                if (!response.ok) throw new Error('Network response was not ok');
                return response.json();
            })
            .then(data => {
                // Update sensor values
                moistureElement.textContent = data.moisture;
                temperatureElement.textContent = data.temperature;
                humidityElement.textContent = data.humidity;
                
                // Update pump status
                pumpStatusElement.textContent = data.pumpStatus ? 'ON' : 'OFF';
                pumpIndicator.className = data.pumpStatus ? 'indicator on' : 'indicator off';
                
                // Update mode indicator
                if (data.autoMode) {
                    modeIndicator.textContent = 'AUTO MODE';
                    modeIndicator.className = 'mode-indicator auto-mode';
                    autoModeButton.disabled = true;
                    manualModeButton.disabled = false;
                } else {
                    modeIndicator.textContent = 'MANUAL MODE';
                    modeIndicator.className = 'mode-indicator manual-mode';
                    autoModeButton.disabled = false;
                    manualModeButton.disabled = true;
                }
            })
            .catch(error => {
                console.error('Error fetching data:', error);
                // Show error state
                moistureElement.textContent = '--';
                temperatureElement.textContent = '--';
                humidityElement.textContent = '--';
            });
    }

    // Initial data load
    updateAllData();
    
    // Set up periodic updates (every 2 seconds)
    setInterval(updateAllData, 2000);

    // Button event handlers
    togglePumpButton.addEventListener('click', function() {
        fetch('/toggle')
            .then(response => response.text())
            .then(text => {
                console.log('Pump toggled:', text);
                updateAllData(); // Immediate update after action
            })
            .catch(error => console.error('Error toggling pump:', error));
    });

    autoModeButton.addEventListener('click', function() {
        fetch('/auto')
            .then(response => response.text())
            .then(text => {
                console.log('Auto mode enabled:', text);
                updateAllData(); // Immediate update after action
            })
            .catch(error => console.error('Error enabling auto mode:', error));
    });

    manualModeButton.addEventListener('click', function() {
        fetch('/manual')
            .then(response => response.text())
            .then(text => {
                console.log('Manual mode enabled:', text);
                updateAllData(); // Immediate update after action
            })
            .catch(error => console.error('Error enabling manual mode:', error));
    });
});
)rawliteral";
  server.send(200, "application/javascript", js);
}

void handleToggle() {
  if (!isAuthenticated) {
    server.send(401, "text/plain", "Unauthorized");
    return;
  }
  
  pumpState = !pumpState;
  digitalWrite(RELAY_PIN, pumpState ? HIGH : LOW);
  server.send(200, "application/json", 
    String("{\"pumpStatus\":") + (pumpState ? "true" : "false") + "}");
}

void handleAuto() {
  if (!isAuthenticated) {
    server.send(401, "text/plain", "Unauthorized");
    return;
  }
  
  autoMode = true;
  server.send(200, "application/json", "{\"autoMode\":true}");
}

void handleManual() {
  if (!isAuthenticated) {
    server.send(401, "text/plain", "Unauthorized");
    return;
  }
  
  autoMode = false;
  server.send(200, "application/json", "{\"autoMode\":false}");
}

void handleStatus() {
  if (!isAuthenticated) {
    server.send(401, "text/plain", "Unauthorized");
    return;
  }
  
  String json = "{";
  json += "\"moisture\":" + String(moisturePercent) + ",";
  json += "\"temperature\":" + String(temperature) + ",";
  json += "\"humidity\":" + String(humidity) + ",";
  json += "\"pumpStatus\":" + String(pumpState) + ",";
  json += "\"autoMode\":" + String(autoMode);
  json += "}";
  server.send(200, "application/json", json);
}