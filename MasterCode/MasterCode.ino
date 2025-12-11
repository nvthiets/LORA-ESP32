#define BLYNK_TEMPLATE_ID "TMPL63l93GTqh"
#define BLYNK_TEMPLATE_NAME "Thiet ke mach"
#define BLYNK_AUTH_TOKEN "z95AvLCXGEFUFB4Tprl1gPjPlyhVXmDb"

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <HardwareSerial.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <SPI.h>
#include <Wire.h>
#include <RTClib.h>
#include <EEPROM.h>

// UART2 cho LoRa
HardwareSerial LoRaSerial(2); // RX: GPIO16, TX: GPIO17

// RTC DS3231
RTC_DS3231 rtc;
char daysOfTheWeek[7][12] = {"Sun", "Mon", "Tue", "Wed", "Thur", "Fri", "Sat"};

// ST7735 TFT
#define TFT_CS         5
#define TFT_RST        4
#define TFT_DC         2
#define TFT_SCLK       18
#define TFT_MOSI       23
Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);

// GPIO
#define BUTTON1_PIN    15 // Nút tăng giá trị
#define BUTTON2_PIN    26 // Nút giảm giá trị
#define BUTTON3_PIN    27 // Nút chuyển màn hình/lưu
#define LED_PIN        32 // LED
#define BUZZER_PIN     33 // Buzzer

// EEPROM
#define EEPROM_SIZE    8
#define EEPROM_TEMP_ADDR 0
#define EEPROM_HUMI_ADDR 4

// WiFi
char ssid[] = "nvthiets";
char pass[] = "1234567890";

// Blynk timer
BlynkTimer timer;

// Ngưỡng cảnh báo
float tempThreshold = 32.0; // Nhiệt độ mặc định
float humThreshold = 90.0;  // Độ ẩm mặc định
float step = 0.5;           // Bước tăng/giảm
bool alertSent = false;     // Trạng thái thông báo Blynk

// Trạng thái màn hình
int screenState = 0; // 0: Chính, 1: Nhiệt độ, 2: Độ ẩm
unsigned long prevTime = 0;
unsigned long lastButtonPress = 0;
unsigned long debounceDelay = 200;

// Dữ liệu LoRa
float receivedTemp = 0.0;
float receivedHum = 0.0;

// Biểu tượng TFT
static const uint8_t bitmap_Temp[] = {
  0x00, 0x06, 0x0f, 0x00, 0x00, 0x06, 0x1f, 0x80, 0x00, 0x06, 0x30, 0xc0, 0x02, 0x00, 0x20, 0x40,
  0x07, 0x00, 0x20, 0x40, 0x03, 0x0f, 0x26, 0x40, 0x00, 0x3f, 0xe6, 0x40, 0x00, 0x70, 0x66, 0x40,
  0x00, 0xc0, 0x26, 0x40, 0x00, 0xc0, 0x26, 0x40, 0x01, 0x80, 0x26, 0x40, 0x39, 0x80, 0x26, 0x40,
  0x39, 0x80, 0x26, 0x40, 0x01, 0x80, 0x26, 0x40, 0x00, 0xc0, 0x26, 0x40, 0x00, 0xc0, 0x26, 0x40,
  0x00, 0x70, 0x66, 0x40, 0x00, 0x3f, 0xe6, 0x60, 0x01, 0x1f, 0xe6, 0x60, 0x07, 0x00, 0xcf, 0x30,
  0x06, 0x00, 0xcf, 0x30, 0x00, 0x06, 0xd9, 0xb0, 0x00, 0x06, 0xcf, 0xb0, 0x00, 0x06, 0xcf, 0x30,
  0x00, 0x00, 0x60, 0x60, 0x00, 0x00, 0x70, 0xe0, 0x00, 0x00, 0x1f, 0xc0, 0x00, 0x00, 0x0f, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
static const uint8_t bitmap_Humi[] = {
  0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x0e, 0x00, 0x00, 0x00, 0x0a, 0x00, 0x00, 0x00, 0x11, 0x00,
  0x00, 0x10, 0x11, 0x80, 0x00, 0x30, 0x20, 0x80, 0x00, 0x28, 0x20, 0x80, 0x00, 0x4c, 0x40, 0x40,
  0x00, 0x44, 0x42, 0x40, 0x00, 0x86, 0x42, 0x40, 0x01, 0x82, 0x60, 0x40, 0x01, 0x01, 0x20, 0x80,
  0x02, 0x01, 0x1f, 0x00, 0x02, 0x00, 0x80, 0x00, 0x06, 0x00, 0x80, 0x00, 0x04, 0x00, 0x40, 0x00,
  0x0c, 0x00, 0x40, 0x00, 0x08, 0x00, 0x60, 0x00, 0x08, 0x00, 0x20, 0x00, 0x08, 0x00, 0x20, 0x00,
  0x08, 0x02, 0x20, 0x00, 0x08, 0x06, 0x20, 0x00, 0x08, 0x0c, 0x60, 0x00, 0x0c, 0x08, 0x40, 0x00,
  0x06, 0x00, 0xc0, 0x00, 0x03, 0x01, 0x80, 0x00, 0x01, 0xee, 0x00, 0x00, 0x00, 0x38, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

// Blynk slider callbacks
BLYNK_WRITE(V2) {
  float value = param.asFloat();
  if (value >= 0 && value <= 100) {
    tempThreshold = value;
    EEPROM.put(EEPROM_TEMP_ADDR, tempThreshold);
    EEPROM.commit();
    if (screenState == 1) displayTemperatureWarning();
  }
}

BLYNK_WRITE(V3) {
  float value = param.asFloat();
  if (value >= 0 && value <= 100) {
    humThreshold = value;
    EEPROM.put(EEPROM_HUMI_ADDR, humThreshold);
    EEPROM.commit();
    if (screenState == 2) displayHumidityWarning();
  }
}

void setup() {
  Serial.begin(115200);
  LoRaSerial.begin(9600, SERIAL_8N1, 16, 17);

  // Khởi tạo GPIO
  pinMode(BUTTON1_PIN, INPUT_PULLUP);
  pinMode(BUTTON2_PIN, INPUT_PULLUP);
  pinMode(BUTTON3_PIN, INPUT_PULLUP);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  // Khởi tạo EEPROM
  EEPROM.begin(EEPROM_SIZE);
  EEPROM.get(EEPROM_TEMP_ADDR, tempThreshold);
  EEPROM.get(EEPROM_HUMI_ADDR, humThreshold);
  if (isnan(tempThreshold) || tempThreshold < 0 || tempThreshold > 100) tempThreshold = 32.0;
  if (isnan(humThreshold) || humThreshold < 0 || humThreshold > 100) humThreshold = 90.0;

  // Khởi tạo RTC
  Wire.begin(21, 22);
  if (!rtc.begin()) {
    Serial.println("Couldn't find RTC");
    while (1);
  }
  rtc.adjust(DateTime(__DATE__, __TIME__)); // Uncomment to set RTC time

  // Khởi tạo TFT
  tft.initR(INITR_BLACKTAB);
  tft.fillScreen(ST7735_BLACK);
  tft.setRotation(3);

  // Kết nối Blynk
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  // Thiết lập timer Blynk
  timer.setInterval(1000L, sendBlynkData);
}

void loop() {
  Blynk.run();
  timer.run();

  unsigned long currentTime = millis();
  if (currentTime - prevTime >= 1000) {
    if (screenState == 0) {
      updateTime();
      updateWeather();
    }
    prevTime = currentTime;
  }

  checkButtons();
}

void sendBlynkData() {
  unsigned long startTime = millis();
  if (receivedTemp != 0.0 && receivedHum != 0.0) {
    Blynk.virtualWrite(V0, receivedTemp);
    Blynk.virtualWrite(V1, receivedHum);
    bool isAlert = (receivedTemp > tempThreshold || receivedHum > humThreshold);
    Blynk.virtualWrite(V4, isAlert ? 255 : 0);
    if (isAlert && !alertSent) {
      String eventMsg = "Temp: " + String(receivedTemp) + "°C, Hum: " + String(receivedHum) + "%";
      Blynk.logEvent("alert_event", eventMsg);
      alertSent = true;
    } else if (!isAlert) {
      alertSent = false;
    }
  }
}

void checkButtons() {
  if (digitalRead(BUTTON3_PIN) == LOW && millis() - lastButtonPress > debounceDelay) {
    lastButtonPress = millis();
    screenState = (screenState + 1) % 3;
    tft.fillScreen(ST7735_BLACK);
    if (screenState == 1) {
      tft.setCursor(20, 30);
      tft.setTextColor(ST77XX_GREEN, ST77XX_BLACK);
      tft.setTextSize(2);
      tft.println("Set Temp:");
      displayTemperatureWarning();
    } else if (screenState == 2) {
      tft.setCursor(20, 30);
      tft.setTextColor(ST77XX_GREEN, ST77XX_BLACK);
      tft.setTextSize(2);
      tft.println("Set Humi:");
      displayHumidityWarning();
    } else {
      EEPROM.put(EEPROM_TEMP_ADDR, tempThreshold);
      EEPROM.put(EEPROM_HUMI_ADDR, humThreshold);
      EEPROM.commit();
      // Update Blynk with the saved thresholds
      Blynk.virtualWrite(V2, tempThreshold);
      Blynk.virtualWrite(V3, humThreshold);
    }
  }

  if (screenState == 1 && millis() - lastButtonPress > debounceDelay) {
    if (digitalRead(BUTTON1_PIN) == LOW) {
      tempThreshold = tempThreshold + step;
      EEPROM.put(EEPROM_TEMP_ADDR, tempThreshold);
      EEPROM.commit();
      Blynk.virtualWrite(V2, tempThreshold); // Update Blynk
      displayTemperatureWarning();
      lastButtonPress = millis();
    } else if (digitalRead(BUTTON2_PIN) == LOW) {
      tempThreshold = tempThreshold - step;
      EEPROM.put(EEPROM_TEMP_ADDR, tempThreshold);
      EEPROM.commit();
      Blynk.virtualWrite(V2, tempThreshold); // Update Blynk
      displayTemperatureWarning();
      lastButtonPress = millis();
    }
  }
  if (screenState == 2 && millis() - lastButtonPress > debounceDelay) {
    if (digitalRead(BUTTON1_PIN) == LOW) {
      humThreshold = humThreshold + step;
      EEPROM.put(EEPROM_HUMI_ADDR, humThreshold);
      EEPROM.commit();
      Blynk.virtualWrite(V3, humThreshold); // Update Blynk
      displayHumidityWarning();
      lastButtonPress = millis();
    } else if (digitalRead(BUTTON2_PIN) == LOW) {
      humThreshold = humThreshold - step;
      EEPROM.put(EEPROM_HUMI_ADDR, humThreshold);
      EEPROM.commit();
      Blynk.virtualWrite(V3, humThreshold); // Update Blynk
      displayHumidityWarning();
      lastButtonPress = millis();
    }
  }
}

void updateTime() {
  DateTime now = rtc.now();
  tft.setCursor(13, 10);
  tft.setTextColor(ST77XX_GREEN, ST77XX_BLACK);
  tft.setTextSize(1);
  tft.println(daysOfTheWeek[now.dayOfTheWeek()]);

  tft.setCursor(58, 10);
  tft.setTextColor(ST77XX_GREEN, ST77XX_BLACK);
  tft.setTextSize(1);
  String currentDate = String(now.day()) + "-" + String(now.month()) + "-" + String(now.year());
  tft.println(currentDate);

  tft.drawRect(12, 24, 106, 28, ST77XX_MAGENTA);
  tft.setCursor(18, 31);
  tft.setTextColor(ST77XX_WHITE, ST77XX_BLACK);
  tft.setTextSize(2);
  String formattedTime =
    (now.hour() < 10 ? "0" + String(now.hour()) : String(now.hour())) + ":" +
    (now.minute() < 10 ? "0" + String(now.minute()) : String(now.minute())) + ":" +
    (now.second() < 10 ? "0" + String(now.second()) : String(now.second()));
  tft.print(formattedTime);
}

void updateWeather() {
  if (LoRaSerial.available()) {
    String receivedMessage = LoRaSerial.readString();
    int commaIndex = receivedMessage.indexOf(',');
    if (commaIndex != -1) {
      receivedTemp = receivedMessage.substring(0, commaIndex).toFloat();
      receivedHum = receivedMessage.substring(commaIndex + 1).toFloat();

      if (receivedTemp >= 0 && receivedTemp <= 50 && receivedHum >= 0 && receivedHum <= 100) {
        tft.drawBitmap(12, 60, bitmap_Temp, 30, 30, ST7735_BLUE);
        tft.setCursor(46, 67);
        tft.setTextColor(ST77XX_CYAN, ST77XX_BLACK);
        tft.setTextSize(2);
        tft.print(receivedTemp);
        printText("o", 105, 65, 1, ST77XX_CYAN);
        printText("C", 110, 67, 2, ST77XX_CYAN);

        tft.drawBitmap(12, 96, bitmap_Humi, 30, 30, ST7735_YELLOW);
        tft.setCursor(46, 103);
        tft.setTextColor(ST77XX_CYAN, ST77XX_BLACK);
        tft.setTextSize(2);
        tft.print(receivedHum);
        printText("%", 94, 103, 2, ST77XX_CYAN);

        bool isAlert = (receivedTemp > tempThreshold || receivedHum > humThreshold);
        digitalWrite(LED_PIN, isAlert ? HIGH : LOW);
        if (isAlert) tone(BUZZER_PIN, 3000);
        else noTone(BUZZER_PIN);
      }
    }
  }
}
void displayTemperatureWarning() {
  tft.setCursor(20, 50);
  tft.setTextColor(ST77XX_CYAN, ST77XX_BLACK);
  tft.setTextSize(2);
  tft.print(tempThreshold);
  tft.println(" C");
}

void displayHumidityWarning() {
  tft.setCursor(20, 50);
  tft.setTextColor(ST77XX_CYAN, ST77XX_BLACK);
  tft.setTextSize(2);
  tft.print(humThreshold);
  tft.println(" %");
}

void printText(String text, int x, int y, int text_size, uint16_t color) {
  tft.setCursor(x, y);
  tft.setTextColor(color, ST77XX_BLACK);
  tft.setTextSize(text_size);
  tft.println(text);
}