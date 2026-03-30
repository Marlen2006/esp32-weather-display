#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ── Настройки ──────────────────────────────────────────
#define SCREEN_WIDTH   128
#define SCREEN_HEIGHT  64
#define OLED_RESET     -1
#define SCREEN_ADDRESS 0x3C

const char* ssid     = "ВАШ_WIFI_SSID";
const char* password = "ВАШ_WIFI_ПАРОЛЬ";

const char* apiKey   = "ВАШ_API_КЛЮЧ";  // openweathermap.org
const char* city     = "Moscow";         // Ваш город
const char* lang     = "ru";             // Язык (ru / en)
const char* units    = "metric";         // metric = °C, imperial = °F

const unsigned long UPDATE_INTERVAL = 10UL * 60UL * 1000UL; // каждые 10 минут
// ───────────────────────────────────────────────────────

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

struct WeatherData {
  String description;
  float  temp;
  float  feels_like;
  int    humidity;
  float  wind_speed;
};

WeatherData weather;
unsigned long lastUpdate = 0;

// ── Получение погоды ────────────────────────────────────
bool fetchWeather() {
  if (WiFi.status() != WL_CONNECTED) return false;

  String url = "http://api.openweathermap.org/data/2.5/weather?q=";
  url += city;
  url += "&appid=" + String(apiKey);
  url += "&units=" + String(units);
  url += "&lang="  + String(lang);

  HTTPClient http;
  http.begin(url);
  int httpCode = http.GET();

  if (httpCode != HTTP_CODE_OK) {
    Serial.printf("HTTP error: %d\n", httpCode);
    http.end();
    return false;
  }

  String payload = http.getString();
  http.end();

  StaticJsonDocument<1024> doc;
  DeserializationError err = deserializeJson(doc, payload);
  if (err) {
    Serial.println("JSON parse error");
    return false;
  }

  weather.description = doc["weather"][0]["description"].as<String>();
  weather.temp        = doc["main"]["temp"];
  weather.feels_like  = doc["main"]["feels_like"];
  weather.humidity    = doc["main"]["humidity"];
  weather.wind_speed  = doc["wind"]["speed"];

  // Первая буква описания — заглавная
  if (weather.description.length() > 0)
    weather.description[0] = toupper(weather.description[0]);

  return true;
}

// ── Отрисовка на дисплее ────────────────────────────────
void drawWeather() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  // Город + описание
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print(city);
  display.setCursor(0, 10);
  display.print(weather.description);

  // Температура (крупно)
  display.setTextSize(2);
  display.setCursor(0, 24);
  display.print(weather.temp, 1);
  display.print((String(units) == "metric") ? " C" : " F");

  // Детали
  display.setTextSize(1);
  display.setCursor(0, 46);
  display.printf("Ощущается: %.1f", weather.feels_like);
  display.setCursor(0, 56);
  display.printf("Влажн: %d%%  Ветер: %.1fm/s", weather.humidity, weather.wind_speed);

  display.display();
}

void drawStatus(const char* msg) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 28);
  display.println(msg);
  display.display();
}

// ── setup / loop ────────────────────────────────────────
void setup() {
  Serial.begin(115200);

  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println("SSD1306 не найден");
    while (true);
  }

  display.clearDisplay();
  display.display();

  // Подключение к Wi-Fi
  drawStatus("Подключение к Wi-Fi...");
  WiFi.begin(ssid, password);
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  if (WiFi.status() != WL_CONNECTED) {
    drawStatus("Wi-Fi: ошибка!");
    while (true);
  }

  Serial.println("\nWi-Fi подключён: " + WiFi.localIP().toString());
  drawStatus("Загрузка погоды...");

  if (fetchWeather()) {
    drawWeather();
  } else {
    drawStatus("Ошибка API!");
  }
  lastUpdate = millis();
}

void loop() {
  if (millis() - lastUpdate >= UPDATE_INTERVAL) {
    drawStatus("Обновление...");
    if (fetchWeather()) {
      drawWeather();
    } else {
      drawStatus("Ошибка обновления");
    }
    lastUpdate = millis();
  }
}
