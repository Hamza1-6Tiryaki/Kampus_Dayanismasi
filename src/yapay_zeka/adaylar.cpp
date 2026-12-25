#include "adaylar.h"

#include "../asm_cekirdek/boole_asm.h"
#include "../asm_cekirdek/noron_asm.h"

namespace kampus::yz {

std::int8_t Olcek127(int deger, int ust) {
    const int d = deger < 0 ? 0 : (deger > ust ? ust : deger);
    return static_cast<std::int8_t>((d * 254 + ust) / (2 * ust));
}
std::int8_t Oran127(std::uint32_t basari, std::uint32_t deneme) {
    const std::uint64_t p = deneme + 2ull;
    return static_cast<std::int8_t>(((basari + 1ull) * 254ull + p) / (2ull * p));
}
int KategoriZorlugu(std::uint32_t oneri, std::uint32_t tamam) { return 127 - Oran127(tamam, oneri); }

int SonYediGunKabul(const DestekciKaydi& d, std::uint32_t gun) {
    int n = 0;
    for (std::uint16_t k : d.kabulGun)
        if (k != GUN_YOK && k <= gun && gun - k < 7u) ++n;
    return n;
}

Elenme AdayDegerlendir(const TalepGirdisi& t, const DestekciKaydi& d, const PaketVerisi& dp, int dBolge,
                       int mesafe, std::uint32_t gun, Aday& a) {
    if (mesafe < 0) return Elenme::YOL_YOK;
    if (d.aktifGorev >= AKTIF_GOREV_SINIRI) return Elenme::GOREV_SINIRI;
    a = Aday{};
    a.B = ((d.yetkinlik >> (t.paket.kategori & 0x0Fu)) & 1u) != 0u;
    if (!a.B) return Elenme::YETKINLIK;
    std::uint32_t ortak = 0u;
    for (int i = 0; i < 3; ++i) ortak += asm_cekirdek::OrtakSaat_ASM(t.saat[i], d.saat[i]);
    a.A = dBolge == t.bolge;
    a.C = ortak > 0u;
    a.D = ((d.sinavGun >> (gun % 7u)) & 1u) != 0u;
    const std::uint8_t bayrak = static_cast<std::uint8_t>((a.A ? BAYRAK_A : 0u) | BAYRAK_B | (a.C ? BAYRAK_C : 0u) | (a.D ? BAYRAK_D : 0u));
    if (!asm_cekirdek::EslesmeUygunMu_ASM(bayrak)) return Elenme::UYGUNLUK;

    a.mesafe = mesafe;
    a.ortakSaat = static_cast<int>(ortak);
    a.aktifGorev = d.aktifGorev;
    a.haftalikSinirda = SonYediGunKabul(d, gun) >= HAFTALIK_GOREV_SINIRI;
    const int fark = static_cast<int>(dp.donem) - static_cast<int>(t.paket.donem);
    const auto bit = [](bool b) { return static_cast<std::int8_t>(b ? 127 : 0); };
    a.oz[OZ_ACILIYET] = Olcek127(t.paket.aciliyet, 15);
    a.oz[OZ_BEKLEME] = Olcek127(t.bekleme, 30);
    a.oz[OZ_ZORLUK] = static_cast<std::int8_t>(t.zorluk);
    a.oz[OZ_REFAKAT] = bit((t.paket.bayrak & BAYRAK_REFAKAT) != 0u);
    a.oz[OZ_MESAFE] = Olcek127(mesafe, 2000);
    a.oz[OZ_A] = bit(a.A);
    a.oz[OZ_C] = bit(a.C);
    a.oz[OZ_D] = bit(a.D);
    a.oz[OZ_ORTAK_SAAT] = Olcek127(a.ortakSaat, 20);
    a.oz[OZ_DONEM_FARKI] = Olcek127(fark < 0 ? -fark : fark, 8);
    a.oz[OZ_UST_DONEM] = bit((dp.bayrak & BAYRAK_UST_DONEM) != 0u);
    a.oz[OZ_LAB] = bit((dp.bayrak & BAYRAK_LAB_YETKI) != 0u);
    a.oz[OZ_AKTIF_GOREV] = Olcek127(d.aktifGorev, 5);
    a.oz[OZ_KABUL_ORANI] = Oran127(d.kabul, d.oneri);
    // Suren gorevler henuz basarisiz sayilmaz: payda yalnizca sonuclanan kabullerdir.
    const std::uint32_t acikIs = d.kabul - d.tamam < d.aktifGorev ? d.kabul - d.tamam : d.aktifGorev;
    a.oz[OZ_TAMAM_ORANI] = Oran127(d.tamam, d.kabul - acikIs);
    a.oz[OZ_DENEYIM] = Olcek127(d.deneyim[t.paket.kategori & 0x0Fu], 15);
    return Elenme::UYGUN;
}

int HaftalikSinirUygula(Aday* a, int& n, bool& hepsi) {
    int uygun = 0;
    for (int i = 0; i < n; ++i) uygun += a[i].haftalikSinirda ? 0 : 1;
    hepsi = n > 0 && uygun == 0;
    if (uygun == 0 || uygun == n) return 0;
    int k = 0;
    for (int i = 0; i < n; ++i) if (!a[i].haftalikSinirda) a[k++] = a[i];
    const int cikan = n - k;
    n = k;
    return cikan;
}

} // namespace kampus::yz
