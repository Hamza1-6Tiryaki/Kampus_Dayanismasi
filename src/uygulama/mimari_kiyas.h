#ifndef KAMPUS_MIMARI_KIYAS_H
#define KAMPUS_MIMARI_KIYAS_H
#include <cstdint>
#include <ostream>
namespace kampus::uygulama {
// Ayni matris isi: KDA-S (sistolik) ve KDA-32 (carpma komutu yok; kaydir-topla yordami).
struct KiyasSonucu {
    int yigin = 0, giris = 0, cikis = 0;
    std::uint64_t carpTopla = 0u, kdasCevrim = 0u, kda32Komut = 0u, kda32Cevrim = 0u, kda32Bekleme = 0u, kda32Iptal = 0u;
    bool dogru = false;          // iki mimarinin ciktisi da C++ ile ayni
};
KiyasSonucu MimariKiyasla(int yigin, int giris, int cikis, std::uint32_t tohum);   // en fazla 512 carp-topla
void MimariKiyasYazdir(std::ostream& os);
} // namespace kampus::uygulama
#endif
