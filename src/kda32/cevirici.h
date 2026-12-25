#ifndef KAMPUS_KDA32_CEVIRICI_H
#define KAMPUS_KDA32_CEVIRICI_H

#include <cstdint>
#include <string>
#include <vector>

#include "isa.h"
#include "../veri_yapilari/hash_tablosu.h"

namespace kda32 {

enum class DugumTipi : std::uint8_t {
    Sayi = 0,
    Degisken,
    Toplama,
    Cikarma,
    CagriPaketle,
    CagriCoz,
    CagriEsles,
    CagriOncelik
};

struct IfadeDugum {
    DugumTipi tip = DugumTipi::Sayi;
    std::int32_t sayiDegeri = 0;
    std::string ad;
    std::vector<IfadeDugum*> cocuklar;
};

// Postorder AST bellek temizleyici
void AgaciSil(IfadeDugum* kok);

struct DerlemeSonucu {
    bool basarili = false;
    std::vector<std::uint32_t> program;
    kampus::veri::HashTablosu<std::string, int> degiskenTablosu;
    std::string hataMesaji;
    int hataSatiri = 0;
};

// Kampus Komut Dili (.kkd) -> KDA-32 makine kodu ceviricisi.
// ozelKomutYok == true ise PAKETLE ve ESLES temel RISC komutlarina acilir.
DerlemeSonucu KkdDerle(const std::string& kaynakKod, bool ozelKomutYok = false);

// Makine kodunu okunabilir assembly listesine donusturur.
std::string ProgramListele(const std::vector<std::uint32_t>& prog);

// Hazir ornek .kkd programi (calistirildiginda s1=118, u1=1, k1=12 uretir).
std::string OrnekKkdMetni();

// 6 is komutluk referans boru hatti test zinciri (.kkd metni ve makine kodu).
std::string AltiKomutZincirKkdMetni();
std::vector<std::uint32_t> AltiKomutZincirProgrami();

} // namespace kda32

#endif // KAMPUS_KDA32_CEVIRICI_H
