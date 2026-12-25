#include "oncelik_asm.h"

#include <cstdlib>

namespace kampus::asm_cekirdek {

std::int32_t OncelikPuani_ASM(
    std::int32_t aciliyet,
    std::int32_t beklemeGunu,
    bool refakat,
    std::int32_t binaTalep,
    std::int32_t binaDestekci) {
    const std::int32_t refakatBonus = refakat ? 30 : 0;
    std::int32_t sonuc = 0;

    __asm {
        push ebx

        // EAX = aciliyet * 10
        mov  eax, aciliyet
        imul eax, 10

        // EAX += beklemeGunu + refakatBonus
        add  eax, beklemeGunu
        add  eax, refakatBonus

        // EBX = |binaTalep - binaDestekci|
        mov  ebx, binaTalep
        sub  ebx, binaDestekci
        jns  mutlak_tamam
        neg  ebx

    mutlak_tamam:
        sub  eax, ebx

        // Negatif sonuc 0'a kirpilir.
        test eax, eax
        jns  sonuc_hazir
        xor  eax, eax

    sonuc_hazir:
        mov  sonuc, eax
        pop  ebx
    }

    return sonuc;
}

std::int32_t OncelikPuani_CPP(
    std::int32_t aciliyet,
    std::int32_t beklemeGunu,
    bool refakat,
    std::int32_t binaTalep,
    std::int32_t binaDestekci) {
    const std::int32_t fark = (binaTalep >= binaDestekci)
        ? (binaTalep - binaDestekci)
        : (binaDestekci - binaTalep);
    const std::int32_t ham = aciliyet * 10 + beklemeGunu + (refakat ? 30 : 0) - fark;
    return (ham < 0) ? 0 : ham;
}

std::uint64_t ToplamBonus64_ASM(std::uint64_t taban, std::uint64_t eklenecek) {
    const std::uint32_t tLow  = static_cast<std::uint32_t>(taban & 0xFFFFFFFFu);
    const std::uint32_t tHigh = static_cast<std::uint32_t>(taban >> 32);
    const std::uint32_t eLow  = static_cast<std::uint32_t>(eklenecek & 0xFFFFFFFFu);
    const std::uint32_t eHigh = static_cast<std::uint32_t>(eklenecek >> 32);

    std::uint32_t rLow = 0;
    std::uint32_t rHigh = 0;

    __asm {
        mov eax, tLow
        mov edx, tHigh
        add eax, eLow
        adc edx, eHigh
        mov rLow, eax
        mov rHigh, edx
    }

    return (static_cast<std::uint64_t>(rHigh) << 32) | static_cast<std::uint64_t>(rLow);
}

std::uint64_t ToplamBonus64_CPP(std::uint64_t taban, std::uint64_t eklenecek) {
    return taban + eklenecek;
}

} // namespace kampus::asm_cekirdek
