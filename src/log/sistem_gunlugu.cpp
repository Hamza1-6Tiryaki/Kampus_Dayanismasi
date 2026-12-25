#include "sistem_gunlugu.h"

#include <chrono>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <utility>

namespace kampus::log {

namespace {

std::string logZamanDamgasi() {
    const auto simdi = std::chrono::system_clock::now();
    const std::time_t tt = std::chrono::system_clock::to_time_t(simdi);
    std::tm yerel{};
#if defined(_WIN32)
    localtime_s(&yerel, &tt);
#else
    localtime_r(&tt, &yerel);
#endif
    char tampon[32]{};
    std::snprintf(tampon, sizeof(tampon), "%04d-%02d-%02d %02d:%02d:%02d",
                  yerel.tm_year + 1900,
                  yerel.tm_mon + 1,
                  yerel.tm_mday,
                  yerel.tm_hour,
                  yerel.tm_min,
                  yerel.tm_sec);
    return std::string(tampon);
}

} // namespace

const char* logSeviyeEtiketi(LogSeviyesi seviye) noexcept {
    switch (seviye) {
    case LogSeviyesi::Bilgi: return "BILGI";
    case LogSeviyesi::Uyari: return "UYARI";
    case LogSeviyesi::Hata:  return "HATA";
    default:                 return "BILGI";
    }
}

SistemGunlugu::SistemGunlugu(std::string dosyaYolu,
                             std::uint64_t maksBoyutBayt,
                             std::size_t maksYedekSayisi) noexcept
    : dosyaYolu_(std::move(dosyaYolu)),
      maksBoyutBayt_(maksBoyutBayt),
      maksYedekSayisi_(maksYedekSayisi),
      mevcutBoyut_(0u) {
    try {
        klasorVeDosyaAc();
    } catch (...) {
        // Log hatasi programi cokertmemelidir.
    }
}

SistemGunlugu::~SistemGunlugu() noexcept {
    try {
        std::lock_guard<std::mutex> guard(kilit_);
        if (akis_.is_open()) {
            akis_.flush();
            akis_.close();
        }
    } catch (...) {
        // Yikici icinde istisna bastirilir.
    }
}

SistemGunlugu::SistemGunlugu(SistemGunlugu&& diger) noexcept
    : maksBoyutBayt_(0u),
      maksYedekSayisi_(0u),
      mevcutBoyut_(0u) {
    try {
        std::lock_guard<std::mutex> guard(diger.kilit_);
        dosyaYolu_ = std::move(diger.dosyaYolu_);
        maksBoyutBayt_ = diger.maksBoyutBayt_;
        maksYedekSayisi_ = diger.maksYedekSayisi_;
        mevcutBoyut_ = diger.mevcutBoyut_;
        akis_ = std::move(diger.akis_);
        diger.mevcutBoyut_ = 0u;
    } catch (...) {
    }
}

SistemGunlugu& SistemGunlugu::operator=(SistemGunlugu&& diger) noexcept {
    if (this == &diger) {
        return *this;
    }
    try {
        std::scoped_lock guard(kilit_, diger.kilit_);
        if (akis_.is_open()) {
            akis_.flush();
            akis_.close();
        }
        dosyaYolu_ = std::move(diger.dosyaYolu_);
        maksBoyutBayt_ = diger.maksBoyutBayt_;
        maksYedekSayisi_ = diger.maksYedekSayisi_;
        mevcutBoyut_ = diger.mevcutBoyut_;
        akis_ = std::move(diger.akis_);
        diger.mevcutBoyut_ = 0u;
    } catch (...) {
    }
    return *this;
}

bool SistemGunlugu::acikMi() const noexcept {
    try {
        std::lock_guard<std::mutex> guard(kilit_);
        return akis_.is_open();
    } catch (...) {
        return false;
    }
}

std::uint64_t SistemGunlugu::mevcutBoyut() const noexcept {
    try {
        std::lock_guard<std::mutex> guard(kilit_);
        return mevcutBoyut_;
    } catch (...) {
        return 0u;
    }
}

std::uint64_t SistemGunlugu::maksBoyutBayt() const noexcept {
    return maksBoyutBayt_;
}

std::size_t SistemGunlugu::maksYedekSayisi() const noexcept {
    return maksYedekSayisi_;
}

const std::string& SistemGunlugu::dosyaYolu() const noexcept {
    return dosyaYolu_;
}

bool SistemGunlugu::klasorVeDosyaAc() noexcept {
    try {
        namespace fs = std::filesystem;
        const fs::path yol(dosyaYolu_);
        std::error_code ec;

        if (yol.has_parent_path()) {
            fs::create_directories(yol.parent_path(), ec);
            if (ec) {
                return false;
            }
        }

        if (fs::exists(yol, ec) && !ec) {
            const std::uintmax_t boyut = fs::file_size(yol, ec);
            mevcutBoyut_ = ec ? 0u : static_cast<std::uint64_t>(boyut);
        } else {
            mevcutBoyut_ = 0u;
        }

        akis_.open(dosyaYolu_, std::ios::binary | std::ios::app);
        return akis_.is_open();
    } catch (...) {
        return false;
    }
}

bool SistemGunlugu::rotasyonGerekliMi(std::size_t eklenecekBayt) const noexcept {
    if (maksBoyutBayt_ == 0u) {
        return false;
    }
    return mevcutBoyut_ > 0u &&
           (mevcutBoyut_ + static_cast<std::uint64_t>(eklenecekBayt) > maksBoyutBayt_);
}

bool SistemGunlugu::rotasyonYap() noexcept {
    try {
        namespace fs = std::filesystem;
        std::error_code ec;

        if (akis_.is_open()) {
            akis_.flush();
            akis_.close();
        }

        if (maksYedekSayisi_ == 0u) {
            fs::remove(dosyaYolu_, ec);
            mevcutBoyut_ = 0u;
            return klasorVeDosyaAc();
        }

        // En eski yedegi sil (.3 gibi)
        const std::string enEski = dosyaYolu_ + "." + std::to_string(maksYedekSayisi_);
        fs::remove(enEski, ec);
        ec.clear();

        // .2 -> .3, .1 -> .2 seklinde kaydir
        for (std::size_t i = maksYedekSayisi_; i > 1u; --i) {
            const std::string kaynak = dosyaYolu_ + "." + std::to_string(i - 1u);
            const std::string hedef = dosyaYolu_ + "." + std::to_string(i);
            if (fs::exists(kaynak, ec) && !ec) {
                fs::rename(kaynak, hedef, ec);
            }
            ec.clear();
        }

        // Aktif log -> .1
        if (fs::exists(dosyaYolu_, ec) && !ec) {
            fs::rename(dosyaYolu_, dosyaYolu_ + ".1", ec);
        }
        ec.clear();

        mevcutBoyut_ = 0u;
        return klasorVeDosyaAc();
    } catch (...) {
        return false;
    }
}

bool SistemGunlugu::yaz(LogSeviyesi seviye, const std::string& mesaj) noexcept {
    try {
        std::lock_guard<std::mutex> guard(kilit_);

        std::string satir = logZamanDamgasi();
        satir += " [";
        satir += logSeviyeEtiketi(seviye);
        satir += "] ";
        satir += mesaj;
        satir += '\n';

        if (!akis_.is_open()) {
            if (!klasorVeDosyaAc()) {
                return false;
            }
        }

        if (rotasyonGerekliMi(satir.size())) {
            if (!rotasyonYap()) {
                return false;
            }
        }

        akis_.write(satir.data(), static_cast<std::streamsize>(satir.size()));
        akis_.flush();
        if (akis_.fail()) {
            akis_.clear();
            return false;
        }

        mevcutBoyut_ += static_cast<std::uint64_t>(satir.size());
        return true;
    } catch (...) {
        return false;
    }
}

bool SistemGunlugu::bilgi(const std::string& mesaj) noexcept {
    return yaz(LogSeviyesi::Bilgi, mesaj);
}

bool SistemGunlugu::uyari(const std::string& mesaj) noexcept {
    return yaz(LogSeviyesi::Uyari, mesaj);
}

bool SistemGunlugu::hata(const std::string& mesaj) noexcept {
    return yaz(LogSeviyesi::Hata, mesaj);
}

void SistemGunlugu::temizle() noexcept {
    try {
        std::lock_guard<std::mutex> guard(kilit_);
        if (akis_.is_open()) {
            akis_.flush();
        }
    } catch (...) {
    }
}

} // namespace kampus::log
