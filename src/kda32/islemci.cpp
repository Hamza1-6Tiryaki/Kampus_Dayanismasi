#include "islemci.h"

#include <cstring>
#include <iomanip>
#include <sstream>

namespace kda32 {

TekCevrimIslemci::TekCevrimIslemci()
    : R{},
      bellek{},
      pc(0u),
      calisanKomut(0u),
      durdu(false),
      watchdogTetiklendi(false),
      gecersizBellekErisimi(false),
      program_() {
    Sifirla();
}

void TekCevrimIslemci::Sifirla() {
    std::memset(R, 0, sizeof(R));
    std::memset(bellek, 0, sizeof(bellek));
    pc = 0u;
    calisanKomut = 0u;
    durdu = false;
    watchdogTetiklendi = false;
    gecersizBellekErisimi = false;
}

void TekCevrimIslemci::ProgramYukle(const std::vector<std::uint32_t>& prog) {
    program_ = prog;
    pc = 0u;
    calisanKomut = 0u;
    durdu = false;
    watchdogTetiklendi = false;
    gecersizBellekErisimi = false;
}

bool TekCevrimIslemci::Adim() {
    return Adim(program_);
}

bool TekCevrimIslemci::Adim(const std::vector<std::uint32_t>& prog) {
    if (durdu) {
        return false;
    }
    if (pc >= prog.size()) {
        durdu = true;
        return false;
    }
    if (calisanKomut >= WATCHDOG_LIMIT) {
        watchdogTetiklendi = true;
        durdu = true;
        return false;
    }

    const Kda32Komut k = KomutCoz(prog[pc]);
    if (k.op == Op::HALT) {
        durdu = true;
        return false;
    }

    std::uint32_t sonrakiPc = pc + 1u;
    const std::uint32_t v1 = R[k.rs1];
    const std::uint32_t v2 = R[k.rs2];
    const std::uint32_t vd = R[k.rd];

    switch (k.op) {
        case Op::NOP:
            break;
        case Op::ADD:
            R[k.rd] = v1 + v2;
            break;
        case Op::SUB:
            R[k.rd] = v1 - v2;
            break;
        case Op::AND:
            R[k.rd] = v1 & v2;
            break;
        case Op::OR:
            R[k.rd] = v1 | v2;
            break;
        case Op::XOR:
            R[k.rd] = v1 ^ v2;
            break;
        case Op::SHLI: {
            const std::uint32_t sh = static_cast<std::uint32_t>(k.imm) & 0x1Fu;
            R[k.rd] = v1 << sh;
            break;
        }
        case Op::SHRI: {
            const std::uint32_t sh = static_cast<std::uint32_t>(k.imm) & 0x1Fu;
            R[k.rd] = v1 >> sh;
            break;
        }
        case Op::ADDI:
            R[k.rd] = v1 + static_cast<std::uint32_t>(k.imm);
            break;
        case Op::ANDI:
            R[k.rd] = v1 & (static_cast<std::uint32_t>(k.imm) & 0x3FFFFu);
            break;
        case Op::LW: {
            const std::int32_t adres = static_cast<std::int32_t>(v1) + k.imm;
            if (adres < 0 || adres >= BELLEK_SOZCUK) {
                gecersizBellekErisimi = true;
                durdu = true;
                return false;
            }
            R[k.rd] = bellek[adres];
            break;
        }
        case Op::SW: {
            const std::int32_t adres = static_cast<std::int32_t>(v1) + k.imm;
            if (adres < 0 || adres >= BELLEK_SOZCUK) {
                gecersizBellekErisimi = true;
                durdu = true;
                return false;
            }
            bellek[adres] = vd;
            break;
        }
        case Op::BEQ:
            if (vd == v1) {
                sonrakiPc = static_cast<std::uint32_t>(static_cast<std::int32_t>(pc) + 1 + k.imm);
            }
            break;
        case Op::BNE:
            if (vd != v1) {
                sonrakiPc = static_cast<std::uint32_t>(static_cast<std::int32_t>(pc) + 1 + k.imm);
            }
            break;
        case Op::J:
            sonrakiPc = k.hedef;
            break;
        case Op::PAKETLE:
            // R[rd] = (R[rs1] << 16) | (R[rs2] & 0xFFFFu)
            R[k.rd] = (v1 << 16) | (v2 & 0xFFFFu);
            break;
        case Op::COZ:
            switch (k.imm) {
                case 0: R[k.rd] = (v1 >> 28) & 0x0Fu; break; // kategori
                case 1: R[k.rd] = (v1 >> 24) & 0x0Fu; break; // aciliyet
                case 2: R[k.rd] = (v1 >> 16) & 0xFFu; break; // bina
                case 3: R[k.rd] = (v1 >> 8)  & 0xFFu; break; // donem
                case 4: R[k.rd] =  v1        & 0xFFu; break; // bayrak
                default: R[k.rd] = 0u; break;
            }
            break;
        case Op::ESLES: {
            // Alt 8 bit bayrakta F(A,B,C,D) = B * (A + C * D')
            const bool a = (v1 & 0x01u) != 0u;
            const bool b = (v1 & 0x02u) != 0u;
            const bool c = (v1 & 0x04u) != 0u;
            const bool d = (v1 & 0x08u) != 0u;
            R[k.rd] = (b && (a || (c && !d))) ? 1u : 0u;
            break;
        }
        case Op::ONCELIK: {
            // rs1 = talep paketi, rs2 = destekci paketi
            // max(0, acil*10 + (refakat ? 30 : 0) - |binaT - binaD|)
            const std::int32_t acil = static_cast<std::int32_t>((v1 >> 24) & 0x0Fu);
            const std::int32_t binaT = static_cast<std::int32_t>((v1 >> 16) & 0xFFu);
            const std::int32_t binaD = static_cast<std::int32_t>((v2 >> 16) & 0xFFu);
            const std::int32_t refBonus = ((v1 & 0x40u) != 0u) ? 30 : 0;
            const std::int32_t fark = (binaT >= binaD) ? (binaT - binaD) : (binaD - binaT);
            const std::int32_t ham = acil * 10 + refBonus - fark;
            R[k.rd] = (ham < 0) ? 0u : static_cast<std::uint32_t>(ham);
            break;
        }
        default:
            break;
    }

    R[0] = 0u;
    pc = sonrakiPc;
    ++calisanKomut;
    return true;
}

bool TekCevrimIslemci::Calistir(const std::vector<std::uint32_t>& prog) {
    ProgramYukle(prog);
    while (!durdu) {
        if (!Adim(prog)) {
            break;
        }
    }
    return !watchdogTetiklendi && !gecersizBellekErisimi;
}

std::string TekCevrimIslemci::YazmacDokumu() const {
    std::ostringstream os;
    os << "PC=" << pc << " Calisan=" << calisanKomut
       << (durdu ? " [DURDU]" : " [AKTIF]")
       << (watchdogTetiklendi ? " [WATCHDOG]" : "")
       << (gecersizBellekErisimi ? " [BELLEK_HATASI]" : "") << '\n';
    for (int i = 0; i < YAZMAC_SAYISI; ++i) {
        os << "R" << std::setw(2) << std::left << i << "=0x"
           << std::right << std::hex << std::uppercase << std::setw(8) << std::setfill('0') << R[i]
           << std::dec << std::setfill(' ') << " (" << R[i] << ")";
        if ((i % 4) == 3) {
            os << '\n';
        } else {
            os << "  ";
        }
    }
    return os.str();
}

bool TekCevrimIslemci::AyniMi(const TekCevrimIslemci& a, const TekCevrimIslemci& b) {
    if (std::memcmp(a.R, b.R, sizeof(a.R)) != 0) {
        return false;
    }
    if (std::memcmp(a.bellek, b.bellek, sizeof(a.bellek)) != 0) {
        return false;
    }
    return true;
}

} // namespace kda32
