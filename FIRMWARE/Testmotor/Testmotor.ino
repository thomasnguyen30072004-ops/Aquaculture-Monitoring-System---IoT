// --- BAO GỒM TẤT CẢ THƯ VIỆN ---
#include <WiFi.h>
#include <PubSubClient.h>
#include <SPI.h>
#include <Adafruit_MAX31865.h>

// --- CẤU HÌNH WI-FI & MQTT ---
//const char* ssid = "GO HOME";
//const char* password = "gohome123";
//const char* mqtt_server = "192.168.1.8";
//const int mqtt_port = 1883;

// WiFiClient espClient;
// PubSubClient client(espClient);

// --- CẤU HÌNH CẢM BIẾN NHIỆT ĐỘ (PT100) ---
#define MAX_CS 5
const float RREF = 430.0;
const float RNOMINAL = 100.0;
const float SAI_SO_OFFSET = 1.6;
Adafruit_MAX31865 thermo = Adafruit_MAX31865(MAX_CS);

// --- CẤU HÌNH MOTOR SỤC KHÍ (L298N) ---
const int IN1_PIN = 26;
const int IN2_PIN = 25;
const int ENA_PIN = 27;
const int MOTOR_SPEED_50_PERCENT = 127;

// --- MÁY CHO ĂN (CÓ MOTOR RIÊNG QUA L298N) ---
#define BUZZER_PIN 21
#define IN3_PIN 13
#define IN4_PIN 14
#define ENB_PIN 33
#define MOTOR_FEED_SPEED 200

#define FEED_INTERVAL 10000    // 10 giây
#define FEED_AMOUNT 10.0       // Trừ 10kg/lần
#define REFILL_INTERVAL 30000  // Sau 30 giây nạp lại

float foodWeight = 50.0;
unsigned long lastFeedTime = 0;
unsigned long emptyTime = 0;   // thời điểm hết thức ăn

// --- BIẾN TOÀN CỤC ---
float currentTemp = 0.0;
float currentPH = 7.5;
float currentDO = 101.2;
String motorStatus = "STOPPED";

unsigned long previousMillisTemp = 0;
unsigned long previousMillisPH_DO_Generate = 0;
unsigned long previousMillisDO_Recharge = 0;

const long intervalTemp = 1000;
const long intervalPH_DO_Generate = 10000;
const long intervalDO_Recharge = 1000;

// ============================================================
// HÀM MOTOR SỤC KHÍ
// ============================================================
void setSpeed(int speed) {
  speed = constrain(speed, 0, 255);
  analogWrite(ENA_PIN, speed);
}

void moveForward() {
  digitalWrite(IN1_PIN, HIGH);
  digitalWrite(IN2_PIN, LOW);
}

void stopMotor() {
  digitalWrite(IN1_PIN, LOW);
  digitalWrite(IN2_PIN, LOW);
}

// ============================================================
// HÀM MOTOR MÁY CHO ĂN
// ============================================================
void setupFeedMotor() {
  pinMode(IN3_PIN, OUTPUT);
  pinMode(IN4_PIN, OUTPUT);
  pinMode(ENB_PIN, OUTPUT);
  digitalWrite(IN3_PIN, LOW);
  digitalWrite(IN4_PIN, LOW);
  analogWrite(ENB_PIN, 0);
}

void startFeedMotor() {
  digitalWrite(IN3_PIN, HIGH);
  digitalWrite(IN4_PIN, LOW);
  analogWrite(ENB_PIN, MOTOR_FEED_SPEED);
}

void stopFeedMotor() {
  digitalWrite(IN3_PIN, LOW);
  digitalWrite(IN4_PIN, LOW);
  analogWrite(ENB_PIN, 0);
}

// ============================================================
// HÀM BUZZER + CHO ĂN
// ============================================================
void beep(int duration_ms) {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(duration_ms);
  digitalWrite(BUZZER_PIN, LOW);
}

void handleFeeding() {
  unsigned long now = millis();

  // Cho ăn mỗi 10 giây nếu còn thức ăn
  if (now - lastFeedTime >= FEED_INTERVAL && foodWeight > 0) {
    lastFeedTime = now;

    Serial.println("\n🐟 Cho ăn...");
    startFeedMotor();   // 🔹 bật motor máy cho ăn
    beep(1500);         // 🔹 buzzer kêu 1.5s
    stopFeedMotor();    // 🔹 tắt motor sau khi kêu xong

    foodWeight -= FEED_AMOUNT;
    if (foodWeight < 0) foodWeight = 0;

    Serial.print("📉 Còn lại: ");
    Serial.print(foodWeight);
    Serial.println(" kg");

    if (foodWeight == 0) {
      Serial.println("⚠️ ĐÃ HẾT THỨC ĂN!");
      beep(1500);
      beep(1500);
      emptyTime = now;
    }
  }

  // Sau 30 giây thì nạp lại 50kg
  if (foodWeight == 0 && (now - emptyTime >= REFILL_INTERVAL) && emptyTime != 0) {
    foodWeight = 50.0;
    Serial.println("\n🔄 ĐÃ NẠP LẠI 50KG THỨC ĂN!");
    beep(1500);
    Serial.println("🟢 Trạng thái: ĐANG ĐẦY");
    emptyTime = 0;
  }
}

// ============================================================
// HÀM CẢM BIẾN & MOTOR LOGIC
// ============================================================
float readCalibratedTemp() {
  uint8_t fault = thermo.readFault();
  if (fault) {
    thermo.clearFault();
    return -999.0;
  }
  float tempC_tho = thermo.temperature(RNOMINAL, RREF);
  return tempC_tho - SAI_SO_OFFSET;
}

float generateRandomPH() {
  return (float)random(750, 851) / 100.0;
}

float generateRandomDO() {
  return (float)random(90, 101);
}

void checkMotorLogic() {
  if (currentDO < 100.0) {
    if (motorStatus != "RUNNING") {
      Serial.println("DO < 100%. Dang bat motor suc khi...");
      moveForward();
      setSpeed(MOTOR_SPEED_50_PERCENT);
      motorStatus = "RUNNING";
    }
  } else {
    if (motorStatus != "STOPPED") {
      Serial.println("DO da dat 100%. Dung motor.");
      stopMotor();
      setSpeed(0);
      motorStatus = "STOPPED";
    }
  }
}

// ============================================================
// SETUP
// ============================================================
void setup() {
  Serial.begin(115200);

  // Motor sục khí
  pinMode(IN1_PIN, OUTPUT);
  pinMode(IN2_PIN, OUTPUT);
  stopMotor();
  setSpeed(0);

  // Buzzer
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  // Motor máy cho ăn
  setupFeedMotor();

  // Cảm biến
  thermo.begin(MAX31865_2WIRE);
  randomSeed(analogRead(34));

  currentTemp = readCalibratedTemp();
  currentPH = generateRandomPH();
  currentDO = generateRandomDO();

  Serial.println("\n=== KHỞI ĐỘNG MÁY CHO ĂN ===");
  Serial.println("📦 Lượng thức ăn ban đầu: 50 kg");
  Serial.println("🟢 Trạng thái: ĐANG ĐẦY");
}

// ============================================================
// LOOP
// ============================================================
void loop() {
  unsigned long currentMillis = millis();

  // 1️⃣ In dữ liệu cảm biến mỗi 1s
  if (currentMillis - previousMillisTemp >= intervalTemp) {
    previousMillisTemp = currentMillis;
    float newTemp = readCalibratedTemp();
    if (newTemp != -999.0) currentTemp = newTemp;

    Serial.print("Temp: "); Serial.print(currentTemp, 2);
    Serial.print(" | pH: "); Serial.print(currentPH, 2);
    Serial.print(" | DO: "); Serial.print(currentDO, 1);
    Serial.print(" | Motor: "); Serial.println(motorStatus);
  }

  // 2️⃣ Sinh giá trị pH, DO mới mỗi 30s
  if (currentMillis - previousMillisPH_DO_Generate >= intervalPH_DO_Generate) {
    previousMillisPH_DO_Generate = currentMillis;
    currentPH = generateRandomPH();
    currentDO = generateRandomDO();
    Serial.println("\n*** (30s) Tạo giá trị mới ***");
  }

  // 3️⃣ Tăng DO 0.6 mỗi 1s nếu <100
  if (currentMillis - previousMillisDO_Recharge >= intervalDO_Recharge) {
    previousMillisDO_Recharge = currentMillis;
    if (currentDO < 100.0) {
      currentDO += 0.6;
      if (currentDO > 100.0) currentDO = 100.0;
    }
  }

  // 4️⃣ Kiểm tra logic motor sục khí
  checkMotorLogic();

  // 5️⃣ Xử lý máy cho ăn
  handleFeeding();
}
