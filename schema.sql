-- ============================================================
--  FindIt! - Campus Lost & Found
--  Skema database PostgreSQL
-- ------------------------------------------------------------
--  Dibuat otomatis oleh program (CREATE TABLE IF NOT EXISTS)
--  saat pertama kali jalan dan berhasil terhubung ke database.
--  File ini disediakan sebagai referensi / untuk dijalankan
--  manual, mis. lewat psql:
--      psql -U findit -d findit_db -f schema.sql
-- ============================================================

CREATE TABLE IF NOT EXISTS barang (
    id       SERIAL PRIMARY KEY,
    jenis    VARCHAR(10)  NOT NULL CHECK (jenis IN ('hilang', 'ditemukan')),
    nama     VARCHAR(100) NOT NULL,
    kategori VARCHAR(50)  NOT NULL,
    warna    VARCHAR(50)  NOT NULL,
    lokasi   VARCHAR(100) NOT NULL,
    tanggal  VARCHAR(10)  NOT NULL,   -- format DD-MM-YYYY, sama seperti di aplikasi
    status   VARCHAR(20)  NOT NULL,   -- 'Belum diklaim' / 'Dalam antrean' / 'Sudah diklaim'
    pelapor  VARCHAR(100) NOT NULL
);

CREATE TABLE IF NOT EXISTS antrean_klaim (
    posisi         SERIAL PRIMARY KEY,     -- urutan FIFO: posisi kecil = lebih dulu
    id_barang      INT NOT NULL REFERENCES barang(id),
    nama_pengklaim VARCHAR(100) NOT NULL
);

CREATE TABLE IF NOT EXISTS riwayat_klaim (
    id             SERIAL PRIMARY KEY,     -- urutan LIFO: id terbesar = klaim terakhir
    id_barang      INT NOT NULL,
    nama_barang    VARCHAR(100) NOT NULL,
    nama_pengklaim VARCHAR(100) NOT NULL,
    waktu          VARCHAR(20) NOT NULL    -- format DD-MM-YYYY HH:MM
);
