#ifndef DB_H
#define DB_H

#include "struktur.h"
#include <string>

// ============================================================
//  Modul database (PostgreSQL, via libpq)
// ------------------------------------------------------------
//  Menyimpan data barang, antrean klaim, dan riwayat klaim agar
//  tetap ada setelah program ditutup. Array, queue, dan stack
//  di struktur.h/.cpp tetap dipakai sebagai struktur data utama
//  selama program berjalan; modul ini hanya menyinkronkan isinya
//  ke/dari tabel PostgreSQL.
//
//  Jika koneksi database gagal (server tidak jalan, kredensial
//  salah, dsb.), program tetap bisa dipakai seperti sebelumnya
//  (data hanya di memori) -- lihat dbAktif().
// ============================================================

// Membuka koneksi ke PostgreSQL memakai info dari environment
// variable (FINDIT_DB_HOST/PORT/NAME/USER/PASSWORD) atau nilai
// default, lalu membuat tabel bila belum ada.
// Mengembalikan true jika berhasil terhubung.
bool dbKoneksi();

// Menutup koneksi (dipanggil sebelum program keluar).
void dbTutup();

// true jika koneksi database sedang aktif.
bool dbAktif();

// Memuat seluruh data tersimpan dari database ke struktur array
// (dipanggil sekali di awal program, setelah dbKoneksi berhasil).
void dbMuatSemua(DaftarBarang& hilang, DaftarBarang& temuan,
                 AntreanKlaim& antrean, StackRiwayat& riwayat, int& idBerikut);

// --- Operasi tulis: dipanggil setiap kali data berubah di memori,
//     supaya database selalu sinkron dengan array/queue/stack. ---

// Menyimpan barang baru, mengembalikan id baru dari database
// (dipakai juga sebagai ID barang di aplikasi), atau -1 jika gagal.
int dbTambahBarang(bool hilang, const Barang& b);

// Mengubah status sebuah barang (Belum diklaim / Dalam antrean / Sudah diklaim).
void dbUbahStatusBarang(int idBarang, const std::string& statusBaru);

// Menambah satu baris antrean klaim (saat enqueue).
void dbTambahAntrean(int idBarang, const std::string& namaPengklaim);

// Menghapus baris antrean paling depan yang cocok (saat dequeue).
void dbHapusAntreanTerdepan(int idBarang, const std::string& namaPengklaim);

// Menambah satu baris riwayat klaim berhasil (saat push).
void dbTambahRiwayat(const Riwayat& r);

// Menghapus baris riwayat yang paling baru (saat pop / batal klaim).
void dbHapusRiwayatTerakhir();

#endif
