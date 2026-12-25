#include "cevirici.h"

#include <cctype>
#include <iomanip>
#include <sstream>

#include "../veri_yapilari/yigin_kuyruk.h"

namespace kda32 {

void AgaciSil(IfadeDugum* kok) {
    if (kok == nullptr) {
        return;
    }
    for (IfadeDugum* c : kok->cocuklar) {
        AgaciSil(c);
    }
    delete kok;
}

namespace {

enum class BelirtecTipi {
    Son = 0,
    Tanimlayici,
    Sayi,
    Esittir,
    Arti,
    Eksi,
    SolPar,
    SagPar,
    Virgul,
    Gecersiz
};

struct Belirtec {
    BelirtecTipi tip = BelirtecTipi::Son;
    std::string metin;
    std::int32_t sayi = 0;
};

std::vector<Belirtec> SatirBelirtecle(const std::string& satir, std::string& hata) {
    std::vector<Belirtec> liste;
    std::size_t i = 0u;
    const std::size_t n = satir.size();

    while (i < n) {
        const unsigned char ch = static_cast<unsigned char>(satir[i]);
        if (std::isspace(ch) != 0) {
            ++i;
            continue;
        }
        if (satir[i] == '#' || (satir[i] == '/' && i + 1u < n && satir[i + 1u] == '/')) {
            break;
        }
        if (std::isalpha(ch) != 0 || satir[i] == '_') {
            std::size_t bas = i;
            while (i < n && (std::isalnum(static_cast<unsigned char>(satir[i])) != 0 || satir[i] == '_')) {
                ++i;
            }
            Belirtec b;
            b.tip = BelirtecTipi::Tanimlayici;
            b.metin = satir.substr(bas, i - bas);
            liste.push_back(b);
            continue;
        }
        if (std::isdigit(ch) != 0) {
            std::size_t bas = i;
            while (i < n && std::isdigit(static_cast<unsigned char>(satir[i])) != 0) {
                ++i;
            }
            Belirtec b;
            b.tip = BelirtecTipi::Sayi;
            b.metin = satir.substr(bas, i - bas);
            try {
                b.sayi = std::stoi(b.metin);
            } catch (...) {
                hata = "Sayi sinir disi: " + b.metin;
                return {};
            }
            liste.push_back(b);
            continue;
        }

        Belirtec b;
        b.metin.assign(1u, satir[i]);
        switch (satir[i]) {
            case '=': b.tip = BelirtecTipi::Esittir; break;
            case '+': b.tip = BelirtecTipi::Arti; break;
            case '-': b.tip = BelirtecTipi::Eksi; break;
            case '(': b.tip = BelirtecTipi::SolPar; break;
            case ')': b.tip = BelirtecTipi::SagPar; break;
            case ',': b.tip = BelirtecTipi::Virgul; break;
            default:
                hata = std::string("Tanimsiz karakter: '") + satir[i] + "'";
                return {};
        }
        liste.push_back(b);
        ++i;
    }

    Belirtec son;
    son.tip = BelirtecTipi::Son;
    liste.push_back(son);
    return liste;
}

class AyrIstirici {
public:
    static constexpr int MAKS_DERINLIK = 64;

    explicit AyrIstirici(const std::vector<Belirtec>& belirtecler)
        : b_(belirtecler), pos_(0u), derinlik_(0), hata_() {}

    IfadeDugum* IfadeCoz() {
        if (++derinlik_ > MAKS_DERINLIK) {
            hata_ = "Cok derin ic ice ifade/parantez (sinir: 64).";
            --derinlik_;
            return nullptr;
        }
        IfadeDugum* sol = TerimCoz();
        if (sol == nullptr) {
            --derinlik_;
            return nullptr;
        }
        while (Mevcut().tip == BelirtecTipi::Arti || Mevcut().tip == BelirtecTipi::Eksi) {
            const BelirtecTipi op = Mevcut().tip;
            ++pos_;
            IfadeDugum* sag = TerimCoz();
            if (sag == nullptr) {
                AgaciSil(sol);
                --derinlik_;
                return nullptr;
            }
            IfadeDugum* yeni = new IfadeDugum();
            yeni->tip = (op == BelirtecTipi::Arti) ? DugumTipi::Toplama : DugumTipi::Cikarma;
            yeni->cocuklar.push_back(sol);
            yeni->cocuklar.push_back(sag);
            sol = yeni;
        }
        --derinlik_;
        return sol;
    }

    bool SondaMi() const {
        return Mevcut().tip == BelirtecTipi::Son;
    }

    const std::string& Hata() const {
        return hata_;
    }

private:
    const Belirtec& Mevcut() const {
        return b_[pos_];
    }

    IfadeDugum* TerimCoz() {
        if (Mevcut().tip == BelirtecTipi::Eksi) {
            ++pos_;
            IfadeDugum* ic = TerimCoz();
            if (ic == nullptr) {
                return nullptr;
            }
            if (ic->tip == DugumTipi::Sayi) {
                ic->sayiDegeri = -ic->sayiDegeri;
                return ic;
            }
            IfadeDugum* sifir = new IfadeDugum();
            sifir->tip = DugumTipi::Sayi;
            sifir->sayiDegeri = 0;

            IfadeDugum* eksi = new IfadeDugum();
            eksi->tip = DugumTipi::Cikarma;
            eksi->cocuklar.push_back(sifir);
            eksi->cocuklar.push_back(ic);
            return eksi;
        }

        if (Mevcut().tip == BelirtecTipi::Sayi) {
            IfadeDugum* d = new IfadeDugum();
            d->tip = DugumTipi::Sayi;
            d->sayiDegeri = Mevcut().sayi;
            ++pos_;
            return d;
        }

        if (Mevcut().tip == BelirtecTipi::SolPar) {
            ++pos_;
            IfadeDugum* ic = IfadeCoz();
            if (ic == nullptr) {
                return nullptr;
            }
            if (Mevcut().tip != BelirtecTipi::SagPar) {
                hata_ = "Kapanmamis parantez ')' bekleniyordu.";
                AgaciSil(ic);
                return nullptr;
            }
            ++pos_;
            return ic;
        }

        if (Mevcut().tip == BelirtecTipi::Tanimlayici) {
            const std::string ad = Mevcut().metin;
            ++pos_;
            if (Mevcut().tip == BelirtecTipi::SolPar) {
                return FonksiyonCagrisiCoz(ad);
            }
            IfadeDugum* d = new IfadeDugum();
            d->tip = DugumTipi::Degisken;
            d->ad = ad;
            return d;
        }

        hata_ = "Beklenmeyen belirtec: '" + Mevcut().metin + "'";
        return nullptr;
    }

    IfadeDugum* FonksiyonCagrisiCoz(const std::string& ad) {
        DugumTipi tip = DugumTipi::Sayi;
        std::size_t beklenenArg = 0u;
        if (ad == "PAKETLE") {
            tip = DugumTipi::CagriPaketle;
            beklenenArg = 5u;
        } else if (ad == "COZ") {
            tip = DugumTipi::CagriCoz;
            beklenenArg = 2u;
        } else if (ad == "ESLES") {
            tip = DugumTipi::CagriEsles;
            beklenenArg = 1u;
        } else if (ad == "ONCELIK") {
            tip = DugumTipi::CagriOncelik;
            beklenenArg = 2u;
        } else {
            hata_ = "Bilinmeyen fonksiyon: " + ad;
            return nullptr;
        }

        ++pos_; // '(' atla
        IfadeDugum* cagri = new IfadeDugum();
        cagri->tip = tip;
        cagri->ad = ad;

        if (Mevcut().tip != BelirtecTipi::SagPar) {
            for (;;) {
                IfadeDugum* arg = IfadeCoz();
                if (arg == nullptr) {
                    AgaciSil(cagri);
                    return nullptr;
                }
                cagri->cocuklar.push_back(arg);
                if (Mevcut().tip == BelirtecTipi::Virgul) {
                    ++pos_;
                    continue;
                }
                break;
            }
        }

        if (Mevcut().tip != BelirtecTipi::SagPar) {
            hata_ = ad + " cagrisinda ')' bekleniyordu.";
            AgaciSil(cagri);
            return nullptr;
        }
        ++pos_;

        if (cagri->cocuklar.size() != beklenenArg) {
            hata_ = ad + " fonksiyonu " + std::to_string(beklenenArg) +
                    " arguman bekler, verilen: " + std::to_string(cagri->cocuklar.size());
            AgaciSil(cagri);
            return nullptr;
        }
        return cagri;
    }

    const std::vector<Belirtec>& b_;
    std::size_t pos_;
    int derinlik_;
    std::string hata_;
};

class KodUretici {
public:
    KodUretici(kampus::veri::HashTablosu<std::string, int>& degTablo,
               std::vector<std::uint32_t>& program,
               bool ozelKomutYok)
        : degTablo_(degTablo),
          prog_(program),
          geciciHavuz_(),
          sonrakiDegReg_(1),
          ozelKomutYok_(ozelKomutYok),
          hata_() {
        // Gecici yazmac havuzunu R15..R10 (ustten) baslatir; degiskenler R1'den yukari buyur.
        // Her gecici tahsisinde degiskenlerle cakisma kontrolu yapilir.
        for (int r = 8; r < YAZMAC_SAYISI; ++r) {
            geciciHavuz_.it(r);
        }
    }

    int DegiskenYazmaciAlVeyaAyir(const std::string& ad) {
        const int* mevcut = degTablo_.bul(ad);
        if (mevcut != nullptr) {
            return *mevcut;
        }
        if (sonrakiDegReg_ >= 8) {
            // 8..15 gecici havuzla paylasilir; havuzda bos varsa en dusuk serbesti kullan
            if (sonrakiDegReg_ >= YAZMAC_SAYISI - 2) {
                hata_ = "Yazmac tukendi (en fazla " + std::to_string(YAZMAC_SAYISI - 3) +
                        " degisken desteklenir): " + ad;
                return -1;
            }
        }
        const int r = sonrakiDegReg_++;
        degTablo_.ekle(ad, r);
        return r;
    }

    int GeciciAl() {
        while (!geciciHavuz_.bosMu()) {
            int r = -1;
            geciciHavuz_.cikar(r);
            if (r >= sonrakiDegReg_) {
                return r;
            }
        }
        hata_ = "Gecici yazmac havuzu tukendi (ifade cok karmasik veya cok fazla degisken var).";
        return -1;
    }

    void GeciciBirak(int r) {
        if (r >= sonrakiDegReg_ && r < YAZMAC_SAYISI) {
            geciciHavuz_.it(r);
        }
    }

    // Sabit bir 32-bit degeri hedef yazmaca yukler.
    void SabitYukle(std::uint8_t rd, std::int32_t deger) {
        if (deger >= -131072 && deger <= 131071) {
            prog_.push_back(KodlaI(Op::ADDI, rd, 0u, deger));
            return;
        }
        const std::uint32_t u = static_cast<std::uint32_t>(deger);
        const std::uint32_t ust = (u >> 16) & 0xFFFFu;
        const std::uint32_t alt = u & 0xFFFFu;
        prog_.push_back(KodlaI(Op::ADDI, rd, 0u, static_cast<std::int32_t>(ust)));
        prog_.push_back(KodlaI(Op::SHLI, rd, rd, 16));
        if (alt != 0u) {
            const int t = GeciciAl();
            if (t >= 0) {
                prog_.push_back(KodlaI(Op::ADDI, static_cast<std::uint8_t>(t), 0u,
                                       static_cast<std::int32_t>(alt)));
                prog_.push_back(KodlaR(Op::OR, rd, rd, static_cast<std::uint8_t>(t)));
                GeciciBirak(t);
            }
        }
    }

    // Postorder kod uretimi: dugumun sonucunu 'hedefReg' yazmacina yazar.
    bool Uret(const IfadeDugum* d, int hedefReg) {
        if (d == nullptr) {
            return false;
        }
        const auto rd = static_cast<std::uint8_t>(hedefReg);

        switch (d->tip) {
            case DugumTipi::Sayi:
                SabitYukle(rd, d->sayiDegeri);
                return hata_.empty();

            case DugumTipi::Degisken: {
                const int* r = degTablo_.bul(d->ad);
                if (r == nullptr) {
                    hata_ = "Tanimsiz degisken: " + d->ad;
                    return false;
                }
                if (*r != hedefReg) {
                    prog_.push_back(KodlaI(Op::ADDI, rd, static_cast<std::uint8_t>(*r), 0));
                }
                return true;
            }

            case DugumTipi::Toplama:
            case DugumTipi::Cikarma: {
                // Sabit sag terim optimizasyonu: x + imm -> ADDI
                if (d->cocuklar[1]->tip == DugumTipi::Sayi) {
                    const std::int32_t imm = (d->tip == DugumTipi::Toplama)
                        ? d->cocuklar[1]->sayiDegeri
                        : -d->cocuklar[1]->sayiDegeri;
                    if (imm >= -131072 && imm <= 131071) {
                        if (!Uret(d->cocuklar[0], hedefReg)) {
                            return false;
                        }
                        prog_.push_back(KodlaI(Op::ADDI, rd, rd, imm));
                        return true;
                    }
                }
                const int tSol = GeciciAl();
                if (tSol < 0) return false;
                if (!Uret(d->cocuklar[0], tSol)) {
                    GeciciBirak(tSol);
                    return false;
                }
                const int tSag = GeciciAl();
                if (tSag < 0) {
                    GeciciBirak(tSol);
                    return false;
                }
                if (!Uret(d->cocuklar[1], tSag)) {
                    GeciciBirak(tSag);
                    GeciciBirak(tSol);
                    return false;
                }
                prog_.push_back(KodlaR(
                    d->tip == DugumTipi::Toplama ? Op::ADD : Op::SUB,
                    rd,
                    static_cast<std::uint8_t>(tSol),
                    static_cast<std::uint8_t>(tSag)));
                GeciciBirak(tSag);
                GeciciBirak(tSol);
                return true;
            }

            case DugumTipi::CagriPaketle:
                return UretPaketle(d, hedefReg);

            case DugumTipi::CagriCoz:
                return UretCoz(d, hedefReg);

            case DugumTipi::CagriEsles:
                return UretEsles(d, hedefReg);

            case DugumTipi::CagriOncelik:
                return UretOncelik(d, hedefReg);
        }
        return false;
    }

    const std::string& Hata() const {
        return hata_;
    }

private:
    bool UretPaketle(const IfadeDugum* d, int hedefReg) {
        // PAKETLE(kat, acil, bina, donem, bayrak)
        // ust16 = ((kat & 0xF) << 12) | ((acil & 0xF) << 8) | (bina & 0xFF)
        // alt16 = ((donem & 0xFF) << 8) | (bayrak & 0xFF)
        const auto rd = static_cast<std::uint8_t>(hedefReg);

        const int rUst = GeciciAl();
        const int rTmp = GeciciAl();
        if (rUst < 0 || rTmp < 0) {
            if (rTmp >= 0) GeciciBirak(rTmp);
            if (rUst >= 0) GeciciBirak(rUst);
            return false;
        }

        // 1) ust16 hesapla -> rUst
        if (d->cocuklar[0]->tip == DugumTipi::Sayi &&
            d->cocuklar[1]->tip == DugumTipi::Sayi &&
            d->cocuklar[2]->tip == DugumTipi::Sayi) {
            const std::uint32_t ust16 =
                ((static_cast<std::uint32_t>(d->cocuklar[0]->sayiDegeri) & 0x0Fu) << 12) |
                ((static_cast<std::uint32_t>(d->cocuklar[1]->sayiDegeri) & 0x0Fu) << 8)  |
                (static_cast<std::uint32_t>(d->cocuklar[2]->sayiDegeri) & 0xFFu);
            SabitYukle(static_cast<std::uint8_t>(rUst), static_cast<std::int32_t>(ust16));
        } else {
            if (!Uret(d->cocuklar[0], rUst)) { GeciciBirak(rTmp); GeciciBirak(rUst); return false; }
            prog_.push_back(KodlaI(Op::ANDI, static_cast<std::uint8_t>(rUst), static_cast<std::uint8_t>(rUst), 0x0F));
            prog_.push_back(KodlaI(Op::SHLI, static_cast<std::uint8_t>(rUst), static_cast<std::uint8_t>(rUst), 12));

            if (!Uret(d->cocuklar[1], rTmp)) { GeciciBirak(rTmp); GeciciBirak(rUst); return false; }
            prog_.push_back(KodlaI(Op::ANDI, static_cast<std::uint8_t>(rTmp), static_cast<std::uint8_t>(rTmp), 0x0F));
            prog_.push_back(KodlaI(Op::SHLI, static_cast<std::uint8_t>(rTmp), static_cast<std::uint8_t>(rTmp), 8));
            prog_.push_back(KodlaR(Op::OR, static_cast<std::uint8_t>(rUst), static_cast<std::uint8_t>(rUst), static_cast<std::uint8_t>(rTmp)));

            if (!Uret(d->cocuklar[2], rTmp)) { GeciciBirak(rTmp); GeciciBirak(rUst); return false; }
            prog_.push_back(KodlaI(Op::ANDI, static_cast<std::uint8_t>(rTmp), static_cast<std::uint8_t>(rTmp), 0xFF));
            prog_.push_back(KodlaR(Op::OR, static_cast<std::uint8_t>(rUst), static_cast<std::uint8_t>(rUst), static_cast<std::uint8_t>(rTmp)));
        }

        // 2) alt16 hesapla -> rAlt (rTmp icinde)
        if (d->cocuklar[3]->tip == DugumTipi::Sayi &&
            d->cocuklar[4]->tip == DugumTipi::Sayi) {
            const std::uint32_t alt16 =
                ((static_cast<std::uint32_t>(d->cocuklar[3]->sayiDegeri) & 0xFFu) << 8) |
                (static_cast<std::uint32_t>(d->cocuklar[4]->sayiDegeri) & 0xFFu);
            SabitYukle(static_cast<std::uint8_t>(rTmp), static_cast<std::int32_t>(alt16));
        } else {
            const int rAlt2 = GeciciAl();
            if (rAlt2 < 0) { GeciciBirak(rTmp); GeciciBirak(rUst); return false; }
            if (!Uret(d->cocuklar[3], rTmp)) { GeciciBirak(rAlt2); GeciciBirak(rTmp); GeciciBirak(rUst); return false; }
            prog_.push_back(KodlaI(Op::ANDI, static_cast<std::uint8_t>(rTmp), static_cast<std::uint8_t>(rTmp), 0xFF));
            prog_.push_back(KodlaI(Op::SHLI, static_cast<std::uint8_t>(rTmp), static_cast<std::uint8_t>(rTmp), 8));

            if (!Uret(d->cocuklar[4], rAlt2)) { GeciciBirak(rAlt2); GeciciBirak(rTmp); GeciciBirak(rUst); return false; }
            prog_.push_back(KodlaI(Op::ANDI, static_cast<std::uint8_t>(rAlt2), static_cast<std::uint8_t>(rAlt2), 0xFF));
            prog_.push_back(KodlaR(Op::OR, static_cast<std::uint8_t>(rTmp), static_cast<std::uint8_t>(rTmp), static_cast<std::uint8_t>(rAlt2)));
            GeciciBirak(rAlt2);
        }

        // 3) Birlesim: ozel PAKETLE komutu veya temel RISC acilimi
        if (!ozelKomutYok_) {
            prog_.push_back(KodlaR(Op::PAKETLE, rd,
                                   static_cast<std::uint8_t>(rUst),
                                   static_cast<std::uint8_t>(rTmp)));
        } else {
            prog_.push_back(KodlaI(Op::SHLI, static_cast<std::uint8_t>(rUst),
                                   static_cast<std::uint8_t>(rUst), 16));
            prog_.push_back(KodlaI(Op::ANDI, static_cast<std::uint8_t>(rTmp),
                                   static_cast<std::uint8_t>(rTmp), 0xFFFF));
            prog_.push_back(KodlaR(Op::OR, rd,
                                   static_cast<std::uint8_t>(rUst),
                                   static_cast<std::uint8_t>(rTmp)));
        }

        GeciciBirak(rTmp);
        GeciciBirak(rUst);
        return true;
    }

    bool UretCoz(const IfadeDugum* d, int hedefReg) {
        if (d->cocuklar[1]->tip != DugumTipi::Sayi) {
            hata_ = "COZ ikinci argumani sabit alan kodu (0..4) olmalidir.";
            return false;
        }
        const std::int32_t alan = d->cocuklar[1]->sayiDegeri;
        const int rX = GeciciAl();
        if (rX < 0) return false;
        if (!Uret(d->cocuklar[0], rX)) {
            GeciciBirak(rX);
            return false;
        }
        const auto rd = static_cast<std::uint8_t>(hedefReg);
        const auto rs = static_cast<std::uint8_t>(rX);

        if (!ozelKomutYok_) {
            prog_.push_back(KodlaI(Op::COZ, rd, rs, alan));
        } else {
            switch (alan) {
                case 0:
                    prog_.push_back(KodlaI(Op::SHRI, rd, rs, 28));
                    prog_.push_back(KodlaI(Op::ANDI, rd, rd, 0x0F));
                    break;
                case 1:
                    prog_.push_back(KodlaI(Op::SHRI, rd, rs, 24));
                    prog_.push_back(KodlaI(Op::ANDI, rd, rd, 0x0F));
                    break;
                case 2:
                    prog_.push_back(KodlaI(Op::SHRI, rd, rs, 16));
                    prog_.push_back(KodlaI(Op::ANDI, rd, rd, 0xFF));
                    break;
                case 3:
                    prog_.push_back(KodlaI(Op::SHRI, rd, rs, 8));
                    prog_.push_back(KodlaI(Op::ANDI, rd, rd, 0xFF));
                    break;
                case 4:
                    prog_.push_back(KodlaI(Op::ANDI, rd, rs, 0xFF));
                    break;
                default:
                    prog_.push_back(KodlaI(Op::ADDI, rd, 0u, 0));
                    break;
            }
        }
        GeciciBirak(rX);
        return true;
    }

    bool UretEsles(const IfadeDugum* d, int hedefReg) {
        const int rX = GeciciAl();
        if (rX < 0) return false;
        if (!Uret(d->cocuklar[0], rX)) {
            GeciciBirak(rX);
            return false;
        }
        const auto rd = static_cast<std::uint8_t>(hedefReg);
        const auto rs = static_cast<std::uint8_t>(rX);

        if (!ozelKomutYok_) {
            prog_.push_back(KodlaR(Op::ESLES, rd, rs, 0u));
            GeciciBirak(rX);
            return true;
        }

        // -ozel_komut_yok: F(A,B,C,D) = B * (A + C * D') temel RISC komutlariyla
        const int t1 = GeciciAl();
        const int t2 = GeciciAl();
        if (t1 < 0 || t2 < 0) {
            if (t2 >= 0) GeciciBirak(t2);
            if (t1 >= 0) GeciciBirak(t1);
            GeciciBirak(rX);
            return false;
        }
        const auto rt1 = static_cast<std::uint8_t>(t1);
        const auto rt2 = static_cast<std::uint8_t>(t2);

        prog_.push_back(KodlaI(Op::SHRI, rt1, rs, 3));   // D
        prog_.push_back(KodlaI(Op::ANDI, rt1, rt1, 1));
        prog_.push_back(KodlaI(Op::ADDI, rt2, 0u, 1));
        prog_.push_back(KodlaR(Op::XOR,  rt1, rt1, rt2)); // D'
        prog_.push_back(KodlaI(Op::SHRI, rt2, rs, 2));   // C
        prog_.push_back(KodlaI(Op::ANDI, rt2, rt2, 1));
        prog_.push_back(KodlaR(Op::AND,  rt1, rt1, rt2)); // C * D'
        prog_.push_back(KodlaI(Op::ANDI, rt2, rs, 1));   // A
        prog_.push_back(KodlaR(Op::OR,   rt1, rt1, rt2)); // A + C * D'
        prog_.push_back(KodlaI(Op::SHRI, rt2, rs, 1));   // B
        prog_.push_back(KodlaI(Op::ANDI, rt2, rt2, 1));
        prog_.push_back(KodlaR(Op::AND,  rd,  rt1, rt2)); // B * (A + C * D')

        GeciciBirak(t2);
        GeciciBirak(t1);
        GeciciBirak(rX);
        return true;
    }

    bool UretOncelik(const IfadeDugum* d, int hedefReg) {
        const int rX = GeciciAl();
        const int rY = GeciciAl();
        if (rX < 0 || rY < 0) {
            if (rY >= 0) GeciciBirak(rY);
            if (rX >= 0) GeciciBirak(rX);
            return false;
        }
        if (!Uret(d->cocuklar[0], rX) || !Uret(d->cocuklar[1], rY)) {
            GeciciBirak(rY);
            GeciciBirak(rX);
            return false;
        }
        prog_.push_back(KodlaR(Op::ONCELIK, static_cast<std::uint8_t>(hedefReg),
                               static_cast<std::uint8_t>(rX),
                               static_cast<std::uint8_t>(rY)));
        GeciciBirak(rY);
        GeciciBirak(rX);
        return true;
    }

    kampus::veri::HashTablosu<std::string, int>& degTablo_;
    std::vector<std::uint32_t>& prog_;
    kampus::veri::Yigin<int> geciciHavuz_;
    int sonrakiDegReg_;
    bool ozelKomutYok_;
    std::string hata_;
};

} // namespace

DerlemeSonucu KkdDerle(const std::string& kaynakKod, bool ozelKomutYok) {
    DerlemeSonucu sonuc;
    KodUretici uretici(sonuc.degiskenTablosu, sonuc.program, ozelKomutYok);

    std::istringstream giris(kaynakKod);
    std::string satir;
    int satirNo = 0;

    while (std::getline(giris, satir)) {
        ++satirNo;
        std::string tokHata;
        const std::vector<Belirtec> belirtecler = SatirBelirtecle(satir, tokHata);
        if (!tokHata.empty()) {
            sonuc.basarili = false;
            sonuc.hataSatiri = satirNo;
            sonuc.hataMesaji = "Satir " + std::to_string(satirNo) + ": " + tokHata;
            return sonuc;
        }
        if (belirtecler.size() <= 1u) {
            continue; // Bos veya yorum satiri
        }
        if (belirtecler.size() < 4u ||
            belirtecler[0].tip != BelirtecTipi::Tanimlayici ||
            belirtecler[1].tip != BelirtecTipi::Esittir) {
            sonuc.basarili = false;
            sonuc.hataSatiri = satirNo;
            sonuc.hataMesaji = "Satir " + std::to_string(satirNo) +
                               ": 'degisken = ifade' bicimi bekleniyordu.";
            return sonuc;
        }

        const std::string solDeg = belirtecler[0].metin;
        std::vector<Belirtec> sagBelirtecler(belirtecler.begin() + 2, belirtecler.end());
        AyrIstirici ayr(sagBelirtecler);
        IfadeDugum* kok = ayr.IfadeCoz();
        if (kok == nullptr || !ayr.SondaMi()) {
            sonuc.basarili = false;
            sonuc.hataSatiri = satirNo;
            sonuc.hataMesaji = "Satir " + std::to_string(satirNo) + ": " +
                               (ayr.Hata().empty() ? "Satir sonunda fazla belirtec." : ayr.Hata());
            AgaciSil(kok);
            return sonuc;
        }

        const int hedefReg = uretici.DegiskenYazmaciAlVeyaAyir(solDeg);
        if (hedefReg < 0 || !uretici.Uret(kok, hedefReg)) {
            sonuc.basarili = false;
            sonuc.hataSatiri = satirNo;
            sonuc.hataMesaji = "Satir " + std::to_string(satirNo) + ": " + uretici.Hata();
            AgaciSil(kok);
            return sonuc;
        }
        AgaciSil(kok);
    }

    sonuc.program.push_back(KodlaR(Op::HALT, 0u, 0u, 0u));
    sonuc.basarili = true;
    return sonuc;
}

std::string ProgramListele(const std::vector<std::uint32_t>& prog) {
    std::ostringstream os;
    for (std::size_t i = 0u; i < prog.size(); ++i) {
        os << std::setw(3) << i << ": [0x"
           << std::hex << std::uppercase << std::setw(8) << std::setfill('0') << prog[i]
           << std::dec << std::setfill(' ') << "] "
           << KomutMetne(prog[i]) << '\n';
    }
    return os.str();
}

std::string OrnekKkdMetni() {
    return
        "# Ornek Kampus Komut Dili (.kkd) programi\n"
        "# Beklenen sonuclar: s1=118, u1=1, k1=12\n"
        "t1 = PAKETLE(3, 12, 45, 6, 7)\n"
        "d1 = PAKETLE(3, 10, 40, 4, 3)\n"
        "s1 = ONCELIK(t1, d1) + 3\n"
        "u1 = ESLES(t1)\n"
        "k1 = COZ(t1, 1)\n";
}

std::string AltiKomutZincirKkdMetni() {
    return
        "# 6 komutluk referans zincir (RAW + bagimsiz komutlar)\n"
        "a = 10\n"
        "b = a + 5\n"
        "c = b + 3\n"
        "d = 20\n"
        "e = d + 4\n"
        "f = e + 2\n";
}

std::vector<std::uint32_t> AltiKomutZincirProgrami() {
    // 6 is komutu + HALT:
    // 0: LW   R1, 0(R0)     (load-use ureticisi -> R1)
    // 1: ADD  R2, R1, R1    (R1 uzerinde load-use RAW!)
    // 2: ADDI R3, R2, 5     (R2 uzerinde RAW)
    // 3: ADDI R4, R0, 10    (bagimsiz)
    // 4: ADDI R5, R4, 7     (R4 uzerinde RAW)
    // 5: ADD  R6, R3, R5    (R3 ve R5 uzerinde RAW)
    // 6: HALT
    // FWD=0, OPT=0 -> 16 cevrim (6 bekleme)
    // FWD=0, OPT=1 -> 12 cevrim (2 bekleme)
    // FWD=1, OPT=0 -> 11 cevrim (1 load-use bekleme)
    // FWD=1, OPT=1 -> 10 cevrim (0 bekleme)
    return {
        KodlaI(Op::LW,   1u, 0u, 0),
        KodlaR(Op::ADD,  2u, 1u, 1u),
        KodlaI(Op::ADDI, 3u, 2u, 5),
        KodlaI(Op::ADDI, 4u, 0u, 10),
        KodlaI(Op::ADDI, 5u, 4u, 7),
        KodlaR(Op::ADD,  6u, 3u, 5u),
        KodlaR(Op::HALT, 0u, 0u, 0u)
    };
}

} // namespace kda32
