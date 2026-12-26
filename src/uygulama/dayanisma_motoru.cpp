#include "dayanisma_motoru.h"

#include <algorithm>
#include <set>
#include <cstdlib>
#include <vector>

#include "../asm_cekirdek/mux_sayac_asm.h"
#include "../asm_cekirdek/oncelik_asm.h"
#include "../asm_cekirdek/paket_asm.h"
#include "../yapay_zeka/adaylar.h"
#include "../yapay_zeka/uyum_agi.h"
#include "../yapay_zeka/yeniden_egitim.h"

namespace kampus::uygulama {

using yz::DestekciKaydi;
using yz::GeriBildirim;
using yz::Sonuc;
using yz::TalepDurumu;

namespace {
constexpr std::uint32_t YOK = 0xFFFFFFFFu;
constexpr std::uint32_t MAKS_TALEP_NO = 4095u;
constexpr int GB_KAPASITE = static_cast<int>(kalicilik::MAKS_GERIBILDIRIM);
constexpr int YENI_SONUC_ESIGI = 32;

struct Destekci { DestekciKaydi k{}; std::uint32_t paket = 0u; yz::Gecmis gecmis{}; };
struct Kart { std::uint32_t ogrNo = 0u; std::int8_t oz[yz::OZNITELIK_SAYISI] = {}; };
struct Talep {
    std::uint32_t no = 0u, ogrNo = 0u, paket = 0u, acilis = 0u, destekci = 0u, gbId = YOK;
    TalepDurumu durum = TalepDurumu::ACIK;
    veri::TekYonluListe denenen;       // reddeden veya yarida birakanlar
    std::uint32_t teklif = 0u;         // cevabi beklenen destekci
    bool bildirildi = false;           // yardim eden bitirdigini bildirdi
    int kartSayisi = 0;
    Kart kart[3];
};
enum class Is : std::uint8_t { EKLE, ESLESTIR, RET, SONUC, BILDIR };
struct Undo {
    Is tur = Is::EKLE;
    std::uint32_t talepNo = 0u, destekci = 0u, gbId = YOK;
    bool gbEklendi = false;
    Talep talep;                       // islemden onceki talep
    DestekciKaydi kayit{};             // islemden onceki sayaclar
    GeriBildirim gb{};                 // islemden onceki geri bildirim
};
} // namespace

struct DayanismaMotoru::Ic {
    veri::KampusGrafi graf;
    int bolge[veri::MAKS_DUGUM] = {};
    int* mesafe[2][veri::MAKS_DUGUM] = {};         // [engelsiz][kaynak] -> 256 uzaklik, gerektikce hesaplanir
    veri::HashTablosu<std::uint32_t, Destekci> destekciler{HASH_TABLO_BOYUTU};
    veri::TekYonluListe destekciSirasi;
    veri::HashTablosu<std::uint32_t, Talep> talepler{HASH_TABLO_BOYUTU};
    veri::TekYonluListe acik;
    veri::CiftYonluListe gecmis;
    veri::Yigin<Undo> undo;
    GeriBildirim* gb = new GeriBildirim[GB_KAPASITE];
    int gbSayi = 0;
    std::uint32_t gbTaban = 0u;                    // gb[0]'in kimligi
    std::uint32_t katOneri[16] = {}, katTamam[16] = {};
    yz::Gecmis kampus;                             // butun destekcilerin gecmisi
    yz::UyumModeli model = yz::BaslangicModeli(), onceki{};
    bool oncekiVar = false;
    int egitilenSonuc = 0;
    std::uint32_t sonrakiNo = 1u;
    kda_s::SistolikDizi dizi;
    struct Yer { int sira; std::uint32_t id; };
    std::vector<Yer> binada[veri::MAKS_DUGUM];     // bina -> oradaki destekciler, kayit sirasiyla
    std::vector<int> doluBina;
    bool yerlerGecerli = false;

    Ic() = default;
    Ic(const Ic&) = delete;
    Ic& operator=(const Ic&) = delete;
    ~Ic() { mesafeSil(); delete[] gb; }

    void mesafeSil() {
        for (auto& tur : mesafe) for (int*& p : tur) { delete[] p; p = nullptr; }
    }
    const int* uzakliklar(int bina, bool engelsiz) {
        int*& p = mesafe[engelsiz ? 1 : 0][bina];
        if (p == nullptr) {
            int u[veri::MAKS_DUGUM], o[veri::MAKS_DUGUM];
            graf.tumMesafeler(bina, engelsiz, u, o);
            p = new int[veri::MAKS_DUGUM];
            for (int i = 0; i < veri::MAKS_DUGUM; ++i) p[i] = u[i] == veri::KampusGrafi::ULASILMAZ ? -1 : u[i];
        }
        return p;
    }
    std::vector<std::uint32_t> kimlikler(const veri::TekYonluListe& l) const {
        std::vector<veri::ListeOgesi> t(l.boyut());
        const std::size_t n = t.empty() ? 0u : l.diziyeKopyala(t.data(), t.size());
        std::vector<std::uint32_t> s;
        for (std::size_t i = 0u; i < n; ++i) s.push_back(t[i].id);
        return s;
    }
    GeriBildirim* gbBul(std::uint32_t id) {
        return (id == YOK || id < gbTaban || id - gbTaban >= static_cast<std::uint32_t>(gbSayi)) ? nullptr : &gb[id - gbTaban];
    }
    // Defter dolunca en eski sonuclanmis kayitlardan 1024'u silinir. Acik taleplerin ret/yarida kayitlari korunur:
    // ayni kisinin yeniden onerilmemesi dosyadan bu kayitlarla kurulur. Kimlikler yenilenir, eski geri almalar silinir.
    std::uint32_t gbEkle(const GeriBildirim& g) {
        if (gbSayi == GB_KAPASITE) {
            std::vector<int> yeniYer(static_cast<std::size_t>(gbSayi), -1);
            int k = 0, silinen = 0;
            for (int i = 0; i < gbSayi; ++i) {
                const Talep* t = talepler.bul(gb[i].talepNo);
                const bool acikTalep = t != nullptr && t->durum != TalepDurumu::TAMAM;
                if (silinen < 1024 && gb[i].sonuc != Sonuc::BEKLIYOR && !acikTalep) { ++silinen; continue; }
                yeniYer[static_cast<std::size_t>(i)] = k;
                gb[k++] = gb[i];
            }
            if (silinen == 0) return YOK;
            const std::uint32_t eskiTaban = gbTaban, yeniTaban = gbTaban + static_cast<std::uint32_t>(gbSayi);
            const auto cevir = [&](const veri::ListeOgesi& o) {
                Talep* t = talepler.bul(o.id);
                if (t == nullptr || t->gbId == YOK) return;
                const std::uint32_t s = t->gbId - eskiTaban;
                const int y = s < yeniYer.size() ? yeniYer[s] : -1;
                t->gbId = y < 0 ? YOK : yeniTaban + static_cast<std::uint32_t>(y);
            };
            for (std::uint32_t no : kimlikler(acik)) cevir({no, 0u});
            std::vector<veri::ListeOgesi> l(gecmis.boyut());
            const std::size_t m = l.empty() ? 0u : gecmis.ileriKopyala(l.data(), l.size());
            for (std::size_t i = 0u; i < m; ++i) cevir(l[i]);
            gbSayi = k;
            gbTaban = yeniTaban;
            egitilenSonuc = (std::max)(0, egitilenSonuc - silinen);
            undo.temizle();
            sayaclariKur();
        }
        gb[gbSayi] = g;
        return gbTaban + static_cast<std::uint32_t>(gbSayi++);
    }
    int etiketli() const {
        int n = 0;
        for (int i = 0; i < gbSayi; ++i) n += gb[i].sonuc != Sonuc::BEKLIYOR && !gb[i].eksik;
        return n;
    }
    void gecmiseYaz(std::uint32_t ogrNo, std::int8_t ozMesafe, bool kabul) {
        yz::GecmiseYaz(kampus, ozMesafe, kabul);
        if (Destekci* d = destekciler.bul(ogrNo)) yz::GecmiseYaz(d->gecmis, ozMesafe, kabul);
    }
    void gecmiseSonuc(std::uint32_t ogrNo, bool tamam) {
        ++kampus.sonuc; kampus.tamam += tamam;
        if (Destekci* d = destekciler.bul(ogrNo)) { ++d->gecmis.sonuc; d->gecmis.tamam += tamam; }
    }
    void sayaclariKur() {                         // kategori sayaclari ve gecmisler geri bildirimlerden turetilir
        kampus = yz::Gecmis{};
        for (std::uint32_t id : kimlikler(destekciSirasi)) if (Destekci* d = destekciler.bul(id)) d->gecmis = yz::Gecmis{};
        for (int i = 0; i < gbSayi; ++i) {
            gecmiseYaz(gb[i].ogrNo, gb[i].oz[yz::OZ_MESAFE], gb[i].sonuc != Sonuc::RET);
            if (gb[i].sonuc == Sonuc::YARIDA || gb[i].sonuc == Sonuc::TAMAMLANDI) gecmiseSonuc(gb[i].ogrNo, gb[i].sonuc == Sonuc::TAMAMLANDI);
        }
        std::fill(katOneri, katOneri + 16, 0u);
        std::fill(katTamam, katTamam + 16, 0u);
        for (int i = 0; i < gbSayi; ++i) {
            if (gb[i].sonuc == Sonuc::BEKLIYOR) continue;   // suren is zorluk hesabina girmez
            ++katOneri[gb[i].kategori & 15u];
            katTamam[gb[i].kategori & 15u] += gb[i].sonuc == Sonuc::TAMAMLANDI;
        }
    }

    yz::TalepGirdisi girdi(const Talep& t, std::uint32_t gun) const {
        static const std::uint32_t bos[3] = {0u, 0u, 0u};
        yz::TalepGirdisi g;
        g.paket = asm_cekirdek::Coz_ASM(t.paket);
        const Destekci* sahip = destekciler.bul(t.ogrNo);
        g.saat = sahip != nullptr ? sahip->k.saat : bos;
        g.bekleme = bekleme(t, gun);
        g.bolge = bolge[g.paket.bina];
        g.kampus = &kampus;
        g.zorluk = yz::KategoriZorlugu(katOneri[g.paket.kategori], katTamam[g.paket.kategori]);
        return g;
    }
    void yerleriKur() {
        for (int b : doluBina) binada[b].clear();
        doluBina.clear();
        int sira = 0;
        for (std::uint32_t id : kimlikler(destekciSirasi)) {
            const int b = asm_cekirdek::Coz_ASM(destekciler.bul(id)->paket).bina;
            if (binada[b].empty()) doluBina.push_back(b);
            binada[b].push_back({sira++, id});
        }
        yerlerGecerli = true;
    }
    // En yakin uygun destekcinin binasi; yoksa talebin binasi. Binalar yakindan uzaga taranir ve ilk uygun uzaklikta durulur.
    int enYakinBina(const Talep& t, std::uint32_t gun) {
        if (!yerlerGecerli) yerleriKur();
        const yz::TalepGirdisi g = girdi(t, gun);
        const int* m = uzakliklar(g.paket.bina, (g.paket.bayrak & BAYRAK_REFAKAT) != 0u);
        std::vector<int> b;
        for (int i : doluBina) if (m[i] >= 0) b.push_back(i);
        std::sort(b.begin(), b.end(), [m](int x, int y) { return m[x] != m[y] ? m[x] < m[y] : x < y; });
        int enSira = -1, enBina = g.paket.bina;
        for (std::size_t i = 0u; i < b.size() && (enSira < 0 || m[b[i]] == m[enBina]); ++i) {   // esit uzaklikta once kaydedilen
            for (const Yer& y : binada[b[i]]) {
                if (enSira >= 0 && y.sira > enSira) break;
                if (y.id == t.ogrNo || t.denenen.bul(y.id) != nullptr) continue;
                const Destekci& d = *destekciler.bul(y.id);
                yz::Aday x;
                if (yz::AdayDegerlendir(g, d.k, asm_cekirdek::Coz_ASM(d.paket), bolge[b[i]], m[b[i]], gun, x) != yz::Elenme::UYGUN) continue;
                enSira = y.sira;
                enBina = b[i];
                break;
            }
        }
        return enBina;
    }

    int listele(const Talep& t, std::uint32_t gun, std::vector<yz::Aday>& a, std::vector<std::uint32_t>& no, ElenmeSayilari& e) {
        a.clear();
        no.clear();
        const yz::TalepGirdisi g = girdi(t, gun);
        const int* m = uzakliklar(g.paket.bina, (g.paket.bayrak & BAYRAK_REFAKAT) != 0u);
        std::vector<std::uint32_t> mesgul;           // baska talepten teklif almis, cevap vermemis kisiler
        for (std::uint32_t tn : kimlikler(acik)) if (const Talep* x = talepler.bul(tn)) if (x->teklif != 0u && x->no != t.no) mesgul.push_back(x->teklif);
        std::sort(mesgul.begin(), mesgul.end());
        for (std::uint32_t id : kimlikler(destekciSirasi)) {
            const Destekci* d = destekciler.bul(id);
            if (d == nullptr) continue;
            if (std::binary_search(mesgul.begin(), mesgul.end(), id)) { ++e.teklifBekliyor; continue; }
            if (id == t.ogrNo) { ++e.kendisi; continue; }
            if (t.denenen.bul(id) != nullptr) { ++e.reddetti; continue; }
            const PaketVerisi p = asm_cekirdek::Coz_ASM(d->paket);
            yz::Aday x;
            switch (yz::AdayDegerlendir(g, d->k, p, bolge[p.bina], m[p.bina], gun, x, &d->gecmis)) {
                case yz::Elenme::YOL_YOK: ++e.yolYok; break;
                case yz::Elenme::GOREV_SINIRI: ++e.gorevSiniri; break;
                case yz::Elenme::YETKINLIK: ++e.yetkinlik; break;
                case yz::Elenme::UYGUNLUK: ++e.uygunluk; break;
                case yz::Elenme::UYGUN: x.indeks = static_cast<int>(no.size()); no.push_back(id); a.push_back(x); break;
            }
        }
        return static_cast<int>(a.size());
    }
    static int bekleme(const Talep& t, std::uint32_t gun) { return gun > t.acilis ? static_cast<int>(gun - t.acilis) : 0; }
    int oncelik(const Talep& t, std::uint32_t gun) {
        const PaketVerisi p = asm_cekirdek::Coz_ASM(t.paket);
        return asm_cekirdek::OncelikPuani_ASM(p.aciliyet, bekleme(t, gun), (p.bayrak & BAYRAK_REFAKAT) != 0u, p.bina, enYakinBina(t, gun));
    }
    void bilgi(const Talep& t, std::uint32_t gun, TalepBilgisi& b) {
        b.no = t.no; b.ogrNo = t.ogrNo; b.paket32 = t.paket; b.acilisGun = t.acilis;
        b.destekciNo = t.destekci; b.durum = t.durum; b.oncelik = oncelik(t, gun); b.teklifNo = t.teklif; b.bildirildi = t.bildirildi;
    }
    void undoYaz(Is tur, const Talep& t, std::uint32_t destekci) {
        Undo u;
        u.tur = tur; u.talepNo = t.no; u.destekci = destekci; u.talep = t;
        if (const Destekci* d = destekciler.bul(destekci)) u.kayit = d->k;
        undo.it(u);
    }
};

DayanismaMotoru::DayanismaMotoru() : ic_(new Ic) {}
DayanismaMotoru::~DayanismaMotoru() { delete ic_; }

void DayanismaMotoru::sifirla() {
    Ic& s = *ic_;
    s.destekciler.temizle(); s.destekciSirasi.temizle(); s.yerlerGecerli = false;
    s.talepler.temizle(); s.acik.temizle(); s.gecmis.temizle(); s.undo.temizle();
    s.gbSayi = 0; s.gbTaban = 0u; s.egitilenSonuc = 0; s.sonrakiNo = 1u;
    s.sayaclariKur();
    hata_.clear();
}
void DayanismaMotoru::grafAta(const veri::KampusGrafi& g) { ic_->graf = g; ic_->mesafeSil(); }
void DayanismaMotoru::bolgeAta(int bina, int bolge) { if (bina >= 0 && bina < veri::MAKS_DUGUM) ic_->bolge[bina] = bolge; }
void DayanismaMotoru::gunAyarla(std::uint32_t gun) { gun_ = (std::min)(gun, 65534u); }   // 65535 "kabul yok" anlamina gelir

bool DayanismaMotoru::destekciKaydet(const DestekciKaydi& k, std::uint32_t paket32) {
    if (k.ogrNo == 0u) { hata_ = "Öğrenci numarası 0 olamaz."; return false; }
    if (k.tamam > k.kabul || k.kabul > k.oneri) { hata_ = "Destekçi sayaçları tutarsız."; return false; }
    bool gecerli = (k.saat[2] >> 16) == 0u && k.sinavGun < 128u;
    for (std::uint8_t x : k.deneyim) gecerli = gecerli && x <= 15u;
    if (!gecerli) { hata_ = "Destekçi profilinde geçersiz alan var."; return false; }
    Destekci d{k, paket32, {}};
    ic_->yerlerGecerli = false;
    if (const Destekci* eski = ic_->destekciler.bul(k.ogrNo)) {
        d.gecmis = eski->gecmis;                    // profil guncellemesi gecmisi silmez
        return ic_->destekciler.guncelle(k.ogrNo, d);
    }
    return ic_->destekciler.ekle(k.ogrNo, d) && ic_->destekciSirasi.sonaEkle(veri::ListeOgesi{k.ogrNo, 0u});
}
bool DayanismaMotoru::destekciGetir(std::uint32_t no, DestekciKaydi& k, std::uint32_t& paket32) const {
    const Destekci* d = ic_->destekciler.bul(no);
    if (d == nullptr) return false;
    k = d->k;
    paket32 = d->paket;
    return true;
}
std::uint32_t DayanismaMotoru::numaraBul(std::uint32_t kimlik12) const {
    std::uint32_t bulunan = 0u;
    for (std::uint32_t id : ic_->kimlikler(ic_->destekciSirasi)) {
        if ((id & 0x0FFFu) != kimlik12) continue;
        if (bulunan != 0u) return 0u;
        bulunan = id;
    }
    return bulunan;
}

int DayanismaMotoru::kimlikAdedi(std::uint32_t kimlik12) const {
    int n = 0;
    for (std::uint32_t id : ic_->kimlikler(ic_->destekciSirasi)) n += (id & 0x0FFFu) == kimlik12;
    return n;
}

std::uint32_t DayanismaMotoru::talepAc(std::uint32_t ogrNo, const PaketVerisi& paket, std::uint32_t istenen, int bekleme) {
    Ic& s = *ic_;
    if (!s.destekciler.varMi(ogrNo)) { hata_ = "Önce öğrenci profili kaydedilmeli."; return 0u; }
    if (paket.kategori >= yz::KATEGORI_SAYISI) { hata_ = "Kategori 0-5 arasında olmalı."; return 0u; }
    if (paket.aciliyet < 1u || paket.aciliyet > 15u) { hata_ = "Aciliyet 1-15 arasında olmalı."; return 0u; }
    if (bekleme < 0 || static_cast<std::uint32_t>(bekleme) > gun_) { hata_ = "Bekleme günü geçersiz."; return 0u; }
    std::uint32_t no = istenen;
    if (no == 0u) {
        // Son verilenden ilerler, sonda basa doner; geri alinan numaralar yeniden kullanilabilir.
        for (std::uint32_t i = 0u; i < MAKS_TALEP_NO && no == 0u; ++i) {
            const std::uint32_t aday = (s.sonrakiNo - 1u + i) % MAKS_TALEP_NO + 1u;
            if (!s.talepler.varMi(aday)) no = aday;
        }
        if (no == 0u) no = MAKS_TALEP_NO + 1u;
        else s.sonrakiNo = no;
    }
    if (no > MAKS_TALEP_NO) { hata_ = "Talep numarası sınırı (4095) doldu."; return 0u; }
    if (s.talepler.varMi(no)) { hata_ = "Bu talep numarası kullanılıyor."; return 0u; }
    PaketVerisi p = paket;
    if (p.kategori == 5u) p.bayrak = static_cast<std::uint8_t>(p.bayrak | BAYRAK_REFAKAT);
    Talep t;
    t.no = no; t.ogrNo = ogrNo; t.paket = asm_cekirdek::Paketle_ASM(p);
    t.acilis = gun_ - static_cast<std::uint32_t>(bekleme);
    if (!s.talepler.ekle(no, t) || !s.acik.sonaEkle(veri::ListeOgesi{no, t.paket})) { hata_ = "Talep kaydedilemedi."; return 0u; }
    s.undoYaz(Is::EKLE, t, 0u);
    hata_.clear();
    return no;
}

int DayanismaMotoru::acikTalepler(TalepBilgisi* dizi, int kapasite) const {
    // Max-Heap: ust bitler Assembly oncelik puani, alt 20 bit acilis sirasi
    Ic& s = *ic_;
    veri::MaxHeap heap;
    for (std::uint32_t no : s.kimlikler(s.acik)) {
        const Talep* t = s.talepler.bul(no);
        if (t != nullptr) heap.ekle((std::min)(2047, s.oncelik(*t, gun_)) * 1048576 + static_cast<int>(1048575u - no), no);
    }
    int n = 0;
    veri::HeapOgesi h{};
    while (n < kapasite && heap.cikarMax(h)) s.bilgi(*s.talepler.bul(h.id), gun_, dizi[n++]);
    return n;
}
int DayanismaMotoru::gecmis(TalepBilgisi* dizi, int kapasite) const {
    std::vector<veri::ListeOgesi> o(ic_->gecmis.boyut());
    const std::size_t m = o.empty() ? 0u : ic_->gecmis.geriKopyala(o.data(), o.size());
    int n = 0;
    for (std::size_t i = 0u; i < m && n < kapasite; ++i)
        if (const Talep* t = ic_->talepler.bul(o[i].id)) ic_->bilgi(*t, gun_, dizi[n++]);
    return n;
}
bool DayanismaMotoru::talepGetir(std::uint32_t no, TalepBilgisi& b) const {
    const Talep* t = ic_->talepler.bul(no);
    if (t == nullptr) return false;
    ic_->bilgi(*t, gun_, b);
    return true;
}
std::size_t DayanismaMotoru::destekciKovaSayisi() const { return ic_->destekciler.kovaSayisi(); }
int DayanismaMotoru::destekciSayisi() const { return static_cast<int>(ic_->destekciler.boyut()); }
int DayanismaMotoru::eslesenSayisi() const {
    int n = 0;
    for (std::uint32_t no : ic_->kimlikler(ic_->acik)) {
        const Talep* t = ic_->talepler.bul(no);
        n += t != nullptr && t->durum == TalepDurumu::ESLESTI;
    }
    return n;
}
int DayanismaMotoru::tamamlananSayisi() const { return static_cast<int>(ic_->gecmis.boyut()); }
std::size_t DayanismaMotoru::geriAlDerinligi() const { return ic_->undo.boyut(); }
void DayanismaMotoru::geriAlTemizle() { ic_->undo.temizle(); }

bool DayanismaMotoru::oner(OneriSonucu& r, std::uint32_t talepNo, bool hizli) {
    Ic& s = *ic_;
    r = OneriSonucu{};
    if (!yzAcik_) { hata_ = r.mesaj = "Yapay zeka kapalı: destekçi seçilemiyor."; return false; }
    if (talepNo == 0u) {
        // Oncelik sirasinda, uygun adayi olan ilk bekleyen talep (onerisi acik kalmis olan dahil). Adayi olmayan talep kuyrukta kalir.
        std::vector<TalepBilgisi> l(s.acik.boyut());
        const int n = l.empty() ? 0 : acikTalepler(l.data(), static_cast<int>(l.size()));
        bool ilkVar = false;
        OneriSonucu ilk;
        for (int i = 0; i < n; ++i) {
            if (l[static_cast<std::size_t>(i)].durum == TalepDurumu::ESLESTI) continue;
            if (oner(r, l[static_cast<std::size_t>(i)].no)) return true;
            if (!ilkVar) { ilk = r; ilkVar = true; }
        }
        r = ilk;
        if (!ilkVar) { r.mesaj = "Bekleyen açık talep yok."; hata_ = r.mesaj; }
        return false;
    }
    Talep* t = s.talepler.bul(talepNo);
    if (t == nullptr) { hata_ = r.mesaj = "Talep bulunamadı."; return false; }
    if (t->durum != TalepDurumu::ACIK && t->durum != TalepDurumu::ONERILDI) { hata_ = r.mesaj = "Bu talep için öneri istenemez."; return false; }
    r.talepNo = talepNo;
    std::vector<yz::Aday> a;
    std::vector<std::uint32_t> no;
    int n = s.listele(*t, gun_, a, no, r.elenen);
    r.elenen.haftalikSinir = yz::HaftalikSinirUygula(a.data(), n, r.yogun);
    a.resize(static_cast<std::size_t>(n));
    r.uygunAday = n;
    t->kartSayisi = 0;
    t->teklif = 0u;
    t->durum = TalepDurumu::ACIK;
    if (n == 0) {
        r.mesaj = (r.elenen.yolYok > 0 && (asm_cekirdek::Coz_ASM(t->paket).bayrak & BAYRAK_REFAKAT) != 0u)
            ? "Uygun destekçi yok; bazı destekçilere engelsiz yol bulunamadı. Buluşma binasını değiştirebilirsin."
            : "Şu anda uygun destekçi yok. Talebin sırada bekliyor.";
        hata_ = r.mesaj;
        return false;
    }
    std::vector<std::int8_t> oz;
    for (const yz::Aday& x : a) oz.insert(oz.end(), x.oz, x.oz + yz::OZNITELIK_SAYISI);
    std::vector<std::int32_t> z(a.size());
    std::vector<std::uint8_t> puan(a.size());
    for (int bas = 0; bas < n; bas += yz::MAKS_ADAY) {          // 255'ten cok aday birden cok yiginda puanlanir
        kda_s::Olcum o;
        if (hizli) { yz::AgPuanla_ASM(s.model, oz.data() + bas * yz::OZNITELIK_SAYISI, (std::min)(yz::MAKS_ADAY, n - bas), z.data() + bas, puan.data() + bas); continue; }
        if (!yz::AgPuanla(s.model, oz.data() + bas * yz::OZNITELIK_SAYISI, (std::min)(yz::MAKS_ADAY, n - bas), z.data() + bas, puan.data() + bas, s.dizi, &o)) {
            hata_ = r.mesaj = "Uyum puanı hesaplanamadı.";
            return false;
        }
        r.olcum.cevrim += o.cevrim; r.olcum.karo += o.karo;
        r.olcum.yuklemeCevrimi += o.yuklemeCevrimi; r.olcum.yararliCarpTopla += o.yararliCarpTopla;
    }
    if (r.yogun) r.mesaj = "Uygun destekçilerin hepsi bu hafta 2 görev aldı; önce en az görevi olanlar öneriliyor.";
    const auto once = [&](std::size_t x, std::size_t y) {       // x, y'den once mi onerilmeli?
        if (r.yogun && a[x].aktifGorev != a[y].aktifGorev) return a[x].aktifGorev < a[y].aktifGorev;
        if (z[x] != z[y]) return z[x] > z[y];
        return a[x].mesafe < a[y].mesafe;
    };
    // z'ye gore ilk uc; esitlikte yakin olan, sonra kayit sirasi.
    std::vector<bool> alindi(a.size(), false);
    for (; r.kartSayisi < 3 && r.kartSayisi < n; ++r.kartSayisi) {
        std::size_t en = a.size();
        for (std::size_t i = 0u; i < a.size(); ++i)
            if (!alindi[i] && (en == a.size() || once(i, en))) en = i;
        alindi[en] = true;
        const Destekci& d = *s.destekciler.bul(no[static_cast<std::size_t>(a[en].indeks)]);
        OneriKarti& k = r.kartlar[r.kartSayisi];
        k.ogrNo = d.k.ogrNo;
        k.bina = asm_cekirdek::Coz_ASM(d.paket).bina;
        k.mesafe = a[en].mesafe;
        k.ortakSaat = a[en].ortakSaat;
        k.aktifGorev = d.k.aktifGorev;
        k.yeniGonullu = d.k.oneri == 0u;
        k.kabulYuzde = k.yeniGonullu ? 50 : static_cast<int>(100ull * d.k.kabul / d.k.oneri);
        k.gecmis = d.gecmis;
        k.puan = puan[en];
        std::copy(a[en].oz, a[en].oz + yz::OZNITELIK_SAYISI, k.oz);
        t->kart[r.kartSayisi].ogrNo = k.ogrNo;
        std::copy(k.oz, k.oz + yz::OZNITELIK_SAYISI, t->kart[r.kartSayisi].oz);
    }
    t->kartSayisi = r.kartSayisi;
    t->durum = TalepDurumu::ONERILDI;
    hata_.clear();
    return true;
}

bool DayanismaMotoru::sec(std::uint32_t talepNo, std::uint32_t destekciNo) {
    Ic& s = *ic_;
    Talep* t = s.talepler.bul(talepNo);
    Destekci* d = s.destekciler.bul(destekciNo);
    if (t == nullptr || t->durum != TalepDurumu::ONERILDI) { hata_ = "Önce öneri alınmalı."; return false; }
    const Kart* k = nullptr;
    for (int i = 0; i < t->kartSayisi; ++i) if (t->kart[i].ogrNo == destekciNo) k = &t->kart[i];
    if (k == nullptr || d == nullptr) { hata_ = "Bu kişi önerilenler arasında değil."; return false; }
    // Oneriden bu yana gun, profil veya gorev degismis olabilir: kesin kurallar secim aninda yeniden denetlenir.
    std::vector<yz::Aday> a;
    std::vector<std::uint32_t> no;
    ElenmeSayilari e;
    const int n = s.listele(*t, gun_, a, no, e);
    const yz::Aday* guncel = nullptr;
    for (int i = 0; i < n; ++i) if (no[static_cast<std::size_t>(i)] == destekciNo) guncel = &a[static_cast<std::size_t>(i)];
    if (guncel == nullptr) { hata_ = "Bu destekçi artık uygun değil; öneriyi yenile."; return false; }
    return esle(talepNo, destekciNo, guncel->oz);
}

bool DayanismaMotoru::esle(std::uint32_t talepNo, std::uint32_t destekciNo, const std::int8_t* oz) {
    Ic& s = *ic_;
    Talep* t = s.talepler.bul(talepNo);
    Destekci* d = s.destekciler.bul(destekciNo);
    Undo u;
    u.tur = Is::ESLESTIR; u.talepNo = talepNo; u.destekci = destekciNo; u.talep = *t; u.kayit = d->k; u.gbEklendi = true;
    GeriBildirim g;
    g.talepNo = talepNo; g.ogrNo = destekciNo; g.sonuc = Sonuc::BEKLIYOR;
    g.kategori = asm_cekirdek::Coz_ASM(t->paket).kategori;
    std::copy(oz, oz + yz::OZNITELIK_SAYISI, g.oz);
    const std::uint32_t id = s.gbEkle(g);
    if (id == YOK) { hata_ = "Geri bildirim defteri dolu."; return false; }
    u.gbId = id;
    s.undo.it(u);
    ++d->k.oneri; ++d->k.kabul; ++d->k.aktifGorev;
    s.gecmiseYaz(destekciNo, g.oz[yz::OZ_MESAFE], true);
    d->k.kabulGun[0] = d->k.kabulGun[1];
    d->k.kabulGun[1] = static_cast<std::uint16_t>(gun_);
    t->durum = TalepDurumu::ESLESTI;
    t->destekci = destekciNo;
    t->gbId = id;
    t->teklif = 0u;
    t->bildirildi = false;
    t->kartSayisi = 0;
    hata_.clear();
    return true;
}

bool DayanismaMotoru::ustlen(std::uint32_t talepNo, std::uint32_t ogrNo) {
    Ic& s = *ic_;
    const Talep* t = s.talepler.bul(talepNo);
    const Destekci* d = s.destekciler.bul(ogrNo);
    if (d == nullptr) { hata_ = "Önce öğrenci profili kaydedilmeli."; return false; }
    if (t == nullptr) { hata_ = "Talep bulunamadı."; return false; }
    if (t->durum != TalepDurumu::ACIK && t->durum != TalepDurumu::ONERILDI) { hata_ = "Bu talebi başka biri üstlenmiş."; return false; }
    if (t->ogrNo == ogrNo) { hata_ = "Kendi talebini üstlenemezsin."; return false; }
    const yz::TalepGirdisi g = s.girdi(*t, gun_);
    const PaketVerisi p = asm_cekirdek::Coz_ASM(d->paket);
    const int m = s.uzakliklar(g.paket.bina, (g.paket.bayrak & BAYRAK_REFAKAT) != 0u)[p.bina];
    yz::Aday a;
    switch (yz::AdayDegerlendir(g, d->k, p, s.bolge[p.bina], m, gun_, a, &d->gecmis, true)) {
        case yz::Elenme::GOREV_SINIRI: hata_ = "Aynı anda en fazla 5 yardım üstlenebilirsin."; return false;
        case yz::Elenme::YOL_YOK: hata_ = "Bulunduğun binadan bu talebe uygun yol yok."; return false;
        default: break;
    }
    return esle(talepNo, ogrNo, a.oz);
}

int DayanismaMotoru::uygunIsler(std::uint32_t ogrNo, UygunIs* dizi, int kapasite) {
    Ic& s = *ic_;
    const Destekci* d = s.destekciler.bul(ogrNo);
    if (d == nullptr || !yzAcik_ || kapasite <= 0) return 0;
    const PaketVerisi p = asm_cekirdek::Coz_ASM(d->paket);
    std::vector<UygunIs> l;
    std::vector<std::int8_t> oz;
    for (std::uint32_t no : s.kimlikler(s.acik)) {
        const Talep* t = s.talepler.bul(no);
        if (t == nullptr || t->durum == TalepDurumu::ESLESTI || t->ogrNo == ogrNo || t->teklif == ogrNo || t->denenen.bul(ogrNo) != nullptr) continue;
        const yz::TalepGirdisi g = s.girdi(*t, gun_);
        const int m = s.uzakliklar(g.paket.bina, (g.paket.bayrak & BAYRAK_REFAKAT) != 0u)[p.bina];
        yz::Aday a;
        if (yz::AdayDegerlendir(g, d->k, p, s.bolge[p.bina], m, gun_, a, &d->gecmis) != yz::Elenme::UYGUN) continue;
        UygunIs u;
        u.talepNo = no; u.mesafe = a.mesafe; u.ortakSaat = a.ortakSaat;
        l.push_back(u);
        oz.insert(oz.end(), a.oz, a.oz + yz::OZNITELIK_SAYISI);
    }
    const int n = static_cast<int>(l.size());
    std::vector<std::int32_t> z(l.size());
    std::vector<std::uint8_t> puan(l.size());
    for (int bas = 0; bas < n; bas += yz::MAKS_ADAY)
        yz::AgPuanla_ASM(s.model, oz.data() + bas * yz::OZNITELIK_SAYISI, (std::min)(yz::MAKS_ADAY, n - bas), z.data() + bas, puan.data() + bas);
    std::vector<int> sira(l.size());
    for (int i = 0; i < n; ++i) { sira[static_cast<std::size_t>(i)] = i; l[static_cast<std::size_t>(i)].puan = puan[static_cast<std::size_t>(i)]; }
    const int k = (std::min)(n, kapasite);
    std::partial_sort(sira.begin(), sira.begin() + k, sira.end(), [&](int x, int y) {
        const std::size_t a = static_cast<std::size_t>(x), b = static_cast<std::size_t>(y);
        return z[a] != z[b] ? z[a] > z[b] : x < y;
    });
    for (int i = 0; i < k; ++i) dizi[i] = l[static_cast<std::size_t>(sira[static_cast<std::size_t>(i)])];
    return k;
}

bool DayanismaMotoru::reddet(std::uint32_t talepNo, std::uint32_t destekciNo) {
    Ic& s = *ic_;
    Talep* t = s.talepler.bul(talepNo);
    Destekci* d = s.destekciler.bul(destekciNo);
    if (t == nullptr || t->durum != TalepDurumu::ONERILDI) { hata_ = "Önce öneri alınmalı."; return false; }
    const Kart* k = nullptr;
    for (int i = 0; i < t->kartSayisi; ++i) if (t->kart[i].ogrNo == destekciNo) k = &t->kart[i];
    if (k == nullptr || d == nullptr) { hata_ = "Bu kişi önerilenler arasında değil."; return false; }
    Undo u;
    u.tur = Is::RET; u.talepNo = talepNo; u.destekci = destekciNo; u.talep = *t; u.kayit = d->k; u.gbEklendi = true;
    GeriBildirim g;
    g.talepNo = talepNo; g.ogrNo = destekciNo; g.sonuc = Sonuc::RET;
    g.kategori = asm_cekirdek::Coz_ASM(t->paket).kategori;
    std::copy(k->oz, k->oz + yz::OZNITELIK_SAYISI, g.oz);
    const std::uint32_t id = s.gbEkle(g);
    if (id == YOK) { hata_ = "Geri bildirim defteri dolu."; return false; }
    u.gbId = id;
    s.undo.it(u);
    ++d->k.oneri; ++s.katOneri[g.kategori];
    s.gecmiseYaz(destekciNo, g.oz[yz::OZ_MESAFE], false);
    t->denenen.sonaEkle(veri::ListeOgesi{destekciNo, 0u});
    t->teklif = 0u;
    t->durum = TalepDurumu::ACIK;
    t->kartSayisi = 0;
    hata_.clear();
    return true;
}

bool DayanismaMotoru::bildir(std::uint32_t talepNo, std::uint32_t destekciNo) {
    Ic& s = *ic_;
    Talep* t = s.talepler.bul(talepNo);
    if (t == nullptr || t->durum != TalepDurumu::ESLESTI) { hata_ = "Talep eşleşmiş durumda değil."; return false; }
    if (t->destekci != destekciNo) { hata_ = "Bu işi üstlenen sen değilsin."; return false; }
    if (t->bildirildi) { hata_ = "Bu işi zaten bildirdin; onay bekleniyor."; return false; }
    const Destekci* d = s.destekciler.bul(destekciNo);
    const GeriBildirim* g = s.gbBul(t->gbId);
    if (d == nullptr || g == nullptr) { hata_ = "Eşleşme kaydı eksik."; return false; }
    Undo u;
    u.tur = Is::BILDIR; u.talepNo = talepNo; u.destekci = destekciNo; u.talep = *t; u.kayit = d->k; u.gb = *g; u.gbId = t->gbId;
    s.undo.it(u);
    t->bildirildi = true;
    hata_.clear();
    return true;
}

bool DayanismaMotoru::sonuclandir(std::uint32_t talepNo, bool tamam) {
    Ic& s = *ic_;
    Talep* t = s.talepler.bul(talepNo);
    if (t == nullptr || t->durum != TalepDurumu::ESLESTI) { hata_ = "Talep eşleşmiş durumda değil."; return false; }
    Destekci* d = s.destekciler.bul(t->destekci);
    GeriBildirim* g = s.gbBul(t->gbId);
    if (d == nullptr || g == nullptr) { hata_ = "Eşleşme kaydı eksik."; return false; }
    Undo u;
    u.tur = Is::SONUC; u.talepNo = talepNo; u.destekci = t->destekci; u.talep = *t; u.kayit = d->k; u.gb = *g; u.gbId = t->gbId;
    s.undo.it(u);
    g->sonuc = tamam ? Sonuc::TAMAMLANDI : Sonuc::YARIDA;
    t->bildirildi = false;
    if (d->k.aktifGorev > 0u) --d->k.aktifGorev;
    ++s.katOneri[g->kategori];
    s.gecmiseSonuc(t->destekci, tamam);
    if (tamam) {
        ++d->k.tamam;
        ++s.katTamam[g->kategori];
        if (d->k.deneyim[g->kategori] < 15u) ++d->k.deneyim[g->kategori];
        t->durum = TalepDurumu::TAMAM;
        s.acik.sil(talepNo);
        s.gecmis.sonaEkle(veri::ListeOgesi{talepNo, t->paket});
    } else {
        t->denenen.sonaEkle(veri::ListeOgesi{t->destekci, 0u});
        t->durum = TalepDurumu::ACIK;
        t->destekci = 0u;
        t->gbId = YOK;
    }
    hata_.clear();
    return true;
}

bool DayanismaMotoru::teklifGonder(OneriSonucu& r, std::uint32_t talepNo, bool hizli) {
    Ic& s = *ic_;
    if (talepNo == 0u) {
        std::vector<TalepBilgisi> l(s.acik.boyut());
        const int n = l.empty() ? 0 : acikTalepler(l.data(), static_cast<int>(l.size()));
        OneriSonucu ilk;
        bool ilkVar = false;
        for (int i = 0; i < n; ++i) {
            const TalepBilgisi& b = l[static_cast<std::size_t>(i)];
            if (b.durum == TalepDurumu::ESLESTI || b.teklifNo != 0u) continue;
            if (teklifGonder(r, b.no, hizli)) return true;
            if (!ilkVar) { ilk = r; ilkVar = true; }
        }
        r = ilk;
        if (!ilkVar) { r = OneriSonucu{}; hata_ = r.mesaj = yzAcik_ ? "Eşleştirilecek açık talep yok." : "Yapay zeka kapalı: destekçi seçilemiyor."; }
        return false;
    }
    const Talep* eski = s.talepler.bul(talepNo);
    const std::uint32_t bekleyen = eski != nullptr ? eski->teklif : 0u;
    if (!oner(r, talepNo, hizli)) return false;
    // Gonderilmis teklif, kisi hala ilk uc adaydaysa yer degistirmez: ekrani yeniden acmak teklifi baskasina kaydirmasin.
    for (int i = 1; bekleyen != 0u && i < r.kartSayisi; ++i) if (r.kartlar[i].ogrNo == bekleyen) std::rotate(r.kartlar, r.kartlar + i, r.kartlar + i + 1);
    s.talepler.bul(talepNo)->teklif = r.kartlar[0].ogrNo;
    return true;
}

bool DayanismaMotoru::teklifCevap(std::uint32_t talepNo, bool kabul, OneriSonucu& r) {
    r = OneriSonucu{};
    Talep* t = ic_->talepler.bul(talepNo);
    if (t == nullptr || t->teklif == 0u) { hata_ = "Bu talep için cevap bekleyen teklif yok."; return false; }
    const std::uint32_t kisi = t->teklif;
    if (t->kartSayisi == 0) {                        // dosyadan gelen teklif: kisinin girdileri bugune gore yeniden cikarilir
        std::vector<yz::Aday> a;
        std::vector<std::uint32_t> no;
        ElenmeSayilari e;
        const int n = ic_->listele(*t, gun_, a, no, e);
        for (int i = 0; i < n; ++i) if (no[static_cast<std::size_t>(i)] == kisi) {
            t->kart[0].ogrNo = kisi;
            std::copy(a[static_cast<std::size_t>(i)].oz, a[static_cast<std::size_t>(i)].oz + yz::OZNITELIK_SAYISI, t->kart[0].oz);
            t->kartSayisi = 1;
        }
        if (t->kartSayisi == 0) {                    // kisi bu arada uygunlugunu yitirmis: teklif duser
            t->teklif = 0u;
            t->durum = TalepDurumu::ACIK;
            teklifGonder(r, talepNo);
            if (!kabul) { hata_.clear(); return true; }
            hata_ = "Bu talep için artık uygun değilsin; teklif sıradaki kişiye geçti.";
            return false;
        }
    }
    if (kabul) return sec(talepNo, kisi);
    if (!reddet(talepNo, kisi)) return false;
    teklifGonder(r, talepNo);                        // aday kalmadiysa talep acik kalir; ret yine kaydedilmistir
    hata_.clear();
    return true;
}

int DayanismaMotoru::topluTeklif(int enCok) {
    std::vector<TalepBilgisi> l(ic_->acik.boyut());
    const int n = l.empty() ? 0 : acikTalepler(l.data(), static_cast<int>(l.size()));
    int gonderilen = 0, bakilan = 0;
    for (int i = 0; i < n && bakilan < enCok; ++i) {
        const TalepBilgisi& b = l[static_cast<std::size_t>(i)];
        if (b.durum == TalepDurumu::ESLESTI || b.teklifNo != 0u) continue;
        ++bakilan;
        OneriSonucu r;
        gonderilen += teklifGonder(r, b.no);
    }
    return gonderilen;
}

bool DayanismaMotoru::geriAl(std::string& ozet) {
    Ic& s = *ic_;
    Undo u;
    if (!s.undo.cikar(u)) { ozet = hata_ = "Geri alınacak işlem yok."; return false; }
    const std::string ad = "Talep #" + std::to_string(u.talepNo);
    if (u.tur == Is::EKLE) {
        s.talepler.sil(u.talepNo);
        s.acik.sil(u.talepNo);
        ozet = ad + " silindi.";
        return true;
    }
    Talep* t = s.talepler.bul(u.talepNo);
    Destekci* d = s.destekciler.bul(u.destekci);
    if (t == nullptr || d == nullptr) { ozet = hata_ = "Geri alınacak kayıt bulunamadı."; return false; }
    if (t->durum == TalepDurumu::TAMAM) {
        s.gecmis.sil(u.talepNo);
        s.acik.sonaEkle(veri::ListeOgesi{u.talepNo, u.talep.paket});
    }
    *t = u.talep;
    // Eski teklif geri gelmez: o kisi bu arada baska bir teklif almis olabilir.
    if (t->teklif != 0u) { t->teklif = 0u; t->durum = TalepDurumu::ACIK; }
    // Bu arada guncellenmis profil bilgileri (saat, yetkinlik) korunur; yalnizca sayaclar geri yuklenir.
    d->k.aktifGorev = u.kayit.aktifGorev;
    d->k.oneri = u.kayit.oneri; d->k.kabul = u.kayit.kabul; d->k.tamam = u.kayit.tamam;
    std::copy(u.kayit.kabulGun, u.kayit.kabulGun + 2, d->k.kabulGun);
    std::copy(u.kayit.deneyim, u.kayit.deneyim + yz::DENEYIM_SAYISI, d->k.deneyim);
    if (u.gbEklendi) --s.gbSayi;                    // LIFO: eklenen kayit defterin sonundadir
    else if (GeriBildirim* g = s.gbBul(u.gbId)) *g = u.gb;
    s.sayaclariKur();
    s.egitilenSonuc = (std::min)(s.egitilenSonuc, s.etiketli());
    ozet = ad + (u.tur == Is::ESLESTIR ? " eşleşmesi" : u.tur == Is::RET ? " reddi" : u.tur == Is::BILDIR ? " bildirimi" : " sonucu") + " geri alındı.";
    return true;
}

bool DayanismaMotoru::rota(std::uint32_t talepNo, std::uint32_t destekciNo, veri::YolSonucu& yol) const {
    const Talep* t = ic_->talepler.bul(talepNo);
    const Destekci* d = ic_->destekciler.bul(destekciNo);
    if (t == nullptr || d == nullptr) return false;
    const PaketVerisi p = asm_cekirdek::Coz_ASM(t->paket);
    return ic_->graf.dijkstra(asm_cekirdek::Coz_ASM(d->paket).bina, p.bina, yol, (p.bayrak & BAYRAK_REFAKAT) != 0u);
}

ModelBilgisi DayanismaMotoru::modelBilgisi() const {
    const Ic& s = *ic_;
    ModelBilgisi b;
    b.surum = s.model.surum; b.tohum = s.model.tohum;
    b.oncekiVar = s.oncekiVar; b.oncekiSurum = s.oncekiVar ? s.onceki.surum : 0u;
    b.etiketliSonuc = s.etiketli();
    b.yeniSonuc = (std::max)(0, b.etiketliSonuc - s.egitilenSonuc);
    for (int i = s.gbSayi - 1; i >= 0 && b.son32Toplam < 32; --i) {
        if (s.gb[i].sonuc == Sonuc::BEKLIYOR) continue;
        ++b.son32Toplam;
        b.son32Tamam += s.gb[i].sonuc == Sonuc::TAMAMLANDI;
    }
    return b;
}
int DayanismaMotoru::ogrenilenler(OgrenmeSatiri* dizi, int kapasite) const {
    const Ic& s = *ic_;
    struct Kisi { OgrenmeSatiri r; int son = -1, suren = 0; int is[16] = {}; };   // is: kategoriye gore tamamlanan
    std::vector<Kisi> l;
    veri::HashTablosu<std::uint32_t, int> yer{HASH_TABLO_BOYUTU};
    for (int i = 0; i < s.gbSayi; ++i) {
        const GeriBildirim& g = s.gb[i];
        const int* y = yer.bul(g.ogrNo);
        if (y == nullptr) {
            yer.ekle(g.ogrNo, static_cast<int>(l.size()));
            l.push_back({});
            l.back().r.ogrNo = g.ogrNo;
        }
        Kisi& k = y == nullptr ? l.back() : l[static_cast<std::size_t>(*y)];
        ++k.r.oneri;
        k.r.kabul += g.sonuc != Sonuc::RET;
        k.suren += g.sonuc == Sonuc::BEKLIYOR;
        if (g.sonuc == Sonuc::TAMAMLANDI) { ++k.r.tamam; ++k.is[g.kategori & 15u]; }
        if (!g.eksik) k.son = i;                       // surum 2 kayitlari yeniden puanlanamaz
    }
    l.erase(std::remove_if(l.begin(), l.end(), [&](const Kisi& k) { return k.son < 0 || s.destekciler.bul(k.r.ogrNo) == nullptr; }), l.end());
    std::vector<std::int8_t> oz;
    for (Kisi& k : l) {
        const GeriBildirim& g = s.gb[k.son];
        const Destekci& d = *s.destekciler.bul(k.r.ogrNo);
        k.r.kategori = g.kategori;
        k.r.mesafe = (g.oz[yz::OZ_MESAFE] * 2000 + 63) / 127;
        DestekciKaydi once = d.k;                      // defterdeki sonuclar yasanmamis gibi
        const auto dus = [](std::uint32_t& x, int n) { x -= (std::min)(x, static_cast<std::uint32_t>(n)); };
        dus(once.oneri, k.r.oneri); dus(once.kabul, k.r.kabul); dus(once.tamam, k.r.tamam);
        once.aktifGorev = static_cast<std::uint8_t>(once.aktifGorev - (std::min)(static_cast<int>(once.aktifGorev), k.suren));
        for (int c = 0; c < 16; ++c) once.deneyim[c] = static_cast<std::uint8_t>(once.deneyim[c] - (std::min)(static_cast<int>(once.deneyim[c]), k.is[c]));
        std::int8_t x[yz::OZNITELIK_SAYISI];
        std::copy(g.oz, g.oz + yz::OZNITELIK_SAYISI, x);
        yz::KisiOznitelikleri(x, once, g.kategori, yz::Gecmis{}, s.kampus);
        oz.insert(oz.end(), x, x + yz::OZNITELIK_SAYISI);
        yz::KisiOznitelikleri(x, d.k, g.kategori, d.gecmis, s.kampus);
        oz.insert(oz.end(), x, x + yz::OZNITELIK_SAYISI);
    }
    if (l.empty()) return 0;
    std::vector<std::int32_t> z(l.size() * 2u);
    std::vector<std::uint8_t> puan(z.size());
    yz::AgPuanla_ASM(s.model, oz.data(), static_cast<int>(z.size()), z.data(), puan.data());
    for (std::size_t i = 0u; i < l.size(); ++i) { l[i].r.onceki = puan[2u * i]; l[i].r.simdiki = puan[2u * i + 1u]; }
    std::stable_sort(l.begin(), l.end(), [](const Kisi& a, const Kisi& b) { return std::abs(a.r.simdiki - a.r.onceki) > std::abs(b.r.simdiki - b.r.onceki); });
    for (int i = 0; i < kapasite && i < static_cast<int>(l.size()); ++i) dizi[i] = l[static_cast<std::size_t>(i)].r;
    return static_cast<int>(l.size());
}

const yz::UyumModeli& DayanismaMotoru::model() const { return ic_->model; }

EgitimSonucu DayanismaMotoru::yenidenEgit(bool zorla) {
    Ic& s = *ic_;
    EgitimSonucu r;
    const ModelBilgisi b = modelBilgisi();
    if (b.yeniSonuc < (zorla ? 1 : YENI_SONUC_ESIGI)) {
        r.mesaj = "Yeniden eğitim için " + std::to_string(zorla ? 1 : YENI_SONUC_ESIGI) + " yeni sonuç gerekiyor; şu an " + std::to_string(b.yeniSonuc) + " var.";
        return r;
    }
    r.calisti = true;
    std::vector<yz::Ornek> sonuclar;
    for (int i = 0; i < s.gbSayi; ++i) {
        if (s.gb[i].sonuc == Sonuc::BEKLIYOR || s.gb[i].eksik) continue;
        yz::Ornek o;
        std::copy(s.gb[i].oz, s.gb[i].oz + yz::OZNITELIK_SAYISI, o.oz);
        o.kabul = s.gb[i].sonuc != Sonuc::RET ? 1u : 0u;
        o.tamam = s.gb[i].sonuc == Sonuc::TAMAMLANDI ? 1u : 0u;
        // Kume, kaydin kimligine baglidir: sonradan etiketlenen kayitlar baskasinin kumesini degistirmez.
        o.bolme = static_cast<std::uint8_t>((s.gb[i].talepNo * 31u + s.gb[i].ogrNo) % 5u);
        sonuclar.push_back(o);
    }
    yz::UyumModeli aday;
    yz::YenidenEgitimAyari ayar;
    ayar.tohumEki = static_cast<std::uint32_t>(b.etiketliSonuc);
    r.kabulEdildi = yz::YenidenEgit(s.model, sonuclar, aday, r.eskiHata, r.yeniHata, ayar);
    s.egitilenSonuc = b.etiketliSonuc;
    if (r.kabulEdildi) {
        s.onceki = s.model;
        s.oncekiVar = true;
        aday.surum = s.model.surum + 1u;
        s.model = aday;
        r.mesaj = "Yeni model (sürüm " + std::to_string(aday.surum) + ") kullanılıyor.";
    } else {
        r.mesaj = "Yeni model daha iyi sonuç vermedi. Mevcut model kullanılmaya devam ediyor.";
    }
    return r;
}
bool DayanismaMotoru::modelGeri() {
    if (!ic_->oncekiVar) { hata_ = "Önceki model sürümü yok."; return false; }
    ic_->model = ic_->onceki;
    ic_->oncekiVar = false;
    return true;
}

void DayanismaMotoru::anlikAl(kalicilik::Anlik2& a) const {
    const Ic& s = *ic_;
    a = kalicilik::Anlik2{};
    for (std::uint32_t id : s.kimlikler(s.destekciSirasi)) {
        const Destekci* d = s.destekciler.bul(id);
        a.profiller.push_back(kalicilik::ProfilKaydi{id, d->paket});
        a.destekciler.push_back(d->k);
    }
    const auto yaz = [&](std::uint32_t no) {
        const Talep* t = s.talepler.bul(no);
        if (t == nullptr) return;
        const TalepDurumu dr = t->durum == TalepDurumu::ONERILDI ? TalepDurumu::ACIK : t->durum;
        kalicilik::Talep2Kaydi k;
        k.komut32 = asm_cekirdek::KomutPaketle_ASM(t->bildirildi ? static_cast<std::uint8_t>(UygulamaOpcode::GERIBILDIRIM) : std::uint8_t{0}, static_cast<std::uint16_t>(t->ogrNo & 0x0FFFu), static_cast<std::uint16_t>(no), static_cast<std::uint8_t>(dr));
        k.paket32 = t->paket; k.acilisGun = t->acilis; k.ogrNo = t->ogrNo;
        k.destekciNo = t->durum == TalepDurumu::ONERILDI ? t->teklif : t->destekci;      // ACIK talepte: cevabi beklenen kisi
        k.geriBildirimSirasi = (t->gbId == YOK || t->gbId < s.gbTaban) ? YOK : t->gbId - s.gbTaban;
        a.talepler.push_back(k);
    };
    std::vector<std::uint32_t> acik = s.kimlikler(s.acik);
    std::sort(acik.begin(), acik.end());            // geri alma liste sirasini degistirse de dosya ayni kalir
    for (std::uint32_t no : acik) yaz(no);
    std::vector<veri::ListeOgesi> g(s.gecmis.boyut());
    const std::size_t m = g.empty() ? 0u : s.gecmis.ileriKopyala(g.data(), g.size());
    for (std::size_t i = 0u; i < m; ++i) yaz(g[i].id);
    a.geriBildirimler.assign(s.gb, s.gb + s.gbSayi);
    a.modeller.push_back(s.model);
    if (s.oncekiVar) a.modeller.push_back(s.onceki);
}

bool DayanismaMotoru::anlikYukle(const kalicilik::Anlik2& a, std::string& uyari) {
    Ic& s = *ic_;
    uyari.clear();
    // Once denetle, sonra degistir: hata varsa bellekteki veri oldugu gibi kalir.
    const auto ret = [this](const char* m) { hata_ = m; return false; };
    if (a.geriBildirimler.size() > static_cast<std::size_t>(GB_KAPASITE)) return ret("Geri bildirim sayısı sınırı aşıyor.");
    veri::HashTablosu<std::uint32_t, int> profil{HASH_TABLO_BOYUTU};          // numara -> eslesen talep sayisi
    for (const kalicilik::ProfilKaydi& p : a.profiller)
        if (p.ogrNo == 0u || !profil.ekle(p.ogrNo, 0)) return ret("Dosyada geçersiz veya tekrarlı öğrenci numarası var.");
    if (!a.surum1denGeldi) {
        for (const DestekciKaydi& d : a.destekciler) if (!profil.varMi(d.ogrNo)) return ret("Dosyada profili olmayan destekçi var.");
        for (const GeriBildirim& g : a.geriBildirimler) if (!profil.varMi(g.ogrNo)) return ret("Geri bildirimde kayıtlı olmayan destekçi var.");
        for (const kalicilik::Talep2Kaydi& k : a.talepler) {
            const UygulamaKomutAlanlari c = asm_cekirdek::KomutCoz_ASM(k.komut32);
            if (!profil.varMi(k.ogrNo)) return ret("Dosyada sahibi kayıtlı olmayan talep var.");
            if (static_cast<TalepDurumu>(c.durum) != TalepDurumu::ESLESTI) continue;
            const std::uint32_t i = k.geriBildirimSirasi;
            if (i >= a.geriBildirimler.size() || a.geriBildirimler[i].sonuc != Sonuc::BEKLIYOR ||
                a.geriBildirimler[i].ogrNo != k.destekciNo || a.geriBildirimler[i].talepNo != c.kaynakId)
                return ret("Eşleşmiş talebin geri bildirim kaydı tutarsız.");
            ++*profil.bul(k.destekciNo);
        }
        for (const DestekciKaydi& d : a.destekciler) if (d.aktifGorev < *profil.bul(d.ogrNo)) return ret("Destekçinin aktif görev sayısı eşleşmelerinden az.");
    }
    for (const yz::UyumModeli& m : a.modeller) if (m.carpan[0] <= 0 || m.carpan[1] <= 0) return ret("Dosyadaki model geçersiz.");
    sifirla();
    for (std::size_t i = 0u; i < a.profiller.size(); ++i) {
        const kalicilik::ProfilKaydi& p = a.profiller[i];
        DestekciKaydi k;
        k.ogrNo = p.ogrNo;
        bool bulundu = false;
        for (const DestekciKaydi& d : a.destekciler) if (d.ogrNo == p.ogrNo) { k = d; bulundu = true; }
        if (!bulundu) {
            const PaketVerisi v = asm_cekirdek::Coz_ASM(p.paket32);
            if ((v.bayrak & BAYRAK_B) != 0u && v.kategori < yz::KATEGORI_SAYISI) k.yetkinlik = static_cast<std::uint16_t>(1u << v.kategori);
        }
        if (k.ogrNo != 0u) destekciKaydet(k, p.paket32);
    }
    std::set<std::uint32_t> teklifliler;
    for (const kalicilik::Talep2Kaydi& k : a.talepler) {
        const UygulamaKomutAlanlari c = asm_cekirdek::KomutCoz_ASM(k.komut32);
        Talep t;
        t.no = c.kaynakId; t.ogrNo = k.ogrNo; t.paket = k.paket32; t.destekci = k.destekciNo;
        t.acilis = k.acilisGun;
        t.durum = static_cast<TalepDurumu>(c.durum);
        if (t.durum == TalepDurumu::ONERILDI) t.durum = TalepDurumu::ACIK;
        // Eslesmis talebin kelimesinde GERIBILDIRIM kodu: yardim eden bildirmis, onay bekliyor. Eski dosyalarda kod 0'dir.
        t.bildirildi = !a.surum1denGeldi && t.durum == TalepDurumu::ESLESTI && c.opcode == static_cast<std::uint8_t>(UygulamaOpcode::GERIBILDIRIM);
        if (a.surum1denGeldi) {
            if (const std::uint32_t tam = numaraBul(k.ogrNo & 0x0FFFu)) t.ogrNo = tam;
            t.acilis = gun_ - (std::min)(k.acilisGun, gun_);            // surum 1: alan bekleme gunudur
            if (t.durum != TalepDurumu::TAMAM) t.durum = TalepDurumu::ACIK; // surum 1 destekciyi saklamaz
            t.destekci = 0u;
            for (std::uint32_t i = 1u; (t.no == 0u || s.talepler.varMi(t.no)) && i <= MAKS_TALEP_NO; ++i) t.no = i;
        }
        if (t.durum == TalepDurumu::ACIK) {
            t.destekci = 0u;
            // Bekleyen teklif geri gelir; kayitsiz kisi, talep sahibi veya ikinci teklif gecersizdir.
            if (!a.surum1denGeldi && k.destekciNo != 0u && k.destekciNo != t.ogrNo && s.destekciler.varMi(k.destekciNo) && teklifliler.insert(k.destekciNo).second) {
                t.teklif = k.destekciNo;
                t.durum = TalepDurumu::ONERILDI;
            }
        }
        if (k.geriBildirimSirasi < a.geriBildirimler.size()) t.gbId = k.geriBildirimSirasi;
        for (const GeriBildirim& g : a.geriBildirimler)
            if (g.talepNo == t.no && (g.sonuc == Sonuc::RET || g.sonuc == Sonuc::YARIDA)) t.denenen.sonaEkle(veri::ListeOgesi{g.ogrNo, 0u});
        s.talepler.ekle(t.no, t);
        if (t.durum == TalepDurumu::TAMAM) s.gecmis.sonaEkle(veri::ListeOgesi{t.no, t.paket});
        else s.acik.sonaEkle(veri::ListeOgesi{t.no, t.paket});
    }
    s.gbSayi = static_cast<int>(a.geriBildirimler.size());
    std::copy(a.geriBildirimler.begin(), a.geriBildirimler.end(), s.gb);
    s.sayaclariKur();
    if (!a.modeller.empty()) {
        s.model = a.modeller[0];
        s.oncekiVar = a.modeller.size() > 1u;
        if (s.oncekiVar) s.onceki = a.modeller[1];
    } else {
        s.model = yz::BaslangicModeli();
        s.oncekiVar = false;
        uyari = a.surum2denGeldi ? "Eski sürüm dosya açıldı. Kayıtlar korundu; model yeni ağ yapısına uymadığı için başlangıç ağırlıkları kullanılıyor."
                                 : "Dosyada model yok; başlangıç ağırlıkları kullanılıyor.";
    }
    s.egitilenSonuc = 0;                           // egitim siniri dosyada tutulmaz: hepsi yeni sayilir
    if (a.surum1denGeldi) uyari += " Eski sürüm dosya açıldı; destekçilerin boş saatlerini girmesi gerekiyor.";
    hata_.clear();
    return true;
}

} // namespace kampus::uygulama
