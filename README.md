# LAPORAN PROYEK AKHIR — SISTEM MIKROKONTROLER

## Sistem Keamanan Pabrik Berbasis ESP32
Sensor: PIR (gerakan), MQ-2 (gas/asap) · Aktuator: LED (lampu), Buzzer · Antarmuka: LCD I2C 16x2, Blynk.Cloud

---

## 1. Identitas Proyek
- **Judul:** Sistem Keamanan Pabrik Berbasis ESP32 (Kontrol Lampu dan Alarm Otomatis via Smartphone)
- **Mikrokontroler:** ESP32
- **Platform IoT:** Blynk IoT (Blynk.Cloud)
- **Protokol:** MQTT (digunakan oleh Blynk Cloud)
- **Tools:** Wokwi Simulator, Wokwi Code Editor, Blynk App / Web Dashboard

## 2. Latar Belakang dan Tujuan
Di lingkungan pabrik, efisiensi energi dan keamanan area produksi sangat penting. Proyek ini bertujuan merancang sistem IoT berbasis ESP32 yang mampu:
- Mengontrol lampu otomatis berdasarkan deteksi gerakan, dengan opsi kontrol manual via smartphone.
- Mendeteksi kebocoran gas/asap dan gerakan ketika "Mode Aman" aktif, lalu membunyikan alarm dan mengirim notifikasi.
- Menampilkan status secara real-time di LCD lokal dan dashboard Blynk.

## 3. Spesifikasi Komponen dan Pin
| Komponen | Pin ESP32 | Fungsi |
|---|---:|---|
| Sensor PIR | GPIO 14 | Deteksi gerakan |
| Sensor Gas (MQ-2) | GPIO 34 (ADC 12-bit) | Baca level gas (0–4095) |
| LED (Lampu) | GPIO 25 | Lampu pabrik / indikator visual |
| Buzzer | GPIO 26 | Alarm (contoh: 1200 Hz, berkedip) |
| LCD I2C 16x2 | SDA=21, SCL=22 (I2C 0x27) | Tampilan status lokal |

> Catatan: Pada simulasi Wokwi, LED + resistor mewakili lampu pabrik; kedipan LED digunakan sebagai indikasi alarm.

## 4. Cara Kerja Sistem

### 4.1 Kontrol Lampu
- PIR dibaca setiap ~150 ms; saat gerakan terdeteksi, timer gerakan di-reset.
- Lampu otomatis menyala selama DURASI_LAMPU (mis. 8 detik) setelah gerakan terakhir.
- Pengguna dapat menyalakan lampu secara manual lewat switch Blynk (Virtual Pin V0). Logika: lampu = lampuManual || gerakan.

### 4.2 Logika Alarm
- MQ-2 dibaca setiap ~150 ms; ambang gas (contoh) BATAS_GAS = 1800 (kalibrasi diperlukan).
- Jika `modeKeamanan` (V3) aktif dan PIR mendeteksi gerakan, maka bahayaGerakan = true.
- Jika terdeteksi bahaya (gas atau gerakan) dan alarm tidak di-silence, maka alarm aktif: buzzer dan LED berkedip (INTERVAL_BUZZER).
- Pengguna dapat menonaktifkan bunyi melalui switch Silence Alarm (V1).
- Notifikasi dikirim via `Blynk.logEvent()` hanya pada transisi (sekali saat kondisi berubah menjadi berbahaya).

### 4.3 Tampilan Status
- LCD menampilkan level gas dan status lampu/alarm; menampilkan pesan peringatan saat alarm aktif.
- Dashboard Blynk menampilkan gauge level gas, indikator gerakan, status lampu, dan switch kontrol.

## 5. Konfigurasi Virtual Pin Blynk
| Pin | Widget | Fungsi |
|---|---|---|
| V0 | Switch (Sakelar Lampu) | Kontrol manual lampu (lampuManual) |
| V1 | Switch (Silence Alarm) | Menonaktifkan alarm (alarmSilence) |
| V2 | Gauge | Menampilkan nilai ADC MQ-2 (0–4095) |
| V3 | Switch (Mode Aman) | Aktifkan/Nonaktifkan alarm gerakan (modeKeamanan) |
| V4 | LED Widget | Indikator status gerakan (PIR) |
| V5 | Value Display | Menampilkan kondisi lampu (1=ON, 0=OFF) |

> Sinkronisasi: nilai V0, V1, V3 disinkronkan saat perangkat terhubung kembali lewat `BLYNK_CONNECTED()`.

## 6. Langkah Implementasi di Wokwi
1. Buka https://wokwi.com dan buat project baru dengan board ESP32.
2. Tambahkan komponen: Buzzer, PIR, modul MQ-2, LED + resistor, LCD1602 I2C.
3. Hubungkan: PIR→GPIO14, MQ-2(AOUT)→GPIO34, LED→GPIO25, Buzzer→GPIO26, LCD SDA→21 SCL→22.
4. Salin sketch Arduino (sketch.ino) ke editor Wokwi; tambahkan Template ID dan Auth Token Blynk.
5. Atur Datastreams di Blynk.Cloud untuk V0–V5, susun dashboard sesuai kebutuhan.
6. Jalankan simulasi dan uji fitur (PIR, MQ-2, switch manual, Mode Aman, Silence Alarm).

## 7. Pengujian — Skenario & Hasil yang Diharapkan
| Skenario | Hasil |
|---|---|
| PIR mendeteksi gerakan | LED menyala otomatis; indikator V4 aktif di dashboard |
| Tidak ada gerakan > DURASI_LAMPU | LED mati otomatis (jika tidak manual) |
| Nilai MQ-2 ≥ BATAS_GAS | Buzzer & LED berkedip; LCD tampilkan "GAS"; notifikasi `gas_bahaya` |
| Mode Aman aktif + PIR deteksi | Alarm gerakan; LCD tampilkan "GERAKAN TERDEKTEKSI"; notifikasi `gerakan_terdeteksi` |
| Silence Alarm ON | Bunyi alarm berhenti meskipun kondisi masih terdeteksi |

## 8. Dokumentasi
- Screenshot rangkaian Wokwi.
- Screenshot dashboard Blynk.
- Video demonstrasi (YouTube) menunjukkan skenario pengujian.
- Laporan tertulis (dokumen ini) berisi deskripsi proyek, rangkaian, kode, dan hasil pengujian.

## 9. Kesimpulan
Sistem ini mengintegrasikan PIR dan MQ-2 dengan ESP32 dan Blynk untuk meningkatkan efisiensi energi dan keamanan pabrik. Fitur `Mode Aman`, `Silence Alarm`, sinkronisasi state, dan notifikasi transisi membuat sistem lebih andal.

---
