#include "paket_asm.h"

namespace kampus::asm_cekirdek {

std::uint32_t Paketle_ASM(
    std::uint8_t kategori,
    std::uint8_t aciliyet,
    std::uint8_t bina,
    std::uint8_t donem,
    std::uint8_t bayrak) {
    std::uint32_t sonuc = 0;
    const std::uint32_t uKat    = static_cast<std::uint32_t>(kategori) & 0x0Fu;
    const std::uint32_t uAcil   = static_cast<std::uint32_t>(aciliyet) & 0x0Fu;
    const std::uint32_t uBina   = static_cast<std::uint32_t>(bina) & 0xFFu;
    const std::uint32_t uDonem  = static_cast<std::uint32_t>(donem) & 0xFFu;
    const std::uint32_t uBayrak = static_cast<std::uint32_t>(bayrak) & 0xFFu;

    __asm {
        push ebx

        mov eax, uKat
        shl eax, 28

        mov ebx, uAcil
        shl ebx, 24
        or  eax, ebx

        mov ebx, uBina
        shl ebx, 16
        or  eax, ebx

        mov ebx, uDonem
        shl ebx, 8
        or  eax, ebx

        mov ebx, uBayrak
        or  eax, ebx

        mov sonuc, eax
        pop ebx
    }
    return sonuc;
}

std::uint32_t Paketle_CPP(
    std::uint8_t kategori,
    std::uint8_t aciliyet,
    std::uint8_t bina,
    std::uint8_t donem,
    std::uint8_t bayrak) {
    return ((static_cast<std::uint32_t>(kategori) & 0x0Fu) << PAKET_KATEGORI_KAYDIRMA) |
           ((static_cast<std::uint32_t>(aciliyet) & 0x0Fu) << PAKET_ACILIYET_KAYDIRMA) |
           ((static_cast<std::uint32_t>(bina)     & 0xFFu) << PAKET_BINA_KAYDIRMA)     |
           ((static_cast<std::uint32_t>(donem)    & 0xFFu) << PAKET_DONEM_KAYDIRMA)    |
           ((static_cast<std::uint32_t>(bayrak)   & 0xFFu) << PAKET_BAYRAK_KAYDIRMA);
}

void Coz_ASM(
    std::uint32_t paket,
    std::uint8_t& kategori,
    std::uint8_t& aciliyet,
    std::uint8_t& bina,
    std::uint8_t& donem,
    std::uint8_t& bayrak) {
    std::uint32_t uKat = 0;
    std::uint32_t uAcil = 0;
    std::uint32_t uBina = 0;
    std::uint32_t uDonem = 0;
    std::uint32_t uBayrak = 0;

    __asm {
        mov eax, paket

        mov ecx, eax
        shr ecx, 28
        and ecx, 0Fh
        mov uKat, ecx

        mov ecx, eax
        shr ecx, 24
        and ecx, 0Fh
        mov uAcil, ecx

        mov ecx, eax
        shr ecx, 16
        and ecx, 0FFh
        mov uBina, ecx

        mov ecx, eax
        shr ecx, 8
        and ecx, 0FFh
        mov uDonem, ecx

        mov ecx, eax
        and ecx, 0FFh
        mov uBayrak, ecx
    }

    kategori = static_cast<std::uint8_t>(uKat);
    aciliyet = static_cast<std::uint8_t>(uAcil);
    bina     = static_cast<std::uint8_t>(uBina);
    donem    = static_cast<std::uint8_t>(uDonem);
    bayrak   = static_cast<std::uint8_t>(uBayrak);
}

void Coz_CPP(
    std::uint32_t paket,
    std::uint8_t& kategori,
    std::uint8_t& aciliyet,
    std::uint8_t& bina,
    std::uint8_t& donem,
    std::uint8_t& bayrak) {
    kategori = static_cast<std::uint8_t>((paket & PAKET_KATEGORI_MASKESI) >> PAKET_KATEGORI_KAYDIRMA);
    aciliyet = static_cast<std::uint8_t>((paket & PAKET_ACILIYET_MASKESI) >> PAKET_ACILIYET_KAYDIRMA);
    bina     = static_cast<std::uint8_t>((paket & PAKET_BINA_MASKESI)     >> PAKET_BINA_KAYDIRMA);
    donem    = static_cast<std::uint8_t>((paket & PAKET_DONEM_MASKESI)    >> PAKET_DONEM_KAYDIRMA);
    bayrak   = static_cast<std::uint8_t>((paket & PAKET_BAYRAK_MASKESI)   >> PAKET_BAYRAK_KAYDIRMA);
}

} // namespace kampus::asm_cekirdek
