#include "kontrol_birimi.h"

#include <algorithm>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <vector>

#include "../asm_cekirdek/boole_asm.h"
#include "../asm_cekirdek/oncelik_asm.h"
#include "../asm_cekirdek/paket_asm.h"

namespace kampus::uygulama {

namespace {
// 30 Aralik 2019 Pazartesi'den bu yana gecen yerel gun: gun % 7 == 0 Pazartesi
std::uint32_t BugunGunu() {
    const std::time_t t = std::time(nullptr);
    std::tm y{};
    localtime_s(&y, &t);
    y.tm_hour = 12; y.tm_min = y.tm_sec = 0; y.tm_isdst = -1;
    std::tm b{};
    b.tm_year = 119; b.tm_mon = 11; b.tm_mday = 30; b.tm_hour = 12; b.tm_isdst = -1;
    return static_cast<std::uint32_t>(std::difftime(std::mktime(&y), std::mktime(&b)) / 86400.0 + 0.5);
}
const char* DurumMetni(yz::TalepDurumu d) {
    switch (d) {
        case yz::TalepDurumu::ACIK: return "ACIK";
        case yz::TalepDurumu::ESLESTI: return "ESLESTI";
        case yz::TalepDurumu::TAMAM: return "TAMAM";
        case yz::TalepDurumu::ONERILDI: return "ONERILDI";
    }
    return "?";
}
} // namespace

KontrolBirimi::KontrolBirimi(log::SistemGunlugu& gunluk)
    : gunluk_(gunluk),
      l1_(),
      sayaclar_{},
      profiller_(HASH_TABLO_BOYUTU),
      motor_(),
      nobetSirasi_(),
      beklemeSirasi_(32u),
      kampusAgaci_(),
      kaynakBst_(),
      kaynakAvl_(),
      graf_(),
      ayrintiModu_(false),
      sonUcIslem_{},
      sonUcIndeks_(0u),
      sonUcSayi_(0u) {
    asm_cekirdek::SayaclariSifirla(sayaclar_);
    OrnekVeriYukle();
}

void KontrolBirimi::BellegiSifirla() {
    l1_.Temizle();
    asm_cekirdek::SayaclariSifirla(sayaclar_);
    profiller_.temizle();
    motor_.sifirla();
    nobetSirasi_.temizle();
    beklemeSirasi_.temizle();
    kaynakBst_.temizle();
    kaynakAvl_.temizle();
}

void KontrolBirimi::OrnekVeriYukle() {
    // 4 duzeyli kampus hiyerarsisi: Fakulte -> Bolum -> Ders -> Materyal
    kampusAgaci_.temizle();
    kampusAgaci_.kokAyarla(1, "Muhendislik Fakultesi");
    kampusAgaci_.ekle(1, 10, "Bilgisayar Muhendisligi");
    kampusAgaci_.ekle(10, 100, "MYM203 Veri Yapilari");
    kampusAgaci_.ekle(100, 1000, "Ders Kitabi: Veri Yapilari");
    kampusAgaci_.ekle(10, 101, "MYM205 Bilgisayar Organizasyonu");
    kampusAgaci_.ekle(101, 1010, "Assembly Laboratuvar Notlari");

    // Kampus grafi: binalar (0..255), mesafe + engelsiz erisim bayragi
    graf_.temizle();
    graf_.kenarEkle(40, 41, 120, true, true);   // Merkez Kutuphane <-> Muh. A (engelsiz)
    graf_.kenarEkle(41, 45, 180, true, true);   // Muh. A <-> Bilgisayar Lab (engelsiz)
    graf_.kenarEkle(40, 42, 90, false, true);   // Merdivenli kisayol (engelliye uygun degil)
    graf_.kenarEkle(42, 45, 110, true, true);   // Muh. B <-> Bilgisayar Lab (engelsiz)
    graf_.kenarEkle(45, 50, 200, true, true);   // Bilgisayar Lab <-> Yemekhane (engelsiz)
    graf_.kenarEkle(40, 50, 350, true, true);   // Kutuphane <-> Yemekhane (engelsiz)

    // Sekil 3.4 binalari (B0..B8) ayni grafta; 8-40 baglantisi iki bolgeyi birlestirir
    graf_.kenarEkle(0, 3, 90, false, true);
    graf_.kenarEkle(0, 4, 120, true, true);
    graf_.kenarEkle(4, 3, 140, true, true);
    graf_.kenarEkle(0, 1, 100, true, true);
    graf_.kenarEkle(1, 2, 110, true, true);
    graf_.kenarEkle(2, 3, 130, true, true);
    graf_.kenarEkle(4, 5, 150, true, true);
    graf_.kenarEkle(5, 6, 160, true, true);
    graf_.kenarEkle(6, 7, 170, true, true);
    graf_.kenarEkle(7, 8, 180, true, true);
    graf_.kenarEkle(3, 8, 220, true, true);
    graf_.kenarEkle(8, 40, 150, true, true);
    motor_.gunAyarla(BugunGunu());
    motor_.grafAta(graf_);
    for (int b = 0; b < 9; ++b) motor_.bolgeAta(b, b / 3);
    for (int b : {40, 41, 42}) motor_.bolgeAta(b, 3);
    for (int b : {45, 50}) motor_.bolgeAta(b, 4);

    // Ornek ogrenci profilleri (ogrNo -> paket32)
    const std::uint32_t ogr1 = 1001u;
    const std::uint32_t ogr2 = 1002u;
    const std::uint32_t ogr3 = 1003u;
    const std::uint32_t p1 = asm_cekirdek::Paketle_ASM(
        3u, 12u, 45u, 6u, static_cast<std::uint8_t>(BAYRAK_A | BAYRAK_B | BAYRAK_C));
    const std::uint32_t p2 = asm_cekirdek::Paketle_ASM(
        1u, 10u, 40u, 4u, static_cast<std::uint8_t>(BAYRAK_B | BAYRAK_C | BAYRAK_UST_DONEM));
    const std::uint32_t p3 = asm_cekirdek::Paketle_ASM(
        4u, 14u, 50u, 2u, static_cast<std::uint8_t>(BAYRAK_A | BAYRAK_B | BAYRAK_REFAKAT));

    ProfilEkleVeyaGuncelle(ogr1, p1);
    ProfilEkleVeyaGuncelle(ogr2, p2);
    ProfilEkleVeyaGuncelle(ogr3, p3);

    nobetSirasi_.sonaEkle(veri::ListeOgesi{ogr1, 45u});
    nobetSirasi_.sonaEkle(veri::ListeOgesi{ogr2, 40u});
    nobetSirasi_.sonaEkle(veri::ListeOgesi{ogr3, 50u});

    // BST/AVL karsilastirmasi icin ornek kaynaklar
    kaynakBst_.temizle();
    kaynakAvl_.temizle();
    for (int id = 1; id <= 15; ++id) {
        const std::uint32_t p = asm_cekirdek::Paketle_ASM(
            static_cast<std::uint8_t>(id % 5),
            static_cast<std::uint8_t>((id % 14) + 1),
            static_cast<std::uint8_t>(40 + (id % 10)),
            static_cast<std::uint8_t>((id % 8) + 1),
            static_cast<std::uint8_t>(BAYRAK_A | BAYRAK_B));
        kaynakBst_.ekle(id, p);
        kaynakAvl_.ekle(id, p);
    }

    gunluk_.bilgi("Ornek kampus verileri bellekte hazirlandi.");
}

bool KontrolBirimi::ProfilEkleVeyaGuncelle(std::uint32_t ogrNo, std::uint32_t paket32) {
    if (ogrNo == 0u) return false;
    if (profiller_.varMi(ogrNo)) {
        profiller_.guncelle(ogrNo, paket32);
    } else {
        profiller_.ekle(ogrNo, paket32);
    }
    // Ayrintili kayit girilmediyse butun saatler bos, yetkinlik profildeki kategori (B aciksa) varsayilir.
    yz::DestekciKaydi k;
    std::uint32_t eski = 0u;
    if (!motor_.destekciGetir(ogrNo, k, eski)) {
        const PaketVerisi v = asm_cekirdek::Coz_ASM(paket32);
        k.ogrNo = ogrNo;
        k.saat[0] = k.saat[1] = 0xFFFFFFFFu;
        k.saat[2] = 0x0000FFFFu;
        if ((v.bayrak & BAYRAK_B) != 0u && v.kategori < yz::KATEGORI_SAYISI) {
            k.yetkinlik = static_cast<std::uint16_t>(1u << v.kategori);
        }
    }
    motor_.destekciKaydet(k, paket32);
    l1_.Yaz(ogrNo, paket32);
    return true;
}

bool KontrolBirimi::ProfilBul(std::uint32_t ogrNo, std::uint32_t& paket32, bool& l1Hit) {
    if (l1_.Oku(ogrNo, paket32)) {
        l1Hit = true;
        return true;
    }
    l1Hit = false;
    const std::uint32_t* bulunan = profiller_.bul(ogrNo);
    if (bulunan == nullptr) {
        return false;
    }
    paket32 = *bulunan;
    l1_.Yaz(ogrNo, paket32);
    return true;
}

bool KontrolBirimi::RotaBul(int baslangic, int hedef, bool sadeceEngelsiz, bool bfsKullan,
                            veri::YolSonucu& sonuc) const {
    if (bfsKullan) {
        return graf_.bfs(baslangic, hedef, sonuc, sadeceEngelsiz);   // en az durak
    }
    return graf_.dijkstra(baslangic, hedef, sonuc, sadeceEngelsiz);  // en kisa yol
}

asm_cekirdek::IslemSayaclari KontrolBirimi::Sayaclar() const {
    asm_cekirdek::IslemSayaclari s = sayaclar_;
    s.aktifOdunc = static_cast<std::uint32_t>(motor_.eslesenSayisi());
    s.toplamTeslim = static_cast<std::uint32_t>(motor_.tamamlananSayisi());
    return s;
}

void KontrolBirimi::BeklemeSirasiKur() {
    std::vector<TalepBilgisi> l(4095u);
    const int n = motor_.acikTalepler(l.data(), static_cast<int>(l.size()));
    std::sort(l.begin(), l.begin() + n, [](const TalepBilgisi& a, const TalepBilgisi& b) { return a.no < b.no; });
    beklemeSirasi_.temizle();
    for (int i = 0; i < n; ++i) beklemeSirasi_.ekle(l[static_cast<std::size_t>(i)].no);
}

void KontrolBirimi::OneriYazdir(const OneriSonucu& r, std::ostream& os) const {
    if (r.kartSayisi == 0 || r.yogun) {
        os << "[BILGI] " << r.mesaj << '\n';
    }
    for (int i = 0; i < r.kartSayisi; ++i) {
        const OneriKarti& k = r.kartlar[i];
        os << "  " << (i + 1) << ". oneri: Ogrenci #" << k.ogrNo << "  puan=" << k.puan << "/255  mesafe=" << k.mesafe
           << " m  ortak saat=" << k.ortakSaat << "  aktif gorev=" << k.aktifGorev;
        if (k.yeniGonullu) os << "  yeni gonullu\n";
        else os << "  kabul gecmisi=%" << k.kabulYuzde << "  yakin/orta/uzak=" << k.gecmis.kabul[0] << '/' << k.gecmis.oneri[0] << ' ' << k.gecmis.kabul[1] << '/' << k.gecmis.oneri[1] << ' ' << k.gecmis.kabul[2] << '/' << k.gecmis.oneri[2] << '\n';
    }
    os << "  Elenen: kendisi=" << r.elenen.kendisi << ", reddeden=" << r.elenen.reddetti << ", yol yok=" << r.elenen.yolYok
       << ", gorev siniri=" << r.elenen.gorevSiniri << ", yetkinlik=" << r.elenen.yetkinlik << ", Boole=" << r.elenen.uygunluk
       << ", haftalik sinir=" << r.elenen.haftalikSinir << '\n';
    if (r.kartSayisi > 0) {
        os << "  KDA-S: " << r.uygunAday << " aday, " << r.olcum.cevrim << " cevrim, " << r.olcum.karo << " karo, doluluk=%"
           << std::fixed << std::setprecision(1) << r.olcum.doluluk() * 100.0 << '\n';
    }
}

void KontrolBirimi::ModelYazdir(std::ostream& os) const {
    const ModelBilgisi m = motor_.modelBilgisi();
    os << "\n=== Uyum Agi (sentetik veriyle egitilmistir) ===\n"
       << "Surum                : " << m.surum << (m.oncekiVar ? " (onceki: " + std::to_string(m.oncekiSurum) + ")" : std::string()) << '\n'
       << "Etiketli sonuc       : " << m.etiketliSonuc << " (son egitimden beri " << m.yeniSonuc << ")\n"
       << "Son 32 sonuc         : " << m.son32Tamam << "/" << m.son32Toplam << " tamamlandi\n";
}

void KontrolBirimi::BoruHattiKaydiEkle(std::uint32_t komut32,
                                       const UygulamaKomutAlanlari& alanlar,
                                       const std::string& ozet) {
    BoruHattiKaydi& kayit = sonUcIslem_[sonUcIndeks_];
    kayit.dolu = true;
    kayit.komut32 = komut32;
    kayit.alanlar = alanlar;
    kayit.ozet = ozet;
    sonUcIndeks_ = (sonUcIndeks_ + 1u) % 3u;
    if (sonUcSayi_ < 3u) {
        ++sonUcSayi_;
    }
}

void KontrolBirimi::UcTaleplikSaatDarbesiYazdir(std::ostream& os) const {
    os << "\n=== 5 Asamali Uygulama Boru Hatti (Son 3 Talep Saat Darbesi) ===\n";
    if (sonUcSayi_ == 0u) {
        os << "Henuz boru hattindan gecmis komut yok.\n";
        return;
    }
    os << "Komut            | C1  C2  C3  C4  C5  C6  C7\n";
    os << "-----------------+---------------------------\n";
    const char* asamalar[5] = {"IF", "ID", "EX", "MM", "WB"};
    const std::size_t bas = (sonUcIndeks_ + 3u - sonUcSayi_) % 3u;
    for (std::size_t i = 0u; i < sonUcSayi_; ++i) {
        const BoruHattiKaydi& k = sonUcIslem_[(bas + i) % 3u];
        os << std::left << std::setw(16)
           << asm_cekirdek::OpcodeAdi(k.alanlar.opcode) << " | ";
        for (std::size_t c = 0u; c < 7u; ++c) {
            if (c >= i && c < i + 5u) {
                os << std::setw(4) << asamalar[c - i];
            } else {
                os << " .  ";
            }
        }
        os << "  (" << k.ozet << ")\n";
    }
}

bool KontrolBirimi::KomutCalistir(std::uint32_t komut32,
                                  std::uint32_t paket32,
                                  std::uint32_t beklemeGunu,
                                  bool ayrintiGoster,
                                  std::ostream& os,
                                  std::uint32_t* sonucDegeri) {
    // 1. FETCH
    const std::uint32_t alinanKomut = komut32;

    // 2. DECODE (x86 __asm KomutCoz + MUX/DEMUX OpcodeYonlendir)
    const UygulamaKomutAlanlari alan = asm_cekirdek::KomutCoz_ASM(alinanKomut);
    const std::int32_t kanal = asm_cekirdek::OpcodeYonlendir_ASM(alan.opcode);
    if (kanal < 0) {
        gunluk_.uyari("Gecersiz uygulama opcode: " + std::to_string(alan.opcode));
        os << "[HATA] Gecersiz opcode: " << static_cast<unsigned>(alan.opcode) << '\n';
        return false;
    }

    const PaketVerisi paket = asm_cekirdek::Coz_ASM(paket32);
    if (ayrintiGoster || ayrintiModu_) {
        os << "\n[IF] Komut=0x" << std::hex << std::uppercase << std::setw(8) << std::setfill('0')
           << alinanKomut << std::dec << std::setfill(' ') << '\n';
        os << "[ID] Opcode=" << asm_cekirdek::OpcodeAdi(alan.opcode)
           << " (" << kanal << "), OgrId=" << alan.ogrId
           << ", KaynakId=" << alan.kaynakId
           << ", Durum=" << asm_cekirdek::DurumAdi(alan.durum) << '\n';
    }

    // 3. EXECUTE / 4. MEMORY / 5. WRITE-BACK
    bool basarili = true;
    std::ostringstream ozetAkisi;
    std::uint32_t cikti = 0u;

    switch (static_cast<UygulamaOpcode>(kanal)) {
        case UygulamaOpcode::TALEP_EKLE: {
            std::uint32_t ogrNo = motor_.numaraBul(alan.ogrId);
            if (ogrNo == 0u && (alan.ogrId == 0u || motor_.kimlikAdedi(alan.ogrId) > 1)) {
                basarili = false;
                os << "[HATA] Ogrenci numarasi gecersiz veya son 12 biti baska biriyle ayni; talebi arayuzden tam numarayla acin.\n";
                ozetAkisi << "Numara belirsiz";
                break;
            }
            if (ogrNo == 0u) {
                // Profili olmayan ogrenci icin yalnizca talep acabilen temel profil olusturulur.
                PaketVerisi p = paket;
                p.bayrak = 0u;
                ProfilEkleVeyaGuncelle(alan.ogrId, asm_cekirdek::Paketle_ASM(p));
                ogrNo = alan.ogrId;
            }
            cikti = motor_.talepAc(ogrNo, paket, alan.kaynakId, static_cast<int>((std::min)(beklemeGunu, 3650u)));
            basarili = cikti != 0u;
            if (!basarili) {
                os << "[HATA] " << motor_.hata() << '\n';
                ozetAkisi << "Talep eklenemedi";
                break;
            }
            TalepBilgisi b;
            motor_.talepGetir(cikti, b);
            beklemeSirasi_.ekle(cikti);
            asm_cekirdek::SayacGuncelle_ASM(sayaclar_, alan.opcode);
            ozetAkisi << "Talep#" << cikti << " Puan=" << b.oncelik;
            gunluk_.bilgi("TALEP_EKLE: id=" + std::to_string(cikti) + " puan=" + std::to_string(b.oncelik));
            break;
        }
        case UygulamaOpcode::ONER:
        case UygulamaOpcode::ESLESTIR: {
            // KAYNAK_ID 0: en oncelikli talep. ESLESTIR'de OGRENCI_ID 0: birinci oneri, degilse secilen destekci.
            OneriSonucu r;
            basarili = motor_.oner(r, alan.kaynakId);
            cikti = r.talepNo;
            if (ayrintiGoster || ayrintiModu_ || !basarili) OneriYazdir(r, os);
            gunluk_.bilgi("ONER: id=" + std::to_string(r.talepNo) + " aday=" + std::to_string(r.uygunAday) +
                          " model=" + std::to_string(motor_.modelBilgisi().surum));
            if (!basarili) {
                ozetAkisi << "Aday yok; talep kuyrukta";      // D-1: talep tamamlananlara gecmez
                break;
            }
            if (alan.opcode == static_cast<std::uint8_t>(UygulamaOpcode::ONER)) {
                ozetAkisi << "Talep#" << r.talepNo << " icin " << r.kartSayisi << " oneri";
                break;
            }
            const std::uint32_t secilen = alan.ogrId == 0u ? r.kartlar[0].ogrNo : motor_.numaraBul(alan.ogrId);
            basarili = motor_.sec(r.talepNo, secilen);
            if (!basarili) {
                os << "[HATA] " << motor_.hata() << '\n';
                ozetAkisi << "Eslestirilemedi";
                break;
            }
            asm_cekirdek::SayacGuncelle_ASM(sayaclar_, alan.opcode);
            os << "[OK] Talep #" << r.talepNo << " -> destekci #" << secilen << '\n';
            ozetAkisi << "Talep#" << r.talepNo << " -> #" << secilen;
            gunluk_.bilgi("ESLESTIR: id=" + std::to_string(r.talepNo) + " destekci=" + std::to_string(secilen));
            break;
        }
        case UygulamaOpcode::GERIBILDIRIM: {
            cikti = alan.kaynakId;
            const std::uint8_t d = alan.durum;
            if (d > 2u) {
                basarili = false;
                os << "[HATA] Gecersiz sonuc kodu.\n";
                ozetAkisi << "Gecersiz sonuc kodu";
                break;
            }
            basarili = d == 0u ? motor_.reddet(alan.kaynakId, motor_.numaraBul(alan.ogrId))
                               : motor_.sonuclandir(alan.kaynakId, d == 2u);
            if (!basarili) os << "[HATA] " << motor_.hata() << '\n';
            ozetAkisi << "Talep#" << alan.kaynakId << (d == 0u ? " ret" : d == 1u ? " yarida" : " tamam") << (basarili ? "" : " KAYDEDILEMEDI");
            gunluk_.bilgi("GERIBILDIRIM: " + ozetAkisi.str());
            break;
        }
        case UygulamaOpcode::EGIT: {
            const EgitimSonucu e = motor_.yenidenEgit(alan.durum == 1u);
            basarili = e.calisti;
            os << e.mesaj << '\n';
            ozetAkisi << (e.kabulEdildi ? "Yeni model" : "Model degismedi");
            gunluk_.bilgi("EGIT: eski hata=" + std::to_string(e.eskiHata) + " yeni hata=" + std::to_string(e.yeniHata) + " " + e.mesaj);
            break;
        }
        case UygulamaOpcode::MODEL_GERI: {
            basarili = motor_.modelGeri();
            if (!basarili) os << "[BILGI] " << motor_.hata() << '\n';
            ozetAkisi << (basarili ? "Onceki model" : "Onceki model yok");
            if (basarili) gunluk_.bilgi("MODEL_GERI: surum=" + std::to_string(motor_.modelBilgisi().surum));
            break;
        }
        case UygulamaOpcode::GERI_AL: {
            std::string ozet;
            basarili = motor_.geriAl(ozet);
            os << (basarili ? "[OK] " : "[BILGI] ") << ozet << '\n';
            ozetAkisi << ozet;
            if (basarili) {
                asm_cekirdek::SayacArtir_ASM(sayaclar_.geriAlSayisi);
                BeklemeSirasiKur();
                gunluk_.bilgi("GERI_AL: " + ozet);
            }
            break;
        }
        case UygulamaOpcode::ARA: {
            bool hit = false;
            std::uint32_t bulunan = 0u;
            basarili = ProfilBul(alan.ogrId, bulunan, hit);
            cikti = bulunan;
            ozetAkisi << "Ara#" << alan.ogrId << (basarili ? (hit ? " L1-HIT" : " HASH-MISS") : " YOK");
            break;
        }
        case UygulamaOpcode::KAYDET: {
            const kalicilik::KalicilikSonuc s = Kaydet();
            basarili = s.basarili();
            ozetAkisi << (basarili ? "Kaydedildi" : s.mesaj);
            break;
        }
        case UygulamaOpcode::YUKLE: {
            const kalicilik::KalicilikSonuc s = Yukle();
            basarili = s.basarili();
            ozetAkisi << (basarili ? "Yuklendi" : s.mesaj);
            break;
        }
        case UygulamaOpcode::ISTATISTIK: {
            IstatistikYazdir(os);
            ozetAkisi << "Istatistik";
            break;
        }
        default:
            basarili = false;
            ozetAkisi << "Tanimsiz";
            break;
    }

    if (ayrintiGoster || ayrintiModu_) {
        os << "[EX] " << ozetAkisi.str() << '\n';
        os << "[MM] Destekci=" << motor_.destekciSayisi()
           << ", GeriBildirim=" << motor_.modelBilgisi().etiketliSonuc
           << ", Undo=" << motor_.geriAlDerinligi() << '\n';
        os << "[WB] ToplamTalep=" << sayaclar_.toplamTalep
           << ", AktifOdunc=" << Sayaclar().aktifOdunc
           << ", L1Hit=" << l1_.HitSayisi()
           << ", L1Miss=" << l1_.MissSayisi() << '\n';
    }

    BoruHattiKaydiEkle(alinanKomut, alan, ozetAkisi.str());
    if (sonucDegeri != nullptr) {
        *sonucDegeri = cikti;
    }
    return basarili;
}

bool KontrolBirimi::AgacKarsilastir(std::ostream& os) const {
    veri::BSTAgaci bst;
    veri::AVLAgaci avl;
    for (int i = 1; i <= 100; ++i) {
        bst.ekle(i, static_cast<std::uint32_t>(i));
        avl.ekle(i, static_cast<std::uint32_t>(i));
    }
    const int bstY = bst.yukseklik();
    const int avlY = avl.yukseklik();
    os << "\n=== 1..100 Sirali Ekleme: BST vs AVL ===\n";
    os << "BST yukseklik : " << bstY << " (dejenere O(n))\n";
    os << "AVL yukseklik : " << avlY << " (dengeli O(log n))\n";
    os << "AVL dengeli   : " << (avl.dengeliMi() ? "EVET" : "HAYIR") << '\n';
    return (bstY == 100) && (avlY <= 8) && avl.dengeliMi();
}

void KontrolBirimi::IstatistikYazdir(std::ostream& os) const {
    os << "\n=== Sistem Istatistikleri ===\n";
    os << "Profiller (Hash)     : " << profiller_.boyut()
       << " (kova=" << profiller_.kovaSayisi()
       << ", yuk=" << std::fixed << std::setprecision(2) << profiller_.yukFaktoru() << ")\n";
    std::vector<TalepBilgisi> l(4095u);
    const int acik = motor_.acikTalepler(l.data(), static_cast<int>(l.size()));
    os << "Acik Talepler (Heap) : " << acik << '\n';
    for (int i = 0; i < acik && i < 10; ++i) {
        const TalepBilgisi& b = l[static_cast<std::size_t>(i)];
        os << "   #" << b.no << " ogrenci=" << b.ogrNo << " puan=" << b.oncelik << ' ' << DurumMetni(b.durum) << '\n';
    }
    os << "Tamamlananlar (DLL)  : " << motor_.gecmis(l.data(), static_cast<int>(l.size())) << '\n';
    os << "Nobet Sirasi (CLL)   : " << nobetSirasi_.boyut() << '\n';
    os << "Bekleme Sirasi (FIFO): " << beklemeSirasi_.boyut() << '\n';
    os << "Geri Al (Stack)      : " << motor_.geriAlDerinligi() << '\n';
    os << "Hiyerarsik Agac      : " << kampusAgaci_.dugumSayisi()
       << " dugum, yukseklik=" << kampusAgaci_.yukseklik() << '\n';
    os << "Flip-Flop Sayaclar   : Talep=" << sayaclar_.toplamTalep
       << ", Eslesme=" << sayaclar_.toplamEslesme
       << ", AktifOdunc=" << Sayaclar().aktifOdunc
       << ", Teslim=" << Sayaclar().toplamTeslim
       << ", GeriAl=" << sayaclar_.geriAlSayisi << '\n';
    os << "L1 On Bellek         : Hit=" << l1_.HitSayisi()
       << ", Miss=" << l1_.MissSayisi()
       << ", Oran=" << std::fixed << std::setprecision(2) << (l1_.HitOrani() * 100.0) << "%\n";
}

std::uint32_t KontrolBirimi::Bugun() { return BugunGunu(); }

bool KontrolBirimi::MetinAnla(const std::string& utf8, yz::Anlam& r) {
    r = yz::Anlam{};
    if (!motor_.yzAcik() || !yz::AnlamCikar(yz::AnlamBaslangicModeli(), utf8, r, anlamDizisi_)) return false;
    // Cumlenin kendisi gunluge yazilmaz: kisisel bilgi icerebilir.
    gunluk_.bilgi("ANLAM: guven=" + std::to_string(r.guven[0]) + "/" + std::to_string(r.guven[1]) + "/" + std::to_string(r.guven[2]) + " cevrim=" + std::to_string(r.olcum.cevrim));
    return true;
}

void KontrolBirimi::VeriyiTemizle() {
    l1_.Temizle();
    asm_cekirdek::SayaclariSifirla(sayaclar_);
    profiller_.temizle();
    motor_.sifirla();
    nobetSirasi_.temizle();
    beklemeSirasi_.temizle();
}

kalicilik::KalicilikSonuc KontrolBirimi::Kaydet(const std::string& yol) {
    kalicilik::Anlik2 anlik;
    motor_.anlikAl(anlik);
    const kalicilik::KalicilikSonuc sonuc = kalicilik::kaydet2(anlik, yol);
    if (sonuc.basarili()) {
        gunluk_.bilgi("Bellek anlik goruntusu (surum 3) kaydedildi: " + yol);
    } else {
        gunluk_.hata("Kaydetme hatasi: " + sonuc.mesaj);
    }
    return sonuc;
}

bool KontrolBirimi::AnlikUygula(const kalicilik::Anlik2& anlik, std::string& uyari) {
    // Dosya gercek takvimle kaydedilmis, program demo takviminde (gun 10) ise bugune gecilir; yoksa bekleme gunleri 0 gorunur.
    const std::uint32_t eskiGun = motor_.bugun();
    std::uint32_t son = 0u;
    if (!anlik.surum1denGeldi) {
        for (const kalicilik::Talep2Kaydi& t : anlik.talepler) son = (std::max)(son, t.acilisGun);
        for (const yz::DestekciKaydi& d : anlik.destekciler) if (d.kabulGun[1] != yz::GUN_YOK) son = (std::max)(son, static_cast<std::uint32_t>(d.kabulGun[1]));
    }
    if (son > eskiGun) motor_.gunAyarla((std::max)(son, BugunGunu()));
    if (!motor_.anlikYukle(anlik, uyari)) { motor_.gunAyarla(eskiGun); return false; }
    // Motor yuklendi; profil tablosu, L1 ve siralar ondan yeniden kurulur.
    l1_.Temizle();
    asm_cekirdek::SayaclariSifirla(sayaclar_);
    profiller_.temizle();
    nobetSirasi_.temizle();
    BeklemeSirasiKur();
    sayaclar_.toplamTalep = static_cast<std::uint32_t>(anlik.talepler.size());
    for (const kalicilik::ProfilKaydi& p : anlik.profiller) {
        profiller_.ekle(p.ogrNo, p.paket32);
        l1_.Yaz(p.ogrNo, p.paket32);
        nobetSirasi_.sonaEkle(veri::ListeOgesi{p.ogrNo, asm_cekirdek::Coz_ASM(p.paket32).bina});
    }
    return true;
}

kalicilik::KalicilikSonuc KontrolBirimi::Yukle(const std::string& yol) {
    kalicilik::Anlik2 anlik;
    kalicilik::KalicilikSonuc sonuc = kalicilik::yukle2(anlik, yol);
    std::string uyari;
    if (sonuc.basarili() && !AnlikUygula(anlik, uyari)) {
        sonuc.durum = kalicilik::KalicilikDurum::AlanHatasi;
        sonuc.mesaj = motor_.hata();
    }
    if (!sonuc.basarili()) {
        gunluk_.uyari("Yukleme basarisiz (" + yol + "): " + sonuc.mesaj);   // bellekteki veri degismez
        return sonuc;
    }
    if (!uyari.empty()) {
        sonuc.mesaj += (sonuc.mesaj.empty() ? "" : " ") + uyari;
        gunluk_.uyari(uyari);
    }
    gunluk_.bilgi("Bellek anlik goruntusu yuklendi: " + yol);
    return sonuc;
}

} // namespace kampus::uygulama
