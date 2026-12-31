
#include <Arduino.h>
#include <Wire.h>
#include <Keypad.h>
#include <LiquidCrystal_I2C.h>

// ====================================
// GAME 3 - TEBAK ANGKA
// ESP32 + KEYPAD 4x5 + LCD I2C
// ====================================

// LCD
#define LCD_SDA 21
#define LCD_SCL 22
#define LCD_ADDR 0x27

LiquidCrystal_I2C lcd(LCD_ADDR, 16, 2);

// ====================================
// KEYPAD 4x5 (20 TOMBOL)
// ====================================

const byte ROWS = 5;
const byte COLS = 4;

// F = F1
// G = F2
// U = Atas
// D = Bawah
// E = ESC
// N = ENT
// L = Kiri
// R = Kanan

char keys[ROWS][COLS] = {
  {'F', 'G', '#', '*'},
  {'1', '2', '3', 'U'},
  {'4', '5', '6', 'D'},
  {'7', '8', '9', 'E'},
  {'L', '0', 'R', 'N'}
};

// Pin ESP32
byte rowPins[ROWS] = {
  13, 14, 16, 17, 27
};

byte colPins[COLS] = {
  18, 19, 25, 26
};

Keypad keypad = Keypad(
  makeKeymap(keys),
  rowPins,
  colPins,
  ROWS,
  COLS
);

// ====================================
// VARIABEL PERMAINAN
// ====================================

int angkaRahasia = 0;
int tebakan = -1;
int jumlahPercobaan = 0;

enum GameState {
  INPUT_ANGKA,
  PETUNJUK,
  MENANG
};

GameState state = INPUT_ANGKA;

unsigned long waktuPetunjuk = 0;

// ====================================
// FUNGSI LCD
// ====================================

void tampilLCD(String baris1, String baris2) {
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print(baris1.substring(0, 16));

  lcd.setCursor(0, 1);
  lcd.print(baris2.substring(0, 16));
}

// ====================================
// TAMPILKAN INPUT
// ====================================

void tampilInput() {
  if (tebakan == -1) {
    tampilLCD(
      "TEBAK ANGKA 1-9",
      "Pilih angka..."
    );
  }

  else {
    tampilLCD(
      "TEBAK ANGKA 1-9",
      "Angka: " + String(tebakan) + " ENT=OK"
    );
  }
}

// ====================================
// GAME BARU
// ====================================

void mulaiGame() {
  angkaRahasia = random(1, 10);

  tebakan = -1;
  jumlahPercobaan = 0;

  state = INPUT_ANGKA;

  Serial.println();
  Serial.println("=== GAME BARU ===");

  tampilInput();
}

// ====================================
// CEK TEBAKAN
// ====================================

void cekTebakan() {
  if (tebakan == -1) {
    tampilLCD(
      "BELUM ADA ANGKA",
      "Pilih angka dulu"
    );

    state = PETUNJUK;
    waktuPetunjuk = millis();
    return;
  }

  jumlahPercobaan++;

  Serial.print("Tebakan: ");
  Serial.println(tebakan);

  if (tebakan == angkaRahasia) {
    state = MENANG;

    tampilLCD(
      "KAMU MENANG!",
      "Coba:" + String(jumlahPercobaan) + " F1=ULANG"
    );

    Serial.println("TEBAKAN BENAR!");
  }

  else if (tebakan > angkaRahasia) {
    tampilLCD(
      "TERLALU BESAR!",
      "Coba lebih kecil"
    );

    state = PETUNJUK;
    waktuPetunjuk = millis();
  }

  else {
    tampilLCD(
      "TERLALU KECIL!",
      "Coba lebih besar"
    );

    state = PETUNJUK;
    waktuPetunjuk = millis();
  }
}

// ====================================
// SETUP
// ====================================

void setup() {
  Serial.begin(115200);

  Wire.begin(LCD_SDA, LCD_SCL);

  lcd.init();
  lcd.backlight();

  randomSeed(esp_random());

  tampilLCD(
    "CNC STORE",
    "GAME TEBAK ANGKA"
  );

  delay(1500);

  tampilLCD(
    "ESP32 + KEYPAD",
    "SIAP BERMAIN!"
  );

  delay(1000);

  mulaiGame();
}

// ====================================
// LOOP
// ====================================

void loop() {
  char tombol = keypad.getKey();

  // F1 = permainan baru
  if (tombol == 'F') {
    mulaiGame();
    return;
  }

  // Tampilan petunjuk sementara
  if (state == PETUNJUK) {
    if (millis() - waktuPetunjuk >= 1300) {
      tebakan = -1;
      state = INPUT_ANGKA;
      tampilInput();
    }

    return;
  }

  if (!tombol) return;

  Serial.print("Tombol: ");
  Serial.println(tombol);

  // Jika sudah menang, tunggu F1
  if (state == MENANG) {
    return;
  }

  // Input angka 1-9
  if (tombol >= '1' && tombol <= '9') {
    tebakan = tombol - '0';
    tampilInput();
    return;
  }

  // Konfirmasi dengan ENT atau #
  if (tombol == 'N' || tombol == '#') {
    cekTebakan();
    return;
  }

  // Hapus input dengan ESC atau *
  if (tombol == 'E' || tombol == '*') {
    tebakan = -1;
    tampilInput();
    return;
  }

  // Angka 0 tidak digunakan
  if (tombol == '0') {
    tampilLCD(
      "ANGKA 1-9 SAJA",
      "Pilih angka lain"
    );

    state = PETUNJUK;
    waktuPetunjuk = millis();
    return;
  }
}
