#ifndef KAMPUS_ASM_ONCELIK_ASM_H
#define KAMPUS_ASM_ONCELIK_ASM_H

#include <cstdint>

namespace kampus::asm_cekirdek {

// Oncelik puani formulu:
// puan = aciliyet * 10 + beklemeGunu + (refakat ? 30 : 0) - |binaTalep - binaDestekci|
// Sonuc negatif ise 0'a kirpilir.
// Dogrulama ornegi: (12, 3, false, 45, 40) -> 118
std::int32_t OncelikPuani_ASM(
    std::int32_t aciliyet,
    std::int32_t beklemeGunu,
    bool refakat,
    std::int32_t binaTalep,
    std::int32_t binaDestekci);

std::int32_t OncelikPuani_CPP(
    std::int32_t aciliyet,
    std::int32_t beklemeGunu,
    bool refakat,
    std::int32_t binaTalep,
    std::int32_t binaDestekci);

// 64-bit ADD/ADC elde bayragi (carry flag) gosterimi: iki 64-bit tam sayiyi toplar.
std::uint64_t ToplamBonus64_ASM(std::uint64_t taban, std::uint64_t eklenecek);
std::uint64_t ToplamBonus64_CPP(std::uint64_t taban, std::uint64_t eklenecek);

} // namespace kampus::asm_cekirdek

#endif // KAMPUS_ASM_ONCELIK_ASM_H
