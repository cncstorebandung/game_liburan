
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ====================================
// GAME 1 - ADU KECEPATAN REAKSI
// ESP32 + OLED + 2 TOMBOL
// ====================================

// OLED
#define OLED_SDA 21
#define OLED_SCL 22
#define OLED_ADDR 0x3C

Adafruit_SSD1306 display(128, 64, &Wire, -1);

// PIN LED
#define LED_START 16
#define LED_P1 17
#define LED_P2 18

// PIN TOMBOL
#define BTN_P1 25
#define BTN_P2 26

// BUZZER 2 PIN
#define BUZZER 23

// false = buzzer aktif
// true  = buzzer pasif
const bool BUZZER_PASIF = false;

// ====================================
// VARIABEL GAME
// ====================================

enum GameState {
  PERSIAPAN,
  MENUNGGU,
  BERMAIN,
  HASIL
};

GameState state = PERSIAPAN;

unsigned long waktuFase = 0;
unsigned long waktuMulai = 0;
unsigned long waktuStart = 0;
unsigned long waktuReaksi = 0;

int pemenang = 0;
bool salahStart = false;

// ====================================
// DEBOUNCE TOMBOL
// ====================================

struct Tombol {
  byte pin;
  bool terakhir;
  bool stabil;
  unsigned long berubah;
};

Tombol tombol1 = {BTN_P1, HIGH, HIGH, 0};
Tombol tombol2 = {BTN_P2, HIGH, HIGH, 0};

bool ditekan(Tombol &t) {
  bool baca = digitalRead(t.pin);

  if (baca != t.terakhir) {
    t.berubah = millis();
  }

  t.terakhir = baca;

  if (millis() - t.berubah >= 20 &&
      baca != t.stabil) {

    t.stabil = baca;
    return baca == LOW;
  }

  return false;
}

// ====================================
// BUZZER AKTIF / PASIF
// ====================================

unsigned long buzzerSelesai = 0;
unsigned long buzzerToggle = 0;
bool buzzerLevel = false;

void bunyi(unsigned long durasi) {
  buzzerSelesai = millis() + durasi;
  buzzerToggle = micros();
  buzzerLevel = false;

  digitalWrite(BUZZER, BUZZER_PASIF ? LOW : HIGH);
}

void updateBuzzer() {
  if (buzzerSelesai == 0) return;

  if ((int32_t)(millis() - buzzerSelesai) >= 0) {
    digitalWrite(BUZZER, LOW);
    buzzerSelesai = 0;
    return;
  }

  if (BUZZER_PASIF) {
    unsigned long sekarang = micros();

    // Sekitar 2000 Hz
    if (sekarang - buzzerToggle >= 250) {
      buzzerToggle = sekarang;
      buzzerLevel = !buzzerLevel;
      digitalWrite(BUZZER, buzzerLevel);
    }
  }
}

// ====================================
// TAMPILAN OLED
// ====================================

void teksTengah(String teks, int y, int ukuran) {
  display.setTextSize(ukuran);

  int lebar = teks.length() * 6 * ukuran;
  int x = (128 - lebar) / 2;

  if (x < 0) x = 0;

  display.setCursor(x, y);
  display.print(teks);
}

void tampil(String utama, String info, String bawah) {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  teksTengah("REACTION GAME", 0, 1);

  display.drawLine(0, 13, 127, 13, SSD1306_WHITE);

  teksTengah(utama, 20, 2);
  teksTengah(info, 46, 1);
  teksTengah(bawah, 56, 1);

  display.display();
}

// ====================================
// RESET PERMAINAN
// ====================================

void resetGame() {
  digitalWrite(LED_START, LOW);
  digitalWrite(LED_P1, LOW);
  digitalWrite(LED_P2, LOW);
  digitalWrite(BUZZER, LOW);

  buzzerSelesai = 0;

  pemenang = 0;
  salahStart = false;
  waktuReaksi = 0;

  state = PERSIAPAN;
  waktuFase = millis();

  tampil(
    "BERSIAP!",
    "Siapkan jarimu",
    "Tunggu lampu start"
  );
}

// ====================================
// MULAI MENUNGGU
// ====================================

void mulaiMenunggu() {
  state = MENUNGGU;

  // Waktu acak 2 sampai 5 detik
  waktuMulai = millis() + random(2000, 5001);

  tampil(
    "TUNGGU...",
    "Jangan tekan dulu",
    "Bersiap!"
  );
}

// ====================================
// START PERMAINAN
// ====================================

void mulaiBermain() {
  digitalWrite(LED_START, HIGH);

  waktuStart = millis();
  state = BERMAIN;

  tampil(
    "MULAI!",
    "TEKAN SEKARANG!",
    "Siapa tercepat?"
  );
}

// ====================================
// HASIL PERMAINAN
// ====================================

void tampilHasil() {
  digitalWrite(LED_START, LOW);

  if (salahStart) {
    tampil(
      "CURANG!",
      "Player " + String(pemenang),
      "Terlalu cepat!"
    );

    bunyi(350);
  }

  else if (pemenang == 1) {
    digitalWrite(LED_P1, HIGH);

    tampil(
      "PLAYER 1",
      "MENANG!",
      String(waktuReaksi) + " ms"
    );

    bunyi(200);
  }

  else if (pemenang == 2) {
    digitalWrite(LED_P2, HIGH);

    tampil(
      "PLAYER 2",
      "MENANG!",
      String(waktuReaksi) + " ms"
    );

    bunyi(200);
  }

  else {
    digitalWrite(LED_P1, HIGH);
    digitalWrite(LED_P2, HIGH);

    tampil(
      "SERI!",
      "Bersamaan!",
      "Main lagi"
    );

    bunyi(200);
  }

  state = HASIL;
  waktuFase = millis();
}

// ====================================
// SETUP
// ====================================

void setup() {
  Serial.begin(115200);

  pinMode(LED_START, OUTPUT);
  pinMode(LED_P1, OUTPUT);
  pinMode(LED_P2, OUTPUT);

  pinMode(BTN_P1, INPUT_PULLUP);
  pinMode(BTN_P2, INPUT_PULLUP);

  pinMode(BUZZER, OUTPUT);

  digitalWrite(BUZZER, LOW);

  Wire.begin(OLED_SDA, OLED_SCL);

  if (!display.begin(
        SSD1306_SWITCHCAPVCC,
        OLED_ADDR)) {

    Serial.println("OLED tidak terdeteksi!");

    while (true) {
      delay(100);
    }
  }

  randomSeed(esp_random());

  tampil(
    "WELCOME!",
    "CNC STORE BANDUNG",
    "ESP32 REACTION GAME"
  );

  delay(1500);

  resetGame();
}

// ====================================
// LOOP
// ====================================

void loop() {
  updateBuzzer();

  unsigned long sekarang = millis();

  bool tekan1 = ditekan(tombol1);
  bool tekan2 = ditekan(tombol2);

  bool tahan1 = digitalRead(BTN_P1) == LOW;
  bool tahan2 = digitalRead(BTN_P2) == LOW;

  switch (state) {

    case PERSIAPAN:
      if (sekarang - waktuFase >= 1500 &&
          !tahan1 && !tahan2) {
        mulaiMenunggu();
      }
      break;

    case MENUNGGU:
      if (tekan1 || tekan2 || tahan1 || tahan2) {
        salahStart = true;
        pemenang = (tekan1 || tahan1) ? 1 : 2;
        tampilHasil();
      }

      else if ((int32_t)(sekarang - waktuMulai) >= 0) {
        mulaiBermain();
      }
      break;

    case BERMAIN:
      if (tekan1 || tekan2 || tahan1 || tahan2) {

        waktuReaksi = millis() - waktuStart;

        if ((tekan1 || tahan1) &&
            (tekan2 || tahan2)) {
          pemenang = 0;
        }
        else if (tekan1 || tahan1) {
          pemenang = 1;
        }
        else {
          pemenang = 2;
        }

        tampilHasil();
      }
      break;

    case HASIL:
      if (sekarang - waktuFase >= 3000 &&
          !tahan1 && !tahan2) {
        resetGame();
      }
      break;
  }
}
