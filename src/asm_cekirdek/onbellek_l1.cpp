#include "onbellek_l1.h"

namespace kampus::asm_cekirdek {

L1OnBellek::L1OnBellek() : satirlar_{}, hitSayisi_(0u), missSayisi_(0u) {
    Temizle();
}

void L1OnBellek::Temizle() {
    for (std::uint32_t i = 0u; i < L1_SATIR_SAYISI; ++i) {
        satirlar_[i].gecerli = false;
        satirlar_[i].etiket  = 0u;
        satirlar_[i].veri    = 0u;
    }
    hitSayisi_  = 0u;
    missSayisi_ = 0u;
}

std::uint32_t L1OnBellek::IndeksHesapla_ASM(std::uint32_t id) {
    std::uint32_t indeks = 0u;
    __asm {
        mov eax, id
        and eax, 0Fh
        mov indeks, eax
    }
    return indeks;
}

std::uint32_t L1OnBellek::EtiketHesapla_ASM(std::uint32_t id) {
    std::uint32_t etiket = 0u;
    __asm {
        mov eax, id
        shr eax, 4
        mov etiket, eax
    }
    return etiket;
}

bool L1OnBellek::Oku(std::uint32_t id, std::uint32_t& ciktiVeri) {
    const std::uint32_t indeks = IndeksHesapla_ASM(id);
    const std::uint32_t etiket = EtiketHesapla_ASM(id);

    L1Satir& satir = satirlar_[indeks];
    std::uint32_t* pHit  = &hitSayisi_;
    std::uint32_t* pMiss = &missSayisi_;

    if (satir.gecerli && satir.etiket == etiket) {
        ciktiVeri = satir.veri;
        __asm {
            mov eax, pHit
            inc dword ptr [eax]
        }
        return true;
    }

    __asm {
        mov eax, pMiss
        inc dword ptr [eax]
    }
    return false;
}

void L1OnBellek::Yaz(std::uint32_t id, std::uint32_t veri) {
    const std::uint32_t indeks = IndeksHesapla_ASM(id);
    const std::uint32_t etiket = EtiketHesapla_ASM(id);

    L1Satir& satir = satirlar_[indeks];
    satir.gecerli = true;
    satir.etiket  = etiket;
    satir.veri    = veri;
}

bool L1OnBellek::GecersizKil(std::uint32_t id) {
    const std::uint32_t indeks = IndeksHesapla_ASM(id);
    const std::uint32_t etiket = EtiketHesapla_ASM(id);

    L1Satir& satir = satirlar_[indeks];
    if (satir.gecerli && satir.etiket == etiket) {
        satir.gecerli = false;
        satir.etiket  = 0u;
        satir.veri    = 0u;
        return true;
    }
    return false;
}

double L1OnBellek::HitOrani() const {
    const std::uint32_t toplam = hitSayisi_ + missSayisi_;
    if (toplam == 0u) {
        return 0.0;
    }
    return static_cast<double>(hitSayisi_) / static_cast<double>(toplam);
}

} // namespace kampus::asm_cekirdek
