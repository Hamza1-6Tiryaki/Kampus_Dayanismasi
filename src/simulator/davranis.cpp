#include "davranis.h"

#include <algorithm>
#include <cmath>
#include <functional>

#include "../asm_cekirdek/noron_asm.h"
#include "../asm_cekirdek/oncelik_asm.h"
#include "../veri_yapilari/kampus_grafi.h"
#include "../veri_yapilari/max_heap.h"
#include "../yapay_zeka/adaylar.h"

namespace kampus::simulator {

namespace {
using namespace yz;
constexpr int BINA = 20, DESTEKCI = 200, REFAKAT_KAT = 5, LAB_KAT = 1, MENTOR_KAT = 3;

double Sig(double z) { return 1.0 / (1.0 + std::exp(-z)); }

// Ayni (tohum, tur, a, b) her yontemde ayni sayiyi verir: yontemler ayni "sansla" karsilastirilir.
double Kura(std::uint32_t tohum, std::uint32_t tur, std::uint32_t a, std::uint32_t b) {
    std::uint64_t x = (static_cast<std::uint64_t>(tohum) << 32) ^ (static_cast<std::uint64_t>(tur) << 60) ^
                      (static_cast<std::uint64_t>(a) << 12) ^ b;
    for (int i = 0; i < 2; ++i) {
        x += 0x9E3779B97F4A7C15ull;
        x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
        x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
        x ^= x >> 31;
    }
    return static_cast<double>(x >> 11) / 9007199254740992.0;
}

struct Kisi {
    DestekciKaydi k;
    PaketVerisi p{};
    int bina = 0;
    double istek = 0.0, guven = 0.0, tolerans = 500.0;   // GIZLI: aga verilmez
    struct Is { int gun, kategori; };
    std::vector<Is> suren;       // tamamlanacak isler: istatistik ancak bitis gununde guncellenir
    Gecmis gecmis;
    int tamamlanan = 0;          // isinma sonrasi
};
struct SimTalep {
    std::uint32_t no = 0u;
    PaketVerisi p{};
    std::uint32_t saat[3] = {};
    int bina = 0, acilis = 0, son = 0;
    std::vector<int> denenen;
};

void SaatUret(Rng& r, std::uint32_t (&s)[3], const Varsayim& v) {
    const double p = v.saatAlt + (v.saatUst - v.saatAlt) * r.birim();   // az ve cok bos saati olan kisiler
    s[0] = s[1] = s[2] = 0u;
    for (int b = 0; b < 80; ++b) if (r.birim() < p) s[b / 32] |= 1u << (b % 32);
}
bool SinavHaftasi(int g) { const int x = g % 60; return x >= 35 && x < 49; }

struct Dunya {
    veri::KampusGrafi graf;
    int bolge[BINA] = {};
    std::vector<Kisi> kisi{static_cast<std::size_t>(DESTEKCI)};
    std::uint32_t katOneri[KATEGORI_SAYISI] = {}, katTamam[KATEGORI_SAYISI] = {};
    Gecmis gecmis;               // butun kampus
    int mesafeN[BINA][BINA], mesafeE[BINA][BINA];

    Dunya(std::uint32_t tohum, const Varsayim& v) {
        Rng r(tohum, 11u);
        double mx[3], my[3], x[BINA], y[BINA];
        for (int i = 0; i < 3; ++i) { mx[i] = 200.0 + 1100.0 * r.birim(); my[i] = 200.0 + 1100.0 * r.birim(); }
        for (int& b : bolge) b = r.tam(3);
        std::sort(bolge, bolge + BINA);   // kodlari yakin binalar cogunlukla ayni bolgede
        for (int i = 0; i < BINA; ++i) { x[i] = mx[bolge[i]] + 150.0 * r.normal(); y[i] = my[bolge[i]] + 150.0 * r.normal(); }
        bool var[BINA][BINA] = {};
        for (int i = 0; i < BINA; ++i) {
            int sira[BINA];
            for (int j = 0; j < BINA; ++j) sira[j] = j;
            const auto d = [&](int j) { return std::hypot(x[i] - x[j], y[i] - y[j]); };
            std::sort(sira, sira + BINA, [&](int a, int b) { return d(a) < d(b); });
            const auto ekle = [&](int j) {
                if (var[i][j]) return;            // ayni iki bina arasinda tek yol
                var[i][j] = var[j][i] = true;
                graf.kenarEkle(i, j, (std::max)(1, static_cast<int>(d(j) * 1.2 + 0.5)), r.birim() < 0.8, true);
            };
            for (int n = 1; n < 4; ++n) ekle(sira[n]);
            if (i > 0) ekle(i - 1);
        }
        for (int i = 0; i < BINA; ++i) {
            int u[veri::MAKS_DUGUM], o[veri::MAKS_DUGUM];
            graf.tumMesafeler(i, false, u, o);
            for (int j = 0; j < BINA; ++j) mesafeN[i][j] = u[j] == veri::KampusGrafi::ULASILMAZ ? -1 : u[j];
            graf.tumMesafeler(i, true, u, o);
            for (int j = 0; j < BINA; ++j) mesafeE[i][j] = u[j] == veri::KampusGrafi::ULASILMAZ ? -1 : u[j];
        }
        for (int i = 0; i < DESTEKCI; ++i) {
            Kisi& q = kisi[static_cast<std::size_t>(i)];
            q.k.ogrNo = static_cast<std::uint32_t>(i + 1);
            q.bina = r.tam(BINA);
            SaatUret(r, q.k.saat, v);
            for (int k = 0; k < KATEGORI_SAYISI; ++k) if (r.birim() < 0.35) q.k.yetkinlik = static_cast<std::uint16_t>(q.k.yetkinlik | (1u << k));
            q.p.donem = static_cast<std::uint8_t>(1 + r.tam(8));
            q.p.bina = static_cast<std::uint8_t>(q.bina * 5);
            q.p.bayrak = static_cast<std::uint8_t>((q.p.donem >= 5 ? BAYRAK_UST_DONEM : 0u) | (r.birim() < 0.4 ? BAYRAK_LAB_YETKI : 0u));
            q.istek = 0.6 * r.normal() * v.kisilik;
            q.guven = 0.6 * r.normal() * v.kisilik;
            q.tolerans = 500.0 * std::exp(0.4 * r.normal()) * v.tolerans;
        }
    }
};
} // namespace

Varsayim CesitliVarsayim(std::uint32_t tohum) {
    Rng r(tohum, 8u);
    Varsayim v;
    v.tolerans = std::exp(std::log(0.4) + r.birim() * std::log(1.5 / 0.4));
    v.kisilik = 0.5 + 1.7 * r.birim();
    v.gorevEki = 0.3 * r.birim();
    v.belirginlik = 0.7 + 0.7 * r.birim();
    v.saatUst = 0.15 + 0.45 * r.birim();
    return v;
}

const char* SecimAdi(Secim s) {
    static const char* const ad[] = {"rastgele", "kod_farki", "en_yakin", "gecmis_oran", "uyum_kayan", "uyum_int8", "ust_sinir"};
    return ad[static_cast<int>(s)];
}

SimSonuc Calistir(const SimAyar& A) {
    Dunya D(A.tohum, A.varsayim);
    Rng rTalep(A.tohum, 21u), rSira(A.tohum, 31u);   // talep akisi secimlerden bagimsizdir
    std::vector<SimTalep> acik;
    SimSonuc S;
    std::uint32_t sonrakiNo = 1u;
    int ilkSayi = 0;
    struct Biten { int gun, kisi; bool tamam; };
    std::vector<Biten> bitecek;                       // kabul edilen isin sonucu iki gun sonra gecmise yazilir

    const auto pKabul = [&](const SimTalep& t, const Aday& a) {
        const Kisi& q = D.kisi[static_cast<std::size_t>(a.indeks)];
        double z = 0.4 + q.istek;
        z -= 1.5 * (std::min)(2.0, (std::max)(0.0, (a.mesafe - q.tolerans) / q.tolerans));
        if (a.D) z -= t.p.aciliyet >= 12 ? 0.48 : 1.6;
        z -= (0.5 + A.varsayim.gorevEki) * q.k.aktifGorev;
        z += 0.8 * (std::min)(a.ortakSaat, 6) / 6.0;
        if (t.p.kategori == REFAKAT_KAT) z += 0.5;
        if (q.k.deneyim[t.p.kategori] >= 3) z += 0.6;
        return Sig(z * A.varsayim.belirginlik);
    };
    const auto pTamam = [&](const SimTalep& t, const Aday& a) {
        const Kisi& q = D.kisi[static_cast<std::size_t>(a.indeks)];
        double z = 1.2 + q.guven - 0.6 * (std::max)(0, q.k.aktifGorev - 2);
        if (a.ortakSaat < 2) z -= 1.0;
        if (t.p.kategori == MENTOR_KAT && (q.p.bayrak & BAYRAK_UST_DONEM)) z += 0.4;
        if (t.p.kategori == LAB_KAT && !(q.p.bayrak & BAYRAK_LAB_YETKI)) z -= 0.8;
        return Sig(z * A.varsayim.belirginlik);
    };
    const auto listele = [&](const SimTalep& t, int gun, Aday* a) {
        TalepGirdisi g;
        g.paket = t.p; g.saat = t.saat; g.bekleme = gun - t.acilis; g.bolge = D.bolge[t.bina];
        g.zorluk = KategoriZorlugu(D.katOneri[t.p.kategori], D.katTamam[t.p.kategori]);
        if (!A.gecmisYok) g.kampus = &D.gecmis;
        const auto& m = t.p.kategori == REFAKAT_KAT ? D.mesafeE : D.mesafeN;
        int n = 0;
        for (int i = 0; i < DESTEKCI; ++i) {
            const Kisi& q = D.kisi[static_cast<std::size_t>(i)];
            if (std::find(t.denenen.begin(), t.denenen.end(), i) != t.denenen.end()) continue;
            Aday x;
            if (AdayDegerlendir(g, q.k, q.p, D.bolge[q.bina], m[t.bina][q.bina], static_cast<std::uint32_t>(gun), x, A.gecmisYok ? nullptr : &q.gecmis) != Elenme::UYGUN) continue;
            x.indeks = i;
            x.haftalikSinirda = SonYediGunKabul(q.k, static_cast<std::uint32_t>(gun)) >= A.haftalikSinir;
            a[n++] = x;
        }
        return n;
    };
    const auto sec = [&](Secim s, const SimTalep& t, const Aday* a, int n) {
        std::int32_t zi[MAKS_ADAY]; std::uint8_t pu[MAKS_ADAY]; std::int8_t oz[MAKS_ADAY * OZNITELIK_SAYISI];
        if (s == Secim::UYUM_INT8) {
            for (int i = 0; i < n; ++i) std::copy(a[i].oz, a[i].oz + OZNITELIK_SAYISI, oz + i * OZNITELIK_SAYISI);
            AgPuanla_ASM(*A.model, oz, n, zi, pu);    // KDA-S ile bit bit ayni (YZ-1), benzetimi kurmaktan hizli
        }
        int en = 0; double ed = -1e300, ek = 0.0;
        for (int i = 0; i < n; ++i) {
            double d = 0.0;
            switch (s) {
                case Secim::RASTGELE: d = Kura(A.tohum, 4u, t.no, static_cast<std::uint32_t>(a[i].indeks)); break;
                case Secim::KOD_FARKI: d = -std::abs(static_cast<int>(D.kisi[static_cast<std::size_t>(a[i].indeks)].p.bina) - static_cast<int>(t.p.bina)); break;
                case Secim::EN_YAKIN: d = -a[i].mesafe; break;
                case Secim::GECMIS_ORAN: d = static_cast<double>(a[i].oz[OZ_KABUL_ORANI]) * a[i].oz[OZ_TAMAM_ORANI]; break;
                case Secim::UYUM_KAYAN: d = AgIleri(*A.model, a[i].oz); break;
                case Secim::UYUM_INT8: d = zi[i]; break;
                default: d = pKabul(t, a[i]) * pTamam(t, a[i]); break;
            }
            // Esitlikte kura: sabit yontemlerin yuku kucuk numaralarda toplanmasin.
            const double kura = Kura(A.tohum, 5u, t.no, static_cast<std::uint32_t>(a[i].indeks));
            if (d > ed || (d == ed && kura > ek)) { ed = d; ek = kura; en = i; }
        }
        return en;
    };

    for (int g = 0; g < A.gun; ++g) {
        for (std::size_t j = 0u; j < bitecek.size();) {
            if (bitecek[j].gun > g) { ++j; continue; }
            for (Gecmis* q : {&D.kisi[static_cast<std::size_t>(bitecek[j].kisi)].gecmis, &D.gecmis}) { ++q->sonuc; q->tamam += bitecek[j].tamam; }
            bitecek.erase(bitecek.begin() + static_cast<std::ptrdiff_t>(j));
        }
        const double pSinav = SinavHaftasi(g) ? 0.30 : 0.05;
        for (int i = 0; i < DESTEKCI; ++i) {
            Kisi& q = D.kisi[static_cast<std::size_t>(i)];
            for (std::size_t j = 0u; j < q.suren.size();) {
                if (q.suren[j].gun > g) { ++j; continue; }
                const int k = q.suren[j].kategori;
                ++q.k.tamam; ++D.katTamam[k]; ++D.katOneri[k];
                if (q.k.deneyim[k] < 15) ++q.k.deneyim[k];
                q.suren.erase(q.suren.begin() + static_cast<std::ptrdiff_t>(j));
            }
            q.k.aktifGorev = static_cast<std::uint8_t>(q.suren.size());
            const std::uint8_t bit = static_cast<std::uint8_t>(1u << (g % 7));
            q.k.sinavGun = Kura(A.tohum, 1u, static_cast<std::uint32_t>(g), static_cast<std::uint32_t>(i)) < pSinav ? bit : std::uint8_t{0};
        }
        for (int n = rTalep.poisson(SinavHaftasi(g) ? 14.0 : 7.0); n > 0; --n) {
            SimTalep t;
            t.no = sonrakiNo++;
            static const double kum[KATEGORI_SAYISI] = {0.20, 0.35, 0.60, 0.80, 0.90, 1.01};
            const double u = rTalep.birim();
            int k = 0;
            while (u >= kum[k]) ++k;
            int ac = 1 + rTalep.tam(15);
            t.son = g + 1 + (15 - ac) / 2 + rTalep.tam(2);
            if (rTalep.birim() < 0.2) ac = (std::min)(15, ac + 3);
            t.bina = rTalep.tam(BINA);
            t.acilis = g;
            t.p.kategori = static_cast<std::uint8_t>(k);
            t.p.aciliyet = static_cast<std::uint8_t>(ac);
            t.p.bina = static_cast<std::uint8_t>(t.bina * 5);
            t.p.donem = static_cast<std::uint8_t>(1 + rTalep.tam(8));
            t.p.bayrak = k == REFAKAT_KAT ? BAYRAK_REFAKAT : std::uint8_t{0};
            SaatUret(rTalep, t.saat, A.varsayim);
            acik.push_back(t);
        }
        for (std::size_t i = 0u; i < acik.size();) {   // suresi dolanlar
            if (acik[i].son > g) { ++i; continue; }
            if (acik[i].acilis >= A.isinma) { ++S.talep; S.refakat += acik[i].p.kategori == REFAKAT_KAT; }
            acik.erase(acik.begin() + static_cast<std::ptrdiff_t>(i));
        }
        veri::MaxHeap heap;
        for (std::size_t i = 0u; i < acik.size(); ++i) {
            Aday a[MAKS_ADAY];
            const int n = listele(acik[i], g, a);
            if (n == 0) continue;                      // uygun aday yoksa kapasite harcanmaz
            int yakin = 0;
            for (int j = 1; j < n; ++j) if (a[j].mesafe < a[yakin].mesafe) yakin = j;
            const int puan = A.rastgeleSira ? rSira.tam(2048)
                : (std::min)(2047, asm_cekirdek::OncelikPuani_ASM(acik[i].p.aciliyet, g - acik[i].acilis, acik[i].p.kategori == REFAKAT_KAT,
                      acik[i].p.bina, D.kisi[static_cast<std::size_t>(a[yakin].indeks)].p.bina));
            heap.ekle(puan * 1048576 + static_cast<int>(1048575u - acik[i].no), static_cast<std::uint32_t>(i));
        }
        std::vector<std::size_t> biten;
        veri::HeapOgesi h{};
        for (int is = 0; is < A.gunlukKapasite && heap.cikarMax(h); ++is) {
            SimTalep& t = acik[h.id];
            for (int d = 0; d < 3; ++d) {
                Aday a[MAKS_ADAY];
                int n = listele(t, g, a);
                if (n == 0) break;
                if (A.ilk != nullptr && g >= A.isinma && n >= 2) {
                    ++A.ilk->kume;
                    for (int s = 0; s < static_cast<int>(Secim::SAYI); ++s) {
                        if ((s == static_cast<int>(Secim::UYUM_KAYAN) || s == static_cast<int>(Secim::UYUM_INT8)) && A.model == nullptr) continue;
                        const Aday& x = a[sec(static_cast<Secim>(s), t, a, n)];
                        A.ilk->toplam[s] += pKabul(t, x) * pTamam(t, x);
                    }
                    if (A.model != nullptr) {
                        std::int32_t z[MAKS_ADAY]; std::uint8_t p[MAKS_ADAY]; std::vector<std::int8_t> o;
                        for (int i = 0; i < n; ++i) o.insert(o.end(), a[i].oz, a[i].oz + OZNITELIK_SAYISI);
                        AgPuanla_ASM(*A.model, o.data(), n, z, p);
                        std::sort(z, z + n, std::greater<std::int32_t>());
                        A.ilk->esitlik += z[0] == z[1];
                    }
                }
                bool hepsi = false;
                HaftalikSinirUygula(a, n, hepsi);
                if (hepsi) {                          // once en az gorevi olanlar
                    int az = a[0].aktifGorev, k = 0;
                    for (int i = 1; i < n; ++i) az = (std::min)(az, a[i].aktifGorev);
                    for (int i = 0; i < n; ++i) if (a[i].aktifGorev == az) a[k++] = a[i];
                    n = k;
                }
                const bool kesif = A.kesif > 0.0 && Kura(A.tohum, 6u, t.no, static_cast<std::uint32_t>(g * 4 + d)) < A.kesif;
                const Aday x = a[sec(kesif ? Secim::RASTGELE : A.secim, t, a, n)];
                Kisi& q = D.kisi[static_cast<std::size_t>(x.indeks)];
                if (d == 0 && g >= A.isinma) { S.ilkBasari += pKabul(t, x) * pTamam(t, x); ++ilkSayi; }
                const std::uint32_t kn = static_cast<std::uint32_t>(x.indeks);
                const bool kabul = Kura(A.tohum, 2u, t.no, kn) < pKabul(t, x);
                const bool tamam = kabul && Kura(A.tohum, 3u, t.no, kn) < pTamam(t, x);
                const int k = t.p.kategori;
                t.denenen.push_back(x.indeks);
                GecmiseYaz(q.gecmis, x.oz[OZ_MESAFE], kabul);
                GecmiseYaz(D.gecmis, x.oz[OZ_MESAFE], kabul);
                if (kabul) bitecek.push_back({g + 2, x.indeks, tamam});
                ++q.k.oneri;
                if (!tamam) ++D.katOneri[k];          // ret ve yarida kalma hemen bellidir
                if (kabul) {
                    ++q.k.kabul;
                    q.k.kabulGun[0] = q.k.kabulGun[1];
                    q.k.kabulGun[1] = static_cast<std::uint16_t>(g);
                }
                if (tamam) {
                    q.suren.push_back({g + 2, k});
                    q.k.aktifGorev = static_cast<std::uint8_t>(q.suren.size());
                    q.tamamlanan += g >= A.isinma;
                }
                S.ozet = S.ozet * 16777619u ^ (t.no * 1009u + kn * 4u + (kabul ? 2u : 0u) + (tamam ? 1u : 0u));
                if (A.ornekler != nullptr && g >= A.ornekGunu) {
                    Ornek o;
                    std::copy(x.oz, x.oz + OZNITELIK_SAYISI, o.oz);
                    o.kabul = kabul ? 1u : 0u;
                    o.tamam = tamam ? 1u : 0u;
                    A.ornekler->push_back(o);
                }
                if (tamam) {
                    if (t.acilis >= A.isinma) { ++S.talep; ++S.karsilanan; if (k == REFAKAT_KAT) { ++S.refakat; ++S.refakatKarsilanan; } }
                    biten.push_back(h.id);
                    break;
                }
            }
        }
        std::sort(biten.begin(), biten.end(), std::greater<std::size_t>());
        for (std::size_t i : biten) acik.erase(acik.begin() + static_cast<std::ptrdiff_t>(i));
    }
    std::vector<std::uint32_t> is;
    double top = 0.0, ust = 0.0;
    for (const Kisi& q : D.kisi) { is.push_back(static_cast<std::uint32_t>(q.tamamlanan)); top += q.tamamlanan; }
    std::sort(is.begin(), is.end(), std::greater<std::uint32_t>());
    for (int i = 0; i < DESTEKCI / 10; ++i) ust += is[static_cast<std::size_t>(i)];
    if (ilkSayi > 0) S.ilkBasari /= ilkSayi;
    S.yukPayi = top > 0.0 ? ust / top : 0.0;
    return S;
}

} // namespace kampus::simulator
