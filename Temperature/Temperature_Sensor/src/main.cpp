#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <math.h>


#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define RED 25
#define RELAY_PIN 4
#define DHTPIN 23
#define DHTTYPE DHT11

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// DHT11

WiFiClient wificlient;
PubSubClient MqttClient(wificlient);

const char *ssid = "To Thanh Hai";
const char *password = "123456789@";

const char *server_mqtt = "192.168.1.31";
const int port_mqtt = 1883;

const char *mqtt_id = "esp32";

const char *topic_subscribe = "to-esp32/#";
const char *topic_cmd_fan_on = "to-esp32/fan/on";
const char *topic_cmd_fan_off = "to-esp32/fan/off";
const char *topic_cmd_led_on = "to-esp32/led/on";
const char *topic_cmd_led_off = "to-esp32/led/off";

const char *topic_temp = "from-esp32/temp";
const char *topic_humi = "from-esp32/humi";
const char *topic_status = "from-esp32/status";

const char *BOT_TOKEN = "8259989700:AAFquhJblRa4x1QfKYi8D46sQgIqcojPlEw";
const char *CHAT_ID = "-1003731679070";

DHT dht(DHTPIN, DHTTYPE);

const uint32_t READ_INTERVAL_MS = 2000;
const float TEMP_LIMIT = 30.0f;
const float HUM_LIMIT = 90.0f;

//khởi tạo các biến để lưu kết quả giá trị nhiệt độ, độ ẩm và thời gian thực
float lastTemp = NAN;
float lastHum = NAN;
uint32_t lastReadMs = 0;

//khởi tạo các biến để kích hoạt led hoặc relay
bool relayOn = false;
bool redOn = false;

//khởi tạo các giá trị để setup đèn nháy
uint32_t lastBlinkMs = 0;
const uint32_t BLINK_INTERVAL = 500; // Tốc độ nháy (500ms)
bool blinkState = false;

bool alertSent = false;
uint32_t lastTelegramMs = 0;
const uint32_t TELEGRAM_COOLDOWN_MS = 60000;

bool fanManualOverride = false;
bool fanManualState = false;
bool ledManualOverride = false;
bool ledManualState = false;
uint32_t fanManualSetMs = 0;
uint32_t ledManualSetMs = 0;
const uint32_t MANUAL_OVERRIDE_TIMEOUT_MS = 30000;  // 30 seconds

// Display refresh thresholds: redraw only when values changed enough.
float shownTemp = NAN;
float shownHum = NAN;
bool hasDisplaySnapshot = false;
const float DISPLAY_TEMP_DELTA = 0.1f;
const float DISPLAY_HUM_DELTA = 1.0f;

bool shouldRefreshDisplay(float temperature, float humidity) {
  if (!hasDisplaySnapshot) {
    return true;
  }
  return (fabsf(temperature - shownTemp) >= DISPLAY_TEMP_DELTA) ||
         (fabsf(humidity - shownHum) >= DISPLAY_HUM_DELTA);
}

void setOutputs(bool relay, bool r) {
  if (relay != relayOn) { 
    relayOn = relay;
    // ACTIVE-LOW relay: LOW=FAN ON, HIGH=FAN OFF
    digitalWrite(RELAY_PIN, relay ? LOW : HIGH);
  }
  if (r != redOn) { 
    redOn = r; digitalWrite(RED, r ? HIGH : LOW); 
  }
}

void callBack(char *topic, byte *payload, unsigned int length){
  Serial.print("Received from: ");
  Serial.println(topic);
  Serial.print("Message: ");
  char message[64];
  size_t msgLen = (length < sizeof(message) - 1) ? length : (sizeof(message) - 1);
  for(size_t i = 0; i < length; i++){
    Serial.print((char)payload[i]);
    if (i < msgLen) {
      message[i] = (char)payload[i];
    }
  }
  message[msgLen] = '\0';

  Serial.println();
  Serial.println("--------------------------------------------");

  if (strcmp(topic, topic_cmd_fan_on) == 0) {
    fanManualOverride = true;
    fanManualState = true;
    fanManualSetMs = millis();
  } else if (strcmp(topic, topic_cmd_fan_off) == 0) {
    fanManualOverride = true;
    fanManualState = false;
    fanManualSetMs = millis();
  } else if (strcmp(topic, topic_cmd_led_on) == 0) {
    ledManualOverride = true;
    ledManualState = true;
    ledManualSetMs = millis();
  } else if (strcmp(topic, topic_cmd_led_off) == 0) {
    ledManualOverride = true;
    ledManualState = false;
    ledManualSetMs = millis();
  }
}

void reconnect() {
  while (!MqttClient.connected()) {

    Serial.println("Dang ket noi MQTT... ");
    if (MqttClient.connect(mqtt_id, topic_status, 0, true, "offline")) {
      Serial.println("Da ket noi MQTT");
      MqttClient.subscribe(topic_subscribe);
      MqttClient.publish(topic_status, "online", true);
    } else {
      Serial.print("That bai, state = ");
      Serial.println(MqttClient.state());
      delay(2000);
    }
  }
}

// Encode only the characters we use in this project for Telegram's `text` query.
// - ' '  -> %20
// - '\n' -> %0A
// - '%'  -> %25
void urlEncodeTelegramText(char *out, size_t outSize, const char *in) {
  size_t j = 0;
  if (!outSize) return;

  for (size_t i = 0; in[i] != '\0' && j < outSize - 1; i++) {
    const char c = in[i];
    if (c == ' ') {
      if (j + 3 >= outSize) break;
      out[j++] = '%';
      out[j++] = '2';
      out[j++] = '0';
    } else if (c == '\n') {
      if (j + 3 >= outSize) break;
      out[j++] = '%';
      out[j++] = '0';
      out[j++] = 'A';
    } else if (c == '%') {
      if (j + 3 >= outSize) break;
      out[j++] = '%';
      out[j++] = '2';
      out[j++] = '5';
    } else {
      out[j++] = c;
    }
  }
  out[j] = '\0';
}

void sendTelegramMessage(const char *encodedMessage) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi khong ket noi, bo qua gui Telegram");
    return;
  }

  WiFiClientSecure client;
  client.setInsecure();  // demo project

  HTTPClient https;

  Serial.println("Dang gui canh bao Telegram...");
  char url[512];
  snprintf(url, sizeof(url),
           "https://api.telegram.org/bot%s/sendMessage?chat_id=%s&text=%s",
           BOT_TOKEN, CHAT_ID, encodedMessage);

  if (https.begin(client, url)) {
    int httpCode = https.GET();

    Serial.print("Telegram HTTP code: ");
    Serial.println(httpCode);

    https.end();
  } else {
    Serial.println("Khong mo duoc ket noi HTTPS toi Telegram");
  }
}


void setup() {
  Serial.begin(115200);

  delay(1000);

  pinMode(RED, OUTPUT);
  pinMode(RELAY_PIN, OUTPUT);

  // Apply initial outputs (relayOn=true means FAN ON).
  digitalWrite(RELAY_PIN, HIGH);

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  Serial.println("Dang ket noi WiFi...");

  while(WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nDa ket noi WiFi thanh cong!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
  
  // Khởi tạo OLED
  
  delay(1000);

  MqttClient.setServer(server_mqtt, port_mqtt);
  MqttClient.setCallback(callBack);

  reconnect();

  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED not found");
    while(true);
  }

  display.clearDisplay();

  // Khởi tạo DHT
  dht.begin();
}

void loop() {
  
  if(!MqttClient.connected()){
    reconnect();
  }
  MqttClient.loop();  

  uint32_t now = millis();

  if (fanManualOverride && (now - fanManualSetMs >= MANUAL_OVERRIDE_TIMEOUT_MS)) {
    fanManualOverride = false;
    Serial.println("Fan manual timeout -> auto mode");
  }
  if (ledManualOverride && (now - ledManualSetMs >= MANUAL_OVERRIDE_TIMEOUT_MS)) {
    ledManualOverride = false;
    Serial.println("LED manual timeout -> auto mode");
  }

  // 1. Logic nhấp nháy (chạy liên tục không phụ thuộc READ_INTERVAL_MS)
  if (now - lastBlinkMs >= BLINK_INTERVAL) {
    lastBlinkMs = now;
    blinkState = !blinkState; // Đảo trạng thái true <-> false
  }


  // 2. Logic đọc cảm biến và điều khiển (2 giây một lần)
  if (now - lastReadMs >= READ_INTERVAL_MS) {
    lastReadMs = now;

    float humidity = dht.readHumidity();
    float temperature = dht.readTemperature();

    if (!isnan(humidity) && !isnan(temperature)) {
      lastHum = humidity;
      lastTemp = temperature;

      bool alarm = (temperature > TEMP_LIMIT) || (humidity > HUM_LIMIT);
      bool targetRelay = alarm;
      bool targetRed = alarm ? blinkState : false;

      if (fanManualOverride) {
        targetRelay = fanManualState;
      }
      if (ledManualOverride) {
        targetRed = ledManualState;
      }

      setOutputs(targetRelay, targetRed);

      if (alarm) {
        if ((!alertSent) || (now - lastTelegramMs >= TELEGRAM_COOLDOWN_MS)) {
          const char *fanState = relayOn ? "ON" : "OFF";

          char rawMsg[220];
          snprintf(rawMsg, sizeof(rawMsg),
                   "CANH BAO ESP32\nNhiet do: %.1f C\nDo am: %.1f %%\nFan: %s\nLED: ON",
                   lastTemp, lastHum, fanState);

          char encodedMsg[320];
          urlEncodeTelegramText(encodedMsg, sizeof(encodedMsg), rawMsg);
          sendTelegramMessage(encodedMsg);
          alertSent = true;
          lastTelegramMs = now;
        }
      } else {
        if(alertSent){
          alertSent = false;
        }
      }

      char tempMsg[16];
      char humiMsg[16];
      snprintf(tempMsg, sizeof(tempMsg), "%.1f", lastTemp);
      snprintf(humiMsg, sizeof(humiMsg), "%.1f", lastHum);
      MqttClient.publish(topic_temp, tempMsg);
      MqttClient.publish(topic_humi, humiMsg);

      if (shouldRefreshDisplay(lastTemp, lastHum)) {
        display.clearDisplay();
        display.setTextSize(2);
        display.setTextColor(WHITE);

        display.setCursor(0,0);
        display.print("T:");
        display.print(lastTemp);
        display.print("C");

        display.setCursor(0,30);
        display.print("H:");
        display.print(lastHum);
        display.print("%");

        display.display();

        shownTemp = lastTemp;
        shownHum = lastHum;
        hasDisplaySnapshot = true;
      }
    }
  }
  // 3. Quan trọng: Cập nhật LED đỏ liên tục khi có Alarm
  // Vì hàm loop chạy rất nhanh, ta cần gọi lại setOutputs để cập nhật trạng thái nháy
  bool alarm = (lastTemp > TEMP_LIMIT) || (lastHum > HUM_LIMIT);
  bool needRealtimeOutputUpdate = alarm || fanManualOverride || ledManualOverride;
  if (needRealtimeOutputUpdate) {
    bool targetRelay = fanManualOverride ? fanManualState : alarm;
    bool targetRed = ledManualOverride ? ledManualState : (alarm ? blinkState : false);
    setOutputs(targetRelay, targetRed);
  }
}
