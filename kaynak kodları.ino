#include <WiFi.h>
#include <LiquidCrystal_I2C.h>
#include <FirebaseESP32.h>
#include "time.h"

// =============================================================
// KULLANICI AYARLARI (Lütfen Kendi Bilgilerinizle Güncelleyin)
// =============================================================
#define WIFI_SSID "WIFI_ADINIZI_BURAYA_YAZIN"           // Örn: "EvInternetim"
#define WIFI_PASSWORD "WIFI_SIFRENIZI_BURAYA_YAZIN"     // Örn: "12345678"
#define FIREBASE_HOST "FIREBASE_PROJE_LINKINIZ.firebaseio.com" 
#define FIREBASE_AUTH "FIREBASE_VERITABANI_GIZLI_ANAHTARI"

// Otopark Kapasite Ayarları
const int max_kapasite = 20; 
const int mesafe_esik = 10;   // Araç algılama mesafesi (cm)

// =============================================================
// PIN TANIMLAMALARI (ESP32)
// =============================================================
const int trigpin = 5;    const int echopin = 18;  // Giriş Sensörü
const int trigpin1 = 25;  const int echopin1 = 26; // Çıkış Sensörü
const int buzzer = 13;                             // Uyarı Buzzerı

#define sound_speed 0.034 // Ses hızı (cm/uS)

// Global Değişkenler
int aracsayisi = 0;
bool s1_mesgul = false; // Giriş sensörü durumu
bool s2_mesgul = false; // Çıkış sensörü durumu

// Nesne Tanımlamaları
LiquidCrystal_I2C lcd(0x27, 16, 2); 
FirebaseData firebasedata;
FirebaseConfig config;
FirebaseAuth auth;

void setup() {
  Serial.begin(115200);

  // Pin Modları
  pinMode(trigpin, OUTPUT); pinMode(echopin, INPUT);
  pinMode(trigpin1, OUTPUT); pinMode(echopin1, INPUT);
  pinMode(buzzer, OUTPUT);

  // LCD Başlatma
  lcd.init();
  lcd.backlight();
  lcd.print("Sistem Hazir");

  // WiFi Bağlantısı
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  // Firebase Bağlantı Ayarları
  config.host = FIREBASE_HOST;
  config.signer.tokens.legacy_token = FIREBASE_AUTH;
  
  // *** KRITIK SSL VE HIZ AYARLARI ***
  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);
  
  // Veritabanı yazma limitlerini ve zaman aşımını gevşet (Donmayı önler)
  firebasedata.setBSSLBufferSize(1024, 1024); 
  firebasedata.setResponseSize(1024);

  // Zaman Sunucusu Ayarı (NTP)
  configTime(10800, 0, "pool.ntp.org"); // GMT+3 için 10800 saniye ofset
  
  // Açılışta veritabanını sıfırla
  veritabaninisifirla();
  
  delay(1000);
  lcd.clear();
  ekranguncelle();
}

void loop() {
  static unsigned long sonWifiKontrol = 0;
  
  // Her 10 saniyede bir WiFi bağlantısını kontrol et
  if (millis() - sonWifiKontrol > 10000) {
    wifiKontrolEt();
    sonWifiKontrol = millis();
  }

  // Sensörlerden mesafe ölçümü al
  float d1 = mesafeolcu(trigpin, echopin);
  delay(20); // Sensörler arası çakışmayı önlemek için kısa bekleme
  float d2 = mesafeolcu(trigpin1, echopin1);

  // --- GİRİŞ MANTIĞI ---
  if (d1 > 1 && d1 < mesafe_esik && !s1_mesgul) { 
    s1_mesgul = true;
    if (aracsayisi < max_kapasite) {
      aracsayisi++;
      ekranguncelle();
      bildirimver(150);
      Serial.println("[Giris] Arac girdi, toplam: " + String(aracsayisi));
      firebasegonder("GIRIS");
    }
  } else if (d1 > mesafe_esik + 5) { 
    s1_mesgul = false; 
  }

  // --- ÇIKIŞ MANTIĞI ---
  if (d2 > 1 && d2 < mesafe_esik && !s2_mesgul) {
    s2_mesgul = true;
    if (aracsayisi > 0) {
      aracsayisi--;
      ekranguncelle();
      bildirimver(150);
      Serial.println("[Cikis] Arac cikti, toplam: " + String(aracsayisi));
      firebasegonder("CIKIS");
    }
  } else if (d2 > mesafe_esik + 5) {
    s2_mesgul = false;
  }
  
  // LCD Sağ Üst Köşede WiFi Durum Noktası
  lcd.setCursor(15, 0); 
  lcd.print(WiFi.status() == WL_CONNECTED ? "." : " ");
}

// WiFi Bağlantısını Kontrol Eden ve Yeniden Bağlayan Fonksiyon
void wifiKontrolEt() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[WiFi] Baglanti koptu, yeniden baglaniliyor...");
    WiFi.disconnect();
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    
    int deneme = 0;
    while (WiFi.status() != WL_CONNECTED && deneme < 20) {
      delay(500);
      Serial.print(".");
      deneme++;
    }
    
    if (WiFi.status() == WL_CONNECTED) {
      Serial.println("\n[WiFi] Yeniden baglandi!");
    } else {
      Serial.println("\n[WiFi] Baglanti basarisiz!");
    }
  }
}

// Sistemi Başlatırken Veritabanındaki Sayacı Sıfırlar
void veritabaninisifirla() {
  aracsayisi = 0;
  if (WiFi.status() == WL_CONNECTED) {
    if(Firebase.setInt(firebasedata, "/otopark/mevcut_arac", 0)) {
      Serial.println("[Sistem] Firebase sifirlandi");
    } else {
      Serial.println("[Sistem] Sifirlama hatasi: " + firebasedata.errorReason());
    }
  }
}

// Ultrasonik Sensör Ölçüm Fonksiyonu
float mesafeolcu(int tp, int ep) {
  digitalWrite(tp, LOW); delayMicroseconds(2);
  digitalWrite(tp, HIGH); delayMicroseconds(10);
  digitalWrite(tp, LOW);
  long duration = pulseIn(ep, HIGH, 20000); // 20ms zaman aşımı
  if (duration <= 0) return 100; // Hata veya uzak mesafe durumu
  return duration * sound_speed / 2;
}

// LCD Ekranı Güncelleyen Fonksiyon
void ekranguncelle() {
  lcd.setCursor(0, 0);
  lcd.print(aracsayisi >= max_kapasite ? "OTOPARK: DOLU   " : "OTOPARK: UYGUN ");
  lcd.setCursor(0, 1);
  lcd.print("Arac:"); lcd.print(aracsayisi);
  lcd.print("/"); lcd.print(max_kapasite);
  lcd.print("     "); 
  lcd.setCursor(11, 1);
  lcd.print(suankizamantial());
}

// Sesli Bildirim Veren Fonksiyon
void bildirimver(int sure) {
  digitalWrite(buzzer, HIGH); delay(sure); digitalWrite(buzzer, LOW);
}

// NTP Sunucusundan Şu Anki Saati Alan Fonksiyon
String suankizamantial() {
  struct tm timeinfo;
  if(!getLocalTime(&timeinfo)) return "..:.."; 
  char b[10]; strftime(b, sizeof(b), "%H:%M", &timeinfo);
  return String(b);
}

// Verileri Firebase'e Gönderen Fonksiyon
void firebasegonder(String islem) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[Firebase] HATA: WiFi bagli degil");
    return;
  }

  // 1. Mevcut araç sayısını güncelle
  if (Firebase.setInt(firebasedata, "/otopark/mevcut_arac", aracsayisi)) {
    Serial.println("[Firebase] Arac sayisi guncellendi: " + String(aracsayisi));
  } else {
    Serial.println("[Firebase] Arac sayisi HATASI: " + firebasedata.errorReason());
    return;
  }

  // 2. Log kaydını (Tarihçe) gönder
  FirebaseJson j;
  j.add("islem", islem);
  j.add("zaman", suankizamantial());
  j.add("toplam", aracsayisi);
  
  if (Firebase.pushJSON(firebasedata, "/otopark/kayitlar", j)) {
    Serial.println("[Firebase] Log kaydedildi: " + islem);
  } else {
    Serial.println("[Firebase] Log HATASI: " + firebasedata.errorReason());
  }
}