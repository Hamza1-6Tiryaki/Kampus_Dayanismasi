#ifndef KAMPUS_KDA32_ISLEMCI_H
#define KAMPUS_KDA32_ISLEMCI_H

#include <cstdint>
#include <string>
#include <vector>

#include "isa.h"

namespace kda32 {

// KDA-32 Tek Cevrimli Referans Yorumlayici (Golden Reference)
// Ayri komut ve veri bellegi, 16 yazmac (R0=0), 100.000 komut watchdog siniri.
class TekCevrimIslemci {
public:
    std::uint32_t R[YAZMAC_SAYISI];
    std::uint32_t bellek[BELLEK_SOZCUK];
    std::uint32_t pc;
    std::uint64_t calisanKomut;
    bool durdu;
    bool watchdogTetiklendi;
    bool gecersizBellekErisimi;

    TekCevrimIslemci();

    void Sifirla();
    void ProgramYukle(const std::vector<std::uint32_t>& prog);

    // Tek bir komutu calistirir. Islemci devam ediyorsa true, durduysa false doner.
    bool Adim();
    bool Adim(const std::vector<std::uint32_t>& prog);

    // Programi HALT veya watchdog limitine kadar calistirir.
    // Normal HALT ile durduysa true, watchdog/hata olduysa false doner.
    bool Calistir(const std::vector<std::uint32_t>& prog);

    std::string YazmacDokumu() const;

    static bool AyniMi(const TekCevrimIslemci& a, const TekCevrimIslemci& b);

private:
    std::vector<std::uint32_t> program_;
};

} // namespace kda32

#endif // KAMPUS_KDA32_ISLEMCI_H
