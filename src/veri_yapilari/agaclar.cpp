#include "agaclar.h"

#include <utility>

namespace kampus::veri {

HiyerarsikAgac::Dugum::Dugum(int dugumId, const std::string& dugumAd,
                             int dugumSeviye)
    : id(dugumId), ad(dugumAd), seviye(dugumSeviye), ilkCocuk(nullptr),
      sonrakiKardes(nullptr) {
}

HiyerarsikAgac::HiyerarsikAgac() noexcept : kok_(nullptr) {
}

HiyerarsikAgac::~HiyerarsikAgac() {
    temizle();
}

HiyerarsikAgac::HiyerarsikAgac(const HiyerarsikAgac& diger)
    : kok_(kopyala(diger.kok_)) {
}

HiyerarsikAgac& HiyerarsikAgac::operator=(const HiyerarsikAgac& diger) {
    if (this != &diger) {
        Dugum* yeniKok = kopyala(diger.kok_);
        temizle();
        kok_ = yeniKok;
    }
    return *this;
}

HiyerarsikAgac::HiyerarsikAgac(HiyerarsikAgac&& diger) noexcept
    : kok_(diger.kok_) {
    diger.kok_ = nullptr;
}

HiyerarsikAgac& HiyerarsikAgac::operator=(HiyerarsikAgac&& diger) noexcept {
    if (this != &diger) {
        temizle();
        kok_ = diger.kok_;
        diger.kok_ = nullptr;
    }
    return *this;
}

HiyerarsikAgac::Dugum* HiyerarsikAgac::kopyala(const Dugum* kaynak) {
    if (kaynak == nullptr) {
        return nullptr;
    }

    Dugum* yeniDugum = new Dugum(kaynak->id, kaynak->ad, kaynak->seviye);
    try {
        yeniDugum->ilkCocuk = kopyala(kaynak->ilkCocuk);
        yeniDugum->sonrakiKardes = kopyala(kaynak->sonrakiKardes);
    } catch (...) {
        silDugumler(yeniDugum);
        throw;
    }
    return yeniDugum;
}

HiyerarsikAgac::Dugum* HiyerarsikAgac::bulDugum(Dugum* dugum, int id) {
    while (dugum != nullptr) {
        if (dugum->id == id) {
            return dugum;
        }
        Dugum* sonuc = bulDugum(dugum->ilkCocuk, id);
        if (sonuc != nullptr) {
            return sonuc;
        }
        dugum = dugum->sonrakiKardes;
    }
    return nullptr;
}

const HiyerarsikAgac::Dugum* HiyerarsikAgac::bulDugum(const Dugum* dugum,
                                                       int id) {
    while (dugum != nullptr) {
        if (dugum->id == id) {
            return dugum;
        }
        const Dugum* sonuc = bulDugum(dugum->ilkCocuk, id);
        if (sonuc != nullptr) {
            return sonuc;
        }
        dugum = dugum->sonrakiKardes;
    }
    return nullptr;
}

void HiyerarsikAgac::silDugumler(Dugum* dugum) {
    while (dugum != nullptr) {
        Dugum* sonraki = dugum->sonrakiKardes;
        silDugumler(dugum->ilkCocuk);
        delete dugum;
        dugum = sonraki;
    }
}

void HiyerarsikAgac::sayVeListele(const Dugum* dugum, int seviye, int* cikis,
                                  std::size_t maks, std::size_t& sayac) {
    while (dugum != nullptr) {
        if (dugum->seviye == seviye && sayac < maks && cikis != nullptr) {
            cikis[sayac] = dugum->id;
            ++sayac;
        }
        sayVeListele(dugum->ilkCocuk, seviye, cikis, maks, sayac);
        dugum = dugum->sonrakiKardes;
    }
}

int HiyerarsikAgac::yukseklikHesapla(const Dugum* dugum) {
    if (dugum == nullptr) {
        return 0;
    }

    int enBuyuk = 0;
    const Dugum* cocuk = dugum->ilkCocuk;
    while (cocuk != nullptr) {
        const int cocukYuksekligi = yukseklikHesapla(cocuk);
        if (cocukYuksekligi > enBuyuk) {
            enBuyuk = cocukYuksekligi;
        }
        cocuk = cocuk->sonrakiKardes;
    }
    return enBuyuk + 1;
}

std::size_t HiyerarsikAgac::dugumSayisiHesapla(const Dugum* dugum) {
    std::size_t sayac = 0;
    while (dugum != nullptr) {
        ++sayac;
        sayac += dugumSayisiHesapla(dugum->ilkCocuk);
        dugum = dugum->sonrakiKardes;
    }
    return sayac;
}

void HiyerarsikAgac::kokAyarla(int id, const std::string& ad) {
    Dugum* yeniKok = new Dugum(id, ad, 0);
    temizle();
    kok_ = yeniKok;
}

bool HiyerarsikAgac::ekle(int ebeveynId, int id, const std::string& ad) {
    Dugum* ebeveyn = bulDugum(kok_, ebeveynId);
    if (ebeveyn == nullptr || ebeveyn->seviye >= 3 ||
        bulDugum(kok_, id) != nullptr) {
        return false;
    }

    Dugum* yeniDugum = new Dugum(id, ad, ebeveyn->seviye + 1);
    if (ebeveyn->ilkCocuk == nullptr) {
        ebeveyn->ilkCocuk = yeniDugum;
    } else {
        Dugum* sonCocuk = ebeveyn->ilkCocuk;
        while (sonCocuk->sonrakiKardes != nullptr) {
            sonCocuk = sonCocuk->sonrakiKardes;
        }
        sonCocuk->sonrakiKardes = yeniDugum;
    }
    return true;
}

int* HiyerarsikAgac::bul(int id) {
    Dugum* dugum = bulDugum(kok_, id);
    return dugum == nullptr ? nullptr : &dugum->id;
}

const int* HiyerarsikAgac::bul(int id) const {
    const Dugum* dugum = bulDugum(kok_, id);
    return dugum == nullptr ? nullptr : &dugum->id;
}

int HiyerarsikAgac::yukseklik() const {
    return yukseklikHesapla(kok_);
}

std::size_t HiyerarsikAgac::dugumSayisi() const {
    return dugumSayisiHesapla(kok_);
}

void HiyerarsikAgac::temizle() noexcept {
    silDugumler(kok_);
    kok_ = nullptr;
}

std::size_t HiyerarsikAgac::seviyeListele(int seviye, int* cikis,
                                          std::size_t maks) const {
    if (seviye < 0 || seviye > 3 || cikis == nullptr || maks == 0) {
        return 0;
    }
    std::size_t sayac = 0;
    sayVeListele(kok_, seviye, cikis, maks, sayac);
    return sayac;
}

BSTAgaci::Dugum::Dugum(int dugumAnahtar, std::uint32_t dugumVeri)
    : anahtar(dugumAnahtar), veri(dugumVeri), sol(nullptr), sag(nullptr) {
}

BSTAgaci::BSTAgaci() noexcept : kok_(nullptr) {
}

BSTAgaci::~BSTAgaci() {
    temizle();
}

BSTAgaci::BSTAgaci(const BSTAgaci& diger) : kok_(kopyala(diger.kok_)) {
}

BSTAgaci& BSTAgaci::operator=(const BSTAgaci& diger) {
    if (this != &diger) {
        Dugum* yeniKok = kopyala(diger.kok_);
        temizle();
        kok_ = yeniKok;
    }
    return *this;
}

BSTAgaci::BSTAgaci(BSTAgaci&& diger) noexcept : kok_(diger.kok_) {
    diger.kok_ = nullptr;
}

BSTAgaci& BSTAgaci::operator=(BSTAgaci&& diger) noexcept {
    if (this != &diger) {
        temizle();
        kok_ = diger.kok_;
        diger.kok_ = nullptr;
    }
    return *this;
}

BSTAgaci::Dugum* BSTAgaci::kopyala(const Dugum* kaynak) {
    if (kaynak == nullptr) {
        return nullptr;
    }

    Dugum* yeniDugum = new Dugum(kaynak->anahtar, kaynak->veri);
    try {
        yeniDugum->sol = kopyala(kaynak->sol);
        yeniDugum->sag = kopyala(kaynak->sag);
    } catch (...) {
        silDugumler(yeniDugum);
        throw;
    }
    return yeniDugum;
}

void BSTAgaci::silDugumler(Dugum* dugum) {
    if (dugum != nullptr) {
        silDugumler(dugum->sol);
        silDugumler(dugum->sag);
        delete dugum;
    }
}

BSTAgaci::Dugum* BSTAgaci::bulDugum(Dugum* dugum, int anahtar) {
    while (dugum != nullptr) {
        if (anahtar == dugum->anahtar) {
            return dugum;
        }
        dugum = anahtar < dugum->anahtar ? dugum->sol : dugum->sag;
    }
    return nullptr;
}

const BSTAgaci::Dugum* BSTAgaci::bulDugum(const Dugum* dugum, int anahtar) {
    while (dugum != nullptr) {
        if (anahtar == dugum->anahtar) {
            return dugum;
        }
        dugum = anahtar < dugum->anahtar ? dugum->sol : dugum->sag;
    }
    return nullptr;
}

int BSTAgaci::yukseklikHesapla(const Dugum* dugum) {
    if (dugum == nullptr) {
        return 0;
    }
    const int solYukseklik = yukseklikHesapla(dugum->sol);
    const int sagYukseklik = yukseklikHesapla(dugum->sag);
    return (solYukseklik > sagYukseklik ? solYukseklik : sagYukseklik) + 1;
}

std::size_t BSTAgaci::dugumSayisiHesapla(const Dugum* dugum) {
    if (dugum == nullptr) {
        return 0;
    }
    return 1 + dugumSayisiHesapla(dugum->sol) +
           dugumSayisiHesapla(dugum->sag);
}

void BSTAgaci::preorderYaz(const Dugum* dugum, int* cikis, std::size_t maks,
                           std::size_t& sayac) {
    if (dugum == nullptr) {
        return;
    }
    if (cikis != nullptr && sayac < maks) {
        cikis[sayac++] = dugum->anahtar;
    }
    preorderYaz(dugum->sol, cikis, maks, sayac);
    preorderYaz(dugum->sag, cikis, maks, sayac);
}

void BSTAgaci::inorderYaz(const Dugum* dugum, int* cikis, std::size_t maks,
                          std::size_t& sayac) {
    if (dugum == nullptr) {
        return;
    }
    inorderYaz(dugum->sol, cikis, maks, sayac);
    if (cikis != nullptr && sayac < maks) {
        cikis[sayac++] = dugum->anahtar;
    }
    inorderYaz(dugum->sag, cikis, maks, sayac);
}

void BSTAgaci::postorderYaz(const Dugum* dugum, int* cikis, std::size_t maks,
                            std::size_t& sayac) {
    if (dugum == nullptr) {
        return;
    }
    postorderYaz(dugum->sol, cikis, maks, sayac);
    postorderYaz(dugum->sag, cikis, maks, sayac);
    if (cikis != nullptr && sayac < maks) {
        cikis[sayac++] = dugum->anahtar;
    }
}

bool BSTAgaci::silDugum(Dugum*& dugum, int anahtar) {
    if (dugum == nullptr) {
        return false;
    }
    if (anahtar < dugum->anahtar) {
        return silDugum(dugum->sol, anahtar);
    }
    if (anahtar > dugum->anahtar) {
        return silDugum(dugum->sag, anahtar);
    }

    if (dugum->sol == nullptr || dugum->sag == nullptr) {
        Dugum* silinecek = dugum;
        dugum = dugum->sol != nullptr ? dugum->sol : dugum->sag;
        delete silinecek;
        return true;
    }

    Dugum** successorLink = &dugum->sag;
    while ((*successorLink)->sol != nullptr) {
        successorLink = &(*successorLink)->sol;
    }
    Dugum* successor = *successorLink;
    dugum->anahtar = successor->anahtar;
    dugum->veri = successor->veri;
    *successorLink = successor->sag;
    delete successor;
    return true;
}

bool BSTAgaci::ekle(int anahtar, std::uint32_t veri) {
    Dugum** baglanti = &kok_;
    while (*baglanti != nullptr) {
        if (anahtar == (*baglanti)->anahtar) {
            return false;
        }
        baglanti = anahtar < (*baglanti)->anahtar ? &(*baglanti)->sol
                                                  : &(*baglanti)->sag;
    }
    *baglanti = new Dugum(anahtar, veri);
    return true;
}

std::uint32_t* BSTAgaci::bul(int anahtar) {
    Dugum* dugum = bulDugum(kok_, anahtar);
    return dugum == nullptr ? nullptr : &dugum->veri;
}

const std::uint32_t* BSTAgaci::bul(int anahtar) const {
    const Dugum* dugum = bulDugum(kok_, anahtar);
    return dugum == nullptr ? nullptr : &dugum->veri;
}

bool BSTAgaci::varMi(int anahtar) const {
    return bulDugum(kok_, anahtar) != nullptr;
}

bool BSTAgaci::sil(int anahtar) {
    return silDugum(kok_, anahtar);
}

int BSTAgaci::yukseklik() const {
    return yukseklikHesapla(kok_);
}

std::size_t BSTAgaci::dugumSayisi() const {
    return dugumSayisiHesapla(kok_);
}

void BSTAgaci::temizle() noexcept {
    silDugumler(kok_);
    kok_ = nullptr;
}

std::size_t BSTAgaci::preorder(int* cikis, std::size_t maks) const {
    std::size_t sayac = 0;
    preorderYaz(kok_, cikis, maks, sayac);
    return sayac;
}

std::size_t BSTAgaci::inorder(int* cikis, std::size_t maks) const {
    std::size_t sayac = 0;
    inorderYaz(kok_, cikis, maks, sayac);
    return sayac;
}

std::size_t BSTAgaci::postorder(int* cikis, std::size_t maks) const {
    std::size_t sayac = 0;
    postorderYaz(kok_, cikis, maks, sayac);
    return sayac;
}

AVLAgaci::Dugum::Dugum(int dugumAnahtar, std::uint32_t dugumVeri)
    : anahtar(dugumAnahtar), veri(dugumVeri), yukseklik(1), sol(nullptr),
      sag(nullptr) {
}

AVLAgaci::AVLAgaci() noexcept : kok_(nullptr) {
}

AVLAgaci::~AVLAgaci() {
    temizle();
}

AVLAgaci::AVLAgaci(const AVLAgaci& diger) : kok_(kopyala(diger.kok_)) {
}

AVLAgaci& AVLAgaci::operator=(const AVLAgaci& diger) {
    if (this != &diger) {
        Dugum* yeniKok = kopyala(diger.kok_);
        temizle();
        kok_ = yeniKok;
    }
    return *this;
}

AVLAgaci::AVLAgaci(AVLAgaci&& diger) noexcept : kok_(diger.kok_) {
    diger.kok_ = nullptr;
}

AVLAgaci& AVLAgaci::operator=(AVLAgaci&& diger) noexcept {
    if (this != &diger) {
        temizle();
        kok_ = diger.kok_;
        diger.kok_ = nullptr;
    }
    return *this;
}

AVLAgaci::Dugum* AVLAgaci::kopyala(const Dugum* kaynak) {
    if (kaynak == nullptr) {
        return nullptr;
    }

    Dugum* yeniDugum = new Dugum(kaynak->anahtar, kaynak->veri);
    yeniDugum->yukseklik = kaynak->yukseklik;
    try {
        yeniDugum->sol = kopyala(kaynak->sol);
        yeniDugum->sag = kopyala(kaynak->sag);
    } catch (...) {
        silDugumler(yeniDugum);
        throw;
    }
    return yeniDugum;
}

void AVLAgaci::silDugumler(Dugum* dugum) {
    if (dugum != nullptr) {
        silDugumler(dugum->sol);
        silDugumler(dugum->sag);
        delete dugum;
    }
}

AVLAgaci::Dugum* AVLAgaci::bulDugum(Dugum* dugum, int anahtar) {
    while (dugum != nullptr) {
        if (anahtar == dugum->anahtar) {
            return dugum;
        }
        dugum = anahtar < dugum->anahtar ? dugum->sol : dugum->sag;
    }
    return nullptr;
}

const AVLAgaci::Dugum* AVLAgaci::bulDugum(const Dugum* dugum, int anahtar) {
    while (dugum != nullptr) {
        if (anahtar == dugum->anahtar) {
            return dugum;
        }
        dugum = anahtar < dugum->anahtar ? dugum->sol : dugum->sag;
    }
    return nullptr;
}

int AVLAgaci::dugumYuksekligi(const Dugum* dugum) {
    return dugum == nullptr ? 0 : dugum->yukseklik;
}

int AVLAgaci::dengeFaktoru(const Dugum* dugum) {
    return dugum == nullptr ? 0
                            : dugumYuksekligi(dugum->sol) -
                                  dugumYuksekligi(dugum->sag);
}

void AVLAgaci::yukseklikGuncelle(Dugum* dugum) {
    const int solYukseklik = dugumYuksekligi(dugum->sol);
    const int sagYukseklik = dugumYuksekligi(dugum->sag);
    dugum->yukseklik =
        (solYukseklik > sagYukseklik ? solYukseklik : sagYukseklik) + 1;
}

AVLAgaci::Dugum* AVLAgaci::sagaDondur(Dugum* dugum) {
    Dugum* yeniKok = dugum->sol;
    Dugum* aktarilacak = yeniKok->sag;
    yeniKok->sag = dugum;
    dugum->sol = aktarilacak;
    yukseklikGuncelle(dugum);
    yukseklikGuncelle(yeniKok);
    return yeniKok;
}

AVLAgaci::Dugum* AVLAgaci::solaDondur(Dugum* dugum) {
    Dugum* yeniKok = dugum->sag;
    Dugum* aktarilacak = yeniKok->sol;
    yeniKok->sol = dugum;
    dugum->sag = aktarilacak;
    yukseklikGuncelle(dugum);
    yukseklikGuncelle(yeniKok);
    return yeniKok;
}

AVLAgaci::Dugum* AVLAgaci::dengele(Dugum* dugum) {
    if (dugum == nullptr) {
        return nullptr;
    }
    yukseklikGuncelle(dugum);
    const int denge = dengeFaktoru(dugum);

    if (denge > 1) {
        if (dengeFaktoru(dugum->sol) < 0) {
            dugum->sol = solaDondur(dugum->sol);
        }
        return sagaDondur(dugum);
    }
    if (denge < -1) {
        if (dengeFaktoru(dugum->sag) > 0) {
            dugum->sag = sagaDondur(dugum->sag);
        }
        return solaDondur(dugum);
    }
    return dugum;
}

AVLAgaci::Dugum* AVLAgaci::ekleDugum(Dugum* dugum, int anahtar,
                                      std::uint32_t veri, bool& eklendi) {
    if (dugum == nullptr) {
        eklendi = true;
        return new Dugum(anahtar, veri);
    }
    if (anahtar < dugum->anahtar) {
        dugum->sol = ekleDugum(dugum->sol, anahtar, veri, eklendi);
    } else if (anahtar > dugum->anahtar) {
        dugum->sag = ekleDugum(dugum->sag, anahtar, veri, eklendi);
    } else {
        return dugum;
    }
    return eklendi ? dengele(dugum) : dugum;
}

AVLAgaci::Dugum* AVLAgaci::enKucukDugum(Dugum* dugum) {
    while (dugum->sol != nullptr) {
        dugum = dugum->sol;
    }
    return dugum;
}

AVLAgaci::Dugum* AVLAgaci::silDugum(Dugum* dugum, int anahtar,
                                     bool& silindi) {
    if (dugum == nullptr) {
        return nullptr;
    }
    if (anahtar < dugum->anahtar) {
        dugum->sol = silDugum(dugum->sol, anahtar, silindi);
    } else if (anahtar > dugum->anahtar) {
        dugum->sag = silDugum(dugum->sag, anahtar, silindi);
    } else {
        silindi = true;
        if (dugum->sol == nullptr || dugum->sag == nullptr) {
            Dugum* cocuk = dugum->sol != nullptr ? dugum->sol : dugum->sag;
            delete dugum;
            return cocuk;
        }
        Dugum* successor = enKucukDugum(dugum->sag);
        dugum->anahtar = successor->anahtar;
        dugum->veri = successor->veri;
        bool successorSilindi = false;
        dugum->sag = silDugum(dugum->sag, successor->anahtar,
                              successorSilindi);
    }
    return dengele(dugum);
}

std::size_t AVLAgaci::dugumSayisiHesapla(const Dugum* dugum) {
    if (dugum == nullptr) {
        return 0;
    }
    return 1 + dugumSayisiHesapla(dugum->sol) +
           dugumSayisiHesapla(dugum->sag);
}

bool AVLAgaci::dengeliMiHesapla(const Dugum* dugum) {
    if (dugum == nullptr) {
        return true;
    }
    const int denge = dengeFaktoru(dugum);
    return denge >= -1 && denge <= 1 && dengeliMiHesapla(dugum->sol) &&
           dengeliMiHesapla(dugum->sag);
}

void AVLAgaci::preorderYaz(const Dugum* dugum, int* cikis, std::size_t maks,
                           std::size_t& sayac) {
    if (dugum == nullptr) {
        return;
    }
    if (cikis != nullptr && sayac < maks) {
        cikis[sayac++] = dugum->anahtar;
    }
    preorderYaz(dugum->sol, cikis, maks, sayac);
    preorderYaz(dugum->sag, cikis, maks, sayac);
}

void AVLAgaci::inorderYaz(const Dugum* dugum, int* cikis, std::size_t maks,
                          std::size_t& sayac) {
    if (dugum == nullptr) {
        return;
    }
    inorderYaz(dugum->sol, cikis, maks, sayac);
    if (cikis != nullptr && sayac < maks) {
        cikis[sayac++] = dugum->anahtar;
    }
    inorderYaz(dugum->sag, cikis, maks, sayac);
}

void AVLAgaci::postorderYaz(const Dugum* dugum, int* cikis, std::size_t maks,
                            std::size_t& sayac) {
    if (dugum == nullptr) {
        return;
    }
    postorderYaz(dugum->sol, cikis, maks, sayac);
    postorderYaz(dugum->sag, cikis, maks, sayac);
    if (cikis != nullptr && sayac < maks) {
        cikis[sayac++] = dugum->anahtar;
    }
}

bool AVLAgaci::ekle(int anahtar, std::uint32_t veri) {
    bool eklendi = false;
    kok_ = ekleDugum(kok_, anahtar, veri, eklendi);
    return eklendi;
}

std::uint32_t* AVLAgaci::bul(int anahtar) {
    Dugum* dugum = bulDugum(kok_, anahtar);
    return dugum == nullptr ? nullptr : &dugum->veri;
}

const std::uint32_t* AVLAgaci::bul(int anahtar) const {
    const Dugum* dugum = bulDugum(kok_, anahtar);
    return dugum == nullptr ? nullptr : &dugum->veri;
}

bool AVLAgaci::varMi(int anahtar) const {
    return bulDugum(kok_, anahtar) != nullptr;
}

bool AVLAgaci::sil(int anahtar) {
    bool silindi = false;
    kok_ = silDugum(kok_, anahtar, silindi);
    return silindi;
}

int AVLAgaci::yukseklik() const {
    return dugumYuksekligi(kok_);
}

std::size_t AVLAgaci::dugumSayisi() const {
    return dugumSayisiHesapla(kok_);
}

bool AVLAgaci::dengeliMi() const {
    return dengeliMiHesapla(kok_);
}

void AVLAgaci::temizle() noexcept {
    silDugumler(kok_);
    kok_ = nullptr;
}

std::size_t AVLAgaci::preorder(int* cikis, std::size_t maks) const {
    std::size_t sayac = 0;
    preorderYaz(kok_, cikis, maks, sayac);
    return sayac;
}

std::size_t AVLAgaci::inorder(int* cikis, std::size_t maks) const {
    std::size_t sayac = 0;
    inorderYaz(kok_, cikis, maks, sayac);
    return sayac;
}

std::size_t AVLAgaci::postorder(int* cikis, std::size_t maks) const {
    std::size_t sayac = 0;
    postorderYaz(kok_, cikis, maks, sayac);
    return sayac;
}

}
