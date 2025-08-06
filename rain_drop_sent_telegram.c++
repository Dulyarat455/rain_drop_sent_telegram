#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <AsyncTelegram2.h>
#include <time.h>

// ====== ใส่ข้อมูลของคุณตรงนี้ ======
const char* ssid        = "YOUR_WIFI_SSID";
const char* password    = "YOUR_WIFI_PASSWORD";
const char* BOT_TOKEN   = "YOUR_TELEGRAM_BOT_TOKEN";
int64_t     chatId      = YOUR_TELEGRAM_CHAT_ID;  // เช่น -1234567890
// ==================================

#define RAIN_SENSOR_PIN 2

WiFiClientSecure secured_client;
AsyncTelegram2  myBot(secured_client);

const unsigned long rainCooldown = 1800000;  // 30 นาที = 1,800,000 ms
unsigned long       rainTimer    = 0;
bool                inCooldown   = false;

void setup() {
  Serial.begin(115200);
  pinMode(RAIN_SENSOR_PIN, INPUT);

  // เชื่อมต่อ WiFi
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConnected to WiFi");

  // ซิงค์เวลา
  configTime(0, 0, "pool.ntp.org", "time.nist.gov");
  time_t now   = time(nullptr);
  unsigned long start = millis();
  while (now < 8 * 3600 * 2 && millis() - start < 10000) {
    delay(500);
    Serial.print(".");
    now = time(nullptr);
  }
  Serial.println(now > 8 * 3600 * 2 ? "\nTime synchronized" : "\n⚠️ Failed to sync time");

  // ตั้งค่าการเชื่อมต่อ Telegram
  secured_client.setInsecure();
  myBot.setUpdateTime(1000);
  myBot.setTelegramToken(BOT_TOKEN);

  if (myBot.begin()) {
    Serial.println("Telegram Bot connected");
    TBMessage msg;
    msg.chatId = chatId;
    msg.text   = "✅ ESP32 พร้อมทำงานแล้ว!";
    myBot.sendMessage(msg, msg.text);
  } else {
    Serial.println("❌ Unable to connect to Telegram server");
  }
}

void loop() {
  TBMessage msg;
  // รับข้อความใหม่
  if (myBot.getNewMessage(msg)) {
    Serial.print("Message from ");
    Serial.println(msg.sender.username != "" ? msg.sender.username : "unknown");
    String reply = "คุณพิมพ์ว่า: " + msg.text;
    myBot.sendMessage(msg, reply);
  }

  // ตรวจจับฝน
  if (!inCooldown) {
    int rainValue = digitalRead(RAIN_SENSOR_PIN);
    Serial.print("Rain sensor value: ");
    Serial.println(rainValue);
    if (rainValue == LOW) {  // เจอฝนตก
      TBMessage rainMsg;
      rainMsg.chatId = chatId;
      rainMsg.text   = "🌧️ ตรวจพบฝนตก! ที่บ้านชมภู...";
      myBot.sendMessage(rainMsg, rainMsg.text);
      inCooldown = true;
      rainTimer  = millis();
    }
  } else {
    // รอครบช่วง cooldown
    if (millis() - rainTimer >= rainCooldown) {
      inCooldown = false;
      Serial.println("🔁 ครบ 30 นาที กลับสู่สถานะพร้อมตรวจฝนใหม่");
    }
  }

  delay(100);
}
