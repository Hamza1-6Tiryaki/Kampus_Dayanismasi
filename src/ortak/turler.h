#ifndef KAMPUS_ORTAK_TURLER_H
#define KAMPUS_ORTAK_TURLER_H

#include <cstdint>

#if !defined(_M_IX86)
#error "Bu proje yalnizca MSVC Win32 (x86) platformunda derlenmelidir (satir ici __asm gereksinimi)."
#endif

namespace kampus {

// 32-bit Veri Paketi (EAX) Bit Haritasi:
// [31:28] Kategori (4 bit) | [27:24] Aciliyet (4 bit) | [23:16] Bina (8 bit)
// [15:8]  Donem/Kredi/Miktar (8 bit, AH) | [7:0] Bayraklar (8 bit, AL)
constexpr std::uint32_t PAKET_KATEGORI_KAYDIRMA = 28u;
constexpr std::uint32_t PAKET_ACILIYET_KAYDIRMA = 24u;
constexpr std::uint32_t PAKET_BINA_KAYDIRMA     = 16u;
constexpr std::uint32_t PAKET_DONEM_KAYDIRMA    = 8u;
constexpr std::uint32_t PAKET_BAYRAK_KAYDIRMA   = 0u;

constexpr std::uint32_t PAKET_KATEGORI_MASKESI  = 0xF0000000u;
constexpr std::uint32_t PAKET_ACILIYET_MASKESI  = 0x0F000000u;
constexpr std::uint32_t PAKET_BINA_MASKESI      = 0x00FF0000u;
constexpr std::uint32_t PAKET_DONEM_MASKESI     = 0x0000FF00u;
constexpr std::uint32_t PAKET_BAYRAK_MASKESI    = 0x000000FFu;

// AL (Bit 7-0) Ogrenci Yetkinlik ve Uygunluk Bayraklari
constexpr std::uint8_t BAYRAK_A         = 0x01u; // Bit 0: Ayni fakulte/bolge
constexpr std::uint8_t BAYRAK_B         = 0x02u; // Bit 1: Ders/materyal yetkinligi
constexpr std::uint8_t BAYRAK_C         = 0x04u; // Bit 2: Bos saat uyumu
constexpr std::uint8_t BAYRAK_D         = 0x08u; // Bit 3: Destekcinin o gun sinavi/teslimi var
constexpr std::uint8_t BAYRAK_UST_DONEM = 0x10u; // Bit 4: Ust donem
constexpr std::uint8_t BAYRAK_LAB_YETKI = 0x20u; // Bit 5: Lab yetkisi
constexpr std::uint8_t BAYRAK_REFAKAT   = 0x40u; // Bit 6: Engelsiz refakat gerekli (0x40)
constexpr std::uint8_t BAYRAK_REZERVE   = 0x80u; // Bit 7: Rezerve / bos

// Uygulama Komut Kelimesi (32-bit):
// OPCODE [31:28] | OGR_ID [27:16] | KAYNAK_ID [15:4] | DURUM [3:0]
constexpr std::uint32_t KOMUT_OPCODE_KAYDIRMA    = 28u;
constexpr std::uint32_t KOMUT_OGR_ID_KAYDIRMA    = 16u;
constexpr std::uint32_t KOMUT_KAYNAK_ID_KAYDIRMA = 4u;
constexpr std::uint32_t KOMUT_DURUM_KAYDIRMA     = 0u;

constexpr std::uint32_t KOMUT_OPCODE_MASKESI     = 0xF0000000u;
constexpr std::uint32_t KOMUT_OGR_ID_MASKESI     = 0x0FFF0000u;
constexpr std::uint32_t KOMUT_KAYNAK_ID_MASKESI  = 0x0000FFF0u;
constexpr std::uint32_t KOMUT_DURUM_MASKESI      = 0x0000000Fu;
constexpr std::uint32_t KOMUT_DURUM_ALT2_MASKESI = 0x00000003u;

enum class UygulamaOpcode : std::uint8_t {
    TALEP_EKLE = 0,
    ESLESTIR   = 1,
    GERI_AL    = 2,
    ARA        = 3,
    KAYDET     = 4,
    YUKLE      = 5,
    ISTATISTIK = 6,
    ONER         = 7,   // adaylari puanla, en iyi ucu listele
    GERIBILDIRIM = 8,   // DURUM: 0 ret, 1 yarida kaldi, 2 tamamlandi
    EGIT         = 9,
    MODEL_GERI   = 10
};

enum class KaynakDurumu : std::uint8_t {
    MUSAIT        = 0, // 00
    ODUNC_VERILDI = 1, // 01
    TESLIM_EDILDI = 2, // 10
    ONERILDI      = 3  // 11
};

// Ortak mimari sabitleri
constexpr std::uint32_t L1_SATIR_SAYISI     = 16u;
constexpr std::uint32_t L1_INDEKS_MASKESI   = 0x0Fu;
constexpr std::uint32_t L1_ETIKET_KAYDIRMA  = 4u;
constexpr std::uint32_t HASH_TABLO_BOYUTU   = 101u;
constexpr std::uint32_t MAX_KAMPUS_DUGUM    = 256u;
constexpr std::uint32_t KALICILIK_IMZA      = 0x4B444131u; // "KDA1"
constexpr std::uint32_t KALICILIK_SURUM     = 1u;

struct PaketVerisi {
    std::uint8_t kategori; // 0..15
    std::uint8_t aciliyet; // 0..15 (pratikte 1..15)
    std::uint8_t bina;     // 0..255
    std::uint8_t donem;    // 0..255
    std::uint8_t bayrak;   // 0..255
};

struct UygulamaKomutAlanlari {
    std::uint8_t  opcode;    // 0..15 (gecerli: 0..6)
    std::uint16_t ogrId;     // 0..4095
    std::uint16_t kaynakId;  // 0..4095
    std::uint8_t  durum;     // 0..15 (alt 2 bit: 00/01/10)
};

} // namespace kampus

#endif // KAMPUS_ORTAK_TURLER_H
