#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <LiquidCrystal_I2C.h>
#include <ArduinoJson.h>
#include <Bounce2.h>

LiquidCrystal_I2C lcd(0x27, 20, 4);

const char *ssid = "Wokwi-GUEST";
const char *password = "";

const char *URL_API =
  "https://api.weatherapi.com/v1/current.json?key=c11009a9d28749e6af4164128261604&q=Sao%20Caetano%20do%20Sul&lang=pt";

String answer;

int tela = 0;
unsigned long lastInteraction = 0;
unsigned long lastUpdateAPI = 0;

const unsigned long timeoutTela = 5000;
const unsigned long intervalAPI = 60000;

Bounce bootButton = Bounce();


// ================= WIFI =================
void connectToWifi() {
  Serial.println("Conectando WiFi...");
  WiFi.begin(ssid, password);

  int tentativas = 0;

  while (WiFi.status() != WL_CONNECTED && tentativas < 30) {
    delay(500);
    Serial.print(".");
    tentativas++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nConectado!");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\nFalha WiFi");
  }
}


// ================= API =================
void connectToAPI() {
  if (WiFi.status() != WL_CONNECTED) return;

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient http;

  if (!http.begin(client, URL_API)) {
    Serial.println("Erro iniciar HTTP");
    return;
  }

  int httpCode = http.GET();

  if (httpCode == HTTP_CODE_OK) {
    answer = http.getString();
    Serial.println("API OK");
  } else {
    Serial.print("Erro HTTP: ");
    Serial.println(httpCode);
  }

  http.end();
}


// ================= TELAS =================
void getLocalization() {
  DynamicJsonDocument doc(2048);
  deserializeJson(doc, answer);

  lcd.clear();

  lcd.setCursor(0,0);
  lcd.print(doc["location"]["name"].as<String>());

  lcd.setCursor(0,1);
  lcd.print(doc["location"]["region"].as<String>());

  lcd.setCursor(0,2);
  String hora = doc["location"]["localtime"].as<String>();
  lcd.print(hora.substring(11));

  lcd.setCursor(0,3);
  lcd.print(doc["current"]["condition"]["text"].as<String>());
}

void getTemperature() {
  DynamicJsonDocument doc(2048);
  deserializeJson(doc, answer);

  lcd.clear();

  lcd.setCursor(0,0);
  lcd.printf("Temp: %.1f C", doc["current"]["temp_c"].as<float>());

  lcd.setCursor(0,1);
  lcd.printf("Sens: %.1f C", doc["current"]["feelslike_c"].as<float>());

  lcd.setCursor(0,2);
  lcd.printf("Umid: %d%%", doc["current"]["humidity"].as<int>());

  lcd.setCursor(0,3);
  lcd.printf("Nuvens: %d%%", doc["current"]["cloud"].as<int>());
}

void getWeather() {
  DynamicJsonDocument doc(2048);
  deserializeJson(doc, answer);

  lcd.clear();

  lcd.setCursor(0,0);
  lcd.printf("Vento: %.1f km/h", doc["current"]["wind_kph"].as<float>());

  lcd.setCursor(0,1);
  String dir = doc["current"]["wind_dir"].as<String>();

  if (dir == "N") lcd.print("Dir: Norte");
  else if (dir == "S") lcd.print("Dir: Sul");
  else if (dir == "E") lcd.print("Dir: Leste");
  else if (dir == "W") lcd.print("Dir: Oeste");
  else lcd.print("Dir: " + dir);

  lcd.setCursor(0,2);
  lcd.printf("Press: %d mb", doc["current"]["pressure_mb"].as<int>());

  lcd.setCursor(0,3);
  lcd.printf("UV: %.1f", doc["current"]["uv"].as<float>());
}

void updateTela() {
  if (tela == 0) getLocalization();
  if (tela == 1) getTemperature();
  if (tela == 2) getWeather();
}


// ================= SETUP =================
void setup() {
  Serial.begin(115200);

  lcd.init();
  lcd.backlight();

  bootButton.attach(0, INPUT_PULLUP);
  bootButton.interval(25);

  connectToWifi();
  connectToAPI();

  updateTela();
  lastInteraction = millis();
}


// ================= LOOP =================
void loop() {
  bootButton.update();

  // ===== BOTÃO =====
  if (bootButton.fell()) {
    tela++;
    if (tela > 2) tela = 0;

    updateTela();
    lastInteraction = millis();
  }

  // ===== INATIVIDADE (5s volta pra tela 0) =====
  if (millis() - lastInteraction > timeoutTela) {
    if (tela != 0) {
      tela = 0;
      updateTela();
    }
  }

  // ===== ATUALIZA API =====
  if (millis() - lastUpdateAPI > intervalAPI) {
    connectToAPI();
    updateTela();
    lastUpdateAPI = millis();
  }
}