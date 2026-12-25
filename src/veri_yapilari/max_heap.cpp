#include "max_heap.h"

#include <limits>
#include <new>

namespace kampus::veri {

MaxHeap::MaxHeap() noexcept : ogeler_(nullptr), boyut_(0), kapasite_(0) {
}

MaxHeap::~MaxHeap() {
    delete[] ogeler_;
}

MaxHeap::MaxHeap(const MaxHeap& diger)
    : ogeler_(diger.kapasite_ == 0 ? nullptr : new HeapOgesi[diger.kapasite_]),
      boyut_(diger.boyut_), kapasite_(diger.kapasite_) {
    for (std::size_t i = 0; i < boyut_; ++i) {
        ogeler_[i] = diger.ogeler_[i];
    }
}

MaxHeap& MaxHeap::operator=(const MaxHeap& diger) {
    if (this != &diger) {
        HeapOgesi* yeniOgeler =
            diger.kapasite_ == 0 ? nullptr : new HeapOgesi[diger.kapasite_];
        for (std::size_t i = 0; i < diger.boyut_; ++i) {
            yeniOgeler[i] = diger.ogeler_[i];
        }
        delete[] ogeler_;
        ogeler_ = yeniOgeler;
        boyut_ = diger.boyut_;
        kapasite_ = diger.kapasite_;
    }
    return *this;
}

MaxHeap::MaxHeap(MaxHeap&& diger) noexcept
    : ogeler_(diger.ogeler_), boyut_(diger.boyut_),
      kapasite_(diger.kapasite_) {
    diger.ogeler_ = nullptr;
    diger.boyut_ = 0;
    diger.kapasite_ = 0;
}

MaxHeap& MaxHeap::operator=(MaxHeap&& diger) noexcept {
    if (this != &diger) {
        delete[] ogeler_;
        ogeler_ = diger.ogeler_;
        boyut_ = diger.boyut_;
        kapasite_ = diger.kapasite_;
        diger.ogeler_ = nullptr;
        diger.boyut_ = 0;
        diger.kapasite_ = 0;
    }
    return *this;
}

void MaxHeap::yerDegistir(std::size_t ilk, std::size_t ikinci) noexcept {
    const HeapOgesi gecici = ogeler_[ilk];
    ogeler_[ilk] = ogeler_[ikinci];
    ogeler_[ikinci] = gecici;
}

void MaxHeap::yukariCik(std::size_t sira) noexcept {
    while (sira > 0) {
        const std::size_t ebeveyn = (sira - 1) / 2;
        if (ogeler_[ebeveyn].oncelik >= ogeler_[sira].oncelik) {
            break;
        }
        yerDegistir(ebeveyn, sira);
        sira = ebeveyn;
    }
}

void MaxHeap::asagiIn(std::size_t sira) noexcept {
    while (sira < boyut_ / 2) {
        const std::size_t sol = sira * 2 + 1;
        const std::size_t sag = sol + 1;
        std::size_t buyuk = sol;
        if (sag < boyut_ &&
            ogeler_[sag].oncelik > ogeler_[sol].oncelik) {
            buyuk = sag;
        }
        if (ogeler_[sira].oncelik >= ogeler_[buyuk].oncelik) {
            break;
        }
        yerDegistir(sira, buyuk);
        sira = buyuk;
    }
}

void MaxHeap::kapasiteyiBuyut() {
    if (kapasite_ > std::numeric_limits<std::size_t>::max() / 2) {
        throw std::bad_array_new_length();
    }
    const std::size_t yeniKapasite = kapasite_ == 0 ? 1 : kapasite_ * 2;
    HeapOgesi* yeniOgeler = new HeapOgesi[yeniKapasite];
    for (std::size_t i = 0; i < boyut_; ++i) {
        yeniOgeler[i] = ogeler_[i];
    }
    delete[] ogeler_;
    ogeler_ = yeniOgeler;
    kapasite_ = yeniKapasite;
}

bool MaxHeap::ekle(int oncelik, std::uint32_t id) {
    return ekle(HeapOgesi{oncelik, id});
}

bool MaxHeap::ekle(const HeapOgesi& oge) {
    if (boyut_ == kapasite_) {
        kapasiteyiBuyut();
    }
    ogeler_[boyut_] = oge;
    yukariCik(boyut_);
    ++boyut_;
    return true;
}

bool MaxHeap::ust(HeapOgesi& oge) const {
    if (boyut_ == 0) {
        return false;
    }
    oge = ogeler_[0];
    return true;
}

bool MaxHeap::cikarMax(HeapOgesi& oge) {
    if (boyut_ == 0) {
        return false;
    }
    oge = ogeler_[0];
    --boyut_;
    if (boyut_ > 0) {
        ogeler_[0] = ogeler_[boyut_];
        asagiIn(0);
    }
    return true;
}

bool MaxHeap::bosMu() const noexcept {
    return boyut_ == 0;
}

std::size_t MaxHeap::boyut() const noexcept {
    return boyut_;
}

std::size_t MaxHeap::kapasite() const noexcept {
    return kapasite_;
}

void MaxHeap::temizle() noexcept {
    delete[] ogeler_;
    ogeler_ = nullptr;
    boyut_ = 0;
    kapasite_ = 0;
}

MinHeap::MinHeap() noexcept : ogeler_(nullptr), boyut_(0), kapasite_(0) {
}

MinHeap::~MinHeap() {
    delete[] ogeler_;
}

MinHeap::MinHeap(const MinHeap& diger)
    : ogeler_(diger.kapasite_ == 0 ? nullptr : new HeapOgesi[diger.kapasite_]),
      boyut_(diger.boyut_), kapasite_(diger.kapasite_) {
    for (std::size_t i = 0; i < boyut_; ++i) {
        ogeler_[i] = diger.ogeler_[i];
    }
}

MinHeap& MinHeap::operator=(const MinHeap& diger) {
    if (this != &diger) {
        HeapOgesi* yeniOgeler =
            diger.kapasite_ == 0 ? nullptr : new HeapOgesi[diger.kapasite_];
        for (std::size_t i = 0; i < diger.boyut_; ++i) {
            yeniOgeler[i] = diger.ogeler_[i];
        }
        delete[] ogeler_;
        ogeler_ = yeniOgeler;
        boyut_ = diger.boyut_;
        kapasite_ = diger.kapasite_;
    }
    return *this;
}

MinHeap::MinHeap(MinHeap&& diger) noexcept
    : ogeler_(diger.ogeler_), boyut_(diger.boyut_),
      kapasite_(diger.kapasite_) {
    diger.ogeler_ = nullptr;
    diger.boyut_ = 0;
    diger.kapasite_ = 0;
}

MinHeap& MinHeap::operator=(MinHeap&& diger) noexcept {
    if (this != &diger) {
        delete[] ogeler_;
        ogeler_ = diger.ogeler_;
        boyut_ = diger.boyut_;
        kapasite_ = diger.kapasite_;
        diger.ogeler_ = nullptr;
        diger.boyut_ = 0;
        diger.kapasite_ = 0;
    }
    return *this;
}

void MinHeap::yerDegistir(std::size_t ilk, std::size_t ikinci) noexcept {
    const HeapOgesi gecici = ogeler_[ilk];
    ogeler_[ilk] = ogeler_[ikinci];
    ogeler_[ikinci] = gecici;
}

void MinHeap::yukariCik(std::size_t sira) noexcept {
    while (sira > 0) {
        const std::size_t ebeveyn = (sira - 1) / 2;
        if (ogeler_[ebeveyn].oncelik <= ogeler_[sira].oncelik) {
            break;
        }
        yerDegistir(ebeveyn, sira);
        sira = ebeveyn;
    }
}

void MinHeap::asagiIn(std::size_t sira) noexcept {
    while (sira < boyut_ / 2) {
        const std::size_t sol = sira * 2 + 1;
        const std::size_t sag = sol + 1;
        std::size_t kucuk = sol;
        if (sag < boyut_ &&
            ogeler_[sag].oncelik < ogeler_[sol].oncelik) {
            kucuk = sag;
        }
        if (ogeler_[sira].oncelik <= ogeler_[kucuk].oncelik) {
            break;
        }
        yerDegistir(sira, kucuk);
        sira = kucuk;
    }
}

void MinHeap::kapasiteyiBuyut() {
    if (kapasite_ > std::numeric_limits<std::size_t>::max() / 2) {
        throw std::bad_array_new_length();
    }
    const std::size_t yeniKapasite = kapasite_ == 0 ? 1 : kapasite_ * 2;
    HeapOgesi* yeniOgeler = new HeapOgesi[yeniKapasite];
    for (std::size_t i = 0; i < boyut_; ++i) {
        yeniOgeler[i] = ogeler_[i];
    }
    delete[] ogeler_;
    ogeler_ = yeniOgeler;
    kapasite_ = yeniKapasite;
}

bool MinHeap::ekle(int oncelik, std::uint32_t id) {
    return ekle(HeapOgesi{oncelik, id});
}

bool MinHeap::ekle(const HeapOgesi& oge) {
    if (boyut_ == kapasite_) {
        kapasiteyiBuyut();
    }
    ogeler_[boyut_] = oge;
    yukariCik(boyut_);
    ++boyut_;
    return true;
}

bool MinHeap::ust(HeapOgesi& oge) const {
    if (boyut_ == 0) {
        return false;
    }
    oge = ogeler_[0];
    return true;
}

bool MinHeap::cikarMin(HeapOgesi& oge) {
    if (boyut_ == 0) {
        return false;
    }
    oge = ogeler_[0];
    --boyut_;
    if (boyut_ > 0) {
        ogeler_[0] = ogeler_[boyut_];
        asagiIn(0);
    }
    return true;
}

bool MinHeap::bosMu() const noexcept {
    return boyut_ == 0;
}

std::size_t MinHeap::boyut() const noexcept {
    return boyut_;
}

std::size_t MinHeap::kapasite() const noexcept {
    return kapasite_;
}

void MinHeap::temizle() noexcept {
    delete[] ogeler_;
    ogeler_ = nullptr;
    boyut_ = 0;
    kapasite_ = 0;
}

}
