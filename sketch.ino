#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>


// 1. KONFIGURASI PIN

const int THROTTLE_PIN = 34;   // GPIO34: input-only, ADC1
const int BUZZER_PIN   = 25;

const int OLED_SDA = 21;
const int OLED_SCL = 22;


// 2. KONFIGURASI OLED

#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64
#define OLED_ADDRESS  0x3C

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// Posisi elemen layar (piksel)
const int TITLE_LINE_Y      = 10;
const int BAR_X             = 0;
const int BAR_Y             = 34;
const int BAR_HEIGHT        = 10;
const int BAR_PADDING       = 2;                              // jarak isi bar ke garis bingkai
const int BAR_INNER_WIDTH   = SCREEN_WIDTH - (2 * BAR_PADDING);
const int BAR_INNER_HEIGHT  = BAR_HEIGHT - (2 * BAR_PADDING);
const int BANNER_HEIGHT     = 10;


// 3. KONSTANTA SISTEM

// ADC ESP32
const int ADC_RESOLUTION_BITS = 12;
const int ADC_MAX             = 4095;                  // 2^12 - 1
const int ADC_DEADZONE        = 100;                   // zona mati di tiap ujung
const int ADC_MIN_LIMIT       = ADC_DEADZONE;
const int ADC_MAX_LIMIT       = ADC_MAX - ADC_DEADZONE;

// Throttle
const float THROTTLE_MIN_PCT   = 0.0;
const float THROTTLE_MAX_PCT   = 100.0;
const float THROTTLE_SNAP_LOW  = 0.5;    // di bawah ini dianggap 0%
const float THROTTLE_SNAP_HIGH = 99.5;   // di atas ini dianggap 100%
const float THROTTLE_FILTER_ALPHA = 0.20; // makin kecil makin halus, makin lambat

// Arus
const float MAX_CURRENT            = 30.0;   // arus puncak pada throttle 100%
const float OVERCURRENT_ON         = 25.0;   // alarm aktif jika arus > nilai ini
const float OVERCURRENT_OFF        = 22.0;   // alarm mati jika arus < nilai ini
const float CURRENT_TIME_CONSTANT  = 600.0;  // ms, konstanta waktu efek lag
const float CURRENT_ZERO_THRESHOLD = 0.05;   // di bawah ini dibulatkan ke 0 A

// Interval proses (ms)
const unsigned long SENSOR_INTERVAL  = 20;
const unsigned long DISPLAY_INTERVAL = 100;
const unsigned long BUZZER_INTERVAL  = 250;
const unsigned long SERIAL_INTERVAL  = 250;

// Buzzer
const int BUZZER_FREQUENCY = 2000;   // Hz

// Serial
const long SERIAL_BAUD = 115200;


// 4. VARIABEL SISTEM


float filteredThrottle = 0.0;   // persen, sudah difilter
float batteryCurrent   = 0.0;   // ampere (simulasi)

bool overCurrent = false;       // status alarm (dengan histeresis)
bool buzzerState = false;       // true = buzzer sedang bunyi (fase ON)
bool oledReady   = false;

unsigned long previousSensorTime  = 0;
unsigned long previousDisplayTime = 0;
unsigned long previousBuzzerTime  = 0;
unsigned long previousSerialTime  = 0;


// 5. MEMBACA POTENSIOMETER


float readThrottle() {

  int adcValue = analogRead(THROTTLE_PIN);

  // Deadzone: ujung bawah dan atas mudah dicapai
  if (adcValue <= ADC_MIN_LIMIT) {
    return THROTTLE_MIN_PCT;
  }

  if (adcValue >= ADC_MAX_LIMIT) {
    return THROTTLE_MAX_PCT;
  }

  // Petakan ADC (di luar deadzone) ke 0..100 %
  float percentage =
    ((float)(adcValue - ADC_MIN_LIMIT) /
     (float)(ADC_MAX_LIMIT - ADC_MIN_LIMIT)) * THROTTLE_MAX_PCT;

  return percentage;
}


// 6. FILTER THROTTLE


void updateThrottle() {

  float rawThrottle = readThrottle();

  // Low-pass filter (exponential moving average) agar nilai stabil
  filteredThrottle =
    (THROTTLE_FILTER_ALPHA * rawThrottle) +
    ((1.0 - THROTTLE_FILTER_ALPHA) * filteredThrottle);

  // Filter tidak pernah tepat 0 atau 100, jadi dibulatkan di ujung
  if (filteredThrottle < THROTTLE_SNAP_LOW) {
    filteredThrottle = THROTTLE_MIN_PCT;
  }

  if (filteredThrottle > THROTTLE_SNAP_HIGH) {
    filteredThrottle = THROTTLE_MAX_PCT;
  }
}


// 7. SIMULASI ARUS BATERAI


void updateCurrent(float deltaTime) {

  // Target arus sebanding dengan bukaan throttle
  float targetCurrent =
    (filteredThrottle / THROTTLE_MAX_PCT) * MAX_CURRENT;

  // Respons orde pertama: arus mengejar target secara bertahap (lag)
  float alpha = deltaTime / (CURRENT_TIME_CONSTANT + deltaTime);

  batteryCurrent += alpha * (targetCurrent - batteryCurrent);

  // Buang sisa arus sangat kecil saat throttle dilepas
  if (filteredThrottle == THROTTLE_MIN_PCT &&
      batteryCurrent < CURRENT_ZERO_THRESHOLD) {
    batteryCurrent = 0.0;
  }
}


// 8. LOGIKA OVER CURRENT DENGAN HISTERESIS


void checkOverCurrent() {

  // Alarm menyala ketika arus melewati batas atas
  if (!overCurrent && batteryCurrent > OVERCURRENT_ON) {
    overCurrent = true;
  }
  // Alarm mati hanya setelah arus turun di bawah batas bawah
  else if (overCurrent && batteryCurrent < OVERCURRENT_OFF) {
    overCurrent = false;
  }
}


// 9. KONTROL BUZZER


void updateBuzzer(unsigned long currentTime) {

  if (overCurrent) {

    // Bunyi putus-putus: ganti ON/OFF setiap BUZZER_INTERVAL
    if (currentTime - previousBuzzerTime >= BUZZER_INTERVAL) {

      previousBuzzerTime = currentTime;
      buzzerState = !buzzerState;

      if (buzzerState) {
        tone(BUZZER_PIN, BUZZER_FREQUENCY);  // PWM berfrekuensi
      } else {
        noTone(BUZZER_PIN);
      }
    }

  } else if (buzzerState) {

    // Kondisi normal: matikan buzzer sekali saja saat status berubah
    buzzerState = false;
    noTone(BUZZER_PIN);
  }
}


// 10. TAMPILAN OLED


void drawDisplay() {

  if (!oledReady) return;

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  // Judul
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("ECO-THROTTLE");
  display.drawLine(0, TITLE_LINE_Y, SCREEN_WIDTH - 1, TITLE_LINE_Y, SSD1306_WHITE);

  // Persentase throttle (angka besar)
  display.setTextSize(1);
  display.setCursor(0, 14);
  display.print("THROTTLE");

  display.setTextSize(2);
  display.setCursor(72, 12);
  display.print((int)(filteredThrottle + 0.5));
  display.print("%");

  // Bar throttle
  display.drawRect(BAR_X, BAR_Y, SCREEN_WIDTH, BAR_HEIGHT, SSD1306_WHITE);

  int barWidth =
    (int)((filteredThrottle / THROTTLE_MAX_PCT) * BAR_INNER_WIDTH);

  if (barWidth > 0) {
    display.fillRect(BAR_X + BAR_PADDING, BAR_Y + BAR_PADDING,
                     barWidth, BAR_INNER_HEIGHT, SSD1306_WHITE);
  }

  // Arus baterai (satu angka di belakang koma)
  display.setTextSize(1);
  display.setCursor(0, 49);
  display.print("CURRENT:");

  display.setCursor(68, 49);
  display.print(batteryCurrent, 1);
  display.print(" A");

  // Banner OVER CURRENT berkedip, sinkron dengan fase bunyi buzzer
  if (overCurrent && buzzerState) {

    display.fillRect(0, 0, SCREEN_WIDTH, BANNER_HEIGHT, SSD1306_WHITE);

    display.setTextColor(SSD1306_BLACK);
    display.setCursor(29, 1);
    display.print("OVER CURRENT");
  }

  display.display();
}


// 11. SERIAL MONITOR CSV


void printSerial(unsigned long currentTime) {

  Serial.print(currentTime);
  Serial.print(",");
  Serial.print(filteredThrottle, 1);
  Serial.print(",");
  Serial.print(batteryCurrent, 1);
  Serial.print(",");
  Serial.println(overCurrent ? "OVER_CURRENT" : "NORMAL");
}


// 12. SETUP

void setup() {

  Serial.begin(SERIAL_BAUD);

  analogReadResolution(ADC_RESOLUTION_BITS);

  pinMode(THROTTLE_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  noTone(BUZZER_PIN);

  Wire.begin(OLED_SDA, OLED_SCL);

  oledReady = display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS);

  if (oledReady) {

    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(1);

    display.setCursor(10, 20);
    display.println("ECO-THROTTLE");

    display.setCursor(10, 35);
    display.println("SYSTEM STARTING");

    display.display();

  } else {
    Serial.println("OLED NOT FOUND!");
  }

  // Mulai filter dari posisi potensiometer saat ini
  filteredThrottle = readThrottle();

  // Header CSV
  Serial.println("Time_ms,Throttle_pct,Current_A,Status");

  unsigned long now = millis();
  previousSensorTime  = now;
  previousDisplayTime = now;
  previousBuzzerTime  = now;
  previousSerialTime  = now;
}


// 13. LOOP UTAMA (tanpa delay, hanya millis)


void loop() {

  unsigned long currentTime = millis();

  // Baca throttle, perbarui arus, cek alarm
  if (currentTime - previousSensorTime >= SENSOR_INTERVAL) {

    float deltaTime = (float)(currentTime - previousSensorTime);
    previousSensorTime = currentTime;

    updateThrottle();
    updateCurrent(deltaTime);
    checkOverCurrent();
  }

  // Perbarui OLED
  if (currentTime - previousDisplayTime >= DISPLAY_INTERVAL) {

    previousDisplayTime = currentTime;
    drawDisplay();
  }

  // Perbarui buzzer
  updateBuzzer(currentTime);

  // Kirim data CSV
  if (currentTime - previousSerialTime >= SERIAL_INTERVAL) {

    previousSerialTime = currentTime;
    printSerial(currentTime);
  }
}
