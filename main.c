#include <iostream>
#include <iomanip>
#include <fstream>
#include <sstream>
#include <cstring>
#include <limits>
#include <string>

using namespace std;

// ============================================================================
// KONSTANTA GLOBAL
// ============================================================================
const int MAX_PESANAN = 100;
const int JUMLAH_MENU = 5;
const char *FILE_DATA = "data_pesanan.txt";
const char *FILE_RIWAYAT = "riwayat_transaksi.txt";

// ============================================================================
// STRUKTUR DATA (Minimal 2 struct yang saling berkaitan)
// ============================================================================

// Struct 1: Data Menu Makanan & Minuman (dipertahankan dari Mini Project 1)
struct Menu
{
    int kode;
    char namaMenu[50];
    double harga;
};

// Struct 2: Rincian Perhitungan & Pembayaran
struct Pembayaran
{
    double subtotal;
    double diskon;
    double subtotalSetelahDiskon;
    double pajak;
    double totalBayar;
    double uangBayar;
    double kembalian;
    int statusBayar; // 0 = Belum Lunas, 1 = Lunas
};

// Struct 3: Data Pesanan (berkaitan dengan Menu dan Pembayaran)
struct Pesanan
{
    char idPesanan[20];
    char namaPelanggan[50];
    int kodeMenu;
    char namaMenu[50];
    int jumlah;
    double harga;
    Pembayaran bayar;
};

// ============================================================================
// FUNGSI UTILITAS INPUT
// ============================================================================

void bersihkanBufferInput()
{
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

int bacaInteger(const char *prompt)
{
    int nilai;
    while (true)
    {
        cout << prompt;
        if (cin >> nilai)
        {
            bersihkanBufferInput();
            return nilai;
        }
        cout << "[!] Input harus berupa angka bulat. Silakan coba lagi.\n";
        bersihkanBufferInput();
    }
}

double bacaDouble(const char *prompt)
{
    double nilai;
    while (true)
    {
        cout << prompt;
        if (cin >> nilai)
        {
            bersihkanBufferInput();
            return nilai;
        }
        cout << "[!] Input harus berupa angka nominal. Silakan coba lagi.\n";
        bersihkanBufferInput();
    }
}

void bacaTeksNonKosong(const char *prompt, char *tujuan, size_t ukuran)
{
    string baris;
    do
    {
        cout << prompt;
        getline(cin, baris);

        // Hapus spasi di awal dan akhir
        size_t awal = baris.find_first_not_of(" \t\r\n");
        size_t akhir = baris.find_last_not_of(" \t\r\n");
        if (awal == string::npos)
        {
            baris.clear();
        }
        else
        {
            baris = baris.substr(awal, akhir - awal + 1);
        }

        if (baris.empty())
        {
            cout << "[!] Input tidak boleh kosong!\n";
        }
        else if (baris.find('|') != string::npos)
        {
            cout << "[!] Input tidak boleh mengandung karakter '|'.\n";
            baris.clear();
        }
    } while (baris.empty());

    strncpy(tujuan, baris.c_str(), ukuran - 1);
    tujuan[ukuran - 1] = '\0';
}

// ============================================================================
// DEKLARASI AWAL (FORWARD DECLARATION) MODUL MAHASISWA 2
// ============================================================================
void hitungSubtotalPesanan(Pesanan *p);
void hitungKalkulasi(Pesanan *p);

// ============================================================================
// MODUL MAHASISWA 1: DATA MENU & PENGELOLAAN PESANAN
// (Struct, Array, String, Pointer, Input & Validasi)
// ============================================================================

void inisialisasiMenu(Menu *daftarMenu)
{
    daftarMenu[0].kode = 1;
    strcpy(daftarMenu[0].namaMenu, "Nasi Goreng Spesial");
    daftarMenu[0].harga = 20000.0;

    daftarMenu[1].kode = 2;
    strcpy(daftarMenu[1].namaMenu, "Mie Goreng Seafood");
    daftarMenu[1].harga = 22000.0;

    daftarMenu[2].kode = 3;
    strcpy(daftarMenu[2].namaMenu, "Ayam Bakar + Nasi");
    daftarMenu[2].harga = 25000.0;

    daftarMenu[3].kode = 4;
    strcpy(daftarMenu[3].namaMenu, "Es Teh Manis");
    daftarMenu[3].harga = 5000.0;

    daftarMenu[4].kode = 5;
    strcpy(daftarMenu[4].namaMenu, "Es Jeruk Segar");
    daftarMenu[4].harga = 8000.0;
}

void tampilkanMenu(const Menu *daftarMenu, int jumlahMenu)
{
    cout << "==============================================\n";
    cout << "           MENU MAKANAN & MINUMAN             \n";
    cout << "==============================================\n";
    for (int i = 0; i < jumlahMenu; i++)
    {
        const Menu *m = daftarMenu + i;
        cout << m->kode << ". " << left << setw(24) << m->namaMenu
             << " >>>>>> Rp " << right << setw(8) << fixed << setprecision(0)
             << m->harga << "\n";
    }
    cout << "==============================================\n";
}

int inputPilihanMenu(const Menu *daftarMenu, int jumlahMenu)
{
    int pilihan;
    do
    {
        tampilkanMenu(daftarMenu, jumlahMenu);
        pilihan = bacaInteger("Pilih nomor menu (1-5): ");
        if (pilihan < 1 || pilihan > jumlahMenu)
        {
            cout << "[!] Pilihan tidak valid! Masukkan angka 1 sampai " << jumlahMenu << ".\n\n";
        }
    } while (pilihan < 1 || pilihan > jumlahMenu);
    return pilihan;
}

int inputJumlahPesanan()
{
    int jumlah;
    do
    {
        jumlah = bacaInteger("Masukkan jumlah porsi/gelas: ");
        if (jumlah <= 0)
        {
            cout << "[!] Jumlah pesanan harus lebih dari 0!\n\n";
        }
    } while (jumlah <= 0);
    return jumlah;
}

// Mengecek apakah ID pesanan sudah ada menggunakan strcmp() dan pointer
bool cekIdSudahAda(const Pesanan *daftar, int jumlahData, const char *id)
{
    for (int i = 0; i < jumlahData; i++)
    {
        if (strcmp((daftar + i)->idPesanan, id) == 0)
        {
            return true;
        }
    }
    return false;
}

// Menu 1: Tambah Data Pesanan (menggunakan pointer ke struct)
void tambahDataPesanan(Pesanan *daftar, int *jumlahData, const Menu *daftarMenu, int jumlahMenu)
{
    if (*jumlahData >= MAX_PESANAN)
    {
        cout << "[!] Kapasitas data pesanan penuh (maksimal " << MAX_PESANAN << " record).\n";
        return;
    }

    cout << "\n--- TAMBAH DATA PESANAN BARU ---\n";
    Pesanan *p = daftar + (*jumlahData);

    // Validasi ID pesanan tidak boleh duplikat
    char idInput[20];
    while (true)
    {
        bacaTeksNonKosong("Masukkan ID Pesanan (contoh ORD011): ", idInput, sizeof(idInput));
        if (cekIdSudahAda(daftar, *jumlahData, idInput))
        {
            cout << "[!] ID Pesanan '" << idInput << "' sudah digunakan. Gunakan ID lain.\n";
        }
        else
        {
            break;
        }
    }
    strcpy(p->idPesanan, idInput);

    // Input nama pelanggan
    bacaTeksNonKosong("Masukkan Nama Pelanggan            : ", p->namaPelanggan, sizeof(p->namaPelanggan));

    // Pilih menu dan salin data menu melalui pointer
    int pilihan = inputPilihanMenu(daftarMenu, jumlahMenu);
    const Menu *menuDipilih = daftarMenu + (pilihan - 1);
    p->kodeMenu = menuDipilih->kode;
    strcpy(p->namaMenu, menuDipilih->namaMenu);
    p->harga = menuDipilih->harga;

    // Input jumlah porsi dengan validasi do-while
    p->jumlah = inputJumlahPesanan();

    // Hitung subtotal, diskon, pajak, dan total bayar
    p->bayar.uangBayar = 0.0;
    p->bayar.kembalian = 0.0;
    p->bayar.statusBayar = 0;
    hitungKalkulasi(p);

    (*jumlahData)++;

    cout << "\n[OK] Pesanan " << p->idPesanan << " atas nama " << p->namaPelanggan
         << " berhasil ditambahkan!\n";
    cout << "     Menu        : " << p->namaMenu << " (" << p->jumlah << " x Rp "
         << fixed << setprecision(2) << p->harga << ")\n";
    cout << "     Total Bayar : Rp " << fixed << setprecision(2) << p->bayar.totalBayar
         << " (Status: Belum Lunas)\n";
}

// Menu 5: Hapus Data Pesanan (berdasarkan ID menggunakan strcmp dan pointer)
void hapusDataPesanan(Pesanan *daftar, int *jumlahData)
{
    if (*jumlahData == 0)
    {
        cout << "[!] Belum ada data pesanan untuk dihapus.\n";
        return;
    }

    cout << "\n--- HAPUS DATA PESANAN ---\n";
    char idCari[20];
    bacaTeksNonKosong("Masukkan ID Pesanan yang akan dihapus: ", idCari, sizeof(idCari));

    int indeks = -1;
    for (int i = 0; i < *jumlahData; i++)
    {
        if (strcmp((daftar + i)->idPesanan, idCari) == 0)
        {
            indeks = i;
            break;
        }
    }

    if (indeks == -1)
    {
        cout << "[!] Pesanan dengan ID '" << idCari << "' tidak ditemukan.\n";
        return;
    }

    cout << "Data yang dihapus: " << (daftar + indeks)->idPesanan
         << " - " << (daftar + indeks)->namaPelanggan
         << " (" << (daftar + indeks)->namaMenu << ")\n";

    // Geser elemen array melalui pointer
    for (int i = indeks; i < (*jumlahData) - 1; i++)
    {
        *(daftar + i) = *(daftar + i + 1);
    }
    (*jumlahData)--;

    cout << "[OK] Data pesanan berhasil dihapus. Sisa data: " << *jumlahData << " record.\n";
}

// ============================================================================
// MODUL MAHASISWA 2: PROSES & PERHITUNGAN PEMBAYARAN
// (Array & Pointer, Subtotal, Diskon, Pajak, Pencarian strcmp(), Ubah Jumlah)
// ============================================================================

// Menghitung subtotal setiap pesanan melalui pointer
void hitungSubtotalPesanan(Pesanan *p)
{
    p->bayar.subtotal = p->harga * p->jumlah;
}

// Menghitung diskon (10% jika subtotal >= 100.000), pajak (10%), dan total bayar
void hitungKalkulasi(Pesanan *p)
{
    hitungSubtotalPesanan(p);

    if (p->bayar.subtotal >= 100000.0)
    {
        p->bayar.diskon = p->bayar.subtotal * 0.10;
    }
    else
    {
        p->bayar.diskon = 0.0;
    }

    p->bayar.subtotalSetelahDiskon = p->bayar.subtotal - p->bayar.diskon;
    p->bayar.pajak = p->bayar.subtotalSetelahDiskon * 0.10;
    p->bayar.totalBayar = p->bayar.subtotalSetelahDiskon + p->bayar.pajak;
}

// Mencari pointer ke struct Pesanan berdasarkan ID menggunakan strcmp()
Pesanan *cariPesananById(Pesanan *daftar, int jumlahData, const char *idCari)
{
    for (int i = 0; i < jumlahData; i++)
    {
        Pesanan *p = daftar + i;
        if (strcmp(p->idPesanan, idCari) == 0)
        {
            return p;
        }
    }
    return nullptr;
}

// Menampilkan detail satu pesanan melalui pointer
void tampilkanDetailPesanan(const Pesanan *p)
{
    cout << "----------------------------------------------\n";
    cout << "ID Pesanan              : " << p->idPesanan << "\n";
    cout << "Nama Pelanggan          : " << p->namaPelanggan << "\n";
    cout << "Menu                    : " << p->namaMenu << " (Kode " << p->kodeMenu << ")\n";
    cout << "Harga Satuan            : Rp " << fixed << setprecision(2) << p->harga << "\n";
    cout << "Jumlah Porsi/Gelas      : " << p->jumlah << "\n";
    cout << "Subtotal                : Rp " << fixed << setprecision(2) << p->bayar.subtotal << "\n";
    cout << "Diskon (10% >= 100rb)   : Rp " << fixed << setprecision(2) << p->bayar.diskon << "\n";
    cout << "Subtotal Setelah Diskon : Rp " << fixed << setprecision(2) << p->bayar.subtotalSetelahDiskon << "\n";
    cout << "Pajak (10%)             : Rp " << fixed << setprecision(2) << p->bayar.pajak << "\n";
    cout << "Total Bayar             : Rp " << fixed << setprecision(2) << p->bayar.totalBayar << "\n";
    cout << "Status Pembayaran       : " << (p->bayar.statusBayar == 1 ? "LUNAS" : "BELUM LUNAS") << "\n";
    if (p->bayar.statusBayar == 1)
    {
        cout << "Uang Pembayaran         : Rp " << fixed << setprecision(2) << p->bayar.uangBayar << "\n";
        cout << "Kembalian               : Rp " << fixed << setprecision(2) << p->bayar.kembalian << "\n";
    }
    cout << "----------------------------------------------\n";
}

// Menu 3: Cari Data Pesanan berdasarkan ID atau Nama Pelanggan menggunakan strcmp()
void cariDataPesanan(Pesanan *daftar, int jumlahData)
{
    if (jumlahData == 0)
    {
        cout << "[!] Belum ada data pesanan.\n";
        return;
    }

    cout << "\n--- CARI DATA PESANAN ---\n";
    cout << "1. Cari berdasarkan ID Pesanan\n";
    cout << "2. Cari berdasarkan Nama Pelanggan\n";
    int metode = bacaInteger("Pilih metode pencarian (1-2): ");

    if (metode == 1)
    {
        char idCari[20];
        bacaTeksNonKosong("Masukkan ID Pesanan: ", idCari, sizeof(idCari));
        Pesanan *hasil = cariPesananById(daftar, jumlahData, idCari);
        if (hasil != nullptr)
        {
            cout << "\n[OK] Data ditemukan:\n";
            tampilkanDetailPesanan(hasil);
        }
        else
        {
            cout << "[!] Pesanan dengan ID '" << idCari << "' tidak ditemukan.\n";
        }
    }
    else if (metode == 2)
    {
        char namaCari[50];
        bacaTeksNonKosong("Masukkan Nama Pelanggan (persis): ", namaCari, sizeof(namaCari));
        int ketemu = 0;
        for (int i = 0; i < jumlahData; i++)
        {
            Pesanan *p = daftar + i;
            if (strcmp(p->namaPelanggan, namaCari) == 0)
            {
                if (ketemu == 0)
                {
                    cout << "\n[OK] Data ditemukan:\n";
                }
                tampilkanDetailPesanan(p);
                ketemu++;
            }
        }
        if (ketemu == 0)
        {
            cout << "[!] Pesanan atas nama '" << namaCari << "' tidak ditemukan.\n";
        }
        else
        {
            cout << "Total data cocok: " << ketemu << " record.\n";
        }
    }
    else
    {
        cout << "[!] Pilihan metode pencarian tidak valid.\n";
    }
}

// Fungsi khusus Mahasiswa 2: Mengubah jumlah pesanan melalui pointer
void ubahJumlahPesanan(Pesanan *p, int jumlahBaru)
{
    p->jumlah = jumlahBaru;
    hitungKalkulasi(p);
    // Jika total berubah setelah lunas, reset status agar dibayar ulang sesuai nominal baru
    if (p->bayar.statusBayar == 1)
    {
        p->bayar.statusBayar = 0;
        p->bayar.uangBayar = 0.0;
        p->bayar.kembalian = 0.0;
    }
}

// Menu 4: Ubah Data Pesanan melalui pointer
void ubahDataPesanan(Pesanan *daftar, int jumlahData, const Menu *daftarMenu, int jumlahMenu)
{
    if (jumlahData == 0)
    {
        cout << "[!] Belum ada data pesanan untuk diubah.\n";
        return;
    }

    cout << "\n--- UBAH DATA PESANAN ---\n";
    char idCari[20];
    bacaTeksNonKosong("Masukkan ID Pesanan yang ingin diubah: ", idCari, sizeof(idCari));

    Pesanan *p = cariPesananById(daftar, jumlahData, idCari);
    if (p == nullptr)
    {
        cout << "[!] Pesanan dengan ID '" << idCari << "' tidak ditemukan.\n";
        return;
    }

    cout << "\nData saat ini:\n";
    tampilkanDetailPesanan(p);

    cout << "Pilih bagian yang ingin diubah:\n";
    cout << "1. Ubah Jumlah Pesanan\n";
    cout << "2. Ubah Menu Pesanan\n";
    cout << "3. Ubah Nama Pelanggan\n";
    int opsi = bacaInteger("Pilihan (1-3): ");

    if (opsi == 1)
    {
        int jumlahBaru = inputJumlahPesanan();
        ubahJumlahPesanan(p, jumlahBaru);
        cout << "\n[OK] Jumlah pesanan berhasil diperbarui melalui pointer!\n";
        tampilkanDetailPesanan(p);
    }
    else if (opsi == 2)
    {
        int pilihanMenu = inputPilihanMenu(daftarMenu, jumlahMenu);
        const Menu *menuBaru = daftarMenu + (pilihanMenu - 1);
        p->kodeMenu = menuBaru->kode;
        strcpy(p->namaMenu, menuBaru->namaMenu);
        p->harga = menuBaru->harga;
        ubahJumlahPesanan(p, p->jumlah);
        cout << "\n[OK] Menu pesanan berhasil diperbarui!\n";
        tampilkanDetailPesanan(p);
    }
    else if (opsi == 3)
    {
        bacaTeksNonKosong("Masukkan Nama Pelanggan Baru: ", p->namaPelanggan, sizeof(p->namaPelanggan));
        cout << "\n[OK] Nama pelanggan berhasil diperbarui!\n";
        tampilkanDetailPesanan(p);
    }
    else
    {
        cout << "[!] Opsi tidak valid.\n";
    }
}

// ============================================================================
// MODUL MAHASISWA 3: PENYIMPANAN FILE, TRANSAKSI, STRUK & LAPORAN
// (ifstream, ofstream, fstream, Tampil Semua, Rekap Menu Terlaris & Pendapatan)
// ============================================================================

// Menampilkan Struk Pembayaran Akhir
void cetakStruk(const Pesanan *p)
{
    cout << "\n==============================================\n";
    cout << "              STRUK PEMBAYARAN                \n";
    cout << "==============================================\n";
    cout << "ID Pesanan              : " << p->idPesanan << "\n";
    cout << "Pelanggan               : " << p->namaPelanggan << "\n";
    cout << "Menu                    : " << p->namaMenu << "\n";
    cout << "Qty x Harga             : " << p->jumlah << " x Rp "
         << fixed << setprecision(2) << p->harga << "\n";
    cout << "----------------------------------------------\n";
    cout << "Subtotal Keseluruhan    : Rp " << setw(12) << fixed << setprecision(2) << p->bayar.subtotal << "\n";
    cout << "Diskon (10%)            : Rp " << setw(12) << fixed << setprecision(2) << p->bayar.diskon << "\n";
    cout << "Subtotal Setelah Diskon : Rp " << setw(12) << fixed << setprecision(2) << p->bayar.subtotalSetelahDiskon << "\n";
    cout << "Pajak (10%)             : Rp " << setw(12) << fixed << setprecision(2) << p->bayar.pajak << "\n";
    cout << "----------------------------------------------\n";
    cout << "TOTAL BAYAR             : Rp " << setw(12) << fixed << setprecision(2) << p->bayar.totalBayar << "\n";
    cout << "Uang Pembayaran         : Rp " << setw(12) << fixed << setprecision(2) << p->bayar.uangBayar << "\n";
    cout << "Kembalian               : Rp " << setw(12) << fixed << setprecision(2) << p->bayar.kembalian << "\n";
    cout << "==============================================\n";
    cout << "       Terima Kasih atas Kunjungan Anda!      \n";
    cout << "==============================================\n";
}

// Mencatat riwayat transaksi pembayaran menggunakan fstream (mode append)
void catatRiwayatTransaksi(const Pesanan *p)
{
    fstream fileLog(FILE_RIWAYAT, ios::out | ios::app);
    if (!fileLog.is_open())
    {
        cout << "[!] Gagal membuka file riwayat transaksi (" << FILE_RIWAYAT << ").\n";
        return;
    }

    fileLog << p->idPesanan << "|"
            << p->namaPelanggan << "|"
            << p->namaMenu << "|"
            << p->jumlah << "|"
            << fixed << setprecision(2) << p->bayar.totalBayar << "|"
            << p->bayar.uangBayar << "|"
            << p->bayar.kembalian << "\n";
    fileLog.close();
}

// Menu 6: Proses Transaksi Pembayaran (validasi do-while jika uang kurang)
void prosesTransaksiPembayaran(Pesanan *daftar, int jumlahData)
{
    if (jumlahData == 0)
    {
        cout << "[!] Belum ada data pesanan untuk diproses.\n";
        return;
    }

    cout << "\n--- PROSES TRANSAKSI PEMBAYARAN ---\n";
    char idCari[20];
    bacaTeksNonKosong("Masukkan ID Pesanan yang akan dibayar: ", idCari, sizeof(idCari));

    Pesanan *p = cariPesananById(daftar, jumlahData, idCari);
    if (p == nullptr)
    {
        cout << "[!] Pesanan dengan ID '" << idCari << "' tidak ditemukan.\n";
        return;
    }

    // Pastikan kalkulasi selalu mutakhir
    hitungKalkulasi(p);

    if (p->bayar.statusBayar == 1)
    {
        cout << "[i] Pesanan " << p->idPesanan << " sudah berstatus LUNAS.\n";
        cetakStruk(p);
        return;
    }

    tampilkanDetailPesanan(p);

    double nominalBayar;
    do
    {
        cout << "\nTotal Tagihan yang Harus Dibayar: Rp "
             << fixed << setprecision(2) << p->bayar.totalBayar << "\n";
        nominalBayar = bacaDouble("Masukkan Uang Pembayaran        : Rp ");

        if (nominalBayar < p->bayar.totalBayar)
        {
            cout << "[!] Uang kurang Rp " << fixed << setprecision(2)
                 << (p->bayar.totalBayar - nominalBayar)
                 << ". Silakan masukkan nominal yang cukup!\n";
        }
    } while (nominalBayar < p->bayar.totalBayar);

    p->bayar.uangBayar = nominalBayar;
    p->bayar.kembalian = nominalBayar - p->bayar.totalBayar;
    p->bayar.statusBayar = 1;

    cetakStruk(p);
    catatRiwayatTransaksi(p);
    cout << "[OK] Transaksi berhasil dicatat ke " << FILE_RIWAYAT << ".\n";
}

// Menu 2: Menampilkan seluruh data pesanan dan rincian pembayaran
void tampilkanSemuaPesanan(const Pesanan *daftar, int jumlahData)
{
    if (jumlahData == 0)
    {
        cout << "[!] Belum ada data pesanan tersimpan di memori.\n";
        return;
    }

    cout << "\n====================================================================================================================\n";
    cout << "                                      DAFTAR SELURUH PESANAN & RINCIAN PEMBAYARAN                                   \n";
    cout << "====================================================================================================================\n";
    cout << left
         << setw(8) << "ID"
         << setw(18) << "Pelanggan"
         << setw(21) << "Menu"
         << right
         << setw(5) << "Qty"
         << setw(11) << "Subtotal"
         << setw(10) << "Diskon"
         << setw(10) << "Pajak"
         << setw(12) << "Total"
         << "  " << left << setw(12) << "Status" << "\n";
    cout << "--------------------------------------------------------------------------------------------------------------------\n";

    for (int i = 0; i < jumlahData; i++)
    {
        const Pesanan *p = daftar + i;
        cout << left
             << setw(8) << p->idPesanan
             << setw(18) << p->namaPelanggan
             << setw(21) << p->namaMenu
             << right << fixed << setprecision(0)
             << setw(5) << p->jumlah
             << setw(11) << p->bayar.subtotal
             << setw(10) << p->bayar.diskon
             << setw(10) << p->bayar.pajak
             << setw(12) << p->bayar.totalBayar
             << "  " << left << setw(12)
             << (p->bayar.statusBayar == 1 ? "LUNAS" : "BELUM LUNAS") << "\n";
    }
    cout << "====================================================================================================================\n";
    cout << "Total Record: " << jumlahData << " pesanan.\n";
}

// Menu 7: Simpan Data Pesanan ke File menggunakan ofstream
bool simpanDataKeFile(const Pesanan *daftar, int jumlahData, const char *namaFile)
{
    ofstream fileOut(namaFile);
    if (!fileOut.is_open())
    {
        cout << "[!] Gagal membuka file '" << namaFile << "' untuk ditulis.\n";
        return false;
    }

    for (int i = 0; i < jumlahData; i++)
    {
        const Pesanan *p = daftar + i;
        fileOut << p->idPesanan << "|"
                << p->namaPelanggan << "|"
                << p->kodeMenu << "|"
                << p->namaMenu << "|"
                << p->jumlah << "|"
                << fixed << setprecision(2) << p->harga << "|"
                << p->bayar.subtotal << "|"
                << p->bayar.diskon << "|"
                << p->bayar.subtotalSetelahDiskon << "|"
                << p->bayar.pajak << "|"
                << p->bayar.totalBayar << "|"
                << p->bayar.uangBayar << "|"
                << p->bayar.kembalian << "|"
                << p->bayar.statusBayar << "\n";
    }

    fileOut.close();
    cout << "[OK] Berhasil menyimpan " << jumlahData << " record pesanan ke '" << namaFile << "'.\n";
    return true;
}

// Menu 8: Baca Data Pesanan dari File menggunakan ifstream
bool bacaDataDariFile(Pesanan *daftar, int *jumlahData, const char *namaFile)
{
    ifstream fileIn(namaFile);
    if (!fileIn.is_open())
    {
        cout << "[!] File '" << namaFile << "' tidak ditemukan atau gagal dibuka.\n";
        return false;
    }

    int count = 0;
    string baris;
    while (getline(fileIn, baris) && count < MAX_PESANAN)
    {
        if (baris.empty())
            continue;

        stringstream ss(baris);
        string token;
        string kolom[14];
        int idx = 0;
        while (getline(ss, token, '|') && idx < 14)
        {
            kolom[idx++] = token;
        }

        if (idx < 14)
            continue;

        Pesanan *p = daftar + count;
        strncpy(p->idPesanan, kolom[0].c_str(), sizeof(p->idPesanan) - 1);
        p->idPesanan[sizeof(p->idPesanan) - 1] = '\0';

        strncpy(p->namaPelanggan, kolom[1].c_str(), sizeof(p->namaPelanggan) - 1);
        p->namaPelanggan[sizeof(p->namaPelanggan) - 1] = '\0';

        p->kodeMenu = stoi(kolom[2]);

        strncpy(p->namaMenu, kolom[3].c_str(), sizeof(p->namaMenu) - 1);
        p->namaMenu[sizeof(p->namaMenu) - 1] = '\0';

        p->jumlah = stoi(kolom[4]);
        p->harga = stod(kolom[5]);
        p->bayar.subtotal = stod(kolom[6]);
        p->bayar.diskon = stod(kolom[7]);
        p->bayar.subtotalSetelahDiskon = stod(kolom[8]);
        p->bayar.pajak = stod(kolom[9]);
        p->bayar.totalBayar = stod(kolom[10]);
        p->bayar.uangBayar = stod(kolom[11]);
        p->bayar.kembalian = stod(kolom[12]);
        p->bayar.statusBayar = stoi(kolom[13]);

        count++;
    }

    fileIn.close();
    *jumlahData = count;
    cout << "[OK] Berhasil membaca " << count << " record pesanan dari '" << namaFile << "'.\n";
    return true;
}

// Menu 9: Laporan Rekap Menu Terlaris & Total Pendapatan (juga membaca jumlah log via fstream)
void tampilkanLaporan(const Pesanan *daftar, int jumlahData, const Menu *daftarMenu, int jumlahMenu)
{
    if (jumlahData == 0)
    {
        cout << "[!] Belum ada data pesanan untuk dibuat laporan.\n";
        return;
    }

    int totalPorsiPerMenu[JUMLAH_MENU] = {0};
    double totalOmzetPerMenu[JUMLAH_MENU] = {0.0};

    double totalPendapatanSemua = 0.0;
    double totalPendapatanLunas = 0.0;
    double totalDiskonDiberikan = 0.0;
    double totalPajakTerkumpul = 0.0;
    int jumlahLunas = 0;
    int jumlahBelumLunas = 0;

    for (int i = 0; i < jumlahData; i++)
    {
        const Pesanan *p = daftar + i;
        totalPendapatanSemua += p->bayar.totalBayar;
        totalDiskonDiberikan += p->bayar.diskon;
        totalPajakTerkumpul += p->bayar.pajak;

        if (p->bayar.statusBayar == 1)
        {
            totalPendapatanLunas += p->bayar.totalBayar;
            jumlahLunas++;
        }
        else
        {
            jumlahBelumLunas++;
        }

        if (p->kodeMenu >= 1 && p->kodeMenu <= jumlahMenu)
        {
            totalPorsiPerMenu[p->kodeMenu - 1] += p->jumlah;
            totalOmzetPerMenu[p->kodeMenu - 1] += p->bayar.totalBayar;
        }
    }

    // Cari menu terlaris berdasarkan total porsi terjual
    int idxTerlaris = 0;
    for (int i = 1; i < jumlahMenu; i++)
    {
        if (totalPorsiPerMenu[i] > totalPorsiPerMenu[idxTerlaris])
        {
            idxTerlaris = i;
        }
    }

    // Hitung jumlah baris log transaksi menggunakan fstream (mode baca)
    int jumlahLogTransaksi = 0;
    fstream fileLog(FILE_RIWAYAT, ios::in);
    if (fileLog.is_open())
    {
        string baris;
        while (getline(fileLog, baris))
        {
            if (!baris.empty())
                jumlahLogTransaksi++;
        }
        fileLog.close();
    }

    cout << "\n==============================================================\n";
    cout << "          LAPORAN REKAPITULASI PESANAN & PENDAPATAN           \n";
    cout << "==============================================================\n";
    cout << left << setw(26) << "Nama Menu"
         << right << setw(14) << "Total Porsi"
         << setw(20) << "Total Nilai (Rp)" << "\n";
    cout << "--------------------------------------------------------------\n";
    for (int i = 0; i < jumlahMenu; i++)
    {
        const Menu *m = daftarMenu + i;
        cout << left << setw(26) << m->namaMenu
             << right << setw(14) << totalPorsiPerMenu[i]
             << setw(20) << fixed << setprecision(2) << totalOmzetPerMenu[i] << "\n";
    }
    cout << "--------------------------------------------------------------\n";
    cout << "Menu Terlaris            : " << (daftarMenu + idxTerlaris)->namaMenu
         << " (" << totalPorsiPerMenu[idxTerlaris] << " porsi/gelas)\n";
    cout << "Total Pesanan            : " << jumlahData << " record ("
         << jumlahLunas << " Lunas, " << jumlahBelumLunas << " Belum Lunas)\n";
    cout << "Total Diskon Diberikan   : Rp " << fixed << setprecision(2) << totalDiskonDiberikan << "\n";
    cout << "Total Pajak (10%)        : Rp " << fixed << setprecision(2) << totalPajakTerkumpul << "\n";
    cout << "Total Pendapatan (Lunas) : Rp " << fixed << setprecision(2) << totalPendapatanLunas << "\n";
    cout << "Total Nilai Semua Pesanan: Rp " << fixed << setprecision(2) << totalPendapatanSemua << "\n";
    cout << "Catatan Log Transaksi    : " << jumlahLogTransaksi << " transaksi tersimpan di " << FILE_RIWAYAT << "\n";
    cout << "==============================================================\n";
}

// ============================================================================
// FUNGSI UTAMA INTEGRASI (MENU 0 - 9)
// ============================================================================

void tampilkanMenuUtama()
{
    cout << "\n==============================================\n";
    cout << "   SISTEM PEMESANAN MAKANAN (KELOMPOK 2)      \n";
    cout << "==============================================\n";
    cout << "1. Tambah Data Pesanan\n";
    cout << "2. Tampilkan Semua Data Pesanan\n";
    cout << "3. Cari Data Pesanan (ID / Nama)\n";
    cout << "4. Ubah Data Pesanan\n";
    cout << "5. Hapus Data Pesanan\n";
    cout << "6. Proses Transaksi Pembayaran\n";
    cout << "7. Simpan Data ke File\n";
    cout << "8. Baca Data dari File\n";
    cout << "9. Laporan (Menu Terlaris & Pendapatan)\n";
    cout << "0. Keluar\n";
    cout << "==============================================\n";
}

int main()
{
    Menu daftarMenu[JUMLAH_MENU];
    Pesanan daftarPesanan[MAX_PESANAN];
    int jumlahData = 0;

    // Pointer ke array struct
    Menu *ptrMenu = daftarMenu;
    Pesanan *ptrPesanan = daftarPesanan;

    inisialisasiMenu(ptrMenu);

    cout << "=== SELAMAT DATANG DI SISTEM PEMESANAN MAKANAN (KELOMPOK 2) ===\n";

    // Muat data awal otomatis jika file data_pesanan.txt sudah tersedia
    ifstream cekFile(FILE_DATA);
    if (cekFile.is_open())
    {
        cekFile.close();
        bacaDataDariFile(ptrPesanan, &jumlahData, FILE_DATA);
    }
    else
    {
        cout << "[i] File '" << FILE_DATA << "' belum ditemukan. Mulai dengan data kosong.\n";
    }

    int pilihan;
    do
    {
        tampilkanMenuUtama();
        pilihan = bacaInteger("Pilih menu (0-9): ");

        switch (pilihan)
        {
        case 1:
            tambahDataPesanan(ptrPesanan, &jumlahData, ptrMenu, JUMLAH_MENU);
            break;
        case 2:
            tampilkanSemuaPesanan(ptrPesanan, jumlahData);
            break;
        case 3:
            cariDataPesanan(ptrPesanan, jumlahData);
            break;
        case 4:
            ubahDataPesanan(ptrPesanan, jumlahData, ptrMenu, JUMLAH_MENU);
            break;
        case 5:
            hapusDataPesanan(ptrPesanan, &jumlahData);
            break;
        case 6:
            prosesTransaksiPembayaran(ptrPesanan, jumlahData);
            break;
        case 7:
            simpanDataKeFile(ptrPesanan, jumlahData, FILE_DATA);
            break;
        case 8:
            bacaDataDariFile(ptrPesanan, &jumlahData, FILE_DATA);
            break;
        case 9:
            tampilkanLaporan(ptrPesanan, jumlahData, ptrMenu, JUMLAH_MENU);
            break;
        case 0:
            cout << "\nTerima kasih telah menggunakan Sistem Pemesanan Makanan Kelompok 2!\n";
            break;
        default:
            cout << "[!] Pilihan menu tidak valid. Masukkan angka 0 sampai 9.\n";
            break;
        }
    } while (pilihan != 0);

    return 0;
}
