#include <LiquidCrystal.h>
#include <EEPROM.h>

LiquidCrystal lcd(12, 11, A5, A4, 3, 2);
const int sensor = A1;
const int buzzer = 8;
const int startButton = 7;

// EEPROM calibration for percentage calculation
struct CalPoint {
  float measured;  // Raw ADC reading
  float actual;    // Real voltage for percentage
};
const int numCalPoints = 6;
const int calAddress = 0;
CalPoint defaultCalPoints[numCalPoints] = {
  {6.0, 7.0},   // 0% point
  {6.5, 7.4}, 
  {6.7, 7.6},   // 25% point
  {7.4, 8.3},   // 50% point
  {7.9, 8.7},   // 75% point
  {8.3, 9.4}    // 100% point (safety margin)
};

// Voltage measurement
const float vref = 4.6;
const float minVoltage = 6.0;
const float maxVoltage = 8.4;
const float R1 = 23260.0;
const float R2 = 11000.0;
const float baseFactor = 7.45/2.7;

// Smoothing 
bool isFirstReading = true;
float smoothVoltage = 0;
const int avgSize = 10;
float buffer[avgSize] = {0};
int avgIndex = 0;

// Timer 
const unsigned long alertInterval = 5000; // 1h
unsigned long cycleStartTime = 0;
unsigned long lastUpdateTime = 0;
const unsigned long updateInterval = 1000; 
bool shouldBeep = false;
unsigned long lastBeepTime = 0;
const unsigned long beepInterval = 600; 
bool cycleRunning = false;
bool cycleCompleted = false; 
bool hasBeeped = false;     

// Voltage-dependent smoothing
float alpha = 0.02;
const float alphaHigh = 0.05;
const float alphaLow = 0.01;
const float voltageChangeThreshold = 0.1;
float lastVoltage = 0;

// Battery display 
int lastDisplayPercent = -1;

unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50;
int buttonState;
int lastButtonState = HIGH;

float getCalibratedVoltageForPercentage(float rawVoltage) {
  CalPoint points[numCalPoints];
  EEPROM.get(calAddress, points);
  
  for (int i = 1; i < numCalPoints; i++) {
    if (rawVoltage <= points[i].measured) {
      float ratio = (rawVoltage - points[i-1].measured) / 
                   (points[i].measured - points[i-1].measured);
      return points[i-1].actual + 
             ratio * (points[i].actual - points[i-1].actual);
    }
  }
  return rawVoltage;
}

void saveCalibration() {
  EEPROM.put(calAddress, defaultCalPoints);
  Serial.println("Calibration saved!");
}

int mapLiPoPercent(float voltage) {
  voltage = constrain(voltage, minVoltage, maxVoltage);
  if (voltage >= 8.25) return 100;
  else if (voltage >= 7.90) return map(voltage * 100, 790, 825, 75, 100);
  else if (voltage >= 7.40) return map(voltage * 100, 740, 790, 50, 75);
  else if (voltage >= 6.70) return map(voltage * 100, 670, 740, 25, 50);
  else return map(voltage * 100, 600, 670, 0, 25);
}

int readStable(int pin) {
  int a = analogRead(pin); delay(20);
  int b = analogRead(pin); delay(20);
  int c = analogRead(pin);
  
  if ((a <= b && b <= c) || (c <= b && b <= a)) return b;
  if ((b <= a && a <= c) || (c <= a && a <= b)) return a;
  return c;
}

void updateDisplay(int percent, unsigned long remaining) {
  if (percent != lastDisplayPercent) {
    lcd.setCursor(0, 0);
    lcd.print("Battery: ");
    lcd.print(percent);
    lcd.print("%   ");
    lastDisplayPercent = percent;
  }

  lcd.setCursor(0, 1);
  if (cycleCompleted) {
    lcd.print("COMPLETED!    ");
  } else if (!cycleRunning) {
    lcd.print("Cycle: 00:00 ");
  } else {
    unsigned long seconds = (remaining / 1000) % 60;
    unsigned long minutes = (remaining / 60000) % 60;
    lcd.print("Cycle: ");
    if (minutes < 10) lcd.print("0");
    lcd.print(minutes);
    lcd.print(":");
    if (seconds < 10) lcd.print("0");
    lcd.print(seconds);
    lcd.print("   ");
  }
}

void setup() {
  Serial.begin(115200);
  lcd.begin(16, 2);
  
  // Uncomment ONLY ONCE to save calibration
  //saveCalibration();
  
  pinMode(buzzer, OUTPUT);
  pinMode(sensor, INPUT);
  pinMode(startButton, INPUT_PULLUP);
  
  cycleStartTime = millis();
  lastUpdateTime = millis();
  lcd.setCursor(0, 0);
  lcd.print("Battery: ---%");
  lcd.setCursor(0, 1);
  lcd.print("Cycle: 00:00");
}

void loop() {
  unsigned long currentTime = millis();
  
  // Handle beeping
  static byte beepCount = 0;
  if (shouldBeep) {
    if (currentTime - lastBeepTime >= beepInterval) {
      if (beepCount < 6) {
        digitalWrite(buzzer, beepCount % 2 == 0 ? HIGH : LOW);
        lastBeepTime = currentTime;
        beepCount++;
      } else {
        shouldBeep = false;
        beepCount = 0;
        digitalWrite(buzzer, LOW);
        hasBeeped = true;
      }
    }
  }

  // Button handling
  int reading = digitalRead(startButton);
  if (reading != lastButtonState) {
    lastDebounceTime = currentTime;
  }
  
  if ((currentTime - lastDebounceTime) > debounceDelay) {
    if (reading != buttonState) {
      buttonState = reading;
      
      if (buttonState == LOW) {
        if (cycleCompleted) {
          cycleCompleted = false;
          hasBeeped = false;
        }
        cycleRunning = !cycleRunning;
        if (cycleRunning) {
          cycleStartTime = currentTime;
          shouldBeep = false;
          beepCount = 0;
        }
      }
    }
  }
  lastButtonState = reading;

  // Voltage reading and processing
  int raw = readStable(sensor);
  float voltage = raw * (vref / 1023.0) * baseFactor;
  
  // For percentage (calibrated)
  float percentageVoltage = getCalibratedVoltageForPercentage(voltage);

  // Smoothing
  float voltageChange = abs(percentageVoltage - lastVoltage);
  alpha = (voltageChange > voltageChangeThreshold) ? alphaHigh : alphaLow;
  lastVoltage = percentageVoltage;

  if (isFirstReading) {
    smoothVoltage = percentageVoltage;
    for (int i = 0; i < avgSize; i++) buffer[i] = percentageVoltage;
    isFirstReading = false;
  }
  
  smoothVoltage = alpha * percentageVoltage + (1 - alpha) * smoothVoltage;
  buffer[avgIndex] = smoothVoltage;
  avgIndex = (avgIndex + 1) % avgSize;
  
  float ultraStable = 0;
  for (int i = 0; i < avgSize; i++) ultraStable += buffer[i];
  ultraStable /= avgSize;

  int chargePercent = mapLiPoPercent(ultraStable);

  // Timer logic
  unsigned long elapsed = cycleRunning ? (currentTime - cycleStartTime) : 0;
  unsigned long remaining = (elapsed >= alertInterval) ? 0 : (alertInterval - elapsed);

  if (cycleRunning && elapsed >= alertInterval && !cycleCompleted) {
    cycleRunning = false;
    cycleCompleted = true;
    shouldBeep = true;
    lastBeepTime = currentTime;
  }

  // Update display
  if (currentTime - lastUpdateTime >= updateInterval) {
    updateDisplay(chargePercent, remaining);
    lastUpdateTime = currentTime;
    
    // Detailed info in Serial Monitor
    Serial.print("Raw Voltage: "); Serial.print(voltage, 2);
    Serial.print("V | Calibrated: "); Serial.print(ultraStable, 2);
    Serial.print("V ("); Serial.print(chargePercent); Serial.println("%)");
  }

  delay(100);
}