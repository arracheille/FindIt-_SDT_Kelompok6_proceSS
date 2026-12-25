CREATE DATABASE IF NOT EXISTS findit_db CHARACTER SET utf8mb4;
USE findit_db;

CREATE TABLE IF NOT EXISTS barang_hilang (
    id       INT PRIMARY KEY,               
    nama     VARCHAR(100) NOT NULL,
    kategori VARCHAR(50)  NOT NULL,
    warna    VARCHAR(50)  NOT NULL,
    lokasi   VARCHAR(100) NOT NULL,
    tanggal  VARCHAR(10)  NOT NULL,         
    status   VARCHAR(20)  NOT NULL DEFAULT 'Belum diklaim',
    pelapor  VARCHAR(100) NOT NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS barang_ditemukan (
    id       INT PRIMARY KEY,
    nama     VARCHAR(100) NOT NULL,
    kategori VARCHAR(50)  NOT NULL,
    warna    VARCHAR(50)  NOT NULL,
    lokasi   VARCHAR(100) NOT NULL,
    tanggal  VARCHAR(10)  NOT NULL,
    status   VARCHAR(20)  NOT NULL DEFAULT 'Belum diklaim',
    pelapor  VARCHAR(100) NOT NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS antrean_klaim (
    id             INT AUTO_INCREMENT PRIMARY KEY,
    id_barang      INT NOT NULL,
    nama_pengklaim VARCHAR(100) NOT NULL,
    dibuat_pada    TIMESTAMP DEFAULT CURRENT_TIMESTAMP
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS riwayat_klaim (
    id             INT AUTO_INCREMENT PRIMARY KEY,
    id_barang      INT NOT NULL,
    nama_barang    VARCHAR(100) NOT NULL,
    nama_pengklaim VARCHAR(100) NOT NULL,
    waktu          VARCHAR(20) NOT NULL  
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
