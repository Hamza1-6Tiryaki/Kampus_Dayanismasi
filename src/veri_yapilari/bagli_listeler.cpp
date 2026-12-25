#include "bagli_listeler.h"

namespace kampus::veri {

TekYonluListe::Dugum::Dugum(const ListeOgesi& deger) : oge(deger), sonraki(nullptr) {}

TekYonluListe::TekYonluListe() : bas_(nullptr), son_(nullptr), boyut_(0U) {}

TekYonluListe::TekYonluListe(const TekYonluListe& diger)
    : TekYonluListe() {
    const Dugum* dugum = diger.bas_;
    while (dugum != nullptr) {
        sonaEkle(dugum->oge);
        dugum = dugum->sonraki;
    }
}

TekYonluListe::TekYonluListe(TekYonluListe&& diger) noexcept
    : bas_(diger.bas_), son_(diger.son_), boyut_(diger.boyut_) {
    diger.bas_ = nullptr;
    diger.son_ = nullptr;
    diger.boyut_ = 0U;
}

TekYonluListe::~TekYonluListe() {
    temizle();
}

TekYonluListe& TekYonluListe::operator=(const TekYonluListe& diger) {
    if (this != &diger) {
        TekYonluListe kopya(diger);
        *this = static_cast<TekYonluListe&&>(kopya);
    }
    return *this;
}

TekYonluListe& TekYonluListe::operator=(TekYonluListe&& diger) noexcept {
    if (this != &diger) {
        temizle();
        bas_ = diger.bas_;
        son_ = diger.son_;
        boyut_ = diger.boyut_;
        diger.bas_ = nullptr;
        diger.son_ = nullptr;
        diger.boyut_ = 0U;
    }
    return *this;
}

bool TekYonluListe::basaEkle(const ListeOgesi& oge) {
    Dugum* yeni = new Dugum(oge);
    yeni->sonraki = bas_;
    bas_ = yeni;
    if (son_ == nullptr) {
        son_ = yeni;
    }
    ++boyut_;
    return true;
}

bool TekYonluListe::sonaEkle(const ListeOgesi& oge) {
    Dugum* yeni = new Dugum(oge);
    if (son_ == nullptr) {
        bas_ = yeni;
        son_ = yeni;
    } else {
        son_->sonraki = yeni;
        son_ = yeni;
    }
    ++boyut_;
    return true;
}

bool TekYonluListe::sil(std::uint32_t id) {
    Dugum* onceki = nullptr;
    Dugum* dugum = bas_;
    while (dugum != nullptr) {
        if (dugum->oge.id == id) {
            if (onceki == nullptr) {
                bas_ = dugum->sonraki;
            } else {
                onceki->sonraki = dugum->sonraki;
            }
            if (son_ == dugum) {
                son_ = onceki;
            }
            delete dugum;
            --boyut_;
            return true;
        }
        onceki = dugum;
        dugum = dugum->sonraki;
    }
    return false;
}

ListeOgesi* TekYonluListe::bul(std::uint32_t id) {
    Dugum* dugum = bas_;
    while (dugum != nullptr) {
        if (dugum->oge.id == id) {
            return &dugum->oge;
        }
        dugum = dugum->sonraki;
    }
    return nullptr;
}

const ListeOgesi* TekYonluListe::bul(std::uint32_t id) const {
    const Dugum* dugum = bas_;
    while (dugum != nullptr) {
        if (dugum->oge.id == id) {
            return &dugum->oge;
        }
        dugum = dugum->sonraki;
    }
    return nullptr;
}

std::size_t TekYonluListe::boyut() const { return boyut_; }
bool TekYonluListe::bosMu() const { return boyut_ == 0U; }

void TekYonluListe::temizle() {
    Dugum* dugum = bas_;
    while (dugum != nullptr) {
        Dugum* sonraki = dugum->sonraki;
        delete dugum;
        dugum = sonraki;
    }
    bas_ = nullptr;
    son_ = nullptr;
    boyut_ = 0U;
}

std::size_t TekYonluListe::diziyeKopyala(ListeOgesi* hedef, std::size_t kapasite) const {
    if (hedef == nullptr) {
        return 0U;
    }
    std::size_t kopyalanan = 0U;
    const Dugum* dugum = bas_;
    while (dugum != nullptr && kopyalanan < kapasite) {
        hedef[kopyalanan] = dugum->oge;
        ++kopyalanan;
        dugum = dugum->sonraki;
    }
    return kopyalanan;
}

CiftYonluListe::Dugum::Dugum(const ListeOgesi& deger)
    : oge(deger), onceki(nullptr), sonraki(nullptr) {}

CiftYonluListe::CiftYonluListe() : bas_(nullptr), son_(nullptr), boyut_(0U) {}

CiftYonluListe::CiftYonluListe(const CiftYonluListe& diger)
    : CiftYonluListe() {
    const Dugum* dugum = diger.bas_;
    while (dugum != nullptr) {
        sonaEkle(dugum->oge);
        dugum = dugum->sonraki;
    }
}

CiftYonluListe::CiftYonluListe(CiftYonluListe&& diger) noexcept
    : bas_(diger.bas_), son_(diger.son_), boyut_(diger.boyut_) {
    diger.bas_ = nullptr;
    diger.son_ = nullptr;
    diger.boyut_ = 0U;
}

CiftYonluListe::~CiftYonluListe() { temizle(); }

CiftYonluListe& CiftYonluListe::operator=(const CiftYonluListe& diger) {
    if (this != &diger) {
        CiftYonluListe kopya(diger);
        *this = static_cast<CiftYonluListe&&>(kopya);
    }
    return *this;
}

CiftYonluListe& CiftYonluListe::operator=(CiftYonluListe&& diger) noexcept {
    if (this != &diger) {
        temizle();
        bas_ = diger.bas_;
        son_ = diger.son_;
        boyut_ = diger.boyut_;
        diger.bas_ = nullptr;
        diger.son_ = nullptr;
        diger.boyut_ = 0U;
    }
    return *this;
}

bool CiftYonluListe::basaEkle(const ListeOgesi& oge) {
    Dugum* yeni = new Dugum(oge);
    yeni->sonraki = bas_;
    if (bas_ != nullptr) {
        bas_->onceki = yeni;
    } else {
        son_ = yeni;
    }
    bas_ = yeni;
    ++boyut_;
    return true;
}

bool CiftYonluListe::sonaEkle(const ListeOgesi& oge) {
    Dugum* yeni = new Dugum(oge);
    yeni->onceki = son_;
    if (son_ != nullptr) {
        son_->sonraki = yeni;
    } else {
        bas_ = yeni;
    }
    son_ = yeni;
    ++boyut_;
    return true;
}

bool CiftYonluListe::sil(std::uint32_t id) {
    Dugum* dugum = bas_;
    while (dugum != nullptr) {
        if (dugum->oge.id == id) {
            if (dugum->onceki != nullptr) {
                dugum->onceki->sonraki = dugum->sonraki;
            } else {
                bas_ = dugum->sonraki;
            }
            if (dugum->sonraki != nullptr) {
                dugum->sonraki->onceki = dugum->onceki;
            } else {
                son_ = dugum->onceki;
            }
            delete dugum;
            --boyut_;
            return true;
        }
        dugum = dugum->sonraki;
    }
    return false;
}

ListeOgesi* CiftYonluListe::bul(std::uint32_t id) {
    Dugum* dugum = bas_;
    while (dugum != nullptr) {
        if (dugum->oge.id == id) {
            return &dugum->oge;
        }
        dugum = dugum->sonraki;
    }
    return nullptr;
}

const ListeOgesi* CiftYonluListe::bul(std::uint32_t id) const {
    const Dugum* dugum = bas_;
    while (dugum != nullptr) {
        if (dugum->oge.id == id) {
            return &dugum->oge;
        }
        dugum = dugum->sonraki;
    }
    return nullptr;
}

std::size_t CiftYonluListe::boyut() const { return boyut_; }
bool CiftYonluListe::bosMu() const { return boyut_ == 0U; }

void CiftYonluListe::temizle() {
    Dugum* dugum = bas_;
    while (dugum != nullptr) {
        Dugum* sonraki = dugum->sonraki;
        delete dugum;
        dugum = sonraki;
    }
    bas_ = nullptr;
    son_ = nullptr;
    boyut_ = 0U;
}

std::size_t CiftYonluListe::ileriKopyala(ListeOgesi* hedef, std::size_t kapasite) const {
    if (hedef == nullptr) {
        return 0U;
    }
    std::size_t kopyalanan = 0U;
    const Dugum* dugum = bas_;
    while (dugum != nullptr && kopyalanan < kapasite) {
        hedef[kopyalanan] = dugum->oge;
        ++kopyalanan;
        dugum = dugum->sonraki;
    }
    return kopyalanan;
}

std::size_t CiftYonluListe::geriKopyala(ListeOgesi* hedef, std::size_t kapasite) const {
    if (hedef == nullptr) {
        return 0U;
    }
    std::size_t kopyalanan = 0U;
    const Dugum* dugum = son_;
    while (dugum != nullptr && kopyalanan < kapasite) {
        hedef[kopyalanan] = dugum->oge;
        ++kopyalanan;
        dugum = dugum->onceki;
    }
    return kopyalanan;
}

DaireselListe::Dugum::Dugum(const ListeOgesi& deger) : oge(deger), sonraki(nullptr) {}

DaireselListe::DaireselListe() : bas_(nullptr), son_(nullptr), boyut_(0U) {}

DaireselListe::DaireselListe(const DaireselListe& diger)
    : DaireselListe() {
    const Dugum* dugum = diger.bas_;
    for (std::size_t i = 0U; i < diger.boyut_; ++i) {
        sonaEkle(dugum->oge);
        dugum = dugum->sonraki;
    }
}

DaireselListe::DaireselListe(DaireselListe&& diger) noexcept
    : bas_(diger.bas_), son_(diger.son_), boyut_(diger.boyut_) {
    diger.bas_ = nullptr;
    diger.son_ = nullptr;
    diger.boyut_ = 0U;
}

DaireselListe::~DaireselListe() { temizle(); }

DaireselListe& DaireselListe::operator=(const DaireselListe& diger) {
    if (this != &diger) {
        DaireselListe kopya(diger);
        *this = static_cast<DaireselListe&&>(kopya);
    }
    return *this;
}

DaireselListe& DaireselListe::operator=(DaireselListe&& diger) noexcept {
    if (this != &diger) {
        temizle();
        bas_ = diger.bas_;
        son_ = diger.son_;
        boyut_ = diger.boyut_;
        diger.bas_ = nullptr;
        diger.son_ = nullptr;
        diger.boyut_ = 0U;
    }
    return *this;
}

bool DaireselListe::basaEkle(const ListeOgesi& oge) {
    Dugum* yeni = new Dugum(oge);
    if (bas_ == nullptr) {
        bas_ = yeni;
        son_ = yeni;
        yeni->sonraki = yeni;
    } else {
        yeni->sonraki = bas_;
        bas_ = yeni;
        son_->sonraki = bas_;
    }
    ++boyut_;
    return true;
}

bool DaireselListe::sonaEkle(const ListeOgesi& oge) {
    Dugum* yeni = new Dugum(oge);
    if (bas_ == nullptr) {
        bas_ = yeni;
        son_ = yeni;
        yeni->sonraki = yeni;
    } else {
        yeni->sonraki = bas_;
        son_->sonraki = yeni;
        son_ = yeni;
    }
    ++boyut_;
    return true;
}

bool DaireselListe::sil(std::uint32_t id) {
    if (bas_ == nullptr) {
        return false;
    }
    Dugum* onceki = son_;
    Dugum* dugum = bas_;
    for (std::size_t i = 0U; i < boyut_; ++i) {
        if (dugum->oge.id == id) {
            if (boyut_ == 1U) {
                delete dugum;
                bas_ = nullptr;
                son_ = nullptr;
                boyut_ = 0U;
                return true;
            }
            onceki->sonraki = dugum->sonraki;
            if (dugum == bas_) {
                bas_ = dugum->sonraki;
            }
            if (dugum == son_) {
                son_ = onceki;
            }
            son_->sonraki = bas_;
            delete dugum;
            --boyut_;
            return true;
        }
        onceki = dugum;
        dugum = dugum->sonraki;
    }
    return false;
}

ListeOgesi* DaireselListe::bul(std::uint32_t id) {
    Dugum* dugum = bas_;
    for (std::size_t i = 0U; i < boyut_; ++i) {
        if (dugum->oge.id == id) {
            return &dugum->oge;
        }
        dugum = dugum->sonraki;
    }
    return nullptr;
}

const ListeOgesi* DaireselListe::bul(std::uint32_t id) const {
    const Dugum* dugum = bas_;
    for (std::size_t i = 0U; i < boyut_; ++i) {
        if (dugum->oge.id == id) {
            return &dugum->oge;
        }
        dugum = dugum->sonraki;
    }
    return nullptr;
}

std::size_t DaireselListe::boyut() const { return boyut_; }
bool DaireselListe::bosMu() const { return boyut_ == 0U; }

void DaireselListe::temizle() {
    Dugum* dugum = bas_;
    std::size_t kalan = boyut_;
    while (kalan > 0U) {
        Dugum* sonraki = dugum->sonraki;
        delete dugum;
        dugum = sonraki;
        --kalan;
    }
    bas_ = nullptr;
    son_ = nullptr;
    boyut_ = 0U;
}

std::size_t DaireselListe::diziyeKopyala(ListeOgesi* hedef, std::size_t kapasite) const {
    if (hedef == nullptr) {
        return 0U;
    }
    std::size_t kopyalanan = 0U;
    const Dugum* dugum = bas_;
    while (dugum != nullptr && kopyalanan < kapasite) {
        hedef[kopyalanan] = dugum->oge;
        ++kopyalanan;
        dugum = dugum->sonraki;
        if (dugum == bas_) {
            break;
        }
    }
    return kopyalanan;
}

}
