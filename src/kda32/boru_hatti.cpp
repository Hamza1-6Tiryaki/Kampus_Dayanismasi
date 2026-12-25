#include "boru_hatti.h"

#include <algorithm>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

namespace kda32 {
namespace {

std::string CsvAlan(const std::string& metin) {
    std::string sonuc = "\"";
    for (char karakter : metin) {
        if (karakter == '"') {
            sonuc += "\"\"";
        } else {
            sonuc += karakter;
        }
    }
    sonuc += '"';
    return sonuc;
}

std::string Hucre(const std::string& metin) {
    return metin.empty() ? "-" : metin;
}

bool RegListesindeMi(int reg, const int okunan[2], int adet) {
    for (int i = 0; i < adet; ++i) {
        if (okunan[i] == reg) {
            return true;
        }
    }
    return false;
}

} // namespace

BoruHattiSimulatoru::BoruHattiSimulatoru() {
    Sifirla();
}

void BoruHattiSimulatoru::Sifirla(bool forwardingAcik) {
    std::fill(R_, R_ + YAZMAC_SAYISI, 0u);
    std::fill(bellek_, bellek_ + BELLEK_SOZCUK, 0u);
    program_.clear();
    pc_ = 0u;
    forwardingAcik_ = forwardingAcik;
    ifDurdu_ = false;
    durdu_ = false;
    watchdogTetiklendi_ = false;
    gecersizBellekErisimi_ = false;
    toplamCevrim_ = 0u;
    tamamlananKomut_ = 0u;
    beklemeSayisi_ = 0u;
    forwardingSayisi_ = 0u;
    iptalSayisi_ = 0u;
    simdiki_ = BoruDurumu{};
    sonraki_ = BoruDurumu{};
    zamanUzay_.clear();
    forwardingGunlugu_.clear();
    degisimIzi_.clear();
}

void BoruHattiSimulatoru::ProgramYukle(
    const std::vector<std::uint32_t>& prog,
    bool forwardingAcik) {
    Sifirla(forwardingAcik);
    program_ = prog;
}

bool BoruHattiSimulatoru::CevrimAdimi() {
    if (durdu_) {
        return false;
    }
    if (toplamCevrim_ >= WATCHDOG_LIMIT) {
        watchdogTetiklendi_ = true;
        durdu_ = true;
        return false;
    }

    ++toplamCevrim_;
    sonraki_ = BoruDurumu{};
    CevrimKaydi kayit;
    kayit.cevrim = toplamCevrim_;

    // WB
    if (simdiki_.memwb.gecerli) {
        ++tamamlananKomut_;
        kayit.wbMetin = KomutMetne(simdiki_.memwb.komut.ham);
        if (simdiki_.memwb.yazmacYaz &&
            simdiki_.memwb.hedefReg > 0 &&
            simdiki_.memwb.hedefReg < YAZMAC_SAYISI) {
            const std::uint32_t deger = simdiki_.memwb.bellekten
                ? simdiki_.memwb.bellekVerisi
                : simdiki_.memwb.aluSonuc;
            R_[simdiki_.memwb.hedefReg] = deger;
            degisimIzi_.push_back(
                "cevrim " + std::to_string(toplamCevrim_) +
                ": R" + std::to_string(simdiki_.memwb.hedefReg) +
                " <- " + std::to_string(deger) + " (WB)");
        }
    }
    R_[0] = 0u;

    // MEM
    if (simdiki_.exmem.gecerli) {
        kayit.memMetin = KomutMetne(simdiki_.exmem.komut.ham);
        std::uint32_t bellekVerisi = 0u;
        const bool bellekOku = simdiki_.exmem.bellekOku;
        if (bellekOku) {
            const std::int32_t adres =
                static_cast<std::int32_t>(simdiki_.exmem.aluSonuc);
            if (adres < 0 || adres >= BELLEK_SOZCUK) {
                gecersizBellekErisimi_ = true;
                durdu_ = true;
            } else {
                bellekVerisi = bellek_[adres];
            }
        }
        if (simdiki_.exmem.bellekYaz) {
            const std::int32_t adres =
                static_cast<std::int32_t>(simdiki_.exmem.aluSonuc);
            if (adres < 0 || adres >= BELLEK_SOZCUK) {
                gecersizBellekErisimi_ = true;
                durdu_ = true;
            } else {
                bellek_[adres] = simdiki_.exmem.depoDeger;
                degisimIzi_.push_back(
                    "cevrim " + std::to_string(toplamCevrim_) +
                    ": BELLEK[" + std::to_string(adres) +
                    "] <- " + std::to_string(simdiki_.exmem.depoDeger) +
                    " (SW)");
            }
        }

        sonraki_.memwb.gecerli = true;
        sonraki_.memwb.pc = simdiki_.exmem.pc;
        sonraki_.memwb.komut = simdiki_.exmem.komut;
        sonraki_.memwb.aluSonuc = simdiki_.exmem.aluSonuc;
        sonraki_.memwb.bellekVerisi = bellekVerisi;
        sonraki_.memwb.yazmacYaz = simdiki_.exmem.yazmacYaz;
        sonraki_.memwb.hedefReg = simdiki_.exmem.hedefReg;
        sonraki_.memwb.bellekten = bellekOku;
    }

    // EX
    bool dallanmaAlindi = false;
    std::uint32_t yeniPc = 0u;
    if (simdiki_.idex.gecerli) {
        const Kda32Komut& k = simdiki_.idex.komut;
        std::uint32_t v1 = simdiki_.idex.degerRs1;
        std::uint32_t v2 = simdiki_.idex.degerRs2;
        std::uint32_t vd = simdiki_.idex.degerRd;

        if (forwardingAcik_) {
            const bool okurRs1 =
                k.op != Op::NOP && k.op != Op::J && k.op != Op::HALT;
            const bool okurRs2 =
                k.op == Op::ADD || k.op == Op::SUB || k.op == Op::AND ||
                k.op == Op::OR || k.op == Op::XOR || k.op == Op::PAKETLE ||
                k.op == Op::ONCELIK;
            const bool okurRd =
                k.op == Op::SW || k.op == Op::BEQ || k.op == Op::BNE;

            int okunan[2] = {};
            const int adet = KomutOkur(k, okunan);
            for (int i = 0; i < adet; ++i) {
                const int reg = okunan[i];
                bool iletildi = false;
                std::uint32_t deger = 0u;
                const char* kaynak = nullptr;
                if (simdiki_.exmem.gecerli &&
                    simdiki_.exmem.yazmacYaz &&
                    !simdiki_.exmem.bellekOku &&
                    simdiki_.exmem.hedefReg == reg) {
                    deger = simdiki_.exmem.aluSonuc;
                    kaynak = "EX/MEM -> EX";
                    iletildi = true;
                } else if (simdiki_.memwb.gecerli &&
                           simdiki_.memwb.yazmacYaz &&
                           simdiki_.memwb.hedefReg == reg) {
                    deger = simdiki_.memwb.bellekten
                        ? simdiki_.memwb.bellekVerisi
                        : simdiki_.memwb.aluSonuc;
                    kaynak = "MEM/WB -> EX";
                    iletildi = true;
                }
                if (iletildi) {
                    if (okurRs1 && reg == static_cast<int>(k.rs1)) {
                        v1 = deger;
                    }
                    if (okurRs2 && reg == static_cast<int>(k.rs2)) {
                        v2 = deger;
                    }
                    if (okurRd && reg == static_cast<int>(k.rd)) {
                        vd = deger;
                    }
                    ++forwardingSayisi_;
                    kayit.forwardingOldu = true;
                    forwardingGunlugu_.push_back(
                        "cevrim " + std::to_string(toplamCevrim_) +
                        ": " + kaynak + ", R" + std::to_string(reg) +
                        " = " + std::to_string(deger));
                }
            }
        }

        std::uint32_t aluSonuc = 0u;
        bool bellekOku = false;
        bool bellekYaz = false;
        bool yazmacYaz = KomutYazar(k) > 0;
        int hedefReg = KomutYazar(k);

        switch (k.op) {
            case Op::ADD: aluSonuc = v1 + v2; break;
            case Op::SUB: aluSonuc = v1 - v2; break;
            case Op::AND: aluSonuc = v1 & v2; break;
            case Op::OR: aluSonuc = v1 | v2; break;
            case Op::XOR: aluSonuc = v1 ^ v2; break;
            case Op::SHLI: aluSonuc = v1 << (static_cast<std::uint32_t>(k.imm) & 0x1Fu); break;
            case Op::SHRI: aluSonuc = v1 >> (static_cast<std::uint32_t>(k.imm) & 0x1Fu); break;
            case Op::ADDI: aluSonuc = v1 + static_cast<std::uint32_t>(k.imm); break;
            case Op::ANDI:
                aluSonuc = v1 & (static_cast<std::uint32_t>(k.imm) & 0x3FFFFu);
                break;
            case Op::LW:
                aluSonuc = v1 + static_cast<std::uint32_t>(k.imm);
                bellekOku = true;
                break;
            case Op::SW:
                aluSonuc = v1 + static_cast<std::uint32_t>(k.imm);
                bellekYaz = true;
                yazmacYaz = false;
                hedefReg = -1;
                break;
            case Op::PAKETLE:
                aluSonuc = (v1 << 16) | (v2 & 0xFFFFu);
                break;
            case Op::COZ:
                switch (k.imm) {
                    case 0: aluSonuc = (v1 >> 28) & 0xFu; break;
                    case 1: aluSonuc = (v1 >> 24) & 0xFu; break;
                    case 2: aluSonuc = (v1 >> 16) & 0xFFu; break;
                    case 3: aluSonuc = (v1 >> 8) & 0xFFu; break;
                    case 4: aluSonuc = v1 & 0xFFu; break;
                    default: aluSonuc = 0u; break;
                }
                break;
            case Op::ESLES: {
                const bool a = (v1 & 1u) != 0u;
                const bool b = (v1 & 2u) != 0u;
                const bool c = (v1 & 4u) != 0u;
                const bool d = (v1 & 8u) != 0u;
                aluSonuc = (b && (a || (c && !d))) ? 1u : 0u;
                break;
            }
            case Op::ONCELIK: {
                const std::uint32_t acil = (v1 >> 24) & 0xFu;
                const std::uint32_t binaT = (v1 >> 16) & 0xFFu;
                const std::uint32_t binaD = (v2 >> 16) & 0xFFu;
                const std::uint32_t refBonus = (v1 & 0x40u) ? 30u : 0u;
                const std::uint32_t fark = binaT > binaD
                    ? binaT - binaD
                    : binaD - binaT;
                const std::int64_t ham =
                    static_cast<std::int64_t>(acil * 10u + refBonus) -
                    static_cast<std::int64_t>(fark);
                aluSonuc = ham > 0 ? static_cast<std::uint32_t>(ham) : 0u;
                break;
            }
            case Op::BEQ:
                dallanmaAlindi = vd == v1;
                break;
            case Op::BNE:
                dallanmaAlindi = vd != v1;
                break;
            case Op::J:
                dallanmaAlindi = true;
                break;
            case Op::NOP:
            case Op::HALT:
            default:
                yazmacYaz = false;
                hedefReg = -1;
                break;
        }

        if (dallanmaAlindi) {
            yeniPc = k.op == Op::J
                ? k.hedef
                : static_cast<std::uint32_t>(
                    static_cast<std::int32_t>(simdiki_.idex.pc) + 1 + k.imm);
        }

        sonraki_.exmem.gecerli = true;
        sonraki_.exmem.pc = simdiki_.idex.pc;
        sonraki_.exmem.komut = k;
        sonraki_.exmem.aluSonuc = aluSonuc;
        sonraki_.exmem.depoDeger = vd;
        sonraki_.exmem.yazmacYaz = yazmacYaz;
        sonraki_.exmem.hedefReg = hedefReg;
        sonraki_.exmem.bellekOku = bellekOku;
        sonraki_.exmem.bellekYaz = bellekYaz;
        kayit.exMetin = KomutMetne(k.ham);
        if (kayit.forwardingOldu) {
            kayit.exMetin += " (*)";
        }
    }

    // Hazard, ID ve IF
    if (dallanmaAlindi) {
        kayit.iptalOldu = true;
        if (simdiki_.ifid.gecerli) {
            ++iptalSayisi_;
            kayit.idMetin = KomutMetne(simdiki_.ifid.komut.ham) + " (X)";
        } else if (ifDurdu_) {
            ++iptalSayisi_;
            kayit.idMetin = "HALT (X)";
        }
        if (!ifDurdu_ && pc_ < program_.size()) {
            ++iptalSayisi_;
            kayit.ifMetin = KomutMetne(program_[pc_]) + " (X)";
        }
        sonraki_.ifid.gecerli = false;
        sonraki_.idex.gecerli = false;
        pc_ = yeniPc;
        ifDurdu_ = false;
    } else {
        bool beklemeGerekli = false;
        if (simdiki_.ifid.gecerli) {
            int okunan[2] = {};
            const int adet = KomutOkur(simdiki_.ifid.komut, okunan);
            if (!forwardingAcik_) {
                if (simdiki_.idex.gecerli) {
                    const int yazilan = KomutYazar(simdiki_.idex.komut);
                    if (yazilan > 0 && RegListesindeMi(yazilan, okunan, adet)) {
                        beklemeGerekli = true;
                    }
                }
                if (simdiki_.exmem.gecerli &&
                    simdiki_.exmem.yazmacYaz &&
                    simdiki_.exmem.hedefReg > 0 &&
                    RegListesindeMi(simdiki_.exmem.hedefReg, okunan, adet)) {
                    beklemeGerekli = true;
                }
            } else if (simdiki_.idex.gecerli &&
                       simdiki_.idex.komut.op == Op::LW) {
                const int yazilan = KomutYazar(simdiki_.idex.komut);
                if (yazilan > 0 && RegListesindeMi(yazilan, okunan, adet)) {
                    beklemeGerekli = true;
                }
            }
        }

        if (beklemeGerekli) {
            ++beklemeSayisi_;
            kayit.beklemeOldu = true;
            sonraki_.ifid = simdiki_.ifid;
            sonraki_.idex.gecerli = false;
            kayit.idMetin = KomutMetne(simdiki_.ifid.komut.ham) + " (S)";
            kayit.ifMetin =
                (!ifDurdu_ &&
                 pc_ < program_.size() &&
                 KomutCoz(program_[pc_]).op != Op::HALT)
                    ? KomutMetne(program_[pc_]) + " (S)"
                    : "-";
        } else {
            if (simdiki_.ifid.gecerli) {
                const Kda32Komut& k = simdiki_.ifid.komut;
                sonraki_.idex.gecerli = true;
                sonraki_.idex.pc = simdiki_.ifid.pc;
                sonraki_.idex.komut = k;
                sonraki_.idex.degerRs1 = R_[k.rs1];
                sonraki_.idex.degerRs2 = R_[k.rs2];
                sonraki_.idex.degerRd = R_[k.rd];
                kayit.idMetin = KomutMetne(k.ham);
            }

            if (!ifDurdu_) {
                if (pc_ < program_.size()) {
                    const std::uint32_t kelime = program_[pc_];
                    const Kda32Komut k = KomutCoz(kelime);
                    if (k.op == Op::HALT) {
                        ifDurdu_ = true;
                        kayit.ifMetin = "HALT";
                    } else {
                        sonraki_.ifid.gecerli = true;
                        sonraki_.ifid.pc = pc_;
                        sonraki_.ifid.ham = kelime;
                        sonraki_.ifid.komut = k;
                        kayit.ifMetin = KomutMetne(kelime);
                        ++pc_;
                    }
                } else {
                    ifDurdu_ = true;
                }
            }
        }
    }

    zamanUzay_.push_back(kayit);
    simdiki_ = sonraki_;

    if (ifDurdu_ &&
        !simdiki_.ifid.gecerli &&
        !simdiki_.idex.gecerli &&
        !simdiki_.exmem.gecerli &&
        !simdiki_.memwb.gecerli) {
        durdu_ = true;
        return false;
    }
    return !durdu_;
}

BoruHattiSonuc BoruHattiSimulatoru::SonucAl() const {
    BoruHattiSonuc sonuc;
    std::memcpy(sonuc.R, R_, sizeof(R_));
    std::memcpy(sonuc.bellek, bellek_, sizeof(bellek_));
    sonuc.toplamCevrim = toplamCevrim_;
    sonuc.tamamlananKomut = tamamlananKomut_;
    sonuc.beklemeSayisi = beklemeSayisi_;
    sonuc.forwardingSayisi = forwardingSayisi_;
    sonuc.iptalSayisi = iptalSayisi_;
    sonuc.cpi = tamamlananKomut_ == 0u
        ? 0.0
        : static_cast<double>(toplamCevrim_) /
              static_cast<double>(tamamlananKomut_);
    sonuc.durdu = durdu_;
    sonuc.watchdogTetiklendi = watchdogTetiklendi_;
    sonuc.gecersizBellekErisimi = gecersizBellekErisimi_;
    sonuc.zamanUzay = zamanUzay_;
    sonuc.forwardingGunlugu = forwardingGunlugu_;
    sonuc.degisimIzi = degisimIzi_;
    return sonuc;
}

BoruHattiSonuc BoruHattiSimulatoru::Calistir(
    const std::vector<std::uint32_t>& prog,
    bool forwardingAcik) {
    ProgramYukle(prog, forwardingAcik);
    while (CevrimAdimi()) {
    }
    return SonucAl();
}

BoruHattiSonuc BoruHattiSimulatoru::AdimAdimCalistir(
    const std::vector<std::uint32_t>& prog,
    bool forwardingAcik,
    std::istream& giris,
    std::ostream& cikis) {
    ProgramYukle(prog, forwardingAcik);
    while (!durdu_) {
        const bool devam = CevrimAdimi();
        if (!zamanUzay_.empty()) {
            const CevrimKaydi& kayit = zamanUzay_.back();
            cikis << kayit.cevrim << " | IF: " << Hucre(kayit.ifMetin)
                  << " | ID: " << Hucre(kayit.idMetin)
                  << " | EX: " << Hucre(kayit.exMetin)
                  << " | MEM: " << Hucre(kayit.memMetin)
                  << " | WB: " << Hucre(kayit.wbMetin) << '\n';
        }
        if (!devam) {
            break;
        }

        std::string satir;
        if (!std::getline(giris, satir)) {
            break;
        }
        if (satir == "q" || satir == "Q") {
            break;
        }
        if (satir == "c" || satir == "C") {
            while (CevrimAdimi()) {
            }
            if (!zamanUzay_.empty()) {
                const CevrimKaydi& kayit = zamanUzay_.back();
                cikis << kayit.cevrim << " | IF: " << Hucre(kayit.ifMetin)
                      << " | ID: " << Hucre(kayit.idMetin)
                      << " | EX: " << Hucre(kayit.exMetin)
                      << " | MEM: " << Hucre(kayit.memMetin)
                      << " | WB: " << Hucre(kayit.wbMetin) << '\n';
            }
            break;
        }
    }
    return SonucAl();
}

std::string BoruHattiSimulatoru::ZamanUzayTablosu(
    const BoruHattiSonuc& sonuc,
    std::size_t maksSatir) {
    std::ostringstream cikis;
    cikis << "Cevrim | IF | ID | EX | MEM | WB\n";
    cikis << "-------+----+----+----+-----+---\n";
    const std::size_t adet = std::min(maksSatir, sonuc.zamanUzay.size());
    for (std::size_t i = 0; i < adet; ++i) {
        const CevrimKaydi& kayit = sonuc.zamanUzay[i];
        cikis << std::setw(6) << kayit.cevrim << " | "
              << Hucre(kayit.ifMetin) << " | "
              << Hucre(kayit.idMetin) << " | "
              << Hucre(kayit.exMetin) << " | "
              << Hucre(kayit.memMetin) << " | "
              << Hucre(kayit.wbMetin) << '\n';
    }
    cikis << "Toplam: " << sonuc.toplamCevrim
          << " cevrim, " << sonuc.tamamlananKomut
          << " komut, bekleme=" << sonuc.beklemeSayisi
          << ", forwarding=" << sonuc.forwardingSayisi
          << ", iptal=" << sonuc.iptalSayisi
          << ", CPI=" << std::fixed << std::setprecision(2) << sonuc.cpi;
    return cikis.str();
}

bool BoruHattiSimulatoru::CsvDisaAktar(
    const BoruHattiSonuc& sonuc,
    const std::string& dosyaYolu) {
    std::ofstream dosya(dosyaYolu.c_str(), std::ios::out | std::ios::trunc);
    if (!dosya) {
        return false;
    }
    dosya << "Cevrim,IF,ID,EX,MEM,WB,Bekleme,Forwarding,Iptal\n";
    for (const CevrimKaydi& kayit : sonuc.zamanUzay) {
        dosya << kayit.cevrim << ','
              << CsvAlan(Hucre(kayit.ifMetin)) << ','
              << CsvAlan(Hucre(kayit.idMetin)) << ','
              << CsvAlan(Hucre(kayit.exMetin)) << ','
              << CsvAlan(Hucre(kayit.memMetin)) << ','
              << CsvAlan(Hucre(kayit.wbMetin)) << ','
              << (kayit.beklemeOldu ? 1 : 0) << ','
              << (kayit.forwardingOldu ? 1 : 0) << ','
              << (kayit.iptalOldu ? 1 : 0) << '\n';
    }
    return static_cast<bool>(dosya);
}

std::string BoruHattiSimulatoru::DortSenaryoCpiTablosu(
    const std::vector<std::uint32_t>& orijinalProg,
    const std::vector<std::uint32_t>& optimizeProg) {
    struct Senaryo {
        const char* ad;
        const std::vector<std::uint32_t>* program;
        bool forwarding;
    };
    const Senaryo senaryolar[] = {
        {"fwd=0/opt=0", &orijinalProg, false},
        {"fwd=0/opt=1", &optimizeProg, false},
        {"fwd=1/opt=0", &orijinalProg, true},
        {"fwd=1/opt=1", &optimizeProg, true}
    };

    std::ostringstream cikis;
    cikis << "Senaryo | Komut | Bekleme | Cevrim | CPI\n";
    cikis << "--------+-------+---------+--------+----\n";
    for (const Senaryo& senaryo : senaryolar) {
        BoruHattiSimulatoru simulator;
        const BoruHattiSonuc sonuc =
            simulator.Calistir(*senaryo.program, senaryo.forwarding);
        cikis << senaryo.ad << " | "
              << sonuc.tamamlananKomut << " | "
              << sonuc.beklemeSayisi << " | "
              << sonuc.toplamCevrim << " | "
              << std::fixed << std::setprecision(2) << sonuc.cpi << '\n';
    }
    return cikis.str();
}

bool BoruHattiSimulatoru::BoruHattiAyniMi(
    const BoruHattiSonuc& bh,
    const TekCevrimIslemci& ref) {
    return std::memcmp(bh.R, ref.R, sizeof(bh.R)) == 0 &&
           std::memcmp(bh.bellek, ref.bellek, sizeof(bh.bellek)) == 0;
}

} // namespace kda32
