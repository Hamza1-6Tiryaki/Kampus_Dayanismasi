#ifndef KAMPUS_NORON_ASM_H
#define KAMPUS_NORON_ASM_H
#include <cstdint>
namespace kampus::asm_cekirdek {
// bias + toplam(girdi[i] * agirlik[i]); int8 x int8 -> int32. adet <= 0 ise bias doner.
std::int32_t NoronTopla_ASM(const std::int8_t* girdi, const std::int8_t* agirlik, std::int32_t adet, std::int32_t bias);
std::int32_t NoronTopla_CPP(const std::int8_t* girdi, const std::int8_t* agirlik, std::int32_t adet, std::int32_t bias);
// Iki 32 bitlik maskenin ortak 1 bitlerinin sayisi (AND + SHR + ADC).
std::uint32_t OrtakSaat_ASM(std::uint32_t a, std::uint32_t b);
std::uint32_t OrtakSaat_CPP(std::uint32_t a, std::uint32_t b);
} // namespace kampus::asm_cekirdek
#endif
