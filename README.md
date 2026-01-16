#  Akıllı Otopark Sistemi (IoT & Web Entegreli)

![GitHub top language](https://img.shields.io/github/languages/top/kullaniciadin/projeadin?color=blue)
![Firebase](https://img.shields.io/badge/Firebase-Realtime%20Database-orange?logo=firebase)
![Hardware](https://img.shields.io/badge/Hardware-ESP32%20%7C%20HC--SR04%20%7C%20LCD-green)

Bu proje, şehirleşmenin getirdiği park sorununa teknolojik bir çözüm sunan, ESP32 tabanlı ve bulut entegrasyonlu bir akıllı otopark yönetim sistemidir. Araç giriş-çıkışları otonom olarak sayılır, veriler anlık olarak Google Firebase'e aktarılır ve modern bir web panelinden canlı olarak izlenebilir.

---

##  Proje Görselleri

| Web İzleme Paneli |
| :---: |
| ![Web Panel](images/web_panel.png) |

---

##  Özellikler

* **Otonom Araç Sayımı:** Giriş ve çıkış sensörleri ile hatasız araç takibi.
* **Anlık Bulut Senkronizasyonu:** Veriler milisaniyeler içinde Firebase Realtime Database'e aktarılır.
* **Dinamik Web Arayüzü:** Otopark doluluğuna göre renk değiştiren (Mavi/Kırmızı) modern kullanıcı paneli.
* **Sesli ve Görsel Uyarı:** Kapasite dolduğunda buzzer ile sesli, LCD ve Web üzerinden görsel ikaz.
* **Dijital Log Sistemi:** Son 10 araç hareketinin zaman damgalı kaydı.

---

##  Kullanılan Malzemeler

| Parça Fotoğrafı | Bileşen Adı | Görevi |
| :---: | :--- | :--- |
| ![ESP32](images/esp32.jpg) | **ESP32 DevKit V4** | Wi-Fi bağlantılı ana kontrol birimi. |
| ![HC-SR04](images/mesafe%20sensörü.jpg) | **HC-SR04 (2 Adet)** | Giriş ve çıkış araç tespiti. |
| ![LCD](images/screen.jpg) | **16x2 I2C LCD** | Fiziksel bilgilendirme ekranı. |
| ![Buzzer](images/buzzle.jpg) | **Aktif Buzzer** | Uyarı ve onay sesleri. |
| ![Breadboard](images/board.jpg) | **830 Pin Breadboard** | Devre bağlantıları için zemin. |

---

## 🔌 Devre Şeması ve Pin Bağlantıları

### Pin Tablosu

| Bileşen | Pin Adı | ESP32 GPIO |
| :--- | :--- | :--- |
| **Giriş Sensörü** | Trig / Echo | GPIO 5 / GPIO 18 |
| **Çıkış Sensörü** | Trig / Echo | GPIO 25 / GPIO 26 |
| **I2C LCD** | SDA / SCL | GPIO 21 / GPIO 22 |
| **Buzzer** | Sinyal (+) | GPIO 13 |
| **Güç** | VCC / GND | VIN (5V) / GND |

### Bağlantı Şeması
![Devre Şeması](images/devre_semasi.png)

---

##  Teknik Detaylar ve Yazılım Mimarisi

### 1. ESP32 Tarafı ve Veri İletimi
Sistem, mesafe verilerini sürekli tarayarak belirlenen eşik değerinin altındaki değişimleri araç geçişi olarak tanımlar.

* **Kullanılan Kütüphaneler:**
    * `WiFi.h`: ESP32'nin ağ bağlantısını yönetir.
    * `FirebaseESP32.h` veya `Firebase-ESP-Client`: Firebase Realtime Database ile HTTP/SSL üzerinden haberleşmeyi sağlar.
    * `LiquidCrystal_I2C.h`: LCD ekranın I2C protokolü ile kontrolünü sağlar.
* **Veri Gönderme Yöntemi:**
    * Sistem, verileri Firebase'e **JSON** formatında gönderir.
    * Mevcut araç sayısı `/otopark/mevcut_arac` yoluna `setInt` metoduyla yazılır.
    * Her hareket (giriş/çıkış), `/otopark/kayitlar` yoluna `pushJSON` yöntemiyle benzersiz bir ID (push ID) oluşturularak eklenir.



### 2. Firebase Veri Yapısı
Veritabanında veriler aşağıdaki hiyerarşik JSON formatında tutulmaktadır:
```json
{
  "otopark": {
    "mevcut_arac": 5,
    "kayitlar": {
      "-NKj...ID1": { "islem": "GIRIS", "zaman": "14:20:05" },
      "-NKj...ID2": { "islem": "CIKIS", "zaman": "14:45:12" }
    }
  }
}
```

## Geliştirirci 

* **Oğuz Han Duran**


