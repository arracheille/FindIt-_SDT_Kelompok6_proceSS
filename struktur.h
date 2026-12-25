#ifndef STRUKTUR_H
#define STRUKTUR_H

#include <string>

const int MAKS_BARANG  = 100;  
const int MAKS_ANTREAN = 100;
const int MAKS_RIWAYAT = 100;

extern const std::string STATUS_BELUM;    
extern const std::string STATUS_ANTREAN;  
extern const std::string STATUS_SUDAH;   

struct Barang {
    int         id;      
    std::string nama;
    std::string kategori;
    std::string warna;
    std::string lokasi;
    std::string tanggal;   
    std::string status;
    std::string pelapor;
};

struct Klaim {         
    int         idBarang;
    std::string namaPengklaim;
};

struct Riwayat {         
    int         idBarang;
    std::string namaBarang;
    std::string namaPengklaim;
    std::string waktu;    
};

struct DaftarBarang {             
    Barang data[MAKS_BARANG];
    int    jumlah = 0;
};

struct AntreanKlaim {                 
    Klaim data[MAKS_ANTREAN];
    int   front  = 0;                
    int   jumlah = 0;
};

struct StackRiwayat {                 
    Riwayat data[MAKS_RIWAYAT];
    int     top = -1;                
};

std::string formatId(int id);
std::string keHurufKecil(std::string s);
std::string potong(const std::string& s, size_t lebar);
std::string trim(const std::string& s);
std::string sekarang(bool denganJam);          
bool        tanggalValid(const std::string& s);

bool    daftarPenuh(const DaftarBarang& d);
bool    tambahBarang(DaftarBarang& d, const Barang& b);   
Barang* cariById(DaftarBarang& d, int id);                
void    tampilDetail(const Barang& b);
void    tampilTabel(const DaftarBarang& d);

int linearSearch(const DaftarBarang& d, const std::string& kataKunci,
                 const std::string& labelDaftar);

bool antreanKosong(const AntreanKlaim& q);
bool antreanPenuh(const AntreanKlaim& q);
bool enqueue(AntreanKlaim& q, const Klaim& k);            
bool dequeue(AntreanKlaim& q, Klaim& hasil);             
bool sudahMengantre(const AntreanKlaim& q, int idBarang, const std::string& nama);
bool adaAntreanUntuk(const AntreanKlaim& q, int idBarang);
void tampilAntrean(const AntreanKlaim& q, DaftarBarang& temuan);

bool stackKosong(const StackRiwayat& s);
bool stackPenuh(const StackRiwayat& s);
bool push(StackRiwayat& s, const Riwayat& r);            
bool pop(StackRiwayat& s, Riwayat& hasil);               
void tampilRiwayat(const StackRiwayat& s);

#endif
