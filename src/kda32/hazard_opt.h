#ifndef KAMPUS_KDA32_HAZARD_OPT_H
#define KAMPUS_KDA32_HAZARD_OPT_H

#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#include "isa.h"

namespace kda32 {

enum class HazardTipi : std::uint8_t {
    RAW = 0,
    WAR,
    WAW,
    KONTROL
};

struct HazardKaydi {
    HazardTipi tip = HazardTipi::RAW;
    int ureticiSatir = -1;
    int tuketiciSatir = -1;
    int yazmac = -1;
    int mesafe = 0;
    int bekleme = 0;
    std::string aciklama;
};

struct HazardRaporu {
    std::vector<HazardKaydi> kayitlar;
    int isKomutSayisi = 0;
    int rawSayisi = 0;
    int warSayisi = 0;
    int wawSayisi = 0;
    int kontrolSayisi = 0;
    int yapisalSayisi = 0;
    std::string yapisalGerekce;
    int toplamBekleme = 0;
    int tahminiCevrim = 0;
    double tahminiCpi = 0.0;
    bool forwardingAcik = false;
    bool dallanmaIceriyor = false;
};

const char* HazardTipiAdi(HazardTipi tip);

// Program uzerinde RAW, WAR, WAW ve Kontrol tehlikelerini tespit eder;
// dallanmasiz bloklarda 5 asamali boru hatti cevrim ve bekleme tahminini hesaplar.
HazardRaporu HazardAnalizEt(const std::vector<std::uint32_t>& prog,
                            bool forwardingAcik = false);

std::string HazardRaporuMetne(const HazardRaporu& rapor);
void HazardRaporuYazdir(const HazardRaporu& rapor, std::ostream& os = std::cout);

// Temel Blok -> DAG -> Liste Cizelgeleme optimizer'i.
// oluYazmaTemizle == true ise yalnizca dallanmasiz programlarda okunmadan
// ustune yazilan (SW/BEQ/BNE/J/HALT haric) olu yazma komutlarini temizler.
std::vector<std::uint32_t> OptimizeEt(const std::vector<std::uint32_t>& prog,
                                      bool oluYazmaTemizle = false);

std::string OnceSonraTablosuMetne(const std::vector<std::uint32_t>& onceki,
                                  const std::vector<std::uint32_t>& sonraki,
                                  bool forwardingAcik = false);

void OnceSonraTablosuYazdir(const std::vector<std::uint32_t>& onceki,
                            const std::vector<std::uint32_t>& sonraki,
                            bool forwardingAcik = false,
                            std::ostream& os = std::cout);

} // namespace kda32

#endif // KAMPUS_KDA32_HAZARD_OPT_H
