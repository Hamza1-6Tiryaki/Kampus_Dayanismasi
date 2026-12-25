#include "hazard_opt.h"

#include <algorithm>
#include <iomanip>
#include <sstream>

namespace kda32 {

namespace {

constexpr int BORU_HATTI_PENCERE = 2; // 5 asamali boru hattinda mesafe <= 2 tehlike penceresi

bool yazmacOkunuyorMu(const Kda32Komut& k, int reg) {
    if (reg <= 0) {
        return false;
    }
    int okunan[2] = {-1, -1};
    const int adet = KomutOkur(k, okunan);
    for (int i = 0; i < adet; ++i) {
        if (okunan[i] == reg) {
            return true;
        }
    }
    return false;
}

bool rawBagimlilikVarMi(const Kda32Komut& uretici, const Kda32Komut& tuketici) {
    const int w = KomutYazar(uretici);
    return w != -1 && yazmacOkunuyorMu(tuketici, w);
}

bool blokSonlandiriciMi(Op op) {
    return KomutDallanmaMi(op) || op == Op::HALT;
}

bool programDallanmaIcerirMi(const std::vector<std::uint32_t>& prog) {
    for (std::uint32_t w : prog) {
        if (KomutDallanmaMi(KomutCoz(w).op)) {
            return true;
        }
    }
    return false;
}

// Yalnizca dallanmasiz programlarda, blok icinde okunmadan ustune yazilan
// olu yazma komutlarini sabit noktaya kadar temizler.
std::vector<std::uint32_t> oluYazmalariTemizle(const std::vector<std::uint32_t>& govde) {
    std::vector<std::uint32_t> mevcut = govde;
    bool degisti = true;

    while (degisti) {
        degisti = false;
        const int n = static_cast<int>(mevcut.size());
        std::vector<bool> sil(static_cast<std::size_t>(n), false);

        for (int i = 0; i < n; ++i) {
            const Kda32Komut ki = KomutCoz(mevcut[static_cast<std::size_t>(i)]);
            if (KomutBellekYazMu(ki.op) || blokSonlandiriciMi(ki.op) || ki.op == Op::NOP) {
                continue;
            }
            const int w = KomutYazar(ki);
            if (w == -1) {
                continue;
            }

            bool okundu = false;
            bool ustuneYazildi = false;
            for (int j = i + 1; j < n; ++j) {
                const Kda32Komut kj = KomutCoz(mevcut[static_cast<std::size_t>(j)]);
                if (yazmacOkunuyorMu(kj, w)) {
                    okundu = true;
                    break;
                }
                if (KomutYazar(kj) == w) {
                    ustuneYazildi = true;
                    break;
                }
            }

            if (!okundu && ustuneYazildi) {
                sil[static_cast<std::size_t>(i)] = true;
                degisti = true;
            }
        }

        if (degisti) {
            std::vector<std::uint32_t> yeni;
            yeni.reserve(mevcut.size());
            for (int i = 0; i < n; ++i) {
                if (!sil[static_cast<std::size_t>(i)]) {
                    yeni.push_back(mevcut[static_cast<std::size_t>(i)]);
                }
            }
            mevcut = std::move(yeni);
        }
    }

    return mevcut;
}

// Tek bir temel blok govdesini DAG + Liste Cizelgeleme ile yeniden siralar.
std::vector<std::uint32_t> temelBlokCizelgele(const std::vector<std::uint32_t>& govde) {
    const int m = static_cast<int>(govde.size());
    if (m <= 1) {
        return govde;
    }

    std::vector<Kda32Komut> komutlar(static_cast<std::size_t>(m));
    for (int i = 0; i < m; ++i) {
        komutlar[static_cast<std::size_t>(i)] = KomutCoz(govde[static_cast<std::size_t>(i)]);
    }

    // DAG insasi: RAW, WAR, WAW ve bellek siralamasi (SW <-> LW/SW)
    std::vector<std::vector<int>> cikisKenar(static_cast<std::size_t>(m));
    std::vector<int> girisDerece(static_cast<std::size_t>(m), 0);
    std::vector<bool> loadUseUretici(static_cast<std::size_t>(m), false);

    for (int j = 0; j < m; ++j) {
        const Kda32Komut& kj = komutlar[static_cast<std::size_t>(j)];
        const int wj = KomutYazar(kj);
        int rj[2] = {-1, -1};
        const int nrj = KomutOkur(kj, rj);

        for (int i = j + 1; i < m; ++i) {
            const Kda32Komut& ki = komutlar[static_cast<std::size_t>(i)];
            const int wi = KomutYazar(ki);
            int ri[2] = {-1, -1};
            const int nri = KomutOkur(ki, ri);

            bool bagimli = false;

            // RAW: j yazar, i okur
            if (wj != -1) {
                for (int a = 0; a < nri; ++a) {
                    if (ri[a] == wj) {
                        bagimli = true;
                        if (KomutBellekOkuMu(kj.op)) {
                            loadUseUretici[static_cast<std::size_t>(j)] = true;
                        }
                        break;
                    }
                }
            }

            // WAR: j okur, i yazar
            if (!bagimli && wi != -1) {
                for (int a = 0; a < nrj; ++a) {
                    if (rj[a] == wi) {
                        bagimli = true;
                        break;
                    }
                }
            }

            // WAW: ikisi de ayni yazmaca yazar
            if (!bagimli && wj != -1 && wj == wi) {
                bagimli = true;
            }

            // Bellek guvenligi: SW ile tum LW/SW arasindaki sirayi koru
            if (!bagimli) {
                const bool jSw = KomutBellekYazMu(kj.op);
                const bool jLw = KomutBellekOkuMu(kj.op);
                const bool iSw = KomutBellekYazMu(ki.op);
                const bool iLw = KomutBellekOkuMu(ki.op);
                if ((jSw && (iLw || iSw)) || (jLw && iSw)) {
                    bagimli = true;
                }
            }

            if (bagimli) {
                cikisKenar[static_cast<std::size_t>(j)].push_back(i);
                ++girisDerece[static_cast<std::size_t>(i)];
            }
        }
    }

    // Bir dugumun DAG altinda load-use (LW -> RAW) olup olmadigini geriye dogru isaretle.
    // Boylece bagimsiz yaprak komutlar erken tuketilmez, LW ile tuketicisi arasina saklanabilir.
    std::vector<bool> loadUseYolunda(static_cast<std::size_t>(m), false);
    for (int u = m - 1; u >= 0; --u) {
        if (loadUseUretici[static_cast<std::size_t>(u)]) {
            loadUseYolunda[static_cast<std::size_t>(u)] = true;
        }
        for (int v : cikisKenar[static_cast<std::size_t>(u)]) {
            if (loadUseYolunda[static_cast<std::size_t>(v)]) {
                loadUseYolunda[static_cast<std::size_t>(u)] = true;
                break;
            }
        }
    }

    std::vector<bool> yerlestirildi(static_cast<std::size_t>(m), false);
    std::vector<int> sira;
    sira.reserve(static_cast<std::size_t>(m));

    auto bagimsizDolguMu = [&](int u) -> bool {
        return !loadUseYolunda[static_cast<std::size_t>(u)] &&
               cikisKenar[static_cast<std::size_t>(u)].empty();
    };

    for (int adim = 0; adim < m; ++adim) {
        std::vector<int> hazir;
        for (int u = 0; u < m; ++u) {
            if (!yerlestirildi[static_cast<std::size_t>(u)] &&
                girisDerece[static_cast<std::size_t>(u)] == 0) {
                hazir.push_back(u);
            }
        }

        // Hala yerlesmemis kac tane LW load-use ureticisi ve kac hazir dolgu var?
        int bekleyenLoadUse = 0;
        for (int u = 0; u < m; ++u) {
            if (!yerlestirildi[static_cast<std::size_t>(u)] &&
                loadUseUretici[static_cast<std::size_t>(u)]) {
                ++bekleyenLoadUse;
            }
        }
        int hazirDolguSayisi = 0;
        for (int u : hazir) {
            if (bagimsizDolguMu(u)) {
                ++hazirDolguSayisi;
            }
        }

        const int onceki1 = (sira.size() >= 1u) ? sira[sira.size() - 1u] : -1;
        const int onceki2 = (sira.size() >= 2u) ? sira[sira.size() - 2u] : -1;
        const bool onceki1LoadUse =
            (onceki1 != -1) && loadUseUretici[static_cast<std::size_t>(onceki1)];

        auto cezaHesapla = [&](int u) -> int {
            int ceza = 0;
            if (onceki1 != -1 &&
                rawBagimlilikVarMi(komutlar[static_cast<std::size_t>(onceki1)],
                                   komutlar[static_cast<std::size_t>(u)])) {
                ceza += KomutBellekOkuMu(komutlar[static_cast<std::size_t>(onceki1)].op) ? 100 : 2;
            }
            if (onceki2 != -1 &&
                rawBagimlilikVarMi(komutlar[static_cast<std::size_t>(onceki2)],
                                   komutlar[static_cast<std::size_t>(u)])) {
                ceza += 1;
            }
            // Eger henuz yerlesmemis bir LW load-use bizi bekliyorsa ve su an LW hemen arkasi
            // degilse, eldeki son bagimsiz dolgu komutunu LW sonrasina sakla.
            if (!onceki1LoadUse && bekleyenLoadUse > 0 &&
                bagimsizDolguMu(u) && hazirDolguSayisi <= bekleyenLoadUse) {
                ceza += 3;
            }
            return ceza;
        };

        int secilen = hazir[0];
        int enIyiCeza = cezaHesapla(secilen);

        for (std::size_t k = 1u; k < hazir.size(); ++k) {
            const int aday = hazir[k];
            const int adayCeza = cezaHesapla(aday);
            if (adayCeza < enIyiCeza) {
                secilen = aday;
                enIyiCeza = adayCeza;
            } else if (adayCeza == enIyiCeza) {
                // Esit cezada load-use yolundaki dugume oncelik ver, aksi halde orijinal sira.
                const bool adayYolda = loadUseYolunda[static_cast<std::size_t>(aday)];
                const bool secilenYolda = loadUseYolunda[static_cast<std::size_t>(secilen)];
                if (adayYolda && !secilenYolda) {
                    secilen = aday;
                } else if (adayYolda == secilenYolda && aday < secilen) {
                    secilen = aday;
                }
            }
        }

        yerlestirildi[static_cast<std::size_t>(secilen)] = true;
        sira.push_back(secilen);
        for (int v : cikisKenar[static_cast<std::size_t>(secilen)]) {
            --girisDerece[static_cast<std::size_t>(v)];
        }
    }

    std::vector<std::uint32_t> sonuc;
    sonuc.reserve(govde.size());
    for (int idx : sira) {
        sonuc.push_back(govde[static_cast<std::size_t>(idx)]);
    }
    return sonuc;
}

} // namespace

const char* HazardTipiAdi(HazardTipi tip) {
    switch (tip) {
        case HazardTipi::RAW:     return "RAW";
        case HazardTipi::WAR:     return "WAR";
        case HazardTipi::WAW:     return "WAW";
        case HazardTipi::KONTROL: return "KONTROL";
        default:                  return "BILINMIYOR";
    }
}

HazardRaporu HazardAnalizEt(const std::vector<std::uint32_t>& prog,
                            bool forwardingAcik) {
    HazardRaporu rapor;
    rapor.forwardingAcik = forwardingAcik;
    rapor.yapisalSayisi = 0;
    rapor.yapisalGerekce =
        "Ayri komut/veri bellegi (Harvard) ve yari-cevrim yazmac dosyasi sayesinde yapisal tehlike 0'dir.";

    std::vector<Kda32Komut> isKomutlari;
    std::vector<int> orijinalSatirlar;
    isKomutlari.reserve(prog.size());
    orijinalSatirlar.reserve(prog.size());

    for (std::size_t i = 0u; i < prog.size(); ++i) {
        const Kda32Komut k = KomutCoz(prog[i]);
        if (!HALT_IS_KOMUTU_SAYILIR && k.op == Op::HALT) {
            continue;
        }
        if (KomutDallanmaMi(k.op)) {
            rapor.dallanmaIceriyor = true;
        }
        isKomutlari.push_back(k);
        orijinalSatirlar.push_back(static_cast<int>(i));
    }

    const int n = static_cast<int>(isKomutlari.size());
    rapor.isKomutSayisi = n;
    if (n == 0) {
        return rapor;
    }

    // Her yazmac icin en son yazan ve en son okuyan is-komut indeksleri
    int sonYazan[YAZMAC_SAYISI];
    int sonOkuyan[YAZMAC_SAYISI];
    for (int r = 0; r < YAZMAC_SAYISI; ++r) {
        sonYazan[r] = -1;
        sonOkuyan[r] = -1;
    }

    std::vector<int> idCevrim(static_cast<std::size_t>(n), 0);
    idCevrim[0] = 2;

    for (int i = 0; i < n; ++i) {
        const Kda32Komut& ki = isKomutlari[static_cast<std::size_t>(i)];
        const int satirI = orijinalSatirlar[static_cast<std::size_t>(i)];

        int beklenenId = (i == 0) ? 2 : (idCevrim[static_cast<std::size_t>(i - 1)] + 1);

        // 1) RAW kontrolu (okunan kaynak yazmaclar)
        int okunan[2] = {-1, -1};
        const int okunanAdet = KomutOkur(ki, okunan);
        for (int a = 0; a < okunanAdet; ++a) {
            const int reg = okunan[a];
            const int j = sonYazan[reg];
            if (j != -1) {
                const int mesafe = i - j;
                if (mesafe <= BORU_HATTI_PENCERE) {
                    const Kda32Komut& kj = isKomutlari[static_cast<std::size_t>(j)];
                    int bekleme = 0;
                    if (!forwardingAcik) {
                        bekleme = 3 - mesafe;
                        const int adayId = idCevrim[static_cast<std::size_t>(j)] + 3;
                        if (adayId > beklenenId) {
                            beklenenId = adayId;
                        }
                    } else if (KomutBellekOkuMu(kj.op) && mesafe == 1) {
                        bekleme = 1;
                        const int adayId = idCevrim[static_cast<std::size_t>(j)] + 2;
                        if (adayId > beklenenId) {
                            beklenenId = adayId;
                        }
                    }

                    HazardKaydi kayit;
                    kayit.tip = HazardTipi::RAW;
                    kayit.ureticiSatir = orijinalSatirlar[static_cast<std::size_t>(j)];
                    kayit.tuketiciSatir = satirI;
                    kayit.yazmac = reg;
                    kayit.mesafe = mesafe;
                    kayit.bekleme = bekleme;
                    std::ostringstream ac;
                    ac << "Satir " << kayit.ureticiSatir << " -> " << kayit.tuketiciSatir
                       << " R" << reg << " RAW (mesafe=" << mesafe
                       << ", bekleme=" << bekleme << ")";
                    kayit.aciklama = ac.str();

                    rapor.kayitlar.push_back(std::move(kayit));
                    ++rapor.rawSayisi;
                }
            }
        }

        // 2) WAR ve WAW kontrolu (yazilan hedef yazmac)
        const int yazilan = KomutYazar(ki);
        if (yazilan != -1) {
            const int jOku = sonOkuyan[yazilan];
            if (jOku != -1 && (i - jOku) <= BORU_HATTI_PENCERE) {
                HazardKaydi kayit;
                kayit.tip = HazardTipi::WAR;
                kayit.ureticiSatir = orijinalSatirlar[static_cast<std::size_t>(jOku)];
                kayit.tuketiciSatir = satirI;
                kayit.yazmac = yazilan;
                kayit.mesafe = i - jOku;
                kayit.bekleme = 0;
                std::ostringstream ac;
                ac << "Satir " << kayit.ureticiSatir << " -> " << kayit.tuketiciSatir
                   << " R" << yazilan << " WAR (sirali boru hattinda bekleme=0)";
                kayit.aciklama = ac.str();
                rapor.kayitlar.push_back(std::move(kayit));
                ++rapor.warSayisi;
            }

            const int jYaz = sonYazan[yazilan];
            if (jYaz != -1 && (i - jYaz) <= BORU_HATTI_PENCERE) {
                HazardKaydi kayit;
                kayit.tip = HazardTipi::WAW;
                kayit.ureticiSatir = orijinalSatirlar[static_cast<std::size_t>(jYaz)];
                kayit.tuketiciSatir = satirI;
                kayit.yazmac = yazilan;
                kayit.mesafe = i - jYaz;
                kayit.bekleme = 0;
                std::ostringstream ac;
                ac << "Satir " << kayit.ureticiSatir << " -> " << kayit.tuketiciSatir
                   << " R" << yazilan << " WAW (sirali boru hattinda bekleme=0)";
                kayit.aciklama = ac.str();
                rapor.kayitlar.push_back(std::move(kayit));
                ++rapor.wawSayisi;
            }
        }

        // 3) Kontrol tehlikesi (BEQ, BNE, J)
        if (KomutDallanmaMi(ki.op)) {
            HazardKaydi kayit;
            kayit.tip = HazardTipi::KONTROL;
            kayit.ureticiSatir = satirI;
            kayit.tuketiciSatir = satirI;
            kayit.yazmac = -1;
            kayit.mesafe = 0;
            kayit.bekleme = 2;
            std::ostringstream ac;
            ac << "Satir " << satirI << " " << OpAdi(ki.op)
               << " kontrol tehlikesi (alinirsa 2 cevrim iptal)";
            kayit.aciklama = ac.str();
            rapor.kayitlar.push_back(std::move(kayit));
            ++rapor.kontrolSayisi;
        }

        idCevrim[static_cast<std::size_t>(i)] = beklenenId;

        // En son okuyan/yazan tablolarini guncelle
        for (int a = 0; a < okunanAdet; ++a) {
            sonOkuyan[okunan[a]] = i;
        }
        if (yazilan != -1) {
            sonYazan[yazilan] = i;
        }
    }

    rapor.tahminiCevrim = idCevrim[static_cast<std::size_t>(n - 1)] + 3;
    const int idealCevrim = n + 4;
    rapor.toplamBekleme = std::max(0, rapor.tahminiCevrim - idealCevrim);
    rapor.tahminiCpi = static_cast<double>(rapor.tahminiCevrim) / static_cast<double>(n);

    return rapor;
}

std::string HazardRaporuMetne(const HazardRaporu& rapor) {
    std::ostringstream os;
    os << "=== KDA-32 Tehlike (Hazard) Analiz Raporu ===\n";
    os << "Forwarding       : " << (rapor.forwardingAcik ? "ACIK" : "KAPALI") << "\n";
    os << "Is Komut Sayisi  : " << rapor.isKomutSayisi << "\n";
    os << "RAW / WAR / WAW  : " << rapor.rawSayisi << " / "
       << rapor.warSayisi << " / " << rapor.wawSayisi << "\n";
    os << "Kontrol Tehlikesi: " << rapor.kontrolSayisi << "\n";
    os << "Yapisal Tehlike  : " << rapor.yapisalSayisi
       << " (" << rapor.yapisalGerekce << ")\n";
    os << "Toplam Bekleme   : " << rapor.toplamBekleme << " cevrim\n";
    os << "Tahmini Cevrim   : " << rapor.tahminiCevrim
       << " (CPI: " << std::fixed << std::setprecision(2) << rapor.tahminiCpi << ")\n";

    if (!rapor.kayitlar.empty()) {
        os << "--- Tespit Edilen Tehlikeler ---\n";
        for (const HazardKaydi& k : rapor.kayitlar) {
            os << "  [" << HazardTipiAdi(k.tip) << "] " << k.aciklama << "\n";
        }
    }
    return os.str();
}

void HazardRaporuYazdir(const HazardRaporu& rapor, std::ostream& os) {
    os << HazardRaporuMetne(rapor);
}

std::vector<std::uint32_t> OptimizeEt(const std::vector<std::uint32_t>& prog,
                                      bool oluYazmaTemizle) {
    const int n = static_cast<int>(prog.size());
    if (n <= 1) {
        return prog;
    }

    const bool dallanmaVar = programDallanmaIcerirMi(prog);
    const bool oluTemizlemeEtkin = oluYazmaTemizle && !dallanmaVar;

    // 1) Temel blok liderlerini belirle
    std::vector<bool> lider(static_cast<std::size_t>(n), false);
    lider[0] = true;

    for (int i = 0; i < n; ++i) {
        const Kda32Komut k = KomutCoz(prog[static_cast<std::size_t>(i)]);
        if (k.op == Op::BEQ || k.op == Op::BNE) {
            const int hedef = i + 1 + k.imm;
            if (hedef >= 0 && hedef < n) {
                lider[static_cast<std::size_t>(hedef)] = true;
            }
            if (i + 1 < n) {
                lider[static_cast<std::size_t>(i + 1)] = true;
            }
        } else if (k.op == Op::J) {
            const int hedef = static_cast<int>(k.hedef);
            if (hedef >= 0 && hedef < n) {
                lider[static_cast<std::size_t>(hedef)] = true;
            }
            if (i + 1 < n) {
                lider[static_cast<std::size_t>(i + 1)] = true;
            }
        } else if (k.op == Op::HALT) {
            if (i + 1 < n) {
                lider[static_cast<std::size_t>(i + 1)] = true;
            }
        }
    }

    // 2) Her temel bloku kendi icinde cizelgele (sonlandirici yerinde kalir)
    std::vector<std::uint32_t> sonuc;
    sonuc.reserve(prog.size());

    int bas = 0;
    while (bas < n) {
        int son = bas + 1;
        while (son < n && !lider[static_cast<std::size_t>(son)]) {
            ++son;
        }

        const Kda32Komut sonKomut = KomutCoz(prog[static_cast<std::size_t>(son - 1)]);
        const bool sonlandiriciVar = blokSonlandiriciMi(sonKomut.op);
        const int govdeSon = sonlandiriciVar ? (son - 1) : son;

        std::vector<std::uint32_t> govde(
            prog.begin() + bas,
            prog.begin() + govdeSon);

        if (oluTemizlemeEtkin) {
            govde = oluYazmalariTemizle(govde);
        }

        std::vector<std::uint32_t> cizelgelenmis = temelBlokCizelgele(govde);
        sonuc.insert(sonuc.end(), cizelgelenmis.begin(), cizelgelenmis.end());

        if (sonlandiriciVar) {
            sonuc.push_back(prog[static_cast<std::size_t>(son - 1)]);
        }

        bas = son;
    }

    return sonuc;
}

std::string OnceSonraTablosuMetne(const std::vector<std::uint32_t>& onceki,
                                  const std::vector<std::uint32_t>& sonraki,
                                  bool forwardingAcik) {
    const HazardRaporu rOnce = HazardAnalizEt(onceki, forwardingAcik);
    const HazardRaporu rSonra = HazardAnalizEt(sonraki, forwardingAcik);

    std::ostringstream os;
    os << "=== Optimizasyon Once / Sonra Karsilastirmasi (Forwarding="
       << (forwardingAcik ? "ACIK" : "KAPALI") << ") ===\n";
    os << std::left << std::setw(22) << "Metrik"
       << std::right << std::setw(12) << "Once"
       << std::setw(12) << "Sonra" << "\n";
    os << std::string(46, '-') << "\n";
    os << std::left << std::setw(22) << "Is Komut Sayisi"
       << std::right << std::setw(12) << rOnce.isKomutSayisi
       << std::setw(12) << rSonra.isKomutSayisi << "\n";
    os << std::left << std::setw(22) << "RAW Tehlikesi"
       << std::right << std::setw(12) << rOnce.rawSayisi
       << std::setw(12) << rSonra.rawSayisi << "\n";
    os << std::left << std::setw(22) << "Toplam Bekleme"
       << std::right << std::setw(12) << rOnce.toplamBekleme
       << std::setw(12) << rSonra.toplamBekleme << "\n";
    os << std::left << std::setw(22) << "Tahmini Cevrim"
       << std::right << std::setw(12) << rOnce.tahminiCevrim
       << std::setw(12) << rSonra.tahminiCevrim << "\n";
    os << std::left << std::setw(22) << "Tahmini CPI"
       << std::right << std::fixed << std::setprecision(2)
       << std::setw(12) << rOnce.tahminiCpi
       << std::setw(12) << rSonra.tahminiCpi << "\n";
    return os.str();
}

void OnceSonraTablosuYazdir(const std::vector<std::uint32_t>& onceki,
                            const std::vector<std::uint32_t>& sonraki,
                            bool forwardingAcik,
                            std::ostream& os) {
    os << OnceSonraTablosuMetne(onceki, sonraki, forwardingAcik);
}

} // namespace kda32
