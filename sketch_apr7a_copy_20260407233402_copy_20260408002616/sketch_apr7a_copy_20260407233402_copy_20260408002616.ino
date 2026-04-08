#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>

// --- Chân ---
#define PIN_TRIG    D5
#define PIN_ECHO    D6
#define PIN_FLAME   D3
#define PIN_SERVO   D4
#define PIN_MQ135   A0

Servo doorServo;
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Góc cửa
const int GOC_DONG = 60;
const int GOC_MO   = 0;

// Ngưỡng gas (phải test thực tế)
int GAS_THRESHOLD = 300;

// Timer không delay
unsigned long lastOpenTime = 0;
bool isDoorOpen = false;

void setup() {
  Serial.begin(115200);

  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_FLAME, INPUT);

  doorServo.attach(PIN_SERVO, 500, 2500);
  doorServo.write(GOC_DONG);

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("HE THONG READY");
  delay(1500);
  lcd.clear();
}

int getDistance() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  long duration = pulseIn(PIN_ECHO, HIGH, 26000);
  int distance = duration * 0.034 / 2;

  return distance;
}

void loop() {
  int distance = getDistance();
  int isFire = digitalRead(PIN_FLAME);
  int gasValue = analogRead(PIN_MQ135);

  // Debug Serial
  Serial.print("Gas: ");
  Serial.print(gasValue);
  Serial.print(" | Fire: ");
  Serial.print(isFire);
  Serial.print(" | Dist: ");
  Serial.println(distance);

  // ===== 1. NGUY HIỂM =====
  if (isFire == LOW || gasValue > GAS_THRESHOLD) {
    doorServo.write(GOC_MO);
    isDoorOpen = true;

    lcd.setCursor(0, 0);
    lcd.print("!! CANH BAO !! ");
    lcd.setCursor(0, 1);
    lcd.print("GAS/LUA: MO CUA");

    Serial.println(">>> NGUY HIEM <<<");
  }

  // ===== 2. CO NGUOI =====
  else if (distance > 2 && distance < 20) {
    doorServo.write(GOC_MO);
    isDoorOpen = true;
    lastOpenTime = millis();

    lcd.setCursor(0, 0);
    lcd.print("CHAO MUNG BAN  ");
    lcd.setCursor(0, 1);
    lcd.print("DANG MO CUA... ");
  }

  // ===== 3. TU DONG DONG SAU 5s =====
  else if (isDoorOpen && millis() - lastOpenTime > 5000) {
    doorServo.write(GOC_DONG);
    isDoorOpen = false;

    lcd.setCursor(0, 0);
    lcd.print("DONG CUA       ");
    lcd.setCursor(0, 1);
    lcd.print("AN TOAN        ");
  }

  // ===== 4. BINH THUONG =====
  else if (!isDoorOpen) {
    doorServo.write(GOC_DONG);

    lcd.setCursor(0, 0);
    lcd.print("AN TOAN        ");

    lcd.setCursor(0, 1);
    lcd.print("G:");
    lcd.print(gasValue);
    lcd.print(" D:");

    if (distance > 0) {
      lcd.print(distance);
      lcd.print("cm ");
    } else {
      lcd.print("--- ");
    }
  }

  delay(200);
}