#include <WiFi.h>
#include <WebServer.h>

const char* ssid = "TECNO CAMON 30S";
const char* password = "100@shanny";

const int pirPin = 14;
const int buzzerPin = 27;

bool alarmEnabled = true;
bool buzzerOn = false;

WebServer server(80);

// HTML + CSS Dashboard
String getHTML(bool motion) {
  String motionStatus = motion ? "Motion Detected" : "No Motion";
  String motionColor = motion ? "#ff4d4d" : "#4CAF50";
  String alarmStatus = alarmEnabled ? "ON" : "OFF";
  String buzzerStatus = buzzerOn ? "ON" : "OFF";

  String html = "<!DOCTYPE html><html><head><title>Motion Detecting Alarm</title><style>";
  html += "body { font-family: Arial; text-align: center; background: #f2f2f2; padding-top: 40px; }";
  html += ".status { font-size: 24px; padding: 20px; background:" + motionColor + "; color:white; border-radius:10px; display:inline-block; margin-bottom:20px; }";
  html += "button { padding: 12px 24px; font-size: 16px; margin: 10px; border: none; border-radius: 8px; cursor: pointer; }";
  html += ".on { background-color: #4CAF50; color: white; }";
  html += ".off { background-color: #f44336; color: white; }";
  html += "</style></head><body>";
  html += "<h1>🏃 Motion Detector Alarm</h1>";
  html += "<div class='status'>" + motionStatus + "</div><br>";
  html += "<h3>Alarm: " + alarmStatus + "</h3>";
  html += "<a href='/toggleAlarm'><button class='" + String(alarmEnabled ? "off" : "on") + "'>Toggle Alarm</button></a>";
  html += "<h3>Buzzer: " + buzzerStatus + "</h3>";
  html += "<a href='/toggleBuzzer'><button class='" + String(buzzerOn ? "off" : "on") + "'>Toggle Buzzer</button></a>";
  html += "</body></html>";

  return html;
}

void handleRoot() {
  bool motion = digitalRead(pirPin) == HIGH;

  // Activate buzzer only if alarm is enabled and motion is detected
  if (motion && alarmEnabled) {
    digitalWrite(buzzerPin, HIGH);
    buzzerOn = true;
  } else if (!buzzerOn) {
    digitalWrite(buzzerPin, LOW);
  }

  server.send(200, "text/html", getHTML(motion));
}

void handleToggleAlarm() {
  alarmEnabled = !alarmEnabled;
  server.sendHeader("Location", "/");
  server.send(303);  // Redirect to home
}

void handleToggleBuzzer() {
  buzzerOn = !buzzerOn;
  digitalWrite(buzzerPin, buzzerOn ? HIGH : LOW);
  server.sendHeader("Location", "/");
  server.send(303);
}

void setup() {
  pinMode(pirPin, INPUT);
  pinMode(buzzerPin, OUTPUT);
  digitalWrite(buzzerPin, LOW);

  Serial.begin(115200);
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500); Serial.print(".");
  }
  Serial.println("\nConnected! IP address: ");
  Serial.println(WiFi.localIP());

  server.on("/", handleRoot);
  server.on("/toggleAlarm", handleToggleAlarm);
  server.on("/toggleBuzzer", handleToggleBuzzer);
  server.begin();
}

void loop() {
  server.handleClient();
}
