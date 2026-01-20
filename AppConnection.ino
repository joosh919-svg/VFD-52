#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>
#include <BLE2902.h>

// Your UUIDs
#define SERVICE_UUID        "12345678-1234-1234-1234-123456789abc"
#define TELEMETRY_UUID      "a1b2c3d4-e5f6-7890-abcd-ef1234567890"
#define COMMAND_UUID        "b2c3d4e5-f678-90ab-cdef-123456789abc"

BLECharacteristic *telemetryChar;
BLECharacteristic *commandChar;

bool deviceConnected = false;

// Motor state variables
bool motorRunning = false;
int motorSpeed = 0;        // RPM
String motorDirection = "CW";

// Example sensor values (replace with real measured ones)
float voltage = 230.0;
float currentA = 2.1;
float currentB = 1.9;
float currentC = 2.2;
float temperature = 33.4;

// ------------------------
// Connection Callbacks
// ------------------------
class ServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer* pServer) {
    deviceConnected = true;
  }
  void onDisconnect(BLEServer* pServer) {
    deviceConnected = false;
    pServer->startAdvertising();  // Auto-reconnect compatible
  }
};

// ------------------------
// Command Write Callback
// ------------------------
class CommandCallback : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *pChar) {
    String value = pChar->getValue();
    String cmd = String(value.c_str());

    Serial.println("Received Command: " + cmd);

    if (cmd == "START_MOTOR") {
      motorRunning = true;
    }
    else if (cmd == "STOP_MOTOR") {
      motorRunning = false;
      motorSpeed = 0;
    }
    else if (cmd.startsWith("SET_SPEED")) {
      int spd = cmd.substring(10).toInt();
      motorSpeed = spd;
    }
    else if (cmd.startsWith("SET_DIRECTION")) {
      motorDirection = cmd.substring(14);

    }
  }
};

void setup() {
  Serial.begin(115200);

  BLEDevice::init("VFD_403");

  BLEServer *server = BLEDevice::createServer();
  server->setCallbacks(new ServerCallbacks());

  BLEService *service = server->createService(SERVICE_UUID);

  telemetryChar = service->createCharacteristic(
      TELEMETRY_UUID,
      BLECharacteristic::PROPERTY_NOTIFY
  );
  telemetryChar->addDescriptor(new BLE2902());

  commandChar = service->createCharacteristic(
      COMMAND_UUID,
      BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_NR
  );
  commandChar->setCallbacks(new CommandCallback());

  service->start();
  server->getAdvertising()->start();

  Serial.println("BLE VFD Ready");
}

void loop() {
  if (deviceConnected) {
    // Example: fake telemetry changes
    voltage += random(-2, 3) * 0.1;
    currentA += random(-1, 2) * 0.05;
    currentB += random(-1, 2) * 0.05;
    currentC += random(-1, 2) * 0.05;
    temperature += random(-1, 2) * 0.02;

    //test prints
    Serial.println("Direction: " + String(motorDirection));
    Serial.println("Speed: " + String(motorSpeed));
    Serial.println("Motor Running: " + String(motorRunning));

    // Build JSON telemetry packet
    String json = "{";
    json += "\"voltage\":" + String(voltage, 1) + ",";
    json += "\"currentA\":" + String(currentA, 1) + ",";
    json += "\"currentB\":" + String(currentB, 1) + ",";
    json += "\"currentC\":" + String(currentC, 1) + ",";
    json += "\"temp\":" + String(temperature, 1); //this and above are from sensors
    json += "}";

    telemetryChar->setValue(json.c_str());
    telemetryChar->notify();

    //Serial.println("Telemetry package sent");
    delay(200);  // 5 Hz update rate
  }

  delay(10);
}
