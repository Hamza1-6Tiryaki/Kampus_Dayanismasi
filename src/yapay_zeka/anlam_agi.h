#ifndef KAMPUS_ANLAM_AGI_H
#define KAMPUS_ANLAM_AGI_H
// Anlam Agi: serbest cumleden kategori, aciliyet ve bina. 2048-32-21, tam sayi cikarim KDA-S'de (AG alani 1).
#include <cstdint>
#include <string>
#include <vector>
#include "../kda_s/sistolik.h"

namespace kampus::yz {

constexpr int ANLAM_GIRIS = 2048;                 // karma sepetleri
constexpr int ANLAM_GIZLI = 32;
constexpr int ANLAM_KATEGORI = 7;                // 0-5 kategori, 6: yardim istegi degil
constexpr int ANLAM_ACILIYET = 4;                // acelesi yok, normal, acil, cok acil
constexpr int ANLAM_BINA = 10;                   // 0-8 bina, 9: belirtilmemis
constexpr int ANLAM_CIKTI = ANLAM_KATEGORI + ANLAM_ACILIYET + ANLAM_BINA;
constexpr int ANLAM_BAS[4] = {0, ANLAM_KATEGORI, ANLAM_KATEGORI + ANLAM_ACILIYET, ANLAM_CIKTI};

struct AnlamModeli {
    std::int8_t  w1[ANLAM_GIRIS][ANLAM_GIZLI] = {};
    std::int32_t q1[ANLAM_GIZLI] = {};
    std::int8_t  w2[ANLAM_GIZLI][ANLAM_CIKTI] = {};
    std::int32_t q2[ANLAM_CIKTI] = {};
    std::int32_t carpan = 0, kaydirma = 0;       // gizli katman olcegi
    float zOlcek = 0.0f;                         // int32 cikti -> gercek deger (yalnizca guven yuzdesi icin)
};

struct Anlam {
    int kategori = ANLAM_KATEGORI - 1, aciliyet = 1, bina = ANLAM_BINA - 1;
    int guven[3] = {};                           // yuzde: kategori, aciliyet, bina
    kda_s::Olcum olcum;
};

// Kucuk harf, Turkce harfler ASCII, harf ve rakam disi bosluk.
std::string MetinSade(const std::string& utf8);
// Harf uclulerinin, kelimelerin ve kelime ciftlerinin karma sepetleri. Doner: farkli sepet sayisi.
int MetinOznitelik(const std::string& utf8, std::int8_t (&x)[ANLAM_GIRIS]);

void AnlamPuanla(const AnlamModeli& m, const std::int8_t* x, std::int32_t (&z)[ANLAM_CIKTI], kda_s::SistolikDizi& dizi, kda_s::Olcum* olcum = nullptr);
void AnlamPuanla_ASM(const AnlamModeli& m, const std::int8_t* x, std::int32_t (&z)[ANLAM_CIKTI]);   // dogrulama
// Anahtar kelime kurallari: tahmin ve kelime bulunup bulunmadigi (kategori, aciliyet, bina).
struct AnlamKural { int tahmin[3] = {ANLAM_KATEGORI - 1, 1, ANLAM_BINA - 1}; bool bulundu[3] = {}; };
AnlamKural AnlamKuralBul(const std::string& utf8);
// Agin ciktisina kural oyu eklenir (kuralli = false: yalniz ag, olcum icin). Bos veya cok kisa metinde false.
bool AnlamCikar(const AnlamModeli& m, const std::string& utf8, Anlam& sonuc, kda_s::SistolikDizi& dizi, bool kuralli = true);

int AciliyetPuani(int sinif);                    // 3, 7, 11, 14 (1-15 olceginde)
const AnlamModeli& AnlamBaslangicModeli();       // olcum_anlam tarafindan uretilir

} // namespace kampus::yz
#endif
