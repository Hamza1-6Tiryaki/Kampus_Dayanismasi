#ifndef KAMPUS_ASM_ONBELLEK_L1_H
#define KAMPUS_ASM_ONBELLEK_L1_H

#include <cstdint>
#include "../ortak/turler.h"

namespace kampus::asm_cekirdek {

struct L1Satir {
    bool gecerli;
    std::uint32_t etiket;
    std::uint32_t veri;
};

// 16 satirli Dogrudan Eslemeli (Direct-Mapped) L1 On Bellek
// indeks = id & 0x0F, etiket = id >> 4
class L1OnBellek {
public:
    L1OnBellek();

    void Temizle();

    // Hit durumunda true doner ve ciktiVeri doldurulur; Miss durumunda false doner.
    // Hit/Miss sayaclari satir ici x86 __asm (INC) ile guncellenir.
    bool Oku(std::uint32_t id, std::uint32_t& ciktiVeri);

    // Satiri yazma (write-allocate / dogrudan yerlestirme).
    void Yaz(std::uint32_t id, std::uint32_t veri);

    // Belirli bir ID'nin satirini gecersiz kilar (invalidate).
    bool GecersizKil(std::uint32_t id);

    std::uint32_t HitSayisi() const { return hitSayisi_; }
    std::uint32_t MissSayisi() const { return missSayisi_; }
    double HitOrani() const;

    const L1Satir& SatirAl(std::uint32_t indeks) const { return satirlar_[indeks & L1_INDEKS_MASKESI]; }

    static std::uint32_t IndeksHesapla_ASM(std::uint32_t id);
    static std::uint32_t EtiketHesapla_ASM(std::uint32_t id);

private:
    L1Satir satirlar_[L1_SATIR_SAYISI];
    std::uint32_t hitSayisi_;
    std::uint32_t missSayisi_;
};

} // namespace kampus::asm_cekirdek

#endif // KAMPUS_ASM_ONBELLEK_L1_H
