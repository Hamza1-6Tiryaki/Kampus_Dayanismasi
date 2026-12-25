#ifndef KAMPUS_ASM_MUX_SAYAC_ASM_H
#define KAMPUS_ASM_MUX_SAYAC_ASM_H

#include <cstdint>
#include "../ortak/turler.h"

namespace kampus::asm_cekirdek {

// Uygulama Komut Kelimesi (32-bit):
// OPCODE [31:28] | OGR_ID [27:16] | KAYNAK_ID [15:4] | DURUM [3:0]
std::uint32_t KomutPaketle_ASM(
    std::uint8_t opcode,
    std::uint16_t ogrId,
    std::uint16_t kaynakId,
    std::uint8_t durum);

std::uint32_t KomutPaketle_CPP(
    std::uint8_t opcode,
    std::uint16_t ogrId,
    std::uint16_t kaynakId,
    std::uint8_t durum);

UygulamaKomutAlanlari KomutCoz_ASM(std::uint32_t komut);
UygulamaKomutAlanlari KomutCoz_CPP(std::uint32_t komut);

// 2-1 MUX (CMP / JE / JMP) — sec==0 ise a, degilse b
std::uint32_t Mux2_ASM(std::uint32_t a, std::uint32_t b, std::uint8_t sec);
std::uint32_t Mux2_CPP(std::uint32_t a, std::uint32_t b, std::uint8_t sec);

// 1-4 DEMUX (CMP / JE / JMP) — girisi sec (0..3) kanalina yonlendirir, digerlerini 0 yapar.
void Demux4_ASM(std::uint32_t giris, std::uint8_t sec, std::uint32_t cikis[4]);
void Demux4_CPP(std::uint32_t giris, std::uint8_t sec, std::uint32_t cikis[4]);

// Opcode -> islem kodu/kanal eslemesi (MUX/DEMUX yonlendirme).
// Gecersiz opcode (11..15) icin -1 doner.
std::int32_t OpcodeYonlendir_ASM(std::uint8_t opcode);
std::int32_t OpcodeYonlendir_CPP(std::uint8_t opcode);

// Durum kodunu metne cevirir (00 musait, 01 odunc verildi, 10 teslim edildi).
const char* DurumAdi(std::uint8_t durum);
const char* OpcodeAdi(std::uint8_t opcode);

// Flip-Flop tarzi ASM INC / DEC sayaclar
void SayacArtir_ASM(std::uint32_t& sayac);
void SayacAzalt_ASM(std::uint32_t& sayac); // 0'in altina inmez (doyumlu azaltma)

struct IslemSayaclari {
    std::uint32_t toplamTalep;
    std::uint32_t aktifOdunc;
    std::uint32_t toplamTeslim;
    std::uint32_t toplamEslesme;
    std::uint32_t geriAlSayisi;
};

void SayaclariSifirla(IslemSayaclari& s);
void SayacGuncelle_ASM(IslemSayaclari& s, std::uint8_t opcode);
void SayacGuncelle_CPP(IslemSayaclari& s, std::uint8_t opcode);

} // namespace kampus::asm_cekirdek

#endif // KAMPUS_ASM_MUX_SAYAC_ASM_H
