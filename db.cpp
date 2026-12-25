#if defined(_WIN32)
    #include <mysql.h> 
#else
    #include <mysql/mysql.h> 
#endif

#include "db.h"

#include <cstdlib>
#include <iostream>
#include <sstream>
#include <vector>

static MYSQL* koneksi = nullptr;

bool dbTerkoneksi() { return koneksi != nullptr; }

static std::string escape(const std::string& s) {
    if (!koneksi) return s;
    std::vector<char> buf(s.size() * 2 + 1);
    unsigned long len = mysql_real_escape_string(koneksi, buf.data(), s.c_str(), s.size());
    return std::string(buf.data(), len);
}

static bool jalankan(const std::string& sql) {
    if (!koneksi) return false;
    if (mysql_query(koneksi, sql.c_str()) != 0) {
        std::cerr << "[DB] Query gagal: " << mysql_error(koneksi) << "\n";
        return false;
    }
    return true;
}

static bool buatTabel() {
    bool ok = true;
    ok &= jalankan(
        "CREATE TABLE IF NOT EXISTS barang_hilang ("
        "  id INT PRIMARY KEY,"
        "  nama VARCHAR(100) NOT NULL,"
        "  kategori VARCHAR(50) NOT NULL,"
        "  warna VARCHAR(50) NOT NULL,"
        "  lokasi VARCHAR(100) NOT NULL,"
        "  tanggal VARCHAR(10) NOT NULL,"
        "  status VARCHAR(20) NOT NULL,"
        "  pelapor VARCHAR(100) NOT NULL"
        ") ENGINE=InnoDB DEFAULT CHARSET=utf8mb4");
    ok &= jalankan(
        "CREATE TABLE IF NOT EXISTS barang_ditemukan ("
        "  id INT PRIMARY KEY,"
        "  nama VARCHAR(100) NOT NULL,"
        "  kategori VARCHAR(50) NOT NULL,"
        "  warna VARCHAR(50) NOT NULL,"
        "  lokasi VARCHAR(100) NOT NULL,"
        "  tanggal VARCHAR(10) NOT NULL,"
        "  status VARCHAR(20) NOT NULL,"
        "  pelapor VARCHAR(100) NOT NULL"
        ") ENGINE=InnoDB DEFAULT CHARSET=utf8mb4");
    ok &= jalankan(
        "CREATE TABLE IF NOT EXISTS antrean_klaim ("
        "  id INT AUTO_INCREMENT PRIMARY KEY,"
        "  id_barang INT NOT NULL,"
        "  nama_pengklaim VARCHAR(100) NOT NULL,"
        "  dibuat_pada TIMESTAMP DEFAULT CURRENT_TIMESTAMP"
        ") ENGINE=InnoDB DEFAULT CHARSET=utf8mb4");
    ok &= jalankan(
        "CREATE TABLE IF NOT EXISTS riwayat_klaim ("
        "  id INT AUTO_INCREMENT PRIMARY KEY,"
        "  id_barang INT NOT NULL,"
        "  nama_barang VARCHAR(100) NOT NULL,"
        "  nama_pengklaim VARCHAR(100) NOT NULL,"
        "  waktu VARCHAR(20) NOT NULL"
        ") ENGINE=InnoDB DEFAULT CHARSET=utf8mb4");
    return ok;
}

bool dbKoneksi(const KonfigDB& cfg) {
    koneksi = mysql_init(nullptr);
    if (!koneksi) return false;

    if (!mysql_real_connect(koneksi, cfg.host.c_str(), cfg.user.c_str(), cfg.pass.c_str(),
                             nullptr, cfg.port, nullptr, 0)) {
        std::cerr << "[DB] Tidak bisa konek ke MySQL Laragon: " << mysql_error(koneksi) << "\n";
        koneksi = nullptr;
        return false;
    }

    std::string buatDb = "CREATE DATABASE IF NOT EXISTS " + cfg.nama + " CHARACTER SET utf8mb4";
    jalankan(buatDb);

    if (mysql_select_db(koneksi, cfg.nama.c_str()) != 0) {
        std::cerr << "[DB] Tidak bisa memilih database '" << cfg.nama << "': "
                  << mysql_error(koneksi) << "\n";
        mysql_close(koneksi);
        koneksi = nullptr;
        return false;
    }

    if (!buatTabel()) {
        mysql_close(koneksi);
        koneksi = nullptr;
        return false;
    }
    return true;
}

void dbTutup() {
    if (koneksi) {
        mysql_close(koneksi);
        koneksi = nullptr;
    }
}

bool dbMuatBarang(const std::string& tabel, DaftarBarang& d) {
    if (!koneksi) return false;
    std::string sql = "SELECT id, nama, kategori, warna, lokasi, tanggal, status, pelapor FROM "
                       + tabel + " ORDER BY id ASC";
    if (!jalankan(sql)) return false;

    MYSQL_RES* res = mysql_store_result(koneksi);
    if (!res) return false;

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res)) != nullptr) {
        Barang b;
        b.id       = std::atoi(row[0]);
        b.nama     = row[1] ? row[1] : "";
        b.kategori = row[2] ? row[2] : "";
        b.warna    = row[3] ? row[3] : "";
        b.lokasi   = row[4] ? row[4] : "";
        b.tanggal  = row[5] ? row[5] : "";
        b.status   = row[6] ? row[6] : "";
        b.pelapor  = row[7] ? row[7] : "";
        tambahBarang(d, b);
    }
    mysql_free_result(res);
    return true;
}

bool dbTambahBarang(const std::string& tabel, const Barang& b) {
    if (!koneksi) return false;
    std::ostringstream q;
    q << "INSERT INTO " << tabel
      << " (id, nama, kategori, warna, lokasi, tanggal, status, pelapor) VALUES ("
      << b.id << ", '" << escape(b.nama) << "', '" << escape(b.kategori) << "', '"
      << escape(b.warna) << "', '" << escape(b.lokasi) << "', '" << escape(b.tanggal) << "', '"
      << escape(b.status) << "', '" << escape(b.pelapor) << "')";
    return jalankan(q.str());
}

bool dbUbahStatusBarang(const std::string& tabel, int id, const std::string& status) {
    if (!koneksi) return false;
    std::ostringstream q;
    q << "UPDATE " << tabel << " SET status = '" << escape(status) << "' WHERE id = " << id;
    return jalankan(q.str());
}

int dbIdBerikut() {
    if (!koneksi) return 1;
    std::string sql =
        "SELECT IFNULL(MAX(id), 0) FROM ("
        "  SELECT id FROM barang_hilang"
        "  UNION ALL"
        "  SELECT id FROM barang_ditemukan"
        ") gabungan";
    if (!jalankan(sql)) return 1;
    MYSQL_RES* res = mysql_store_result(koneksi);
    if (!res) return 1;
    MYSQL_ROW row = mysql_fetch_row(res);
    int maksId = row && row[0] ? std::atoi(row[0]) : 0;
    mysql_free_result(res);
    return maksId + 1;
}

bool dbMuatAntrean(AntreanKlaim& q) {
    if (!koneksi) return false;
    if (!jalankan("SELECT id_barang, nama_pengklaim FROM antrean_klaim ORDER BY id ASC"))
        return false;
    MYSQL_RES* res = mysql_store_result(koneksi);
    if (!res) return false;
    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res)) != nullptr) {
        Klaim k;
        k.idBarang = std::atoi(row[0]);
        k.namaPengklaim = row[1] ? row[1] : "";
        enqueue(q, k);
    }
    mysql_free_result(res);
    return true;
}

bool dbEnqueueKlaim(const Klaim& k) {
    if (!koneksi) return false;
    std::ostringstream q;
    q << "INSERT INTO antrean_klaim (id_barang, nama_pengklaim) VALUES ("
      << k.idBarang << ", '" << escape(k.namaPengklaim) << "')";
    return jalankan(q.str());
}

bool dbDequeueKlaim(Klaim& hasil) {
    if (!koneksi) return false;
    if (!jalankan("SELECT id, id_barang, nama_pengklaim FROM antrean_klaim ORDER BY id ASC LIMIT 1"))
        return false;
    MYSQL_RES* res = mysql_store_result(koneksi);
    if (!res) return false;
    MYSQL_ROW row = mysql_fetch_row(res);
    if (!row) { mysql_free_result(res); return false; }

    int idBaris = std::atoi(row[0]);
    hasil.idBarang = std::atoi(row[1]);
    hasil.namaPengklaim = row[2] ? row[2] : "";
    mysql_free_result(res);

    std::ostringstream hapus;
    hapus << "DELETE FROM antrean_klaim WHERE id = " << idBaris;
    return jalankan(hapus.str());
}

bool dbMuatRiwayat(StackRiwayat& s) {
    if (!koneksi) return false;
    if (!jalankan("SELECT id_barang, nama_barang, nama_pengklaim, waktu FROM riwayat_klaim ORDER BY id ASC"))
        return false;
    MYSQL_RES* res = mysql_store_result(koneksi);
    if (!res) return false;
    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res)) != nullptr) {
        Riwayat r;
        r.idBarang      = std::atoi(row[0]);
        r.namaBarang    = row[1] ? row[1] : "";
        r.namaPengklaim = row[2] ? row[2] : "";
        r.waktu         = row[3] ? row[3] : "";
        push(s, r);
    }
    mysql_free_result(res);
    return true;
}

bool dbPushRiwayat(const Riwayat& r) {
    if (!koneksi) return false;
    std::ostringstream q;
    q << "INSERT INTO riwayat_klaim (id_barang, nama_barang, nama_pengklaim, waktu) VALUES ("
      << r.idBarang << ", '" << escape(r.namaBarang) << "', '" << escape(r.namaPengklaim) << "', '"
      << escape(r.waktu) << "')";
    return jalankan(q.str());
}

bool dbPopRiwayat(Riwayat& hasil) {
    if (!koneksi) return false;
    if (!jalankan("SELECT id, id_barang, nama_barang, nama_pengklaim, waktu FROM riwayat_klaim "
                  "ORDER BY id DESC LIMIT 1"))
        return false;
    MYSQL_RES* res = mysql_store_result(koneksi);
    if (!res) return false;
    MYSQL_ROW row = mysql_fetch_row(res);
    if (!row) { mysql_free_result(res); return false; }

    int idBaris = std::atoi(row[0]);
    hasil.idBarang      = std::atoi(row[1]);
    hasil.namaBarang    = row[2] ? row[2] : "";
    hasil.namaPengklaim = row[3] ? row[3] : "";
    hasil.waktu         = row[4] ? row[4] : "";
    mysql_free_result(res);

    std::ostringstream hapus;
    hapus << "DELETE FROM riwayat_klaim WHERE id = " << idBaris;
    return jalankan(hapus.str());
}
