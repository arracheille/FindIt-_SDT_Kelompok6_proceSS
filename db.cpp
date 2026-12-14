#include "db.h"

#include <cstdlib>
#include <iostream>
#include <libpq-fe.h>

static PGconn* koneksi = nullptr;

// Mengambil nilai environment variable, atau nilai default jika tidak ada.
static std::string env(const char* nama, const std::string& bawaan) {
    const char* v = std::getenv(nama);
    return (v != nullptr) ? std::string(v) : bawaan;
}

static bool jalankanPerintah(const std::string& sql) {
    PGresult* r = PQexec(koneksi, sql.c_str());
    bool ok = (PQresultStatus(r) == PGRES_COMMAND_OK);
    if (!ok) std::cerr << "[DB ERROR] " << PQerrorMessage(koneksi);
    PQclear(r);
    return ok;
}

static void buatTabel() {
    jalankanPerintah(
        "CREATE TABLE IF NOT EXISTS barang ("
        "  id       SERIAL PRIMARY KEY,"
        "  jenis    VARCHAR(10)  NOT NULL CHECK (jenis IN ('hilang','ditemukan')),"
        "  nama     VARCHAR(100) NOT NULL,"
        "  kategori VARCHAR(50)  NOT NULL,"
        "  warna    VARCHAR(50)  NOT NULL,"
        "  lokasi   VARCHAR(100) NOT NULL,"
        "  tanggal  VARCHAR(10)  NOT NULL,"
        "  status   VARCHAR(20)  NOT NULL,"
        "  pelapor  VARCHAR(100) NOT NULL"
        ");");

    jalankanPerintah(
        "CREATE TABLE IF NOT EXISTS antrean_klaim ("
        "  posisi         SERIAL PRIMARY KEY,"
        "  id_barang      INT NOT NULL REFERENCES barang(id),"
        "  nama_pengklaim VARCHAR(100) NOT NULL"
        ");");

    jalankanPerintah(
        "CREATE TABLE IF NOT EXISTS riwayat_klaim ("
        "  id             SERIAL PRIMARY KEY,"
        "  id_barang      INT NOT NULL,"
        "  nama_barang    VARCHAR(100) NOT NULL,"
        "  nama_pengklaim VARCHAR(100) NOT NULL,"
        "  waktu          VARCHAR(20) NOT NULL"
        ");");
}

bool dbKoneksi() {
    std::string conninfo =
        "host="     + env("FINDIT_DB_HOST", "localhost") +
        " port="    + env("FINDIT_DB_PORT", "5432") +
        " dbname="  + env("FINDIT_DB_NAME", "findit_db") +
        " user="    + env("FINDIT_DB_USER", "findit") +
        " password=" + env("FINDIT_DB_PASSWORD", "findit123") +
        " connect_timeout=5";

    koneksi = PQconnectdb(conninfo.c_str());
    if (PQstatus(koneksi) != CONNECTION_OK) {
        std::cerr << "[DB ERROR] Gagal terhubung ke PostgreSQL: " << PQerrorMessage(koneksi);
        PQfinish(koneksi);
        koneksi = nullptr;
        return false;
    }

    buatTabel();
    return true;
}

void dbTutup() {
    if (koneksi != nullptr) {
        PQfinish(koneksi);
        koneksi = nullptr;
    }
}

bool dbAktif() { return koneksi != nullptr; }

void dbMuatSemua(DaftarBarang& hilang, DaftarBarang& temuan,
                 AntreanKlaim& antrean, StackRiwayat& riwayat, int& idBerikut) {
    if (!dbAktif()) return;

    int idMaks = 0;

    // --- Barang ---
    PGresult* r = PQexec(koneksi,
        "SELECT id, jenis, nama, kategori, warna, lokasi, tanggal, status, pelapor "
        "FROM barang ORDER BY id;");
    if (PQresultStatus(r) == PGRES_TUPLES_OK) {
        int n = PQntuples(r);
        for (int i = 0; i < n; i++) {
            Barang b;
            b.id       = std::atoi(PQgetvalue(r, i, 0));
            std::string jenis = PQgetvalue(r, i, 1);
            b.nama     = PQgetvalue(r, i, 2);
            b.kategori = PQgetvalue(r, i, 3);
            b.warna    = PQgetvalue(r, i, 4);
            b.lokasi   = PQgetvalue(r, i, 5);
            b.tanggal  = PQgetvalue(r, i, 6);
            b.status   = PQgetvalue(r, i, 7);
            b.pelapor  = PQgetvalue(r, i, 8);

            if (b.id > idMaks) idMaks = b.id;

            if (jenis == "hilang") {
                if (!daftarPenuh(hilang)) tambahBarang(hilang, b);
            } else {
                if (!daftarPenuh(temuan)) tambahBarang(temuan, b);
            }
        }
    }
    PQclear(r);
    idBerikut = idMaks + 1;

    // --- Antrean klaim (urut posisi = urutan FIFO) ---
    r = PQexec(koneksi,
        "SELECT id_barang, nama_pengklaim FROM antrean_klaim ORDER BY posisi;");
    if (PQresultStatus(r) == PGRES_TUPLES_OK) {
        int n = PQntuples(r);
        for (int i = 0; i < n && !antreanPenuh(antrean); i++) {
            Klaim k;
            k.idBarang      = std::atoi(PQgetvalue(r, i, 0));
            k.namaPengklaim = PQgetvalue(r, i, 1);
            enqueue(antrean, k);
        }
    }
    PQclear(r);

    // --- Riwayat klaim (urut id = urutan terjadinya, lama -> baru) ---
    r = PQexec(koneksi,
        "SELECT id_barang, nama_barang, nama_pengklaim, waktu FROM riwayat_klaim ORDER BY id;");
    if (PQresultStatus(r) == PGRES_TUPLES_OK) {
        int n = PQntuples(r);
        for (int i = 0; i < n && !stackPenuh(riwayat); i++) {
            Riwayat rw;
            rw.idBarang      = std::atoi(PQgetvalue(r, i, 0));
            rw.namaBarang    = PQgetvalue(r, i, 1);
            rw.namaPengklaim = PQgetvalue(r, i, 2);
            rw.waktu         = PQgetvalue(r, i, 3);
            push(riwayat, rw);
        }
    }
    PQclear(r);
}

int dbTambahBarang(bool hilang, const Barang& b) {
    if (!dbAktif()) return -1;

    const char* jenis = hilang ? "hilang" : "ditemukan";
    const char* params[8] = {
        jenis, b.nama.c_str(), b.kategori.c_str(), b.warna.c_str(),
        b.lokasi.c_str(), b.tanggal.c_str(), b.status.c_str(), b.pelapor.c_str()
    };

    PGresult* r = PQexecParams(koneksi,
        "INSERT INTO barang (jenis, nama, kategori, warna, lokasi, tanggal, status, pelapor) "
        "VALUES ($1,$2,$3,$4,$5,$6,$7,$8) RETURNING id;",
        8, nullptr, params, nullptr, nullptr, 0);

    int id = -1;
    if (PQresultStatus(r) == PGRES_TUPLES_OK && PQntuples(r) == 1) {
        id = std::atoi(PQgetvalue(r, 0, 0));
    } else {
        std::cerr << "[DB ERROR] Gagal menyimpan barang: " << PQerrorMessage(koneksi);
    }
    PQclear(r);
    return id;
}

void dbUbahStatusBarang(int idBarang, const std::string& statusBaru) {
    if (!dbAktif()) return;
    std::string idStr = std::to_string(idBarang);
    const char* params[2] = { statusBaru.c_str(), idStr.c_str() };
    PGresult* r = PQexecParams(koneksi,
        "UPDATE barang SET status = $1 WHERE id = $2;",
        2, nullptr, params, nullptr, nullptr, 0);
    if (PQresultStatus(r) != PGRES_COMMAND_OK)
        std::cerr << "[DB ERROR] Gagal mengubah status barang: " << PQerrorMessage(koneksi);
    PQclear(r);
}

void dbTambahAntrean(int idBarang, const std::string& namaPengklaim) {
    if (!dbAktif()) return;
    std::string idStr = std::to_string(idBarang);
    const char* params[2] = { idStr.c_str(), namaPengklaim.c_str() };
    PGresult* r = PQexecParams(koneksi,
        "INSERT INTO antrean_klaim (id_barang, nama_pengklaim) VALUES ($1,$2);",
        2, nullptr, params, nullptr, nullptr, 0);
    if (PQresultStatus(r) != PGRES_COMMAND_OK)
        std::cerr << "[DB ERROR] Gagal menambah antrean: " << PQerrorMessage(koneksi);
    PQclear(r);
}

void dbHapusAntreanTerdepan(int idBarang, const std::string& namaPengklaim) {
    if (!dbAktif()) return;
    std::string idStr = std::to_string(idBarang);
    const char* params[2] = { idStr.c_str(), namaPengklaim.c_str() };
    PGresult* r = PQexecParams(koneksi,
        "DELETE FROM antrean_klaim WHERE posisi = ("
        "  SELECT posisi FROM antrean_klaim"
        "  WHERE id_barang = $1 AND nama_pengklaim = $2"
        "  ORDER BY posisi LIMIT 1"
        ");",
        2, nullptr, params, nullptr, nullptr, 0);
    if (PQresultStatus(r) != PGRES_COMMAND_OK)
        std::cerr << "[DB ERROR] Gagal menghapus antrean: " << PQerrorMessage(koneksi);
    PQclear(r);
}

void dbTambahRiwayat(const Riwayat& r_) {
    if (!dbAktif()) return;
    std::string idStr = std::to_string(r_.idBarang);
    const char* params[4] = {
        idStr.c_str(), r_.namaBarang.c_str(), r_.namaPengklaim.c_str(), r_.waktu.c_str()
    };
    PGresult* r = PQexecParams(koneksi,
        "INSERT INTO riwayat_klaim (id_barang, nama_barang, nama_pengklaim, waktu) "
        "VALUES ($1,$2,$3,$4);",
        4, nullptr, params, nullptr, nullptr, 0);
    if (PQresultStatus(r) != PGRES_COMMAND_OK)
        std::cerr << "[DB ERROR] Gagal menyimpan riwayat: " << PQerrorMessage(koneksi);
    PQclear(r);
}

void dbHapusRiwayatTerakhir() {
    if (!dbAktif()) return;
    PGresult* r = PQexec(koneksi,
        "DELETE FROM riwayat_klaim WHERE id = (SELECT max(id) FROM riwayat_klaim);");
    if (PQresultStatus(r) != PGRES_COMMAND_OK)
        std::cerr << "[DB ERROR] Gagal menghapus riwayat: " << PQerrorMessage(koneksi);
    PQclear(r);
}
