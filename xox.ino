
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ====================================
// GAME 2 - TIC TAC TOE (XOX)
// ESP32 + OLED + 3 TOMBOL
// ====================================

// OLED
#define OLED_SDA 21
#define OLED_SCL 22
#define OLED_ADDR 0x3C

Adafruit_SSD1306 display(128, 64, &Wire, -1);

// TOMBOL
#define BTN_GESER 25
#define BTN_PILIH 26
#define BTN_RESET 27

// ====================================
// VARIABEL GAME
// ====================================

char papan[9];

char pemain = 'X';
char pemenang = ' ';

int cursor = 0;

bool gameSelesai = false;

// ====================================
// DEBOUNCE TOMBOL
// ====================================

struct Tombol {
  byte pin;
  bool terakhir;
  bool stabil;
  unsigned long berubah;
};

Tombol btnGeser = {BTN_GESER, HIGH, HIGH, 0};
Tombol btnPilih = {BTN_PILIH, HIGH, HIGH, 0};
Tombol btnReset = {BTN_RESET, HIGH, HIGH, 0};

bool ditekan(Tombol &t) {
  bool baca = digitalRead(t.pin);

  if (baca != t.terakhir) {
    t.berubah = millis();
  }

  t.terakhir = baca;

  if (millis() - t.berubah >= 30 &&
      baca != t.stabil) {

    t.stabil = baca;
    return baca == LOW;
  }

  return false;
}

// ====================================
// GAMBAR SIMBOL X DAN O
// ====================================

void gambarSimbol(int posisi, char simbol) {
  int kolom = posisi % 3;
  int baris = posisi / 3;

  int x = 12 + kolom * 20;
  int y = 12 + baris * 20;

  if (simbol == 'X') {
    display.drawLine(
      x - 6, y - 6,
      x + 6, y + 6,
      SSD1306_WHITE
    );

    display.drawLine(
      x + 6, y - 6,
      x - 6, y + 6,
      SSD1306_WHITE
    );
  }

  if (simbol == 'O') {
    display.drawCircle(
      x, y, 6,
      SSD1306_WHITE
    );
  }
}

// ====================================
// TAMPILAN OLED
// ====================================

void gambarGame() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  // Papan 3x3
  display.drawRect(
    2, 2, 60, 60,
    SSD1306_WHITE
  );

  // Garis vertikal
  display.drawFastVLine(22, 2, 60, SSD1306_WHITE);
  display.drawFastVLine(42, 2, 60, SSD1306_WHITE);

  // Garis horizontal
  display.drawFastHLine(2, 22, 60, SSD1306_WHITE);
  display.drawFastHLine(2, 42, 60, SSD1306_WHITE);

  // Gambar X / O
  for (int i = 0; i < 9; i++) {
    gambarSimbol(i, papan[i]);
  }

  // Kotak kursor
  if (!gameSelesai) {
    int kolom = cursor % 3;
    int baris = cursor / 3;

    int x = 4 + kolom * 20;
    int y = 4 + baris * 20;

    display.drawRect(
      x, y, 16, 16,
      SSD1306_WHITE
    );
  }

  // Informasi sisi kanan
  display.setTextSize(1);

  if (!gameSelesai) {
    display.setCursor(69, 7);
    display.print("GILIRAN");

    display.setTextSize(3);
    display.setCursor(84, 23);
    display.print(pemain);

    display.setTextSize(1);
    display.setCursor(73, 52);
    display.print("MAIN!");
  }

  else if (pemenang == 'S') {
    display.setCursor(76, 7);
    display.print("HASIL");

    display.setTextSize(2);
    display.setCursor(73, 25);
    display.print("SERI");

    display.setTextSize(1);
    display.setCursor(72, 52);
    display.print("RESET");
  }

  else {
    display.setCursor(69, 7);
    display.print("PEMENANG");

    display.setTextSize(3);
    display.setCursor(84, 23);
    display.print(pemenang);

    display.setTextSize(1);
    display.setCursor(72, 52);
    display.print("RESET");
  }

  display.display();
}

// ====================================
// CEK PEMENANG
// ====================================

char cekPemenang() {
  const byte garis[8][3] = {
    {0, 1, 2},
    {3, 4, 5},
    {6, 7, 8},
    {0, 3, 6},
    {1, 4, 7},
    {2, 5, 8},
    {0, 4, 8},
    {2, 4, 6}
  };

  for (int i = 0; i < 8; i++) {
    byte a = garis[i][0];
    byte b = garis[i][1];
    byte c = garis[i][2];

    if (papan[a] != ' ' &&
        papan[a] == papan[b] &&
        papan[b] == papan[c]) {
      return papan[a];
    }
  }

  // Cek kotak kosong
  for (int i = 0; i < 9; i++) {
    if (papan[i] == ' ') {
      return ' ';
    }
  }

  return 'S'; // Seri
}

// ====================================
// RESET GAME
// ====================================

void resetGame() {
  for (int i = 0; i < 9; i++) {
    papan[i] = ' ';
  }

  pemain = 'X';
  pemenang = ' ';
  cursor = 0;
  gameSelesai = false;

  gambarGame();

  Serial.println("Game baru dimulai!");
}

// ====================================
// PILIH KOTAK
// ====================================

void pilihKotak() {
  if (gameSelesai) return;

  // Kotak terisi tidak boleh ditimpa
  if (papan[cursor] != ' ') {
    Serial.println("Kotak sudah terisi!");
    return;
  }

  papan[cursor] = pemain;

  Serial.print("Pemain ");
  Serial.print(pemain);
  Serial.print(" memilih kotak ");
  Serial.println(cursor + 1);

  char hasil = cekPemenang();

  if (hasil != ' ') {
    gameSelesai = true;
    pemenang = hasil;

    if (hasil == 'S') {
      Serial.println("GAME SERI!");
    }
    else {
      Serial.print("Pemenang: ");
      Serial.println(hasil);
    }
  }

  else {
    pemain = (pemain == 'X') ? 'O' : 'X';
  }

  gambarGame();
}

// ====================================
// SETUP
// ====================================

void setup() {
  Serial.begin(115200);

  pinMode(BTN_GESER, INPUT_PULLUP);
  pinMode(BTN_PILIH, INPUT_PULLUP);
  pinMode(BTN_RESET, INPUT_PULLUP);

  Wire.begin(OLED_SDA, OLED_SCL);

  if (!display.begin(
        SSD1306_SWITCHCAPVCC,
        OLED_ADDR)) {

    Serial.println("OLED tidak terdeteksi!");

    while (true) {
      delay(100);
    }
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(2);
  display.setCursor(20, 10);
  display.println("TIC TAC");

  display.setCursor(45, 35);
  display.println("TOE");

  display.setTextSize(1);
  display.setCursor(24, 56);
  display.println("CNC STORE");

  display.display();

  delay(1500);

  resetGame();
}

// ====================================
// LOOP
// ====================================

void loop() {
  bool geser = ditekan(btnGeser);
  bool pilih = ditekan(btnPilih);
  bool reset = ditekan(btnReset);

  if (reset) {
    resetGame();
    return;
  }

  if (gameSelesai) {
    return;
  }

  // Pindah posisi pilihan
  if (geser) {
    cursor++;

    if (cursor >= 9) {
      cursor = 0;
    }

    gambarGame();
  }

  // Masukkan X atau O
  if (pilih) {
    pilihKotak();
  }
}
