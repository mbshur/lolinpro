// ESP8266 LOLİN MQTT SERVER İÇİN (OPTİMİZE EDİLMİŞ SÜRÜM)
// Flash size 4M(FS:1MB OTA:~1019KB)
// MMU 32KB CACHE, 16KB IRAM(balanced)

#include <Arduino.h>
#include <ESP8266HTTPClient.h>
#include <ESP8266WiFi.h>
#include "LittleFS.h"
#include <sMQTTBroker.h>
#include <ESP8266mDNS.h>
#include <SPI.h>
#include <SD.h>
#include <time.h>

String ACL="0";
String eACL="0";

bool ACLilanciyim;

#if defined(ESP32)
  const int MAX_PIN = 20;      // ESP32 için geniş pin kapasitesi
  const int ANALOG_BASLANGIC = 14; // D0..D13 -> 0..13, A0..A5 -> 14..19
#else
  const int MAX_PIN = 10;      // ESP8266 için tam yeterli kapasite (D0..D8 -> 0..8, A0 -> 9)
  const int ANALOG_BASLANGIC = 9;
#endif



void mqttLogEkle(String hamMesaj);
// --- BROKER VE SİSTEM DEĞİŞKENLERİ ---
class MyBroker : public sMQTTBroker {
public:
  bool onEvent(sMQTTEvent *event) override {
    switch (event->Type()) {
      
      // 1. BAĞLANTI KONTROLÜ (Kullanıcı Adı / Şifre Doğrulama)
      case NewClient_sMQTTEventType: {
        sMQTTNewClientEvent *e = (sMQTTNewClientEvent*)event;
        String user = String(e->Login().c_str());
        String pass = String(e->Password().c_str());
        String cid  = String(e->Client()->getClientId().c_str());
        
        Serial.println("MQTT Baglanti Istegi -> ID: " + cid + " User: " + user);
        mqttLogEkle("BAGLANDI -> ID: " + cid + " User: " + user);

        // Örnek ACL: Şifresi yanlışsa bağlantıyı reddet
        // if (user != "lolin" || pass != "1234") return false;
      } break;

      // 2. İÇİNDEN GEÇEN VERİYİ OKUMA VE YAZMA (PUBLISH) ACL KONTROLÜ
       case Public_sMQTTEventType: {
        sMQTTPublicClientEvent *e = (sMQTTPublicClientEvent*)event;
        String topic   = String(e->Topic().c_str());
        String payload = String(e->Payload().c_str());

        // Dinamik ACL Seviyesini Yakala (Örn: ACL:3; veya ACL:1)
        int aclPos = payload.indexOf("ACL:");
        if (aclPos == -1) aclPos = topic.indexOf("ACL:"); // Topic içinde gelirse de yakala

        if (aclPos > -1) {
          String kaynak = (payload.indexOf("ACL:") > -1) ? payload : topic;
          String kalan = kaynak.substring(aclPos + 4);
          
          // ';' veya boşluk varsa oraya kadar olan kısmı al
          int bitis = kalan.indexOf(';');
          if (bitis == -1) bitis = kalan.indexOf(' ');
          String yeniACL = (bitis > -1) ? kalan.substring(0, bitis) : kalan;
          yeniACL.trim();

          if (yeniACL.length() > 0) {
            ACL = yeniACL;
            if (ACL == "0") {
              mqttLogEkle("✅ NORMAL DURUM -> ACL: 0 (Acil Durum Sona Erdi)");
            } else {
              mqttLogEkle("⚠️ ACIL DURUM -> " + ACL + " İlan edildi!");
            }
          }
        } else {
          // Normal MQTT mesajlarını logla
          mqttLogEkle("[" + topic + "] : " + payload);
        }
      } break;

    }
    return true; // true dönerse paket broker üzerinden normal şekilde dağıtılır
  }
};
MyBroker broker; // Standart 'sMQTTBroker broker;' yerine bunu kullanın
//sMQTTBrokerWithoutEvent broker;


// =========================================================================
// GERÇEK ZAMANLI (NTP) VE TEKRAR ÖNLEYİCİ 20 SATIRLIK MQTT LOG MOTORU
// =========================================================================
const int MAX_MQTT_LOG = 20;
String mqttLoglar[MAX_MQTT_LOG];
String sonMqttMesaj = "";

String zamanDamgasiAl() {
  time_t now = time(nullptr);
  if (now > 1600000000) { // NTP'den gerçek zaman alındıysa
    struct tm *t = localtime(&now);
    char buf[25];
    snprintf(buf, sizeof(buf), "%02d.%02d.%04d %02d:%02d:%02d",
             t->tm_mday, t->tm_mon + 1, t->tm_year + 1900,
             t->tm_hour, t->tm_min, t->tm_sec);
    return String(buf);
  } else { // Henüz internet/NTP yoksa cihaz çalışma süresini (Uptime) yaz
    unsigned long sn = millis() / 1000;
    char buf[15];
    snprintf(buf, sizeof(buf), "Up %02lu:%02lu:%02lu", sn / 3600, (sn % 3600) / 60, sn % 60);
    return String(buf);
  }
}

void mqttLogEkle(String hamMesaj) {
  hamMesaj.trim();
  if (hamMesaj == "" || hamMesaj == sonMqttMesaj) return; // Aynı satır geldiyse pas geç!
  sonMqttMesaj = hamMesaj;

  // JSON formatını bozabilecek çift tırnak ve ters eğik çizgileri temizle
  hamMesaj.replace("\\", "/");
  hamMesaj.replace("\"", "'");

  // Tarayıcının <NEW> gibi ifadeleri HTML etiketi sanıp gizlemesini önle
  hamMesaj.replace("<", "&lt;");
  hamMesaj.replace(">", "&gt;");


  String yeniSatir = zamanDamgasiAl() + ": " + hamMesaj;

  // Mevcut satırları bir aşağı kaydır (En yeni en üstte [0] olur)
  for (int i = MAX_MQTT_LOG - 1; i > 0; i--) {
    mqttLoglar[i] = mqttLoglar[i - 1];
  }
  mqttLoglar[0] = yeniSatir;
}





WiFiServer httpserver(80);

#define MAX_TIMERS 11

String header;
String creator;
String errorlog;
String progmsg;
String erlog = "";
String perlog = "";
String fberror = "";


String pinayar;
String pinayartmp;
String Pinler;
String Pinlertpm;

int CHZz;
int fbresulsay = 0;
bool psco = false;
bool psci = false;
bool pinlerdagitildi = false;
bool WiFiAP = true;
bool high_low_invert = false;

unsigned long reConnectsayac = 0;
unsigned int zamanfark;
unsigned int xcurrentTime = 0;
const int timeoutTime = 3000;
int say = 0;
int Menu = 0;
int webstart = 0;
int fben;
int rescanwifi = 0;
int statusCode;
String st;

String esphostnameOnek = "";
String esphostname = "esp-sMQTT-bos";
String ssid = "";
String pass = "";
// --- PİN TANIMLAMALARI (SADECE OUT, INP, ANG VE DIG) ---
const int pinsayisi = MAX_PIN;

//int Pin[pinsayisi];

bool pinayarchg = false;
bool habpchg = false;
int Pin[MAX_PIN];
String pinsatir[MAX_PIN];
String pinname[MAX_PIN];
String pinmode[MAX_PIN];
String pinsignaltype[MAX_PIN];
String pinminvalue[MAX_PIN];
String pinval[MAX_PIN];
String PinState[MAX_PIN];
String ePinState[MAX_PIN];
bool acildeyim[MAX_PIN];
String fbPinState[MAX_PIN];
String pinmaxvalue[MAX_PIN];
String acilseviyesi[MAX_PIN];
String acildeger[MAX_PIN];
String pinlabel[MAX_PIN];
String pindurumrec;
bool pindurumrecyap;


// --- PROGRAM YÜRÜTME DEĞİŞKENLERİ ---

String pinayarerrorlog = "";
String programerrorlog = "";

String programdata;
String Program;

bool setupisOk=false;
bool waiting=false;

// PROGRAM İÇİN ////////////////////////
String satirp;
String degis[31];
String degdeg[31];
String tmris[MAX_TIMERS];
String tmrdeg[MAX_TIMERS];
String utmris[MAX_TIMERS]; // kullanmadım
String utmrdeg[MAX_TIMERS]; // kullanmadım
String* aktifTmrDeger = nullptr;

// 0-10  PİN     11-20 degisken
int PIN_TONE;

// Matematiksel / Float Değişkenler
int floatDegiskenSayisi = 0;
const int floatdegiskenismisayisi = 27;
String floatdegiskenismi[floatdegiskenismisayisi];
float floatdegiskenvalue[floatdegiskenismisayisi];
String islem;

// --- SD KART VE SUNUCU KULLANICILARI ---
File dosya;
File mySdFile;
File root;
bool SD_ok = false;
int SDtestsayac = 0;
bool SD_ciktidugmesibasildi = false;


//defi /////////////////////////////////////////////////////////////////////////////////////////
#define MAX_USER 5
String users;
String usernames[MAX_USER];
String passwords[MAX_USER];
int userLevels[MAX_USER];
String usertokn[MAX_USER];
unsigned long userlogouttime[MAX_USER];
String usernamelbl;
String usertoken;

String RXTXerrorlog="";

//bool aut[5]=false;
String unme;
String pwrd;
String capt;
unsigned long logintimeout;
int aut;
int logintimeoutmax = 240000;

unsigned long timereski = millis();

String cihazmac = "";       // Dosyadan okunan veya üretilen aktivasyon kodu
bool cihazorjinal = false;  // Cihazın durum bayrağı ("EVET" veya "HAYIR")

String edegisenler;
String degisenler;

bool ntpBaslatildi;

String SERVERlogbuf;
String eSERVERlogbuf;
String SERVERkullanici;
unsigned long urltestsayac;
String zaman;
int espv4sayac = 1;
String bulunanespv4[20];
int kimdir = -1;
int kimdirsonyeri = -1;

String Host;
bool htpcldepindegisti = false;

int sayfayenile = 0; // httpcl.ino temizlenene kadar geçici tutucu

// --- ARAYÜZ RENK DEĞİŞKENLERİ ---
String butonactcol = "d1ca03";
String butonpascol = "A3A3A3";
String butonayrcol = "20d3c8";
String menutextcol = "000000";
String butonpbgcol = "ffb12a";

// İleri Bildirimler (Prototipler)
void Programtakip(String progdata);
void dosyaOkuprogram();
void programrun();
void serin();
void dosyaokupindurum();
void dosyaokumyssidname();
void dosyaokussidpass();
void dosyayazhabp();
void otasetup();
void otaloop();
void htpcl();

// =========================================================================
// HIZLI VE SIFIR RAM YÜKLÜ KARAKTER DÜZELTME MOTORU (F() MAKROSU İLE)
// =========================================================================
String Karakterduzeltfunc(String gelent) {
  gelent.replace(F("%0D%0A"), F("\n"));
  gelent.replace(F("+"), F(" "));
  gelent.replace(F("%20"), F(" "));
  gelent.replace(F("%2B"), F("+"));
  gelent.replace(F("%26"), F("&"));
  gelent.replace(F("%28"), F("("));
  gelent.replace(F("%29"), F(")"));
  gelent.replace(F("%7C"), F("|"));  
  gelent.replace(F("%3B"), F(";"));
  gelent.replace(F("%3D"), F("="));
  gelent.replace(F("%3F"), F("?"));
  gelent.replace(F("%3E"), F(">"));
  gelent.replace(F("%3C"), F("<"));
  gelent.replace(F("%7B"), F("{"));
  gelent.replace(F("%7D"), F("}"));
  gelent.replace(F("%5B"), F("["));
  gelent.replace(F("%5D"), F("]"));
  gelent.replace(F("%21"), F("!"));
  gelent.replace(F("%22"), F("\""));
  gelent.replace(F("%3A"), F(":"));  
  gelent.replace(F("%23"), F("#"));
  gelent.replace(F("%27"), F("'"));
  gelent.replace(F("%2C"), F(","));
  gelent.replace(F("%2F"), F("/"));
  gelent.replace(F("%40"), F("@"));
  // Türkçe Karakterler
  gelent.replace(F("%C5%9E"), F("Ş"));
  gelent.replace(F("%C5%9F"), F("ş"));
  gelent.replace(F("%C3%87"), F("Ç"));
  gelent.replace(F("%C3%A7"), F("ç"));
  gelent.replace(F("%C3%96"), F("Ö"));
  gelent.replace(F("%C3%B6"), F("ö"));
  gelent.replace(F("%C3%9C"), F("Ü"));
  gelent.replace(F("%C3%BC"), F("ü"));
  gelent.replace(F("%C4%9E"), F("Ğ"));
  gelent.replace(F("%C4%9F"), F("ğ"));
  gelent.replace(F("%C4%B1"), F("ı"));
  gelent.replace(F("%C4%B0"), F("İ"));
  gelent.replace(F("%25"), F("%"));

  // Çift satır atlamalarını temizle
  while (gelent.indexOf(F("\n\n")) > -1) {
    gelent.replace(F("\n\n"), F("\n"));
  }
  return gelent;
}

// =========================================================================
// DOSYA OKUMA VE YAZMA İŞLEMLERİ (GÜVENLİ SINIRLAR VE TRIM İLE)
// =========================================================================
void dosyaOkupinayar() {
  if (dosya) dosya.close();
  dosya = LittleFS.open(F("/pinayar.txt"), "r");
  if (dosya) {
    pinayar = dosya.readString();
    dosya.close();
    Pinlertpm = pinayar;

    for (int x = 0; x < pinsayisi; x++) {
      pinname[x] = "";
      pinmode[x] = "";
      pinsignaltype[x] = "";
      pinminvalue[x] = "";
      pinval[x] = "";
      PinState[x] = "";
      ePinState[x] = "";
      fbPinState[x] = "";
      pinmaxvalue[x] = "";
      pinlabel[x] = "";
    }

    erlog = "";

    while (Pinlertpm.length() > 4) {
      int pipeIdx = Pinlertpm.indexOf("|");
      if (pipeIdx == -1) break;

      String pinnametm = Pinlertpm.substring(0, pipeIdx);
      pinnametm.trim();
      
      int pinismiint = 0;
      if (pinnametm.length() > 1) {
        pinismiint = pinnametm.substring(1).toInt();
        if (pinnametm.startsWith("A")) pinismiint += 9;
      } else {
        pinismiint = pinnametm.toInt();
      }

      if (pinismiint < 0 || pinismiint >= pinsayisi) {
        int nextLine = Pinlertpm.indexOf("\n");
        if (nextLine > -1) Pinlertpm = Pinlertpm.substring(nextLine + 1);
        else break;
        continue;
      }

      int lineEnd = Pinlertpm.indexOf("\n");
      pinsatir[pinismiint] = (lineEnd > -1) ? Pinlertpm.substring(0, lineEnd) : Pinlertpm;

      pinname[pinismiint] = pinnametm;
      Pinlertpm = Pinlertpm.substring(pipeIdx + 1);

      pinmode[pinismiint] = Pinlertpm.substring(0, Pinlertpm.indexOf("|"));
      Pinlertpm = Pinlertpm.substring(Pinlertpm.indexOf("|") + 1);

      pinsignaltype[pinismiint] = Pinlertpm.substring(0, Pinlertpm.indexOf("|"));
      Pinlertpm = Pinlertpm.substring(Pinlertpm.indexOf("|") + 1);

      pinminvalue[pinismiint] = Pinlertpm.substring(0, Pinlertpm.indexOf("|"));
      Pinlertpm = Pinlertpm.substring(Pinlertpm.indexOf("|") + 1);

      String okunanState = Pinlertpm.substring(0, Pinlertpm.indexOf("|"));
      if (pinlerdagitildi == false && PinState[pinismiint] == "") {
        PinState[pinismiint] = okunanState;
        ePinState[pinismiint] = okunanState;
      }

      pinval[pinismiint] = okunanState;
      Pinlertpm = Pinlertpm.substring(Pinlertpm.indexOf("|") + 1);

      pinmaxvalue[pinismiint] = Pinlertpm.substring(0, Pinlertpm.indexOf("|"));
      Pinlertpm = Pinlertpm.substring(Pinlertpm.indexOf("|") + 1);

      if (Pinlertpm.indexOf("\n") > -1) {
        pinlabel[pinismiint] = Pinlertpm.substring(0, Pinlertpm.indexOf("\n"));
        pinlabel[pinismiint].trim();
        Pinlertpm = Pinlertpm.substring(Pinlertpm.indexOf("\n") + 1);
      } else {
        pinlabel[pinismiint] = Pinlertpm;
        pinlabel[pinismiint].trim();
        Pinlertpm = "";
      }
    }
    pinlerdagitildi = true; 
    dosyaokupindurum();
  }
}

void dosyaYazpinayar() {
  reConnectsayac = millis();
  if (dosya) dosya.close();
  LittleFS.remove(F("/pinayar.txt"));
  dosya = LittleFS.open(F("/pinayar.txt"), "w+");
  if (dosya) {
    dosya.print(pinayar);
    dosya.close();
  }
}

void dosyaOkuprogram() {
  if (dosya) dosya.close();
  dosya = LittleFS.open(F("/program.txt"), "r");
  if (dosya) {
    programdata = dosya.readString();
    dosya.close();
    if (programdata.indexOf(F("%0D")) > -1) programdata = "";
  } else {
    programdata = " \n";
  }
}

void dosyaYazprogram(String programdata) {
  programdata = Karakterduzeltfunc(programdata); 
  if (programdata.indexOf(F(" HTTP/1.1")) > -1) {
    programdata = programdata.substring(0, programdata.indexOf(F(" HTTP/1.1")));
  }
  
  reConnectsayac = millis();
  for (int x = 0; x < floatdegiskenismisayisi; x++) {
    floatdegiskenismi[x] = "";
    floatdegiskenvalue[x] = 0;
  }

  for (int x = 0; x < pinsayisi; x++) {
    pinname[x] = "";
    pinmode[x] = "";
    pinsignaltype[x] = "";
    pinminvalue[x] = "";
    PinState[x] = "";
    ePinState[x] = "";
    pinmaxvalue[x] = "";
    pinlabel[x] = "";
  }
  
  erlog = "";
  if (dosya) dosya.close();
  LittleFS.remove(F("/program.txt"));
  dosya = LittleFS.open(F("/program.txt"), "w+");
  if (dosya) {
    dosya.print(programdata);
    dosya.close();
  }
  dosyaOkupinayar();
  programrun();
}

// --- RENK DOSYALARI (TRIM İLE GÜVENLİ HALE GETİRİLDİ) ---
void butonactcoloku() {
  if (dosya) dosya.close();
  dosya = LittleFS.open(F("/butonactcol.txt"), "r");
  if (dosya) {
    butonactcol = dosya.readStringUntil('\n');
    butonactcol.trim();
    dosya.close();
  } else butonactcol = "d1ca03";
}
void butonactcolyaz() {
  if (dosya) dosya.close();
  LittleFS.remove(F("/butonactcol.txt"));
  dosya = LittleFS.open(F("/butonactcol.txt"), "w+");
  if (dosya) { dosya.println(butonactcol); dosya.close(); }
  butonactcoloku();
}

void butonpascoloku() {
  if (dosya) dosya.close();
  dosya = LittleFS.open(F("/butonpascol.txt"), "r");
  if (dosya) {
    butonpascol = dosya.readStringUntil('\n');
    butonpascol.trim();
    dosya.close();
  } else butonpascol = "A3A3A3";
}
void butonpascolyaz() {
  if (dosya) dosya.close();
  LittleFS.remove(F("/butonpascol.txt"));
  dosya = LittleFS.open(F("/butonpascol.txt"), "w+");
  if (dosya) { dosya.println(butonpascol); dosya.close(); }
  butonpascoloku();
}

void butonayrcoloku() {
  if (dosya) dosya.close();
  dosya = LittleFS.open(F("/butonayrcol.txt"), "r");
  if (dosya) {
    butonayrcol = dosya.readStringUntil('\n');
    butonayrcol.trim();
    dosya.close();
  } else butonayrcol = "20d3c8";
}
void butonayrcolyaz() {
  if (dosya) dosya.close();
  LittleFS.remove(F("/butonayrcol.txt"));
  dosya = LittleFS.open(F("/butonayrcol.txt"), "w+");
  if (dosya) { dosya.println(butonayrcol); dosya.close(); }
  butonayrcoloku();
}

void butonpbgcoloku() {
  if (dosya) dosya.close();
  dosya = LittleFS.open(F("/butonpbgcol.txt"), "r");
  if (dosya) {
    butonpbgcol = dosya.readStringUntil('\n');
    butonpbgcol.trim();
    dosya.close();
  } else butonpbgcol = "ffb12a";
}
void butonpbgcolyaz() {
  if (dosya) dosya.close();
  LittleFS.remove(F("/butonpbgcol.txt"));
  dosya = LittleFS.open(F("/butonpbgcol.txt"), "w+");
  if (dosya) { dosya.println(butonpbgcol); dosya.close(); }
  butonpbgcoloku();
}

void dosyayazssidpass() {
  reConnectsayac = 0;
  if (dosya) dosya.close();
  LittleFS.remove(F("/ssidpass.txt"));
  dosya = LittleFS.open(F("/ssidpass.txt"), "w+");
  if (dosya) {
    dosya.println(ssid);
    dosya.println(pass);
    dosya.close();
    Serial.println(F("SSID/Pass Write bitti"));
  }
}


// Dinamik Pin Çözücü (RAM dostu ve esnek)
int getGPIOPin(String pinStr) {
  pinStr.trim();
  pinStr.toUpperCase();

  if (pinStr == "A0") return A0;
#ifdef A1
  if (pinStr == "A1") return A1;
  if (pinStr == "A2") return A2;
  if (pinStr == "A3") return A3;
#endif

  if (pinStr == "D0") return D0;
  if (pinStr == "D1") return D1;
  if (pinStr == "D2") return D2;
  if (pinStr == "D3") return D3;
  if (pinStr == "D4") return D4;
  if (pinStr == "D5") return D5;
  if (pinStr == "D6") return D6;
  if (pinStr == "D7") return D7;
  if (pinStr == "D8") return D8;

  if (pinStr.length() > 0 && isDigit(pinStr.charAt(0))) {
    return pinStr.toInt();
  }

  return -1;
}
// =========================================================================
// DONANIM VE PİN YAPILANDIRMASI (OUT, INP, ANG VE DIG)
// =========================================================================
void espLolin() {
  Pin[0] = D0; Pin[1] = D1; Pin[2] = D2; Pin[3] = D3; Pin[4] = D4;
  Pin[5] = D5; Pin[6] = D6; Pin[7] = D7; Pin[8] = D8; Pin[9] = A0;
}

void setup2() {
  dosyaOkuprogram();
  setupisOk = false;
  if (programdata.length() > 0) programrun(); // PIN satırlarını hemen işleyip pinmode/Pin dizilerini doldurur
  String progtmp = programdata; 
  progtmp.toUpperCase();
  if (progtmp.indexOf(F("//PIN_INVERT;")) < 0 && progtmp.indexOf(F("PIN_INVERT;")) > -1) {
    high_low_invert = true;
  } else {
    high_low_invert = false;
  }

  for (int c = 0; c < pinsayisi; c++) {
    if (pinmode[c] == "OUT" && pinsignaltype[c] == "DIG") {
      pinMode(Pin[c], OUTPUT);
    }
    if (pinmode[c] == "INP" && pinsignaltype[c] == "DIG") {
      pinMode(Pin[c], INPUT);
    }
    if (pinmode[c] == "OUT" && pinsignaltype[c] == "PWM") {
      pinMode(Pin[c], OUTPUT);
    }
  }
}

void Outpwm(String pinismi, int PWMdegerint) {
  if (pinismi == "") return;
  int pinismiint = (pinismi.length() > 1) ? pinismi.substring(1).toInt() : pinismi.toInt();
    if (pinismi.indexOf("A") > -1) pinismiint += 9;
  
  if (pinismiint >= 0 && pinismiint < pinsayisi) {
    analogWrite(Pin[pinismiint], PWMdegerint);
    PinState[pinismiint] = String(PWMdegerint);
  }
}

// =========================================================================
// WI-FI BAĞLANTI VE TARAMA YÖNETİMİ
// =========================================================================
bool testWifi(void) {
  if (ssid.length() < 2) return false;
  int c1 = 0;
  Serial.println(F("Con Wifi"));
  while (c1 < 11) {
    if (WiFi.status() == WL_CONNECTED) return true;
    delay(1000);
    Serial.print("*");
    digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
    c1++;
    serin();
  }
  Serial.println(F("\nConWifi timeout, open AP"));
  return false;
}

void connectWifi(void) {
  WiFi.mode(WIFI_AP_STA);
  dosyaokussidpass();
  WiFi.hostname(esphostname);
  WiFi.begin(ssid, pass);
  
  if (testWifi()) {
    Serial.println(F("Connected!!!"));
    Serial.println(WiFi.localIP());
    WiFi.softAP(esphostname, pass);
  } else {
    WiFi.hostname(esphostname);
    Serial.println(F("HotSpot On"));
    WiFi.softAP(F("Esp01-sMQTT-bos-v3"), F("12345678"));
    Serial.println(WiFi.softAPIP());
  }
}

void wifiscan(void) {
  int n = WiFi.scanNetworks();
  Serial.println(F("scan done"));
  if (n == 0) {
    st = F("Wifi cihaz yok<br>");
  } else {
    st = "[ " + String(n) + " ] Wifi cihaz bulundu<br><ol>";
    for (int i = 0; i < n; ++i) {
      st += "<li>" + WiFi.SSID(i) + " (" + String(WiFi.RSSI(i)) + ")";
      st += (WiFi.encryptionType(i) == ENC_TYPE_NONE) ? " " : "*";
      st += "</li>";
    }
    st += "</ol><br>";
  }
}

// =========================================================================
// ANA SETUP VE LOOP (BROKER ODAKLI)
// =========================================================================
int sil = 0;

WiFiClient xilent;

void setup() {
  Serial.begin(115200);
  if (LittleFS.begin()) {
    Serial.println(F("\nDosya sistemi basarili"));
    if (sil == 1) {
      LittleFS.remove(F("/pinayar.txt")); delay(10);
      LittleFS.remove(F("/ssidpass.txt")); delay(10);
      LittleFS.remove(F("/users.txt")); delay(10);
      LittleFS.remove(F("/MQTTip.txt")); delay(10);
      LittleFS.remove(F("/myssidname.txt")); delay(10);
      sil = 0;
    }
  } else {
    Serial.println(F("Dosya sistemi basarisiz"));
  }

  pinMode(LED_BUILTIN, OUTPUT);
  espLolin();
  dosyaOkupinayar();
  dosyaOkuprogram();
  dosyaOkuusers();

  dosyaokumyssidname();
  dosyaokussidpass();

  if (WiFi.status() != WL_CONNECTED) {
    connectWifi();
  }

  httpserver.setNoDelay(true);
  otasetup();
  setup2();
  dosyaokucihazmac();
  httpserver.begin();
  butonactcoloku();
  butonpascoloku();
  butonayrcoloku();
  menutextcoloku();
  butonpbgcoloku();
  dosyaOkuAutDurum();

  Serial.println(F("Web server Launched."));

  const unsigned short mqttPort = 1883;
  if (broker.init(mqttPort)) {
    Serial.println(F("Broker init ok"));
  } else {
    Serial.println(F("Broker init failed"));
  }

  if (MDNS.begin(esphostname)) {
    Serial.println("mDNS baslatildi: http://" + esphostname + ".local");
  }
}



void loop() {

if (WiFi.status() == WL_CONNECTED && !ntpBaslatildi) {
  configTime(3 * 3600, 0, "pool.ntp.org", "time.nist.gov");
  ntpBaslatildi = true;
}

  otaloop();
  broker.update(); // En yüksek öncelik MQTT Broker trafiğinde

    xilent = httpserver.available();
    if(xilent)htpcl(xilent);
if (pinayar.length() > 1 || programdata.indexOf("PIN ") > -1 || programdata.indexOf("pin ") > -1)  updateinput();
if (programdata.length() > 0) programrun();
if (pinayar.length() > 1 || programdata.indexOf("PIN ") > -1 || programdata.indexOf("pin ") > -1)  updateoutput();

    if (htpcldepindegisti == true) {
      pinuygula();
    }

  if (rescanwifi == 1) {
    wifiscan();
    rescanwifi = 0;
  }

  if (WiFi.status() != WL_CONNECTED) {
    if (millis() - reConnectsayac > 60000) {
      reConnectsayac = millis();
      connectWifi();
    }
  }

  if (say > 1880) {
    if (say == 1881) {
      digitalWrite(LED_BUILTIN, LOW);
      otaloop();
    }  
    say++;
    if (say > 2000) {
      say = 0;
      digitalWrite(LED_BUILTIN, HIGH);
    }
  } else {
    say++;
  }

  MDNS.update();
}

void pinuygula() {

  if (!cihazorjinal) return;

  if (programdata.length() > 4) programrun();

  // 🎯 HATA DÜZELTİLDİ: Sınır taşması engellendi (pinsayisi + 1 yerine pinsayisi)
  for (int x = 0; x < pinsayisi; x++) {

    if (pinmode[x] == "OUT") {
      String pinstatesakla;
      if (acildeyim[x] == true) {
        pinstatesakla = PinState[x];
        PinState[x] = acildeger[x];
      }

      // --- DİJİTAL ÇIKIŞLAR (RÖLE / LAMBA) ---
      if (pinsignaltype[x] == "DIG") {
        bool yildizli = (pinlabel[x].indexOf("*") + 1 == pinlabel[x].length());
        
        if (PinState[x] == "0.00" || PinState[x] == "0" || PinState[x] == "LOW" || PinState[x] == "OFF") {
          if (!yildizli) digitalWrite(getGPIOPin(pinname[x]), LOW);
          else digitalWrite(getGPIOPin(pinname[x]), HIGH);
        }

        if (PinState[x] == "1.00" || PinState[x] == "1" || PinState[x] == "HIGH" || PinState[x] == "ON") {
          if (!yildizli) digitalWrite(getGPIOPin(pinname[x]), HIGH);
          else digitalWrite(getGPIOPin(pinname[x]), LOW);
        }
      }
/*
      // --- SERVO MOTOR KONTROLÜ (Mükerrer kod temizlendi, tek çatıda toplandı) ---
      if (pinsignaltype[x] == "SER") {
        if (servovar[x] && myservo[x] != NULL) {
          int aciDeperi = constrain(PinState[x].toInt(), 0, 180);
          myservo[x]->write(aciDeperi);
          ePinState[x] = PinState[x];
        }
      }
*/
      // --- PWM ÇIKIŞLARI ---
      if (pinsignaltype[x] == "PWM") {
        int PWMdegerint = PinState[x].toInt();
        Outpwm(pinname[x], PWMdegerint);
      }

      // --- DURUM DEĞİŞİM KONTROLLERİ VE GERİ BİLDİRİM ---
      if (ePinState[x] != PinState[x]) {
        // Durum değiştiğinde Firebase'e yazma bayrağını (psco) kaldırıyoruz
        psco = true; 
        
        // Eğer eski durum yedeklemesi yapılıyorsa senkron et
        if (acildeyim[x] == true) {
          PinState[x] = pinstatesakla;
        }
        
        // Eski durumu güncel durumla eşitle
        ePinState[x] = PinState[x];
      }
    }
  }
  
  if (htpcldepindegisti == true) htpcldepindegisti = false;
}
