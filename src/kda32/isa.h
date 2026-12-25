#ifndef KAMPUS_KDA32_ISA_H
#define KAMPUS_KDA32_ISA_H

#include <cstdint>
#include <sstream>
#include <string>

namespace kda32 {

// KDA-32 Mimari Sabitleri
constexpr int           YAZMAC_SAYISI       = 16;      // R0..R15 (R0 daima 0)
constexpr int           BELLEK_SOZCUK       = 1024;    // 1024 x 32-bit ayri veri bellegi
constexpr std::uint64_t WATCHDOG_LIMIT      = 100000u; // Sonsuz dongu korumasi

// HALT_SAYIM_KURALI:
// HALT komutu program sonlandirici isaretcidir; tamamlanan is komutu sayisina (N)
// ve dallanmasiz n+4 cevrim hesabina dahil edilmez. Boylece 6 komutluk referans
// zincirde N=6, 16->12->11->10 cevrim ve CPI 2.67->2.00->1.83->1.67 birebir tutar.
constexpr bool HALT_IS_KOMUTU_SAYILIR = false;

enum class Op : std::uint8_t {
    NOP     = 0x00,
    ADD     = 0x01,
    SUB     = 0x02,
    AND     = 0x03,
    OR      = 0x04,
    XOR     = 0x05,
    SHLI    = 0x06,
    SHRI    = 0x07,
    ADDI    = 0x08,
    ANDI    = 0x09,
    LW      = 0x0A,
    SW      = 0x0B,
    BEQ     = 0x0C,
    BNE     = 0x0D,
    J       = 0x0E,
    HALT    = 0x0F,
    PAKETLE = 0x10,
    COZ     = 0x11,
    ESLES   = 0x12,
    ONCELIK = 0x13
};

struct Kda32Komut {
    Op            op    = Op::NOP;
    std::uint8_t  rd    = 0u;
    std::uint8_t  rs1   = 0u;
    std::uint8_t  rs2   = 0u;
    std::int32_t  imm   = 0;
    std::uint32_t hedef = 0u;
    std::uint32_t ham   = 0u;
};

// R-tipi: OP [31:26] | RD [25:22] | RS1 [21:18] | RS2 [17:14] | bos [13:0]
inline std::uint32_t KodlaR(Op op, std::uint8_t rd, std::uint8_t rs1, std::uint8_t rs2) {
    return ((static_cast<std::uint32_t>(op)  & 0x3Fu) << 26) |
           ((static_cast<std::uint32_t>(rd)  & 0x0Fu) << 22) |
           ((static_cast<std::uint32_t>(rs1) & 0x0Fu) << 18) |
           ((static_cast<std::uint32_t>(rs2) & 0x0Fu) << 14);
}

// I-tipi: OP [31:26] | RD [25:22] | RS1 [21:18] | IMM [17:0] (isaretli 18-bit)
inline std::uint32_t KodlaI(Op op, std::uint8_t rd, std::uint8_t rs1, std::int32_t imm) {
    return ((static_cast<std::uint32_t>(op)  & 0x3Fu) << 26) |
           ((static_cast<std::uint32_t>(rd)  & 0x0Fu) << 22) |
           ((static_cast<std::uint32_t>(rs1) & 0x0Fu) << 18) |
           (static_cast<std::uint32_t>(imm) & 0x3FFFFu);
}

// J-tipi: OP [31:26] | HEDEF [25:0]
inline std::uint32_t KodlaJ(Op op, std::uint32_t hedef) {
    return ((static_cast<std::uint32_t>(op) & 0x3Fu) << 26) |
           (hedef & 0x03FFFFFFu);
}

// 32-bit KDA-32 komutunu tum alanlarina cozer (18-bit isaretli IMM sign-extend dahil).
inline Kda32Komut KomutCoz(std::uint32_t w) {
    Kda32Komut k{};
    k.ham   = w;
    k.op    = static_cast<Op>((w >> 26) & 0x3Fu);
    k.rd    = static_cast<std::uint8_t>((w >> 22) & 0x0Fu);
    k.rs1   = static_cast<std::uint8_t>((w >> 18) & 0x0Fu);
    k.rs2   = static_cast<std::uint8_t>((w >> 14) & 0x0Fu);
    k.imm   = static_cast<std::int32_t>(w << 14) >> 14;
    k.hedef = w & 0x03FFFFFFu;
    return k;
}

inline bool KomutDallanmaMi(Op op) {
    return op == Op::BEQ || op == Op::BNE || op == Op::J;
}

inline bool KomutBellekOkuMu(Op op) {
    return op == Op::LW;
}

inline bool KomutBellekYazMu(Op op) {
    return op == Op::SW;
}

// Komutun yazdigi yazmaci doner (-1 veya 1..15).
// R0 yazilamaz (donanimda 0), BEQ/BNE/SW/J/HALT/NOP yazmaz.
inline int KomutYazar(const Kda32Komut& k) {
    switch (k.op) {
        case Op::NOP:
        case Op::SW:
        case Op::BEQ:
        case Op::BNE:
        case Op::J:
        case Op::HALT:
            return -1;
        default:
            return (k.rd == 0u) ? -1 : static_cast<int>(k.rd);
    }
}

// Komutun okudugu kaynak yazmaclari okunan[0..1] dizisine doldurur ve adedi (0..2) doner.
// R0 gercek veri bagimliligi olusturmadigi icin listeye eklenmez.
inline int KomutOkur(const Kda32Komut& k, int okunan[2]) {
    int adet = 0;
    auto ekle = [&](std::uint8_t reg) {
        if (reg == 0u) {
            return;
        }
        if (adet == 1 && okunan[0] == static_cast<int>(reg)) {
            return;
        }
        if (adet < 2) {
            okunan[adet++] = static_cast<int>(reg);
        }
    };

    switch (k.op) {
        case Op::NOP:
        case Op::J:
        case Op::HALT:
            break;
        case Op::ADD:
        case Op::SUB:
        case Op::AND:
        case Op::OR:
        case Op::XOR:
        case Op::PAKETLE:
        case Op::ONCELIK:
            ekle(k.rs1);
            ekle(k.rs2);
            break;
        case Op::SHLI:
        case Op::SHRI:
        case Op::ADDI:
        case Op::ANDI:
        case Op::LW:
        case Op::COZ:
        case Op::ESLES:
            ekle(k.rs1);
            break;
        case Op::SW:
        case Op::BEQ:
        case Op::BNE:
            ekle(k.rd);
            ekle(k.rs1);
            break;
        default:
            break;
    }
    return adet;
}

inline const char* OpAdi(Op op) {
    switch (op) {
        case Op::NOP:     return "NOP";
        case Op::ADD:     return "ADD";
        case Op::SUB:     return "SUB";
        case Op::AND:     return "AND";
        case Op::OR:      return "OR";
        case Op::XOR:     return "XOR";
        case Op::SHLI:    return "SHLI";
        case Op::SHRI:    return "SHRI";
        case Op::ADDI:    return "ADDI";
        case Op::ANDI:    return "ANDI";
        case Op::LW:      return "LW";
        case Op::SW:      return "SW";
        case Op::BEQ:     return "BEQ";
        case Op::BNE:     return "BNE";
        case Op::J:       return "J";
        case Op::HALT:    return "HALT";
        case Op::PAKETLE: return "PAKETLE";
        case Op::COZ:     return "COZ";
        case Op::ESLES:   return "ESLES";
        case Op::ONCELIK: return "ONCELIK";
        default:          return "BILINMIYOR";
    }
}

inline std::string KomutMetne(std::uint32_t w) {
    const Kda32Komut k = KomutCoz(w);
    std::ostringstream os;
    os << OpAdi(k.op);
    switch (k.op) {
        case Op::NOP:
        case Op::HALT:
            break;
        case Op::J:
            os << " " << k.hedef;
            break;
        case Op::ADD:
        case Op::SUB:
        case Op::AND:
        case Op::OR:
        case Op::XOR:
        case Op::PAKETLE:
        case Op::ONCELIK:
            os << " R" << static_cast<int>(k.rd)
               << ", R" << static_cast<int>(k.rs1)
               << ", R" << static_cast<int>(k.rs2);
            break;
        case Op::ESLES:
            os << " R" << static_cast<int>(k.rd)
               << ", R" << static_cast<int>(k.rs1);
            break;
        case Op::SHLI:
        case Op::SHRI:
        case Op::ADDI:
        case Op::ANDI:
        case Op::COZ:
        case Op::BEQ:
        case Op::BNE:
            os << " R" << static_cast<int>(k.rd)
               << ", R" << static_cast<int>(k.rs1)
               << ", " << k.imm;
            break;
        case Op::LW:
        case Op::SW:
            os << " R" << static_cast<int>(k.rd)
               << ", " << k.imm << "(R" << static_cast<int>(k.rs1) << ")";
            break;
        default:
            break;
    }
    return os.str();
}

} // namespace kda32

#endif // KAMPUS_KDA32_ISA_H
