#pragma once

#include <cstddef>
#include <utility>

namespace kampus::veri {

template <typename T>
class Yigin {
private:
    T* veriler_;
    std::size_t boyut_;
    std::size_t kapasite_;

    void buyut() {
        const std::size_t yeniKapasite = (kapasite_ == 0U) ? 1U : kapasite_ * 2U;
        T* yeniVeriler = new T[yeniKapasite];
        for (std::size_t i = 0U; i < boyut_; ++i) {
            yeniVeriler[i] = veriler_[i];
        }
        delete[] veriler_;
        veriler_ = yeniVeriler;
        kapasite_ = yeniKapasite;
    }

public:
    Yigin() : veriler_(new T[8U]), boyut_(0U), kapasite_(8U) {}

    Yigin(const Yigin& diger)
        : veriler_(new T[diger.kapasite_]), boyut_(diger.boyut_), kapasite_(diger.kapasite_) {
        for (std::size_t i = 0U; i < boyut_; ++i) {
            veriler_[i] = diger.veriler_[i];
        }
    }

    Yigin(Yigin&& diger) noexcept
        : veriler_(diger.veriler_), boyut_(diger.boyut_), kapasite_(diger.kapasite_) {
        diger.veriler_ = nullptr;
        diger.boyut_ = 0U;
        diger.kapasite_ = 0U;
    }

    ~Yigin() {
        delete[] veriler_;
    }

    Yigin& operator=(const Yigin& diger) {
        if (this != &diger) {
            T* yeniVeriler = new T[diger.kapasite_];
            for (std::size_t i = 0U; i < diger.boyut_; ++i) {
                yeniVeriler[i] = diger.veriler_[i];
            }
            delete[] veriler_;
            veriler_ = yeniVeriler;
            boyut_ = diger.boyut_;
            kapasite_ = diger.kapasite_;
        }
        return *this;
    }

    Yigin& operator=(Yigin&& diger) noexcept {
        if (this != &diger) {
            delete[] veriler_;
            veriler_ = diger.veriler_;
            boyut_ = diger.boyut_;
            kapasite_ = diger.kapasite_;
            diger.veriler_ = nullptr;
            diger.boyut_ = 0U;
            diger.kapasite_ = 0U;
        }
        return *this;
    }

    bool it(const T& deger) {
        return push(deger);
    }

    bool push(const T& deger) {
        if (boyut_ == kapasite_) {
            buyut();
        }
        veriler_[boyut_] = deger;
        ++boyut_;
        return true;
    }

    bool cikar() {
        if (boyut_ == 0U) {
            return false;
        }
        --boyut_;
        return true;
    }

    bool cikar(T& sonuc) {
        if (boyut_ == 0U) {
            return false;
        }
        sonuc = veriler_[boyut_ - 1U];
        --boyut_;
        return true;
    }

    bool pop() {
        return cikar();
    }

    const T* ust() const {
        return (boyut_ == 0U) ? nullptr : &veriler_[boyut_ - 1U];
    }

    bool ust(T& sonuc) const {
        if (boyut_ == 0U) {
            return false;
        }
        sonuc = veriler_[boyut_ - 1U];
        return true;
    }

    const T* peek() const {
        return ust();
    }

    bool bosMu() const {
        return boyut_ == 0U;
    }

    std::size_t boyut() const {
        return boyut_;
    }

    std::size_t kapasite() const {
        return kapasite_;
    }

    void temizle() {
        boyut_ = 0U;
    }
};

template <typename T>
class DaireselQueue {
private:
    T* veriler_;
    std::size_t boyut_;
    std::size_t kapasite_;
    std::size_t bas_;

    void buyut() {
        const std::size_t yeniKapasite = (kapasite_ == 0U) ? 16U : kapasite_ * 2U;
        T* yeniVeriler = new T[yeniKapasite];
        for (std::size_t i = 0U; i < boyut_; ++i) {
            yeniVeriler[i] = veriler_[(bas_ + i) % kapasite_];
        }
        delete[] veriler_;
        veriler_ = yeniVeriler;
        kapasite_ = yeniKapasite;
        bas_ = 0U;
    }

public:
    explicit DaireselQueue(std::size_t kapasite = 16U)
        : veriler_(new T[(kapasite == 0U) ? 16U : kapasite]),
          boyut_(0U),
          kapasite_((kapasite == 0U) ? 16U : kapasite),
          bas_(0U) {}

    DaireselQueue(const DaireselQueue& diger)
        : veriler_(new T[diger.kapasite_]),
          boyut_(diger.boyut_),
          kapasite_(diger.kapasite_),
          bas_(0U) {
        for (std::size_t i = 0U; i < boyut_; ++i) {
            veriler_[i] = diger.veriler_[(diger.bas_ + i) % diger.kapasite_];
        }
    }

    DaireselQueue(DaireselQueue&& diger) noexcept
        : veriler_(diger.veriler_),
          boyut_(diger.boyut_),
          kapasite_(diger.kapasite_),
          bas_(diger.bas_) {
        diger.veriler_ = nullptr;
        diger.boyut_ = 0U;
        diger.kapasite_ = 0U;
        diger.bas_ = 0U;
    }

    ~DaireselQueue() {
        delete[] veriler_;
    }

    DaireselQueue& operator=(const DaireselQueue& diger) {
        if (this != &diger) {
            T* yeniVeriler = new T[diger.kapasite_];
            for (std::size_t i = 0U; i < diger.boyut_; ++i) {
                yeniVeriler[i] = diger.veriler_[(diger.bas_ + i) % diger.kapasite_];
            }
            delete[] veriler_;
            veriler_ = yeniVeriler;
            boyut_ = diger.boyut_;
            kapasite_ = diger.kapasite_;
            bas_ = 0U;
        }
        return *this;
    }

    DaireselQueue& operator=(DaireselQueue&& diger) noexcept {
        if (this != &diger) {
            delete[] veriler_;
            veriler_ = diger.veriler_;
            boyut_ = diger.boyut_;
            kapasite_ = diger.kapasite_;
            bas_ = diger.bas_;
            diger.veriler_ = nullptr;
            diger.boyut_ = 0U;
            diger.kapasite_ = 0U;
            diger.bas_ = 0U;
        }
        return *this;
    }

    bool ekle(const T& deger) {
        return enqueue(deger);
    }

    bool enqueue(const T& deger) {
        if (boyut_ == kapasite_) {
            buyut();
        }
        const std::size_t son = (bas_ + boyut_) % kapasite_;
        veriler_[son] = deger;
        ++boyut_;
        return true;
    }

    bool cikar() {
        if (boyut_ == 0U) {
            return false;
        }
        bas_ = (bas_ + 1U) % kapasite_;
        --boyut_;
        return true;
    }

    bool cikar(T& sonuc) {
        if (boyut_ == 0U) {
            return false;
        }
        sonuc = veriler_[bas_];
        bas_ = (bas_ + 1U) % kapasite_;
        --boyut_;
        return true;
    }

    bool dequeue() {
        return cikar();
    }

    const T* on() const {
        return (boyut_ == 0U) ? nullptr : &veriler_[bas_];
    }

    bool on(T& sonuc) const {
        if (boyut_ == 0U) {
            return false;
        }
        sonuc = veriler_[bas_];
        return true;
    }

    const T* front() const {
        return on();
    }

    bool bosMu() const {
        return boyut_ == 0U;
    }

    bool doluMu() const {
        return kapasite_ != 0U && boyut_ == kapasite_;
    }

    std::size_t boyut() const {
        return boyut_;
    }

    std::size_t kapasite() const {
        return kapasite_;
    }

    void temizle() {
        boyut_ = 0U;
        bas_ = 0U;
    }
};

}
