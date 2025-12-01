#define BUZZER_PIN 18        // Chân buzzer
#define FEED_INTERVAL 10000  // 10 giây
#define FEED_AMOUNT 10.0     // Mỗi lần cho ăn trừ 10kg
#define REFILL_INTERVAL 30000 // Sau 30 giây sẽ nạp lại 50kg

float foodWeight = 50.0;
unsigned long lastFeedTime = 0;
unsigned long emptyTime = 0;  // Thời điểm hết thức ăn

void beep(int duration_ms) {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(duration_ms);
  digitalWrite(BUZZER_PIN, LOW);
}

void setup() {
  Serial.begin(115200);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  Serial.println("\n=== KHỞI ĐỘNG MÁY CHO ĂN ===");
  Serial.print("📦 Lượng thức ăn ban đầu: ");
  Serial.print(foodWeight);
  Serial.println(" kg");
  Serial.println("🟢 Trạng thái: ĐANG ĐẦY");
}

void loop() {
  unsigned long now = millis();

  // Cho ăn mỗi 10 giây nếu còn thức ăn
  if (now - lastFeedTime >= FEED_INTERVAL && foodWeight > 0) {
    lastFeedTime = now;

    Serial.println("\n🐟 Cho ăn...");
    beep(1500);  // Bíp trong 1.5 giây
    foodWeight -= FEED_AMOUNT;
    if (foodWeight < 0) foodWeight = 0;

    Serial.print("📉 Còn lại: ");
    Serial.print(foodWeight);
    Serial.println(" kg");

    // Nếu vừa hết thức ăn
    if (foodWeight == 0) {
      Serial.println("⚠️ ĐÃ HẾT THỨC ĂN!");
      beep(1500);
      beep(1500);
      emptyTime = now;  // Lưu lại thời điểm hết thức ăn
    }
  }

  // Sau khi hết 60 giây từ lúc hết thức ăn thì tự nạp lại 50kg
  if (foodWeight == 0 && (now - emptyTime >= REFILL_INTERVAL) && emptyTime != 0) {
    foodWeight = 50.0;
    Serial.println("\n🔄 ĐÃ NẠP LẠI 50KG THỨC ĂN!");
    beep(1500);
    Serial.println("🟢 Trạng thái: ĐANG ĐẦY");
    emptyTime = 0; // Reset thời điểm trống
  }
}
