#ifndef DB_H
#define DB_H

#include <string>
#include "struktur.h"

struct KonfigDB {
    std::string host = "localhost";
    std::string user = "root";
    std::string pass = "";
    std::string nama = "findit_db";
    unsigned int port = 3306;
};

bool dbKoneksi(const KonfigDB& cfg = KonfigDB());
void dbTutup();
bool dbTerkoneksi();

bool dbMuatBarang(const std::string& tabel, DaftarBarang& d);
bool dbTambahBarang(const std::string& tabel, const Barang& b);
bool dbUbahStatusBarang(const std::string& tabel, int id, const std::string& status);
int  dbIdBerikut();  

bool dbMuatAntrean(AntreanKlaim& q);
bool dbEnqueueKlaim(const Klaim& k);
bool dbDequeueKlaim(Klaim& hasil);

bool dbMuatRiwayat(StackRiwayat& s);
bool dbPushRiwayat(const Riwayat& r);
bool dbPopRiwayat(Riwayat& hasil);

#endif

