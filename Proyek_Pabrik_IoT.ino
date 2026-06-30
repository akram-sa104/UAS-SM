/*******************************************************
 * SISTEM KEAMANAN PABRIK BERBASIS ESP32
 * PIR + MQ2 + LCD + BLYNK
 *******************************************************/

#define BLYNK_TEMPLATE_ID "TMPL6AuLKIo3H"
#define BLYNK_TEMPLATE_NAME "KONTROL PABRIK"
#define BLYNK_AUTH_TOKEN "0zmsKPSdV9ndQ3YcsOiEjLHRyiIoKY-o"

#define BLYNK_PRINT Serial

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

char ssid[] = "Wokwi-GUEST";
char pass[] = "";

BlynkTimer timer;
LiquidCrystal_I2C lcd(0x27,16,2);

/*******************************************************
 * PIN
 *******************************************************/
#define PIN_PIR        14
#define PIN_GAS        34
#define PIN_LED        25
#define PIN_BUZZER     26

/*******************************************************
 * KONSTANTA
 *******************************************************/
const int BATAS_GAS = 1800;
const unsigned long DURASI_LAMPU = 8000;
const unsigned long INTERVAL_BUZZER = 300;

/*******************************************************
 * STATUS SISTEM
 *******************************************************/
bool modeKeamanan = false;
bool lampuManual = false;
bool alarmSilence = false;

bool gerakan = false;
bool bahayaGas = false;
bool bahayaGerakan = false;

bool statusLampu = false;
bool statusAlarm = false;

/*******************************************************
 * SENSOR
 *******************************************************/
int nilaiGas = 0;
bool pirState = false;

/*******************************************************
 * TIMER
 *******************************************************/
unsigned long waktuGerakan = 0;
unsigned long waktuBuzzer = 0;

/*******************************************************
 * LCD BUFFER
 *******************************************************/
String lcdBaris1 = "";
String lcdBaris2 = "";

String lastBaris1 = "";
String lastBaris2 = "";

/*******************************************************
 * NOTIFIKASI
 *******************************************************/
bool notifGas = false;
bool notifGerakan = false;

/*******************************************************
 * CALLBACK BLYNK
 *******************************************************/
BLYNK_WRITE(V0)
{
  lampuManual = param.asInt();
}

BLYNK_WRITE(V1)
{
  alarmSilence = param.asInt();
}

BLYNK_WRITE(V3)
{
  modeKeamanan = param.asInt();
}

BLYNK_CONNECTED()
{
  Blynk.syncVirtual(V0);
  Blynk.syncVirtual(V1);
  Blynk.syncVirtual(V3);
}

/*******************************************************
 * PROTOTYPE
 *******************************************************/
void readSensors();
void processLamp();
void processAlarm();
void updateLCD();
void sendBlynk();
void serialDebug();

/*******************************************************
 * SETUP
 *******************************************************/
void setup()
{
  Serial.begin(115200);

  analogReadResolution(12);

  pinMode(PIN_PIR, INPUT);
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);

  digitalWrite(PIN_LED, LOW);
  noTone(PIN_BUZZER);

  lcd.init();
  lcd.backlight();

  lcd.setCursor(0,0);
  lcd.print("Sistem Pabrik");

  lcd.setCursor(0,1);
  lcd.print("Connecting...");

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  delay(1000);

  /******** RESET STATUS ********/
  gerakan = false;
  bahayaGas = false;
  bahayaGerakan = false;

  statusLampu = false;
  statusAlarm = false;

  notifGas = false;

  nilaiGas = 0;

  waktuGerakan = millis();
  waktuBuzzer = millis();

  lcd.clear();

  /******** TIMER ********/
  timer.setInterval(150L, readSensors);
  timer.setInterval(150L, processLamp);
  timer.setInterval(150L, processAlarm);

  timer.setInterval(400L, updateLCD);

  timer.setInterval(1000L, sendBlynk);

  timer.setInterval(1000L, serialDebug);
}

/*******************************************************
 * MEMBACA SENSOR
 *******************************************************/
void readSensors()
{
  //==============================
  // PIR
  //==============================
  pirState = digitalRead(PIN_PIR);

  if (pirState)
  {
    gerakan = true;
    waktuGerakan = millis();
  }

  if (millis() - waktuGerakan >= DURASI_LAMPU)
  {
    gerakan = false;
  }

  //==============================
  // MQ2
  //==============================
  nilaiGas = analogRead(PIN_GAS);

  bahayaGas = (nilaiGas >= BATAS_GAS);

  //==============================
  // PIR hanya aktif saat Mode Keamanan
  //==============================
  bahayaGerakan = modeKeamanan && gerakan;
}


/*******************************************************
 * PROSES LAMPU
 *******************************************************/
void processLamp()
{
  statusLampu = lampuManual || gerakan;

  digitalWrite(PIN_LED, statusLampu);
}


/*******************************************************
 * PROSES ALARM
 *******************************************************/
void processAlarm()
{
  statusAlarm =
      (bahayaGas || bahayaGerakan) &&
      !alarmSilence;

  static bool buzzerState = false;
  static bool ledBlink = false;

  if(statusAlarm)
  {
      if(millis() - waktuBuzzer >= INTERVAL_BUZZER)
      {
          waktuBuzzer = millis();

          buzzerState = !buzzerState;
          ledBlink = !ledBlink;

          if(buzzerState)
              tone(PIN_BUZZER,1200);
          else
              noTone(PIN_BUZZER);

          if(!lampuManual)
              digitalWrite(PIN_LED,ledBlink);
      }
  }
  else
  {
      buzzerState = false;
      ledBlink = false;

      noTone(PIN_BUZZER);

      digitalWrite(PIN_LED,statusLampu);
  }

  //==============================
  // NOTIFIKASI GAS
  //==============================
  if(bahayaGas && !notifGas)
  {
      Blynk.logEvent(
        "gas_bahaya",
        "🚨 PERINGATAN!Konsentrasi gas melebihi batas aman.Segera lakukan pemeriksaan area pabrik."
      );

      notifGas = true;
  }

  if(!bahayaGas)
  {
      notifGas = false;
  }


//==============================
// NOTIFIKASI GERAKAN
//==============================
  if(bahayaGerakan && !notifGerakan)
  {
     Blynk.logEvent(
        "gerakan_terdeteksi",
        "🚨 PERINGATAN!Gerakan terdeteksi pada area yang diamankan.Segera lakukan pengecekan lokasi."
     );

    notifGerakan = true;
  }

  if(!bahayaGerakan)
  {
    notifGerakan = false;
  }
}

/*******************************************************
 * UPDATE LCD
 *******************************************************/
void updateLCD()
{
  // Menentukan isi LCD
  if(statusAlarm)
  {
      if(bahayaGas)
      {
          lcdBaris1 = "!!! GAS !!!";
          lcdBaris2 = "ADC : " + String(nilaiGas);
      }
      else if(bahayaGerakan)
      {
          lcdBaris1 = "GERAKAN";
          lcdBaris2 = "TERDETEKSI";
      }
  }
  else
  {
      lcdBaris1 = "Gas:" + String(nilaiGas);

      lcdBaris2 =
          "L:" +
          String(statusLampu ? "ON " : "OFF") +
          " A:" +
          String(statusAlarm ? "ON" : "OFF");
  }

  // Update LCD hanya jika berubah
  if(lcdBaris1 != lastBaris1)
  {
      lcd.setCursor(0,0);
      lcd.print("                ");
      lcd.setCursor(0,0);
      lcd.print(lcdBaris1);

      lastBaris1 = lcdBaris1;
  }

  if(lcdBaris2 != lastBaris2)
  {
      lcd.setCursor(0,1);
      lcd.print("                ");
      lcd.setCursor(0,1);
      lcd.print(lcdBaris2);

      lastBaris2 = lcdBaris2;
  }
}


/*******************************************************
 * KIRIM DATA KE BLYNK
 *******************************************************/
void sendBlynk()
{
    Blynk.virtualWrite(V2, nilaiGas);

    Blynk.virtualWrite(V4, gerakan ? 255 : 0);

    Blynk.virtualWrite(V5,statusLampu ? 1 : 0);
}


/*******************************************************
 * SERIAL DEBUG
 *******************************************************/
void serialDebug()
{
    Serial.println("--------------------------------");

    Serial.print("Gas ADC        : ");
    Serial.println(nilaiGas);

    Serial.print("PIR            : ");
    Serial.println(pirState);

    Serial.print("Gerakan        : ");
    Serial.println(gerakan);

    Serial.print("Mode Keamanan  : ");
    Serial.println(modeKeamanan);

    Serial.print("Bahaya Gas     : ");
    Serial.println(bahayaGas);

    Serial.print("Bahaya Gerakan : ");
    Serial.println(bahayaGerakan);

    Serial.print("Lampu          : ");
    Serial.println(statusLampu);

    Serial.print("Alarm          : ");
    Serial.println(statusAlarm);

    Serial.println("--------------------------------");
}

/*******************************************************
 * LOOP
 *******************************************************/
void loop()
{
  Blynk.run();
  timer.run();
}