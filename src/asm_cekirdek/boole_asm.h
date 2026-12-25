#ifndef KAMPUS_ASM_BOOLE_ASM_H
#define KAMPUS_ASM_BOOLE_ASM_H

#include <cstdint>
#include <ostream>
#include "../ortak/turler.h"

namespace kampus::asm_cekirdek {

// Ham ifade:          F(A,B,C,D) = (A*B*D) + (A*B*D') + (C*B*D')
// Sadelestirilmis:    F(A,B,C,D) = B * (A + C*D')
// Giris: alt 4 bitinde A(bit0), B(bit1), C(bit2), D(bit3) bulunan bayrak bayti.
bool EslesmeUygunMu_ASM(std::uint8_t bayrak);
bool EslesmeUygunMu_CPP(std::uint8_t bayrak);
bool EslesmeUygunMu_Ham(std::uint8_t bayrak);

// 16 durumun tamaminda ASM, sadelestirilmis CPP ve ham ifade esitligini dogrular.
bool Boole16DurumDogrula();

// Konsola veya herhangi bir akisa 16 durumluk dogruluk tablosu ve 4x4 Karnaugh haritasini yazar.
void KarnaughHaritasiYazdir(std::ostream& os);

} // namespace kampus::asm_cekirdek

#endif // KAMPUS_ASM_BOOLE_ASM_H
