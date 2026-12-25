#include "mux_sayac_asm.h"

namespace kampus::asm_cekirdek {

std::uint32_t KomutPaketle_ASM(
    std::uint8_t opcode,
    std::uint16_t ogrId,
    std::uint16_t kaynakId,
    std::uint8_t durum) {
    const std::uint32_t uOp  = static_cast<std::uint32_t>(opcode) & 0x0Fu;
    const std::uint32_t uOgr = static_cast<std::uint32_t>(ogrId) & 0x0FFFu;
    const std::uint32_t uKay = static_cast<std::uint32_t>(kaynakId) & 0x0FFFu;
    const std::uint32_t uDur = static_cast<std::uint32_t>(durum) & 0x0Fu;
    std::uint32_t sonuc = 0;

    __asm {
        push ebx

        mov eax, uOp
        shl eax, 28

        mov ebx, uOgr
        shl ebx, 16
        or  eax, ebx

        mov ebx, uKay
        shl ebx, 4
        or  eax, ebx

        mov ebx, uDur
        or  eax, ebx

        mov sonuc, eax
        pop ebx
    }

    return sonuc;
}

std::uint32_t KomutPaketle_CPP(
    std::uint8_t opcode,
    std::uint16_t ogrId,
    std::uint16_t kaynakId,
    std::uint8_t durum) {
    return ((static_cast<std::uint32_t>(opcode)   & 0x0Fu)   << KOMUT_OPCODE_KAYDIRMA)    |
           ((static_cast<std::uint32_t>(ogrId)    & 0x0FFFu) << KOMUT_OGR_ID_KAYDIRMA)    |
           ((static_cast<std::uint32_t>(kaynakId) & 0x0FFFu) << KOMUT_KAYNAK_ID_KAYDIRMA) |
           ((static_cast<std::uint32_t>(durum)    & 0x0Fu)   << KOMUT_DURUM_KAYDIRMA);
}

UygulamaKomutAlanlari KomutCoz_ASM(std::uint32_t komut) {
    std::uint32_t uOp = 0;
    std::uint32_t uOgr = 0;
    std::uint32_t uKay = 0;
    std::uint32_t uDur = 0;

    __asm {
        mov eax, komut

        mov ecx, eax
        shr ecx, 28
        and ecx, 0Fh
        mov uOp, ecx

        mov ecx, eax
        shr ecx, 16
        and ecx, 0FFFh
        mov uOgr, ecx

        mov ecx, eax
        shr ecx, 4
        and ecx, 0FFFh
        mov uKay, ecx

        mov ecx, eax
        and ecx, 0Fh
        mov uDur, ecx
    }

    UygulamaKomutAlanlari alan{};
    alan.opcode   = static_cast<std::uint8_t>(uOp);
    alan.ogrId    = static_cast<std::uint16_t>(uOgr);
    alan.kaynakId = static_cast<std::uint16_t>(uKay);
    alan.durum    = static_cast<std::uint8_t>(uDur);
    return alan;
}

UygulamaKomutAlanlari KomutCoz_CPP(std::uint32_t komut) {
    UygulamaKomutAlanlari alan{};
    alan.opcode   = static_cast<std::uint8_t>((komut & KOMUT_OPCODE_MASKESI) >> KOMUT_OPCODE_KAYDIRMA);
    alan.ogrId    = static_cast<std::uint16_t>((komut & KOMUT_OGR_ID_MASKESI) >> KOMUT_OGR_ID_KAYDIRMA);
    alan.kaynakId = static_cast<std::uint16_t>((komut & KOMUT_KAYNAK_ID_MASKESI) >> KOMUT_KAYNAK_ID_KAYDIRMA);
    alan.durum    = static_cast<std::uint8_t>((komut & KOMUT_DURUM_MASKESI) >> KOMUT_DURUM_KAYDIRMA);
    return alan;
}

std::uint32_t Mux2_ASM(std::uint32_t a, std::uint32_t b, std::uint8_t sec) {
    const std::uint32_t uSec = static_cast<std::uint32_t>(sec);
    std::uint32_t sonuc = 0;

    __asm {
        mov eax, uSec
        cmp eax, 0
        je  sec_a
        mov eax, b
        jmp bitir
    sec_a:
        mov eax, a
    bitir:
        mov sonuc, eax
    }

    return sonuc;
}

std::uint32_t Mux2_CPP(std::uint32_t a, std::uint32_t b, std::uint8_t sec) {
    return (sec == 0u) ? a : b;
}

void Demux4_ASM(std::uint32_t giris, std::uint8_t sec, std::uint32_t cikis[4]) {
    if (cikis == nullptr) {
        return;
    }
    const std::uint32_t uSec = static_cast<std::uint32_t>(sec);

    __asm {
        push edi
        mov edi, cikis

        // Tum cikis kanallarini sifirla
        xor eax, eax
        mov [edi], eax
        mov [edi + 4], eax
        mov [edi + 8], eax
        mov [edi + 12], eax

        mov edx, giris
        mov ecx, uSec

        cmp ecx, 0
        je  kanal0
        cmp ecx, 1
        je  kanal1
        cmp ecx, 2
        je  kanal2
        cmp ecx, 3
        je  kanal3
        jmp bitir

    kanal0:
        mov [edi], edx
        jmp bitir
    kanal1:
        mov [edi + 4], edx
        jmp bitir
    kanal2:
        mov [edi + 8], edx
        jmp bitir
    kanal3:
        mov [edi + 12], edx

    bitir:
        pop edi
    }
}

void Demux4_CPP(std::uint32_t giris, std::uint8_t sec, std::uint32_t cikis[4]) {
    if (cikis == nullptr) {
        return;
    }
    for (int i = 0; i < 4; ++i) {
        cikis[i] = 0u;
    }
    if (sec < 4u) {
        cikis[sec] = giris;
    }
}

std::int32_t OpcodeYonlendir_ASM(std::uint8_t opcode) {
    const std::uint32_t uOp = static_cast<std::uint32_t>(opcode);
    std::int32_t kanal = -1;

    __asm {
        mov eax, uOp
        cmp eax, 0
        je  op0
        cmp eax, 1
        je  op1
        cmp eax, 2
        je  op2
        cmp eax, 3
        je  op3
        cmp eax, 4
        je  op4
        cmp eax, 5
        je  op5
        cmp eax, 6
        je  op6
        cmp eax, 7
        je  op7
        cmp eax, 8
        je  op8
        cmp eax, 9
        je  op9
        cmp eax, 10
        je  op10
        mov kanal, -1
        jmp bitir

    op0: mov kanal, 0
         jmp bitir
    op1: mov kanal, 1
         jmp bitir
    op2: mov kanal, 2
         jmp bitir
    op3: mov kanal, 3
         jmp bitir
    op4: mov kanal, 4
         jmp bitir
    op5: mov kanal, 5
         jmp bitir
    op6: mov kanal, 6
         jmp bitir
    op7: mov kanal, 7
         jmp bitir
    op8: mov kanal, 8
         jmp bitir
    op9: mov kanal, 9
         jmp bitir
    op10: mov kanal, 10
    bitir:
    }

    return kanal;
}

std::int32_t OpcodeYonlendir_CPP(std::uint8_t opcode) {
    if (opcode <= static_cast<std::uint8_t>(UygulamaOpcode::MODEL_GERI)) {
        return static_cast<std::int32_t>(opcode);
    }
    return -1;
}

const char* DurumAdi(std::uint8_t durum) {
    switch (static_cast<KaynakDurumu>(durum & KOMUT_DURUM_ALT2_MASKESI)) {
        case KaynakDurumu::MUSAIT:        return "MUSAIT";
        case KaynakDurumu::ODUNC_VERILDI: return "ODUNC_VERILDI";
        case KaynakDurumu::TESLIM_EDILDI: return "TESLIM_EDILDI";
        default:                          return "BILINMIYOR";
    }
}

const char* OpcodeAdi(std::uint8_t opcode) {
    switch (static_cast<UygulamaOpcode>(opcode)) {
        case UygulamaOpcode::TALEP_EKLE: return "TALEP_EKLE";
        case UygulamaOpcode::ESLESTIR:   return "ESLESTIR";
        case UygulamaOpcode::GERI_AL:    return "GERI_AL";
        case UygulamaOpcode::ARA:        return "ARA";
        case UygulamaOpcode::KAYDET:     return "KAYDET";
        case UygulamaOpcode::YUKLE:      return "YUKLE";
        case UygulamaOpcode::ISTATISTIK: return "ISTATISTIK";
        case UygulamaOpcode::ONER:         return "ONER";
        case UygulamaOpcode::GERIBILDIRIM: return "GERIBILDIRIM";
        case UygulamaOpcode::EGIT:         return "EGIT";
        case UygulamaOpcode::MODEL_GERI:   return "MODEL_GERI";
        default:                         return "GECERSIZ";
    }
}

void SayacArtir_ASM(std::uint32_t& sayac) {
    std::uint32_t* p = &sayac;
    __asm {
        mov eax, p
        inc dword ptr [eax]
    }
}

void SayacAzalt_ASM(std::uint32_t& sayac) {
    std::uint32_t* p = &sayac;
    __asm {
        mov eax, p
        cmp dword ptr [eax], 0
        je  bitir
        dec dword ptr [eax]
    bitir:
    }
}

void SayaclariSifirla(IslemSayaclari& s) {
    s.toplamTalep   = 0u;
    s.aktifOdunc    = 0u;
    s.toplamTeslim  = 0u;
    s.toplamEslesme = 0u;
    s.geriAlSayisi  = 0u;
}

void SayacGuncelle_ASM(IslemSayaclari& s, std::uint8_t opcode) {
    const std::int32_t kanal = OpcodeYonlendir_ASM(opcode);
    if (kanal == 0) {
        SayacArtir_ASM(s.toplamTalep);
    } else if (kanal == 1) {
        SayacArtir_ASM(s.toplamEslesme);
        SayacArtir_ASM(s.aktifOdunc);
    } else if (kanal == 2) {
        SayacArtir_ASM(s.geriAlSayisi);
        SayacAzalt_ASM(s.aktifOdunc);
    }
}

void SayacGuncelle_CPP(IslemSayaclari& s, std::uint8_t opcode) {
    const std::int32_t kanal = OpcodeYonlendir_CPP(opcode);
    if (kanal == 0) {
        ++s.toplamTalep;
    } else if (kanal == 1) {
        ++s.toplamEslesme;
        ++s.aktifOdunc;
    } else if (kanal == 2) {
        ++s.geriAlSayisi;
        if (s.aktifOdunc > 0u) {
            --s.aktifOdunc;
        }
    }
}

} // namespace kampus::asm_cekirdek
