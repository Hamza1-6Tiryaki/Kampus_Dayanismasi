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

int MesafeBandi(std::int8_t x) { return x < 22 ? 0 : (x < 48 ? 1 : 2); }
void GecmiseYaz(Gecmis& g, std::int8_t x, bool kabul) {
    const int b = MesafeBandi(x);
    ++g.oneri[b];
    if (kabul) ++g.kabul[b];
}

namespace {
std::int8_t Oran8(std::int64_t pay, std::int64_t payda) {      // pay / payda, -127..127'ye yuvarlanir
    const std::int64_t p = pay * 254 + (pay < 0 ? -payda : payda);
    const std::int64_t v = p / (2 * payda);
    return static_cast<std::int8_t>(v < -127 ? -127 : (v > 127 ? 127 : v));
}
// Kisinin beklenenden fazla (+) veya az (-) basarisi: (k - n * K / N) / (n + 3). Az veride 0'a yakin kalir.
std::int8_t Artik8(std::uint32_t k, std::uint32_t n, std::int64_t K, std::int64_t N) {
    return Oran8(static_cast<std::int64_t>(k) * N - K * static_cast<std::int64_t>(n), N * (static_cast<std::int64_t>(n) + 3));
}
void GecmisOznitelikleri(std::int8_t* oz, const Gecmis& kisi, const Gecmis& kampus) {
    for (int b = 0; b < 3; ++b) {
        const std::int64_t K = kampus.kabul[b] + 1ll, N = kampus.oneri[b] + 2ll;
        oz[OZ_KISI_KABUL + b] = Artik8(kisi.kabul[b], kisi.oneri[b], K, N);
        oz[OZ_KISI_SAYI + b] = Oran8(kisi.oneri[b], kisi.oneri[b] + 3ll);
        oz[OZ_KAMPUS_KABUL + b] = Oran8(K * (kampus.oneri[b] < 50u ? kampus.oneri[b] : 50u), N * 50);
    }
    const std::int64_t K = kampus.tamam + 3ll, N = kampus.sonuc + 4ll;
    oz[OZ_KISI_TAMAM] = Artik8(kisi.tamam, kisi.sonuc, K, N);
    oz[OZ_KAMPUS_TAMAM] = Oran8(K, N);
}
} // namespace

void KisiOznitelikleri(std::int8_t* oz, const DestekciKaydi& d, int kategori, const Gecmis& kisi, const Gecmis& kampus) {
    oz[OZ_KABUL_ORANI] = Oran127(d.kabul, d.oneri);
    // Suren gorevler henuz basarisiz sayilmaz: payda yalnizca sonuclanan kabullerdir.
    const std::uint32_t acikIs = d.kabul - d.tamam < d.aktifGorev ? d.kabul - d.tamam : d.aktifGorev;
    oz[OZ_TAMAM_ORANI] = Oran127(d.tamam, d.kabul - acikIs);
    const int deneyim = d.deneyim[kategori & 0x0F];
    oz[OZ_DENEYIM] = Olcek127(deneyim, 15);
    oz[OZ_USTALIK] = Olcek127(deneyim, 3);
    GecmisOznitelikleri(oz, kisi, kampus);
}

int SonYediGunKabul(const DestekciKaydi& d, std::uint32_t gun) {
    int n = 0;
    for (std::uint16_t k : d.kabulGun)
        if (k != GUN_YOK && k <= gun && gun - k < 7u) ++n;
    return n;
}

Elenme AdayDegerlendir(const TalepGirdisi& t, const DestekciKaydi& d, const PaketVerisi& dp, int dBolge,
                       int mesafe, std::uint32_t gun, Aday& a, const Gecmis* kisi, bool gonullu) {
    if (mesafe < 0) return Elenme::YOL_YOK;
    if (d.aktifGorev >= AKTIF_GOREV_SINIRI) return Elenme::GOREV_SINIRI;
    a = Aday{};
    a.B = ((d.yetkinlik >> (t.paket.kategori & 0x0Fu)) & 1u) != 0u;
    if (!a.B && !gonullu) return Elenme::YETKINLIK;
    std::uint32_t ortak = 0u;
    for (int i = 0; i < 3; ++i) ortak += asm_cekirdek::OrtakSaat_ASM(t.saat[i], d.saat[i]);
    a.A = dBolge == t.bolge;
    a.C = ortak > 0u;
    a.D = ((d.sinavGun >> (gun % 7u)) & 1u) != 0u;
    const std::uint8_t bayrak = static_cast<std::uint8_t>((a.A ? BAYRAK_A : 0u) | (a.B ? BAYRAK_B : 0u) | (a.C ? BAYRAK_C : 0u) | (a.D ? BAYRAK_D : 0u));
    if (!asm_cekirdek::EslesmeUygunMu_ASM(bayrak) && !gonullu) return Elenme::UYGUNLUK;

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
    a.oz[OZ_YETERLI_SAAT] = Olcek127(a.ortakSaat, 6);
    a.oz[OZ_KAT_LAB] = bit(t.paket.kategori == 1u);
    a.oz[OZ_KAT_MENTOR] = bit(t.paket.kategori == 3u);
    a.oz[OZ_YAKIN_MESAFE] = Olcek127(mesafe, 1000);
    static const Gecmis bos;
    KisiOznitelikleri(a.oz, d, t.paket.kategori, kisi != nullptr ? *kisi : bos, t.kampus != nullptr ? *t.kampus : bos);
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
