#define BLYNK_PRINT Serial
#define BLYNK_TEMPLATE_ID   "TMPL3NNDS3ucK"
#define BLYNK_TEMPLATE_NAME "Gas Detector using ESP"
#define BLYNK_AUTH_TOKEN    "SagAcoURjb0t5NLm32VHFoVyl57UcPu8"

#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>

#define MQ6_ANALOG  34
#define BUZZER_PIN  26
#define LED_PIN     27

const char* ssid = "R-N";
const char* pass = "RN12345678";

int threshold = 500;
unsigned long lastPush = 0;

BLYNK_WRITE(V1) {
  threshold = param.asInt();
  Serial.print("THRESHOLD = ");
  Serial.println(threshold);
}

void setup() {
  pinMode(BUZZER_PIN, OUTPUT); digitalWrite(BUZZER_PIN, LOW);
  pinMode(LED_PIN,    OUTPUT); digitalWrite(LED_PIN,    LOW);
  pinMode(MQ6_ANALOG, INPUT);

  Serial.begin(115200);
  delay(1000);

  // Self test 3 beeps
  for (int i = 0; i < 3; i++) {
    digitalWrite(BUZZER_PIN, HIGH); digitalWrite(LED_PIN, HIGH); delay(500);
    digitalWrite(BUZZER_PIN, LOW);  digitalWrite(LED_PIN, LOW);  delay(500);
  }
  Serial.println("SELF TEST DONE");

  // WiFi
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, pass);
  Serial.print("WiFi");
  for (int i = 0; i < 20 && WiFi.status() != WL_CONNECTED; i++) {
    delay(500); Serial.print(".");
  }
  Serial.println(WiFi.status() == WL_CONNECTED ? " OK" : " FAILED");

  // Blynk
  Blynk.config(BLYNK_AUTH_TOKEN);
  Blynk.connect(3000);
  Serial.println(Blynk.connected() ? "Blynk OK" : "Blynk FAILED");

  // Calibrate — average clean air reading
  Serial.println("Calibrating...");
  delay(2000);
  long sum = 0;
  for (int i = 0; i < 50; i++) {
    sum += analogRead(MQ6_ANALOG);
    delay(100);
  }
  int avg = sum / 50;
  threshold = avg * 1.5;
  Serial.print("Clean air ADC = "); Serial.println(avg);
  Serial.print("Threshold     = "); Serial.println(threshold);
  if (Blynk.connected()) Blynk.virtualWrite(V1, threshold);

  Serial.println("READY");
}

void loop() {
  Blynk.run();

  int  raw = analogRead(MQ6_ANALOG);
  // ONLY analog — DOUT removed completely, it was causing always ON
  bool gas = (raw >= threshold);

  digitalWrite(BUZZER_PIN, gas ? HIGH : LOW);
  digitalWrite(LED_PIN,    gas ? HIGH : LOW);

  if (millis() - lastPush >= 1000) {
    lastPush = millis();
    Serial.print("ADC:"); Serial.print(raw);
    Serial.print(" THR:"); Serial.print(threshold);
    Serial.print(" GAS:"); Serial.println(gas ? "ON" : "off");
    if (Blynk.connected()) {
      Blynk.virtualWrite(V0, raw);
      Blynk.virtualWrite(V2, gas ? 1 : 0);
    }
  }
}