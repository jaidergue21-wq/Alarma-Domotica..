#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <RTClib.h>
#include <Servo.h>

const int UMBRAL_CLARO = 700;
const int UMBRAL_OSCURO = 300;
const int HORA_ALARMA = 7;
const int MINUTO_ALARMA = 0;
const int PIN_LDR = A0;
const int PIN_SERVO = 9;
const int PIN_BUZZER = 8;
const int PIN_LED_ROJO = 5;
const int PIN_LED_VERDE = 6;
const int PIN_PULSADOR = 7;
const int PER_ABIERTA = 0;
const int PER_MEDIA = 1;
const int PER_CERRADA = 2;

LiquidCrystal_I2C lcd(0x27, 16, 2);
RTC_DS3231 rtc;
Servo servoPersiana;

bool alarmaActiva = false;
bool alarmaProgramada = true;
int estadoPersiana = PER_ABIERTA;
int ultimoEstado = -1;

void setup() {
  Serial.begin(9600);
  pinMode(PIN_LDR, INPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_LED_ROJO, OUTPUT);
  pinMode(PIN_LED_VERDE, OUTPUT);
  pinMode(PIN_PULSADOR, INPUT_PULLUP);
  lcd.init();
  lcd.backlight();
  lcd.clear();
  if (!rtc.begin()) {
    lcd.setCursor(0, 0);
    lcd.print("Error RTC");
    while (1);
  }
  if (!rtc.isrunning()) {
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }
  servoPersiana.attach(PIN_SERVO);
  digitalWrite(PIN_LED_ROJO, LOW);
  digitalWrite(PIN_LED_VERDE, LOW);
  noTone(PIN_BUZZER);
}

void loop() {
  ajustarPersianaPorLuz();
  if (digitalRead(PIN_PULSADOR) == LOW) {
    if (alarmaActiva) {
      alarmaActiva = false;
      alarmaProgramada = false;
      noTone(PIN_BUZZER);
    }
  }
  DateTime ahora = rtc.now();
  int hora = ahora.hour();
  int minuto = ahora.minute();
  if (alarmaProgramada && !alarmaActiva && hora == HORA_ALARMA && minuto == MINUTO_ALARMA) {
    alarmaActiva = true;
  }
  if (alarmaActiva) {
    tone(PIN_BUZZER, 1000);
    digitalWrite(PIN_LED_ROJO, HIGH);
    digitalWrite(PIN_LED_VERDE, LOW);
  } else {
    noTone(PIN_BUZZER);
    digitalWrite(PIN_LED_ROJO, LOW);
    digitalWrite(PIN_LED_VERDE, HIGH);
  }
  mostrarLCD(hora, minuto, estadoPersiana);
  delay(100);
}

void ajustarPersianaPorLuz() {
  int luz = analogRead(PIN_LDR);
  if (luz > UMBRAL_CLARO) {
    estadoPersiana = PER_ABIERTA;
    moverServo(0);
  } else if (luz < UMBRAL_OSCURO) {
    estadoPersiana = PER_CERRADA;
    moverServo(90);
  } else {
    estadoPersiana = PER_MEDIA;
    moverServo(45);
  }
}

void moverServo(int angulo) {
  static int anguloActual = -1;
  if (anguloActual != angulo) {
    servoPersiana.write(angulo);
    anguloActual = angulo;
    delay(200);
  }
}

void mostrarLCD(int hora, int minuto, int estado) {
  char horaStr[9];
  sprintf(horaStr, "%02d:%02d", hora, minuto);
  lcd.setCursor(0, 0);
  lcd.print("Hora: ");
  lcd.print(horaStr);
  lcd.setCursor(0, 1);
  lcd.print("Persiana: ");
  if (estado == PER_ABIERTA) {
    lcd.print("Abierta ");
  } else if (estado == PER_MEDIA) {
    lcd.print("Media   ");
  } else {
    lcd.print("Cerrada ");
  }
}