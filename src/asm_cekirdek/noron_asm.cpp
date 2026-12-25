#include "noron_asm.h"

namespace kampus::asm_cekirdek {

std::int32_t NoronTopla_ASM(const std::int8_t* girdi, const std::int8_t* agirlik, std::int32_t adet, std::int32_t bias) {
    std::int32_t sonuc = 0;
    __asm {
        push ebx
        push esi
        push edi
        mov  esi, girdi
        mov  edi, agirlik
        mov  ecx, adet
        mov  edx, bias
        test ecx, ecx
        jle  bitti
    dongu:
        movsx eax, byte ptr [esi]
        movsx ebx, byte ptr [edi]
        imul eax, ebx
        add  edx, eax
        inc  esi
        inc  edi
        dec  ecx
        jnz  dongu
    bitti:
        mov  sonuc, edx
        pop  edi
        pop  esi
        pop  ebx
    }
    return sonuc;
}

std::int32_t NoronTopla_CPP(const std::int8_t* girdi, const std::int8_t* agirlik, std::int32_t adet, std::int32_t bias) {
    std::int32_t t = bias;
    for (std::int32_t i = 0; i < adet; ++i) t += static_cast<std::int32_t>(girdi[i]) * static_cast<std::int32_t>(agirlik[i]);
    return t;
}

std::uint32_t OrtakSaat_ASM(std::uint32_t a, std::uint32_t b) {
    std::uint32_t sonuc = 0u;
    __asm {
        mov  eax, a
        and  eax, b
        xor  ecx, ecx
    say:
        test eax, eax
        jz   tamam
        shr  eax, 1          // dusuk bit elde bayragina
        adc  ecx, 0
        jmp  say
    tamam:
        mov  sonuc, ecx
    }
    return sonuc;
}

std::uint32_t OrtakSaat_CPP(std::uint32_t a, std::uint32_t b) {
    std::uint32_t m = a & b, n = 0u;
    for (; m != 0u; m >>= 1) n += m & 1u;
    return n;
}

} // namespace kampus::asm_cekirdek
