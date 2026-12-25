# FindIt! - Campus Lost & Found

Program konsol berbahasa C++ untuk mencatat barang hilang dan barang ditemukan di
lingkungan kampus, mengatur antrean klaim, dan menyimpan riwayat klaim.

Tugas Besar Struktur Data - Program Studi S1 Teknik Informatika,
Fakultas Informatika, Universitas Telkom Purwokerto (2026).

**Kelompok 6 proceSS:**
- Shasa Olivia Rose | 109082500207
- Itrhoh Anggun Pamungkas | 109082500117
- Aqilla Rachel Rabbani | 109082500199
- Zirlynaila Fairuzahwa | 109082500200

Dosen pengampu: Rakhmad Maulidi, S.Kom., M.Kom.

---

## Fitur

Menu utama:

```
==================================
   CAMPUS LOST & FOUND
==================================
1. Tambah Barang Hilang
2. Tambah Barang Ditemukan
3. Lihat Barang Hilang
4. Lihat Barang Ditemukan
5. Cari Barang
6. Klaim Barang
7. Riwayat Klaim
8. Keluar
==================================
```

| Menu | Fungsi |
|---|---|
| 1, 2 | Mencatat barang hilang / ditemukan (nama, kategori, warna, lokasi, tanggal, pelapor). ID dibuat otomatis (001, 002, ...). |
| 3, 4 | Menampilkan daftar barang dalam bentuk tabel beserta statusnya. |
| 5 | Mencari barang berdasarkan kata kunci pada nama barang (Linear Search). |
| 6 | Submenu klaim: ajukan klaim (masuk antrean), proses klaim terdepan, lihat antrean. |
| 7 | Menampilkan klaim yang berhasil, terbaru di paling atas. Klaim terakhir bisa dibatalkan (pop). |
| 8 | Keluar dari program. |

## Struktur data yang dipakai

Semua struktur data dibuat dari **array**. Sejak ditambahkannya `db.cpp`, program
ini sekarang juga tersambung ke **database MySQL** (lewat Laragon) supaya data
tidak hilang setiap kali program ditutup -- tapi array, queue, stack, dan linear
search di `struktur.cpp` tidak berubah sama sekali. Database hanya berfungsi
sebagai "penyimpanan permanen": saat program dibuka, data lama dibaca dari MySQL
ke dalam array; setiap kali array berubah (tambah barang, ajukan klaim, proses
klaim, batalkan klaim), perubahan yang sama ditulis ke MySQL.

| Kebutuhan | Struktur | Implementasi |
|---|---|---|
| Daftar barang hilang dan ditemukan | Array of struct | `Barang data[100]` + penghitung `jumlah` (dua array: hilang dan ditemukan) |
| Antrean klaim | Queue (FIFO) | Array melingkar: `front` dan `jumlah`, posisi belakang = `(front + jumlah) % 100` |
| Riwayat klaim | Stack (LIFO) | Array dengan `top` (-1 = kosong) |
| Pencarian | Linear Search | Memeriksa indeks 0 sampai `jumlah-1`, tidak membedakan huruf besar/kecil, cukup mengandung kata kunci |

Kapasitas masing-masing array adalah 100 data (konstanta `MAKS_BARANG`,
`MAKS_ANTREAN`, `MAKS_RIWAYAT` di `struktur.h`). Jika penuh, program menampilkan pesan.

**Alur klaim:**
1. Mahasiswa mengajukan klaim atas barang ditemukan, lalu masuk ke belakang antrean (`enqueue`) dan status barang menjadi *Dalam antrean*.
2. Petugas memproses klaim di depan antrean (`dequeue`). Verifikasi kepemilikan dilakukan manual oleh petugas (mis. cek KTM), lalu hasilnya diisi `y` atau `n`.
3. Jika berhasil, klaim masuk ke riwayat (`push`) dan status barang menjadi *Sudah diklaim*. Jika gagal, klaim ditolak. Klaim lain untuk barang yang sudah diserahkan otomatis ditolak saat gilirannya tiba.

## Struktur file

| File | Isi |
|---|---|
| `main.cpp` | Menu, input pengguna, dan alur program |
| `struktur.h` | Deklarasi struct, array, dan fungsi |
| `struktur.cpp` | Implementasi array, queue, stack, dan linear search |
| `db.h` / `db.cpp` | Koneksi & query ke database MySQL (load saat start, simpan tiap ada perubahan) |
| `findit.sql` | Skema database untuk di-import lewat phpMyAdmin (opsional, program bisa buat tabel sendiri) |

## Cara kompilasi dan menjalankan

Syarat: compiler C++ yang mendukung C++11 (g++ / MinGW / clang).

**Windows (MinGW) atau Linux/macOS:**

```
g++ -std=c++11 main.cpp struktur.cpp -o findit
```

Jalankan:

```
findit          (Windows)
./findit        (Linux / macOS)
```

**Visual Studio Code:** buka folder ini, lalu jalankan perintah `g++` di atas pada terminal
VS Code. Ketiga file harus berada di folder yang sama.

**Mode demo:** tambahkan `--demo` untuk langsung memuat 5 barang contoh
(2 hilang, 3 ditemukan), cocok untuk presentasi. Mode ini tidak ditulis ke
database -- hanya di memori, supaya data demo tidak bercampur dengan data asli.

```
./findit --demo
```

## Menyambungkan ke database (Laragon)

Program butuh **MySQL C API** (`mysql.h` + library `libmysql`) untuk bisa
compile dengan `db.cpp`. Laragon sudah menyertakan file ini di folder MySQL
bawaannya, jadi tidak perlu install apa pun lagi.

**1. Nyalakan Laragon**

Buka Laragon, klik **Start All** (pastikan MySQL berwarna hijau/running).
Secara default Laragon pakai user `root` tanpa password di port `3306` --
sama persis dengan konfigurasi default di `db.cpp` (`KonfigDB`), jadi tidak
perlu diubah apa-apa kecuali konfigurasi Laragon kalian berbeda.

**2. Cari folder MySQL Laragon**

Klik kanan ikon Laragon di tray -> **MySQL** -> lihat versinya, atau buka
langsung folder instalasi Laragon, biasanya:

```
C:\laragon\bin\mysql\mysql-8.0.xx-winx64\include\mysql.h
C:\laragon\bin\mysql\mysql-8.0.xx-winx64\lib\libmysql.lib
C:\laragon\bin\mysql\mysql-8.0.xx-winx64\lib\libmysql.dll
```

Sesuaikan `mysql-8.0.xx-winx64` dengan nama folder/versi MySQL yang ada di
komputer kalian.

**3. Compile (Windows, MinGW/g++ bawaan Laragon atau terminal)**

```
g++ -std=c++11 main.cpp struktur.cpp db.cpp -o findit.exe ^
    -I"C:\laragon\bin\mysql\mysql-8.0.xx-winx64\include" ^
    -L"C:\laragon\bin\mysql\mysql-8.0.xx-winx64\lib" -lmysql
```

Lalu **copy `libmysql.dll`** dari folder `lib` di atas ke folder yang sama
dengan `findit.exe` (atau tambahkan folder `lib` tersebut ke PATH Windows),
supaya `findit.exe` bisa menemukan library-nya saat dijalankan.

**4. Jalankan seperti biasa**

```
findit.exe
```

Jika berhasil konek, akan muncul:

```
[INFO] Terkoneksi ke database MySQL (Laragon, database 'findit_db').
       Data akan tersimpan permanen walau program ditutup.
```

Program otomatis membuat database `findit_db` beserta 4 tabelnya
(`barang_hilang`, `barang_ditemukan`, `antrean_klaim`, `riwayat_klaim`) kalau
belum ada -- tidak perlu import `findit.sql` secara manual. File `findit.sql`
disediakan sebagai dokumentasi skema dan supaya bisa diperiksa/di-import
langsung lewat phpMyAdmin kalau mau melihat isinya secara visual.

**Kalau Laragon/MySQL belum running,** atau library-nya belum ketemu,
program tetap bisa dipakai seperti biasa -- akan muncul peringatan dan data
hanya tersimpan selama program berjalan (persis seperti sebelum ada database).

**Linux/macOS** (untuk latihan/testing di luar Windows): install
`libmysqlclient-dev` (Ubuntu/Debian) lalu compile dengan:

```
g++ -std=c++11 main.cpp struktur.cpp db.cpp -o findit $(mysql_config --cflags --libs)
```

## Contoh pemakaian

Pencarian dengan kata kunci `dompet` setelah menjalankan `./findit --demo`
(menampilkan hasil dari daftar hilang dan daftar ditemukan):

```
==================================
  CARI BARANG
==================================
Masukkan nama barang yang dicari: dompet

[Data Ditemukan!] (Daftar Barang Hilang)
ID Barang    : 001
Nama         : Dompet
Kategori     : Aksesoris
Warna        : Hitam
Lokasi       : Gedung A
Tanggal      : 28-09-2026
Status       : Belum diklaim
Pelapor      : Anggun

[Data Ditemukan!] (Daftar Barang Ditemukan)
ID Barang    : 003
Nama         : Dompet
Kategori     : Aksesoris
Warna        : Hitam
Lokasi       : Gedung A
Tanggal      : 29-09-2026
Status       : Belum diklaim
Pelapor      : Petugas Keamanan

==================================
Total ditemukan: 2 barang.
```

## Aturan input

- Tanggal berformat `DD-MM-YYYY` dan harus tanggal yang valid. Jika dikosongkan, dipakai tanggal hari ini.
- Isian teks tidak boleh kosong.
- Pilihan menu berupa angka sesuai nomor. Input yang salah akan diminta ulang.

## Batasan

- Data tersimpan permanen **hanya jika** berhasil konek ke MySQL (Laragon harus running). Jika tidak, data hanya tersimpan selama program berjalan.
- Kapasitas tiap array 100 data (batas ini berlaku di memori; jumlah baris di database tidak dibatasi otomatis olehnya).
- Pencarian hanya berdasarkan nama barang.
- Klaim hanya bisa diajukan untuk barang berstatus ditemukan.

## Rencana pengembangan

- Login berdasarkan peran (mahasiswa, petugas, admin).
- Ubah dan hapus data barang.
- Pencocokan barang hilang dan ditemukan yang lebih fleksibel (kemiripan kata).
- ~~Penyimpanan data ke file atau database.~~ (sudah ada, lihat "Menyambungkan ke database (Laragon)")
- Pengembangan menjadi aplikasi web.