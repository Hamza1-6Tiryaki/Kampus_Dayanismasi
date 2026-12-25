#pragma once

#include <cstddef>
#include <cstdint>
#include <fstream>
#include <mutex>
#include <string>

namespace kampus::log {

constexpr const char* VARSAYILAN_LOG_YOLU = "veri/sistem_gunlugu.log";
constexpr std::uint64_t VARSAYILAN_LOG_ESIK_BAYT = 1024u * 1024u; // 1 MB
constexpr std::size_t VARSAYILAN_LOG_YEDEK_SAYISI = 3u;

enum class LogSeviyesi {
    Bilgi = 0,
    Uyari,
    Hata
};

const char* logSeviyeEtiketi(LogSeviyesi seviye) noexcept;

// RAII uyumlu, boyut tabanli donen (log rotation) sistem gunlugu yazicisi.
// Hata aninda istisna firlatmaz ve programi cokertmez.
class SistemGunlugu {
public:
    explicit SistemGunlugu(std::string dosyaYolu = VARSAYILAN_LOG_YOLU,
                           std::uint64_t maksBoyutBayt = VARSAYILAN_LOG_ESIK_BAYT,
                           std::size_t maksYedekSayisi = VARSAYILAN_LOG_YEDEK_SAYISI) noexcept;
    ~SistemGunlugu() noexcept;

    SistemGunlugu(const SistemGunlugu&) = delete;
    SistemGunlugu& operator=(const SistemGunlugu&) = delete;
    SistemGunlugu(SistemGunlugu&& diger) noexcept;
    SistemGunlugu& operator=(SistemGunlugu&& diger) noexcept;

    bool acikMi() const noexcept;
    std::uint64_t mevcutBoyut() const noexcept;
    std::uint64_t maksBoyutBayt() const noexcept;
    std::size_t maksYedekSayisi() const noexcept;
    const std::string& dosyaYolu() const noexcept;

    bool yaz(LogSeviyesi seviye, const std::string& mesaj) noexcept;
    bool bilgi(const std::string& mesaj) noexcept;
    bool uyari(const std::string& mesaj) noexcept;
    bool hata(const std::string& mesaj) noexcept;
    void temizle() noexcept; // flush

private:
    bool klasorVeDosyaAc() noexcept;
    bool rotasyonGerekliMi(std::size_t eklenecekBayt) const noexcept;
    bool rotasyonYap() noexcept;

    std::string dosyaYolu_;
    std::uint64_t maksBoyutBayt_;
    std::size_t maksYedekSayisi_;
    std::uint64_t mevcutBoyut_;
    std::ofstream akis_;
    mutable std::mutex kilit_;
};

} // namespace kampus::log
