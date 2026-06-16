#include <Arduino.h>

/* ============================================================
 *   MONITORING PINTU - ESP8266 (NodeMCU) - VERSI BLYNK IoT
 *   - Sensor jarak HC-SR04 + LCD I2C 16x2 + Buzzer
 *   - Tampilkan teks custom dari app (text_near / text_far)
 *   - Tombol ON/OFF buzzer (V0)
 * ============================================================ */

// ====== WAJIB DI PALING ATAS (dari Blynk Template) ======
#define BLYNK_TEMPLATE_ID   "TMPL67zxjlfkm"
#define BLYNK_TEMPLATE_NAME "pintu"
#define BLYNK_AUTH_TOKEN    "0VawFQ9S_1XoRmS_-HNppruDcY7Xb_DY"
#define BLYNK_PRINT Serial

#include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <time.h>

// ----------------------- WIFI ----------------------------
char ssid[] = "LAPTOP";
char pass[] = "ijlal123";

// ----------------------- ZONA WAKTU ----------------------
const long GMT_OFFSET = 7 * 3600;   // GMT+7 (WIB)

// ----------------------- PIN MAP -------------------------
#define TRIG   D5   // GPIO14
#define ECHO   D6   // GPIO12
#define BUZZER D7   // GPIO13
// LCD I2C: SDA = D2 (GPIO4), SCL = D1 (GPIO5)

// ----------------------- VIRTUAL PIN ---------------------
#define VPIN_BUZZER_SW  V0   // Switch ON/OFF buzzer
#define VPIN_TEXT_NEAR  V1   // Text Input (teks saat ada orang)
#define VPIN_TEXT_FAR   V2   // Text Input (teks saat aman)
#define VPIN_JARAK      V3   // Nilai jarak (cm)
#define VPIN_STATUS     V4   // Status (ADA ORANG / AMAN)
#define VPIN_LOG        V5   // Terminal/riwayat (opsional)

LiquidCrystal_I2C lcd(0x27, 16, 2);
BlynkTimer timer;

float distance;
bool  buzzerAllowed = true;
String textNear = "";
String textFar  = "";

// ---- Deklarasi fungsi (wajib di .cpp, beda dgn .ino) ----
void printLCD(String text);
String waktuSekarang();
void bacaSensor();

// ============ Fungsi split teks ke LCD ============
void printLCD(String text) {
  lcd.clear();
  String line1 = text.substring(0, 16);
  String line2 = "";
  if (text.length() > 16) line2 = text.substring(16, 32);
  lcd.setCursor(0, 0); lcd.print(line1);
  lcd.setCursor(0, 1); lcd.print(line2);
}

// ============ Waktu nyata (NTP) ============
String waktuSekarang() {
  time_t now = time(nullptr);
  if (now < 100000) return "(waktu...)";
  struct tm* t = localtime(&now);
  char buf[24];
  sprintf(buf, "%02d/%02d %02d:%02d:%02d",
          t->tm_mday, t->tm_mon + 1, t->tm_hour, t->tm_min, t->tm_sec);
  return String(buf);
}

// ============ Callback dari aplikasi Blynk ============
BLYNK_WRITE(VPIN_BUZZER_SW) {        // Switch buzzer (1=ON, 0=OFF)
  buzzerAllowed = (param.asInt() == 1);
}
BLYNK_WRITE(VPIN_TEXT_NEAR) {        // teks saat ada orang
  textNear = param.asStr();
}
BLYNK_WRITE(VPIN_TEXT_FAR) {         // teks saat aman
  textFar = param.asStr();
}

// ============ Saat terhubung ke Blynk ============
BLYNK_CONNECTED() {
  Serial.println(">> Terhubung ke Blynk!");
  Blynk.syncVirtual(VPIN_BUZZER_SW, VPIN_TEXT_NEAR, VPIN_TEXT_FAR);
}

// ============ Baca sensor + kirim ke Blynk (tiap 3 detik) ============
void bacaSensor() {
  digitalWrite(TRIG, LOW);  delayMicroseconds(2);
  digitalWrite(TRIG, HIGH); delayMicroseconds(10);
  digitalWrite(TRIG, LOW);

  long duration = pulseIn(ECHO, HIGH, 30000); // timeout 30 ms
  distance = duration * 0.034 / 2;

  bool adaOrang = (distance < 50 && distance > 0);
  String status = adaOrang ? "ADA ORANG" : "AMAN";

  // Kirim ke aplikasi Blynk
  Blynk.virtualWrite(VPIN_JARAK, distance);
  Blynk.virtualWrite(VPIN_STATUS, status);
  Blynk.virtualWrite(VPIN_LOG,
      waktuSekarang() + " | " + status + " | " + String(distance) + " cm\n");

  // ---- LCD ----
  if (adaOrang) {
    printLCD(textNear != "" ? textNear : "ADA ORANG");
    if (!buzzerAllowed) {
      lcd.setCursor(0, 1);
      lcd.print("BUZZER OFF");
    }
    // buzzer 3x
    if (buzzerAllowed) {
      for (int i = 0; i < 3; i++) {
        digitalWrite(BUZZER, HIGH); delay(200);
        digitalWrite(BUZZER, LOW);  delay(200);
      }
    }
  } else {
    printLCD(textFar != "" ? textFar : "AMAN");
  }
}

// ====================== SETUP =============================
void setup() {
  Serial.begin(115200);
  delay(300);

  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  pinMode(BUZZER, OUTPUT);
  digitalWrite(BUZZER, LOW);

  Wire.begin(D2, D1);   // SDA=D2, SCL=D1
  lcd.init();
  lcd.backlight();
  printLCD("Menghubungkan...");

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
  configTime(GMT_OFFSET, 0, "pool.ntp.org", "time.nist.gov");

  printLCD("WiFi Connected");
  timer.setInterval(3000L, bacaSensor);
}

// ====================== LOOP ==============================
void loop() {
  Blynk.run();
  timer.run();
}