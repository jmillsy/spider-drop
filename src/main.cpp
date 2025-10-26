// Spider Drop - Motion Activated Motor Control with Web API
// PIR triggers motor: tick-based forward -> reverse -> cooldown
// Web API allows configurable movement values from phone
// RAW ENCODER MODE: Reports raw hall effect transitions without calibration

#include <Arduino.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include "config.h"

//////////////////// WiFi Configuration ////////////////////
#include <Arduino.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include "config.h"

//////////////////// WiFi Configuration ////////////////////
const char* WIFI_SSID = WIFI_SSID_PARAM;        // WiFi network name from config
const char* WIFI_PASSWORD = WIFI_PASSWORD_PARAM; // WiFi password from config
const char* AP_SSID = AP_SSID_PARAM;             // Fallback Access Point name from config
const char* AP_PASSWORD = AP_PASSWORD_PARAM;     // Fallback Access Point password from config

//////////////////// Pin Configuration ////////////////////
const int PIN_RPWM = 5;   // BTS7960 forward PWM
const int PIN_LPWM = 6;   // BTS7960 reverse PWM  
const int PIN_ENC_A = 11; // Encoder C1
const int PIN_ENC_B = 12; // Encoder C2
const int PIN_PIR = 10;   // HC-SR501 motion sensor

//////////////////// Tick Conversion ////////////////////
const float TICK_SCALE_FACTOR = 10000.0;  // 1.0 "real tick" = 10,000 raw encoder ticks
const float MIN_REAL_TICKS = 0.1;          // Minimum: 1,000 raw ticks  
const float MAX_REAL_TICKS = 10.0;         // Maximum: 100,000 raw ticks

//////////////////// PWM Setup ////////////////////
const int CH_R = 0;       // LEDC channel for forward
const int CH_L = 1;       // LEDC channel for reverse
const int PWM_FREQ = 20000; // 20kHz PWM frequency
const int PWM_RES = 8;    // 8-bit resolution (0-255)

//////////////////// Motor States ////////////////////
enum MotorState {
  IDLE,           // Waiting for motion (cooldown)
  FORWARD_PHASE,  // Running forward for set ticks
  PAUSE_PHASE,    // Brief pause between forward and reverse
  REVERSE_PHASE,  // Running reverse for set ticks
  COOLDOWN        // 5s break before accepting new motion
};

MotorState currentState = IDLE;
uint32_t stateStartTime = 0;

// Web server and storage
AsyncWebServer server(80);
Preferences preferences;

// Raw encoder counting - no calibration or processing
volatile long rawEncoderCount = 0;  // Raw hall effect transitions (never reset)

// Manual trigger system
volatile bool manualTrigger = false;  // Set by web interface to simulate motion detection

// Encoder statistics tracking
long cycleStartEncoder = 0;    // Encoder value when cycle starts
long forwardStartEncoder = 0;  // Encoder value when forward phase starts
long forwardEndEncoder = 0;    // Encoder value when forward phase ends
long reverseStartEncoder = 0;  // Encoder value when reverse phase starts  
long reverseEndEncoder = 0;    // Encoder value when reverse phase ends

// Tick-based movement targets
long forwardTargetTicks = 0;   // Target encoder count for forward phase
long reverseTargetTicks = 0;   // Target encoder count for reverse phase

// Timing tracking for stats
uint32_t forwardStartTime = 0;  // When forward phase started
uint32_t forwardDuration = 0;   // How long forward phase took (ms)
uint32_t reverseStartTime = 0;  // When reverse phase started  
uint32_t reverseDuration = 0;   // How long reverse phase took (ms)

//////////////////// Movement Configuration ////////////////////
// User-configurable values (stored in EEPROM, configurable via web API)
float forwardRealTicks = DEFAULT_FORWARD_TICKS;  // Default from config.h
float reverseRealTicks = DEFAULT_REVERSE_TICKS;  // Default from config.h
const uint32_t PAUSE_DURATION_MS = 500;     // Pause between forward/reverse (0.5 seconds)

//////////////////// Tick Conversion Functions ////////////////////
float rawToReal(long rawTicks) {
  return rawTicks / TICK_SCALE_FACTOR;  // Convert raw ticks to "real ticks"
}

long realToRaw(float realTicks) {
  return realTicks * TICK_SCALE_FACTOR;  // Convert "real ticks" to raw ticks
}

bool isValidRealTicks(float value) {
  return (value >= MIN_REAL_TICKS && value <= MAX_REAL_TICKS);
}

//////////////////// Encoder Interrupts - RAW HALL EFFECT ////////////////////
// These count every hall effect transition with NO processing or calibration
void IRAM_ATTR onEncA() {
  rawEncoderCount++;  // Count every A transition (raw hall effect)
}

void IRAM_ATTR onEncB() {
  rawEncoderCount++;  // Count every B transition (raw hall effect)
}

//////////////////// Motor Control Functions ////////////////////
void motorForward(uint8_t duty) {
  ledcWrite(CH_R, 0);
  ledcWrite(CH_L, duty);
  Serial.print("🔄 MOTOR: FORWARD (duty="); 
  Serial.print(duty); Serial.print(") - PWM: R=0, L="); Serial.println(duty);
}

void motorReverse(uint8_t duty) {
  ledcWrite(CH_R, duty);
  ledcWrite(CH_L, 0);
  Serial.print("🔄 MOTOR: REVERSE (duty="); 
  Serial.print(duty); Serial.println(")");
}

void motorStop() {
  ledcWrite(CH_R, 0);
  ledcWrite(CH_L, 0);
  Serial.println("⏹️  MOTOR: STOP");
}

//////////////////// Configuration Storage ////////////////////
void loadConfiguration() {
  preferences.begin("spider-config", false);
  forwardRealTicks = preferences.getFloat("forward", 2.5);
  reverseRealTicks = preferences.getFloat("reverse", 2.5);
  preferences.end();
  
  // Validate loaded values
  if (!isValidRealTicks(forwardRealTicks)) forwardRealTicks = 2.5;
  if (!isValidRealTicks(reverseRealTicks)) reverseRealTicks = 2.5;
  
  Serial.println("Configuration loaded:");
  Serial.print("Forward: "); Serial.print(forwardRealTicks); 
  Serial.print(" real ticks ("); Serial.print(realToRaw(forwardRealTicks)); Serial.println(" raw)");
  Serial.print("Reverse: "); Serial.print(reverseRealTicks);
  Serial.print(" real ticks ("); Serial.print(realToRaw(reverseRealTicks)); Serial.println(" raw)");
}

void saveConfiguration() {
  preferences.begin("spider-config", false);
  preferences.putFloat("forward", forwardRealTicks);
  preferences.putFloat("reverse", reverseRealTicks);
  preferences.end();
  Serial.println("Configuration saved to EEPROM");
}

//////////////////// WiFi Setup ////////////////////
void setupWiFi() {
  Serial.println("Setting up WiFi...");
  
  // Try to connect to configured WiFi
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to WiFi");
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println();
    Serial.println("✅ WiFi connected!");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
    Serial.print("🌐 Web interface: http://");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println();
    Serial.println("❌ WiFi connection failed, starting Access Point...");
    
    // Start Access Point mode
    WiFi.softAP(AP_SSID, AP_PASSWORD);
    IPAddress apIP = WiFi.softAPIP();
    Serial.println("✅ Access Point started!");
    Serial.print("SSID: "); Serial.println(AP_SSID);
    Serial.print("Password: "); Serial.println(AP_PASSWORD);  
    Serial.print("🌐 Web interface: http://");
    Serial.println(apIP);
  }
}

//////////////////// Web Server Setup ////////////////////
void setupWebServer() {
  // Serve simple HTML page
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    String html = "<!DOCTYPE html><html><head><title>Spider Drop Control</title>";
    html += "<meta name='viewport' content='width=device-width, initial-scale=1.0'>";
    html += "<style>body{font-family:Arial;margin:20px;background:#f0f0f0;}";
    html += ".container{max-width:400px;margin:0 auto;background:white;padding:20px;border-radius:10px;}";
    html += "input{width:100%;padding:10px;margin:10px 0;font-size:16px;}";
    html += "button{padding:15px;font-size:16px;background:#45b7d1;color:white;border:none;border-radius:5px;width:100%;margin:10px 0;}";
    html += "</style></head><body><div class='container'>";
    html += "<h1>Spider Drop Control</h1>";
    html += "<form action='/update' method='POST'>";
    html += "<label>Forward Movement (real ticks):</label>";
    html += "<input type='number' name='forward' step='0.1' min='0.1' max='10.0' value='" + String(forwardRealTicks) + "'>";
    html += "<label>Reverse Movement (real ticks):</label>";
    html += "<input type='number' name='reverse' step='0.1' min='0.1' max='10.0' value='" + String(reverseRealTicks) + "'>";
    html += "<button type='submit'>Apply Settings</button>";
    html += "</form>";
    html += "<hr>";
    html += "<h2>Manual Control</h2>";
    html += "<form action='/trigger' method='POST'>";
    html += "<button type='submit' style='background:#ff6b6b;'>🕷️ Manual Trigger</button>";
    html += "</form>";
    html += "<p><small>Use manual trigger to test the spider drop sequence without motion sensor</small></p>";
    html += "<hr>";
    html += "<p>Current: Forward=" + String(forwardRealTicks) + ", Reverse=" + String(reverseRealTicks) + "</p>";
    html += "<p>Raw equivalent: Forward=" + String(realToRaw(forwardRealTicks)) + ", Reverse=" + String(realToRaw(reverseRealTicks)) + "</p>";
    html += "</div></body></html>";
    request->send(200, "text/html", html);
  });
  
  // Handle form submission
  server.on("/update", HTTP_POST, [](AsyncWebServerRequest *request){
    if (request->hasParam("forward", true) && request->hasParam("reverse", true)) {
      float newForward = request->getParam("forward", true)->value().toFloat();
      float newReverse = request->getParam("reverse", true)->value().toFloat();
      
      if (isValidRealTicks(newForward) && isValidRealTicks(newReverse)) {
        forwardRealTicks = newForward;
        reverseRealTicks = newReverse;
        saveConfiguration();
        
        Serial.println("Configuration updated via web interface:");
        Serial.print("Forward: "); Serial.print(forwardRealTicks); Serial.println(" real ticks");
        Serial.print("Reverse: "); Serial.print(reverseRealTicks); Serial.println(" real ticks");
        
        request->redirect("/");
      } else {
        request->send(400, "text/html", "<h1>Error: Invalid values. Must be between 0.1 and 10.0</h1><a href='/'>Go back</a>");
      }
    } else {
      request->send(400, "text/html", "<h1>Error: Missing parameters</h1><a href='/'>Go back</a>");
    }
  });
  
  // Handle manual trigger
  server.on("/trigger", HTTP_POST, [](AsyncWebServerRequest *request){
    if (currentState == IDLE) {
      manualTrigger = true;
      Serial.println("🔘 Manual trigger activated via web interface");
      request->send(200, "text/html", "<h1>✅ Manual Trigger Activated!</h1><p>Spider drop sequence starting...</p><a href='/'>Go back</a>");
    } else {
      String stateStr = (currentState == FORWARD_PHASE) ? "FORWARD" :
                        (currentState == PAUSE_PHASE) ? "PAUSE" :
                        (currentState == REVERSE_PHASE) ? "REVERSE" : "COOLDOWN";
      request->send(200, "text/html", "<h1>⚠️ System Busy</h1><p>Current state: " + stateStr + "</p><p>Wait for cycle to complete before triggering again.</p><a href='/'>Go back</a>");
    }
  });
  
  // Status endpoint
  server.on("/status", HTTP_GET, [](AsyncWebServerRequest *request){
    StaticJsonDocument<200> doc;
    doc["forward"] = forwardRealTicks;
    doc["reverse"] = reverseRealTicks;
    doc["state"] = (currentState == IDLE) ? "IDLE" : 
                   (currentState == FORWARD_PHASE) ? "FORWARD" :
                   (currentState == PAUSE_PHASE) ? "PAUSE" :
                   (currentState == REVERSE_PHASE) ? "REVERSE" : "COOLDOWN";
    doc["rawCount"] = rawEncoderCount;
    
    String response;
    serializeJson(doc, response);
    request->send(200, "application/json", response);
  });
  
  // Configuration endpoint
  server.on("/config", HTTP_POST, [](AsyncWebServerRequest *request){}, NULL,
    [](AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total){
      StaticJsonDocument<200> doc;
      deserializeJson(doc, (char*)data);
      
      float newForward = doc["forward"];
      float newReverse = doc["reverse"];
      
      // Validate inputs
      if (isValidRealTicks(newForward) && isValidRealTicks(newReverse)) {
        forwardRealTicks = newForward;
        reverseRealTicks = newReverse;
        saveConfiguration();
        
        StaticJsonDocument<200> response;
        response["status"] = "success";
        response["forward"] = forwardRealTicks;
        response["reverse"] = reverseRealTicks;
        
        String responseStr;
        serializeJson(response, responseStr);
        request->send(200, "application/json", responseStr);
        
        Serial.println("🔧 Configuration updated via web API:");
        Serial.print("Forward: "); Serial.print(forwardRealTicks); Serial.println(" real ticks");
        Serial.print("Reverse: "); Serial.print(reverseRealTicks); Serial.println(" real ticks");
      } else {
        request->send(400, "application/json", "{\"status\":\"error\",\"message\":\"Invalid values\"}");
      }
    });
  
  server.begin();
  Serial.println("✅ Web server started");
}

//////////////////// Setup ////////////////////
void setup() {
  Serial.begin(115200);
  delay(300);
  
  Serial.println("🕷️  SPIDER DROP - WEB API MODE");
  Serial.println("═══════════════════════════════════════");
  Serial.println("Tick-based control with configurable web API");
  
  // Load configuration from EEPROM
  loadConfiguration();
  
  // Motor PWM setup
  ledcSetup(CH_R, PWM_FREQ, PWM_RES);
  ledcAttachPin(PIN_RPWM, CH_R);
  ledcSetup(CH_L, PWM_FREQ, PWM_RES);
  ledcAttachPin(PIN_LPWM, CH_L);
  motorStop();
  
  // Encoder setup
  pinMode(PIN_ENC_A, INPUT_PULLUP);
  pinMode(PIN_ENC_B, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_A), onEncA, CHANGE);
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_B), onEncB, CHANGE);
  
  // PIR sensor setup
  pinMode(PIN_PIR, INPUT);
  
  // WiFi and Web Server setup
  setupWiFi(); 
  setupWebServer();
  
  Serial.println("✅ System ready! Web API enabled for configuration.");
  Serial.println("📍 PIR on GPIO 10, Motor on GPIO 5/6, Encoder on GPIO 11/12");
  Serial.println("🔢 Encoder reports raw hall effect transitions (no calibration)");
  Serial.println("🌐 Configure settings via web interface");
}

//////////////////// Main Loop ////////////////////
void loop() {
  uint32_t now = millis();
  bool motionDetected = digitalRead(PIN_PIR);
  
  // State machine
  switch (currentState) {
    case IDLE:
      if (motionDetected || manualTrigger) {
        if (manualTrigger) {
          Serial.println("\n🔘 === MANUAL TRIGGER! STARTING SEQUENCE === �");
          manualTrigger = false; // Reset the manual trigger
        } else {
          Serial.println("\n�🚨 === MOTION DETECTED! STARTING SEQUENCE === 🚨");
        }
        Serial.print("Forward: "); Serial.print(forwardRealTicks); Serial.print(" real ("); 
        Serial.print(realToRaw(forwardRealTicks)); Serial.print(" raw), Reverse: "); 
        Serial.print(reverseRealTicks); Serial.print(" real ("); 
        Serial.print(realToRaw(reverseRealTicks)); Serial.println(" raw)");
        Serial.println("⚡ Starting FORWARD phase...");
        cycleStartEncoder = rawEncoderCount;      // Capture starting encoder value
        forwardStartEncoder = rawEncoderCount;    // Capture forward start value
        forwardStartTime = now;                   // Capture forward start time
        forwardTargetTicks = rawEncoderCount + realToRaw(forwardRealTicks);  // Set forward target
        motorForward(MOTOR_PWM_DUTY);  // Configurable duty cycle
        currentState = FORWARD_PHASE;
        stateStartTime = now;
      }
      break;
      
    case FORWARD_PHASE:
      if (rawEncoderCount >= forwardTargetTicks) {
        Serial.println("⏭️  Forward phase complete, entering pause...");
        Serial.print("Forward target: "); Serial.print(forwardTargetTicks);
        Serial.print(", Actual: "); Serial.println(rawEncoderCount);
        forwardEndEncoder = rawEncoderCount;      // Capture forward end value
        forwardDuration = now - forwardStartTime; // Capture forward duration
        motorStop();  // Stop motor for pause
        currentState = PAUSE_PHASE;
        stateStartTime = now;  // Reset timer for pause
      }
      break;
      
    case PAUSE_PHASE:
      if (now - stateStartTime >= PAUSE_DURATION_MS) {
        Serial.println("⏸️  Pause complete, starting reverse...");
        reverseStartEncoder = rawEncoderCount;    // Capture reverse start value
        reverseStartTime = now;                   // Capture reverse start time
        reverseTargetTicks = rawEncoderCount + realToRaw(reverseRealTicks);  // Set reverse target
        motorReverse(MOTOR_PWM_DUTY);  // Start reverse motion with configurable power
        currentState = REVERSE_PHASE;
        stateStartTime = now;  // Reset timer for reverse phase
      }
      break;
      
    case REVERSE_PHASE:
      if (rawEncoderCount >= reverseTargetTicks) {
        Serial.println("⏭️  Reverse phase complete, entering cooldown...");
        Serial.print("Reverse target: "); Serial.print(reverseTargetTicks);
        Serial.print(", Actual: "); Serial.println(rawEncoderCount);
        reverseEndEncoder = rawEncoderCount;      // Capture reverse end value
        reverseDuration = now - reverseStartTime; // Capture reverse duration
        motorStop();
        currentState = COOLDOWN;
        stateStartTime = now;
      }
      break;
      
    case COOLDOWN:
      if (now - stateStartTime >= COOLDOWN_DURATION_MS) {   // Configurable cooldown period
        Serial.println("✅ Cooldown complete. Ready for next motion detection.");
        
        // Display encoder statistics for the completed cycle
        Serial.println("\n📊 === ENCODER STATS ===");
        Serial.print("🔄 Forward:  "); Serial.print(forwardStartEncoder); 
        Serial.print(" → "); Serial.print(forwardEndEncoder);
        Serial.print(" (Δ: "); Serial.print(forwardEndEncoder - forwardStartEncoder); 
        Serial.print(" ticks, "); Serial.print(forwardDuration); Serial.println("ms)");
        Serial.print("🔄 Reverse:  "); Serial.print(reverseStartEncoder);
        Serial.print(" → "); Serial.print(reverseEndEncoder);
        Serial.print(" (Δ: "); Serial.print(reverseEndEncoder - reverseStartEncoder); 
        Serial.print(" ticks, "); Serial.print(reverseDuration); Serial.println("ms)");
        Serial.print("📈 Net Move: "); Serial.print(reverseEndEncoder - cycleStartEncoder); Serial.println(" ticks total");
        Serial.print("🔢 Raw Count: "); Serial.print(rawEncoderCount); Serial.println(" (cumulative since boot)");
        Serial.print("⏱️  Total Time: "); Serial.print(forwardDuration + reverseDuration); Serial.println("ms (forward + reverse)");
        Serial.println("═══════════════════════\n");
        currentState = IDLE;
      }
      break;
  }
  
  // Status reporting every 2 seconds during active phases
  static uint32_t lastStatusPrint = 0;
  if (now - lastStatusPrint >= 2000 && currentState != IDLE) {
    uint32_t timeRemaining = 0;
    String stateStr;
    
    switch (currentState) {
      case FORWARD_PHASE:
        stateStr = "⚡ FORWARD";
        timeRemaining = (rawEncoderCount >= forwardTargetTicks) ? 0 : forwardTargetTicks - rawEncoderCount;
        break;
      case PAUSE_PHASE:
        stateStr = "⏸️  PAUSE";
        timeRemaining = (now - stateStartTime >= PAUSE_DURATION_MS) ? 0 : PAUSE_DURATION_MS - (now - stateStartTime);
        break;
      case REVERSE_PHASE:
        stateStr = "🔄 REVERSE";
        timeRemaining = (rawEncoderCount >= reverseTargetTicks) ? 0 : reverseTargetTicks - rawEncoderCount;
        break;
      case COOLDOWN:
        stateStr = "⏸️  COOLDOWN";
        timeRemaining = (now - stateStartTime >= 5000) ? 0 : 5000 - (now - stateStartTime);
        break;
    }
    
    Serial.print("Status: "); Serial.print(stateStr);
    if (currentState == PAUSE_PHASE || currentState == COOLDOWN) {
      if (timeRemaining > 0) {
        Serial.print(" | Time left: "); Serial.print(timeRemaining/1000); Serial.print("s");
      }
    } else if (currentState == FORWARD_PHASE || currentState == REVERSE_PHASE) {
      if (timeRemaining > 0) {
        Serial.print(" | Ticks left: "); Serial.print(timeRemaining);
      }
    }
    Serial.print(" | PIR: "); Serial.print(motionDetected ? "HIGH" : "LOW");
    Serial.print(" | Encoder: "); Serial.println(rawEncoderCount);
    
    lastStatusPrint = now;
  }
}