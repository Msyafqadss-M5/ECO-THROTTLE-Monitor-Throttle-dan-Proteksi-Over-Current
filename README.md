# ECO-THROTTLE
## Monitor Throttle dan Proteksi Over Current

### 1. Deskripsi Proyek

ECO-THROTTLE merupakan proyek simulasi sistem monitoring throttle dan proteksi over current pada kendaraan listrik (Electric Vehicle) menggunakan mikrokontroler ESP32.

Proyek ini bertujuan untuk memantau persentase bukaan throttle, menyimulasikan arus baterai, serta memberikan peringatan apabila arus melebihi batas aman yang telah ditentukan.

Simulasi dibuat menggunakan Wokwi dengan bahasa pemrograman Arduino C++.

### 2. Komponen yang Digunakan

| Komponen | Fungsi |
|---|---|
| ESP32 DevKit | Mikrokontroler utama |
| Potensiometer | Simulasi pedal throttle |
| OLED SSD1306 128x64 I2C | Menampilkan informasi throttle dan arus |
| Buzzer | Alarm peringatan over current |

### 3. Cara Kerja Sistem

**A. Pembacaan Throttle**

Potensiometer digunakan untuk merepresentasikan pedal gas kendaraan listrik. ESP32 membaca nilai analog menggunakan ADC 12-bit dengan rentang 0–4095, kemudian mengubahnya menjadi persentase throttle 0–100%.

Pembacaan menggunakan filter agar nilai throttle lebih stabil.

**B. Simulasi Arus Baterai**

Arus baterai disimulasikan berdasarkan persentase bukaan throttle dengan arus maksimum sebesar 30 A.

Kenaikan dan penurunan arus dilakukan secara bertahap untuk merepresentasikan respons motor listrik.

**C. Monitoring OLED**

OLED menampilkan:
- Persentase throttle.
- Bar indikator throttle.
- Arus baterai dalam satuan Ampere.
- Peringatan OVER CURRENT ketika arus melewati batas aman.

**D. Proteksi Over Current**

Sistem menggunakan konsep histeresis:
- Alarm aktif ketika arus melebihi 25 A.
- Alarm tetap aktif ketika arus masih berada di antara 22–25 A.
- Alarm mati ketika arus turun di bawah 22 A.

Buzzer memberikan peringatan berupa bunyi terputus-putus selama kondisi over current aktif.

**E. Pengaturan Waktu**

Program menggunakan fungsi `millis()` untuk mengatur pembaruan sistem tanpa menggunakan `delay()` di dalam loop utama.

### 4. Hasil Pengujian

Pengujian dilakukan melalui simulasi Wokwi dengan skenario berikut:

| No. | Skenario | Hasil yang Diharapkan |
|---|---|---|
| 1 | Throttle 0% | Arus 0.0 A dan buzzer diam |
| 2 | Throttle 50% | Persentase dan arus meningkat |
| 3 | Throttle 90% | Peringatan OVER CURRENT aktif |
| 4 | Arus sekitar 23 A | Alarm masih aktif |
| 5 | Arus di bawah 22 A | Alarm mati |
| 6 | Throttle 0% ke 100% | Arus meningkat secara bertahap |

### 5. Dokumentasi Proyek

**A. Rangkaian Wokwi**

![Rangkaian ECO-THROTTLE](screenshots/rangkaian.png)

**B. Tampilan OLED Kondisi Normal**

![OLED Normal](screenshots/oled-normal.png)

**C. Tampilan OLED Kondisi Over Current**

![OLED Over Current](screenshots/oled-overcurrent.png)

### 6. Kendala Selama Pengerjaan

Selama proses pengerjaan, beberapa kendala yang ditemui antara lain:
- Penyesuaian koneksi pin potensiometer dengan pin ADC ESP32.
- Pengaturan komunikasi I2C antara ESP32 dan OLED.
- Penyesuaian pembacaan throttle agar lebih stabil.
- Pengaturan logika alarm over current menggunakan histeresis.

Kendala tersebut diselesaikan melalui pemeriksaan rangkaian, penyesuaian program, dan pengujian secara bertahap menggunakan simulator Wokwi.

### 7. Teknologi dan Library

- Wokwi Simulator
- ESP32
- Arduino C++
- Adafruit GFX Library
- Adafruit SSD1306

### 8. Tautan Proyek

- **Wokwi:** [Masukkan link proyek Wokwi]
- **Video Demonstrasi:** [Masukkan link video demonstrasi]

---

**ECO-THROTTLE – KHAD TEAM UMY**  
Divisi Electrical & Technology  
Open Recruitment 2026
