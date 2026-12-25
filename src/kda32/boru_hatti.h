#ifndef KAMPUS_KDA32_BORU_HATTI_H
#define KAMPUS_KDA32_BORU_HATTI_H

#include "isa.h"
#include "islemci.h"

#include <cstddef>
#include <cstdint>
#include <istream>
#include <ostream>
#include <string>
#include <vector>

namespace kda32 {

struct LatchIFID {
    bool gecerli = false;
    std::uint32_t pc = 0u;
    std::uint32_t ham = 0u;
    Kda32Komut komut{};
};

struct LatchIDEX {
    bool gecerli = false;
    std::uint32_t pc = 0u;
    Kda32Komut komut{};
    std::uint32_t degerRs1 = 0u;
    std::uint32_t degerRs2 = 0u;
    std::uint32_t degerRd = 0u;
};

struct LatchEXMEM {
    bool gecerli = false;
    std::uint32_t pc = 0u;
    Kda32Komut komut{};
    std::uint32_t aluSonuc = 0u;
    std::uint32_t depoDeger = 0u;
    bool yazmacYaz = false;
    int hedefReg = -1;
    bool bellekOku = false;
    bool bellekYaz = false;
};

struct LatchMEMWB {
    bool gecerli = false;
    std::uint32_t pc = 0u;
    Kda32Komut komut{};
    std::uint32_t aluSonuc = 0u;
    std::uint32_t bellekVerisi = 0u;
    bool yazmacYaz = false;
    int hedefReg = -1;
    bool bellekten = false;
};

struct CevrimKaydi {
    std::uint64_t cevrim = 0u;
    std::string ifMetin;
    std::string idMetin;
    std::string exMetin;
    std::string memMetin;
    std::string wbMetin;
    bool beklemeOldu = false;
    bool forwardingOldu = false;
    bool iptalOldu = false;
};

struct BoruHattiSonuc {
    std::uint32_t R[YAZMAC_SAYISI];
    std::uint32_t bellek[BELLEK_SOZCUK];
    std::uint64_t toplamCevrim = 0u;
    std::uint64_t tamamlananKomut = 0u;
    std::uint64_t beklemeSayisi = 0u;
    std::uint64_t forwardingSayisi = 0u;
    std::uint64_t iptalSayisi = 0u;
    double cpi = 0.0;
    bool durdu = false;
    bool watchdogTetiklendi = false;
    bool gecersizBellekErisimi = false;
    std::vector<CevrimKaydi> zamanUzay;
    std::vector<std::string> forwardingGunlugu;
    std::vector<std::string> degisimIzi;

    BoruHattiSonuc() : R{}, bellek{} {}
};

class BoruHattiSimulatoru {
public:
    BoruHattiSimulatoru();

    void Sifirla(bool forwardingAcik = true);
    void ProgramYukle(const std::vector<std::uint32_t>& prog, bool forwardingAcik = true);
    bool CevrimAdimi();
    BoruHattiSonuc Calistir(const std::vector<std::uint32_t>& prog, bool forwardingAcik = true);
    BoruHattiSonuc AdimAdimCalistir(
        const std::vector<std::uint32_t>& prog,
        bool forwardingAcik,
        std::istream& giris,
        std::ostream& cikis);
    BoruHattiSonuc SonucAl() const;

    static std::string ZamanUzayTablosu(
        const BoruHattiSonuc& sonuc,
        std::size_t maksSatir = 30u);
    static bool CsvDisaAktar(
        const BoruHattiSonuc& sonuc,
        const std::string& dosyaYolu);
    static std::string DortSenaryoCpiTablosu(
        const std::vector<std::uint32_t>& orijinalProg,
        const std::vector<std::uint32_t>& optimizeProg);
    static bool BoruHattiAyniMi(
        const BoruHattiSonuc& bh,
        const TekCevrimIslemci& ref);

private:
    std::uint32_t R_[YAZMAC_SAYISI];
    std::uint32_t bellek_[BELLEK_SOZCUK];
    std::vector<std::uint32_t> program_;
    std::uint32_t pc_ = 0u;
    bool forwardingAcik_ = true;
    bool ifDurdu_ = false;
    bool durdu_ = false;
    bool watchdogTetiklendi_ = false;
    bool gecersizBellekErisimi_ = false;
    std::uint64_t toplamCevrim_ = 0u;
    std::uint64_t tamamlananKomut_ = 0u;
    std::uint64_t beklemeSayisi_ = 0u;
    std::uint64_t forwardingSayisi_ = 0u;
    std::uint64_t iptalSayisi_ = 0u;

    struct BoruDurumu {
        LatchIFID ifid;
        LatchIDEX idex;
        LatchEXMEM exmem;
        LatchMEMWB memwb;
    };

    BoruDurumu simdiki_{};
    BoruDurumu sonraki_{};
    std::vector<CevrimKaydi> zamanUzay_;
    std::vector<std::string> forwardingGunlugu_;
    std::vector<std::string> degisimIzi_;
};

} // namespace kda32

#endif // KAMPUS_KDA32_BORU_HATTI_H
