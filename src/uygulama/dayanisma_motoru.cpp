#include "dayanisma_motoru.h"

#include <algorithm>
#include <vector>

#include "../asm_cekirdek/mux_sayac_asm.h"
#include "../asm_cekirdek/oncelik_asm.h"
#include "../asm_cekirdek/paket_asm.h"
#include "../simulator/davranis.h"
#include "../yapay_zeka/adaylar.h"
#include "../yapay_zeka/uyum_agi.h"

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

struct Destekci { DestekciKaydi k{}; std::uint32_t paket = 0u; };
struct Kart { std::uint32_t ogrNo = 0u; std::int8_t oz[yz::OZNITELIK_SAYISI] = {}; };
struct Talep {
    std::uint32_t no = 0u, ogrNo = 0u, paket = 0u, acilis = 0u, destekci = 0u, gbId = YOK;
    TalepDurumu durum = TalepDurumu::ACIK;
    veri::TekYonluListe denenen;       // reddeden veya yarida birakanlar
    int kartSayisi = 0;
    Kart kart[3];
};
enum class Is : std::uint8_t { EKLE, ESLESTIR, RET, SONUC };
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
    yz::UyumModeli model = yz::BaslangicModeli(), onceki{};
    bool oncekiVar = false;
    int egitilenSonuc = 0;
    std::uint32_t sonrakiNo = 1u;
    kda_s::SistolikDizi dizi;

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
    // Defter dolduysa en eski SONUCLANMIS kayitlar silinir; kimlikler korunur, eski geri almalar gecersizlesir.
    std::uint32_t gbEkle(const GeriBildirim& g) {
        if (gbSayi == GB_KAPASITE) {
            int k = 0;
            while (k < 1024 && gb[k].sonuc != Sonuc::BEKLIYOR) ++k;
            if (k == 0) return YOK;
            std::copy(gb + k, gb + gbSayi, gb);
            gbSayi -= k;
            gbTaban += static_cast<std::uint32_t>(k);
            egitilenSonuc = (std::max)(0, egitilenSonuc - k);
            undo.temizle();
        }
        gb[gbSayi] = g;
        return gbTaban + static_cast<std::uint32_t>(gbSayi++);
    }
    int etiketli() const {
        int n = 0;
        for (int i = 0; i < gbSayi; ++i) n += gb[i].sonuc != Sonuc::BEKLIYOR;
        return n;
    }
    void sayaclariKur() {                         // kategori sayaclari geri bildirimlerden turetilir
        std::fill(katOneri, katOneri + 16, 0u);
        std::fill(katTamam, katTamam + 16, 0u);
        for (int i = 0; i < gbSayi; ++i) {
            ++katOneri[gb[i].kategori & 15u];
            katTamam[gb[i].kategori & 15u] += gb[i].sonuc == Sonuc::TAMAMLANDI;
        }
    }

    int listele(const Talep& t, std::uint32_t gun, yz::Aday* a, std::uint32_t* no, ElenmeSayilari& e) {
        yz::TalepGirdisi g;
        static const std::uint32_t bos[3] = {0u, 0u, 0u};
        g.paket = asm_cekirdek::Coz_ASM(t.paket);
        const Destekci* sahip = destekciler.bul(t.ogrNo);
        g.saat = sahip != nullptr ? sahip->k.saat : bos;
        g.bekleme = static_cast<int>(gun - t.acilis);
        g.bolge = bolge[g.paket.bina];
        g.zorluk = yz::KategoriZorlugu(katOneri[g.paket.kategori], katTamam[g.paket.kategori]);
        const int* m = uzakliklar(g.paket.bina, (g.paket.bayrak & BAYRAK_REFAKAT) != 0u);
        int n = 0;
        for (std::uint32_t id : kimlikler(destekciSirasi)) {
            if (n == yz::MAKS_ADAY) break;
            const Destekci* d = destekciler.bul(id);
            if (d == nullptr) continue;
            if (id == t.ogrNo) { ++e.kendisi; continue; }
            if (t.denenen.bul(id) != nullptr) { ++e.reddetti; continue; }
            const PaketVerisi p = asm_cekirdek::Coz_ASM(d->paket);
            yz::Aday x;
            switch (yz::AdayDegerlendir(g, d->k, p, bolge[p.bina], m[p.bina], gun, x)) {
                case yz::Elenme::YOL_YOK: ++e.yolYok; break;
                case yz::Elenme::GOREV_SINIRI: ++e.gorevSiniri; break;
                case yz::Elenme::YETKINLIK: ++e.yetkinlik; break;
                case yz::Elenme::UYGUNLUK: ++e.uygunluk; break;
                case yz::Elenme::UYGUN: x.indeks = n; no[n] = id; a[n++] = x; break;
            }
        }
        return n;
    }
    int oncelik(const Talep& t, std::uint32_t gun) {
        yz::Aday a[yz::MAKS_ADAY];
        std::uint32_t no[yz::MAKS_ADAY];
        ElenmeSayilari e;
        const int n = listele(t, gun, a, no, e);
        const PaketVerisi p = asm_cekirdek::Coz_ASM(t.paket);
        int bina = p.bina, en = 0;
        for (int i = 1; i < n; ++i) if (a[i].mesafe < a[en].mesafe) en = i;
        if (n > 0) bina = asm_cekirdek::Coz_ASM(destekciler.bul(no[en])->paket).bina;
        return asm_cekirdek::OncelikPuani_ASM(p.aciliyet, static_cast<int>(gun - t.acilis), (p.bayrak & BAYRAK_REFAKAT) != 0u, p.bina, bina);
    }
    void bilgi(const Talep& t, std::uint32_t gun, TalepBilgisi& b) {
        b.no = t.no; b.ogrNo = t.ogrNo; b.paket32 = t.paket; b.acilisGun = t.acilis;
        b.destekciNo = t.destekci; b.durum = t.durum; b.oncelik = oncelik(t, gun);
    }
    void undoYaz(Is tur, const Talep& t, std::uint32_t destekci) {
        Undo u;
        u.tur = tur; u.talepNo = t.no; u.destekci = destekci; u.talep = t;
        if (const Destekci* d = destekciler.bul(destekci)) u.kayit = d->k;
        undo.it(u);
    }
    std::vector<yz::Ornek> sim(std::uint32_t tohum, std::size_t enFazla) const {
        std::vector<yz::Ornek> v;
        while (v.size() < enFazla) {
            simulator::SimAyar a;
            a.tohum = tohum++; a.rastgeleSira = true; a.secim = simulator::Secim::RASTGELE; a.ornekler = &v;
            simulator::Calistir(a);
        }
        v.resize(enFazla);
        return v;
    }
};

DayanismaMotoru::DayanismaMotoru() : ic_(new Ic) {}
DayanismaMotoru::~DayanismaMotoru() { delete ic_; }

void DayanismaMotoru::sifirla() {
    Ic& s = *ic_;
    s.destekciler.temizle(); s.destekciSirasi.temizle();
    s.talepler.temizle(); s.acik.temizle(); s.gecmis.temizle(); s.undo.temizle();
    s.gbSayi = 0; s.gbTaban = 0u; s.egitilenSonuc = 0; s.sonrakiNo = 1u;
    s.sayaclariKur();
    hata_.clear();
}
void DayanismaMotoru::grafAta(const veri::KampusGrafi& g) { ic_->graf = g; ic_->mesafeSil(); }
void DayanismaMotoru::bolgeAta(int bina, int bolge) { if (bina >= 0 && bina < veri::MAKS_DUGUM) ic_->bolge[bina] = bolge; }
void DayanismaMotoru::gunAyarla(std::uint32_t gun) { gun_ = gun; }

bool DayanismaMotoru::destekciKaydet(const DestekciKaydi& k, std::uint32_t paket32) {
    if (k.ogrNo == 0u) { hata_ = "Öğrenci numarası 0 olamaz."; return false; }
    if (k.tamam > k.kabul || k.kabul > k.oneri) { hata_ = "Destekçi sayaçları tutarsız."; return false; }
    const Destekci d{k, paket32};
    if (ic_->destekciler.varMi(k.ogrNo)) return ic_->destekciler.guncelle(k.ogrNo, d);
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

std::uint32_t DayanismaMotoru::talepAc(std::uint32_t ogrNo, const PaketVerisi& paket, std::uint32_t istenen, int bekleme) {
    Ic& s = *ic_;
    if (!s.destekciler.varMi(ogrNo)) { hata_ = "Önce öğrenci profili kaydedilmeli."; return 0u; }
    if (paket.kategori >= yz::KATEGORI_SAYISI) { hata_ = "Kategori 0-5 arasında olmalı."; return 0u; }
    if (paket.aciliyet < 1u || paket.aciliyet > 15u) { hata_ = "Aciliyet 1-15 arasında olmalı."; return 0u; }
    if (bekleme < 0 || static_cast<std::uint32_t>(bekleme) > gun_) { hata_ = "Bekleme günü geçersiz."; return 0u; }
    std::uint32_t no = istenen;
    if (no == 0u) {
        while (s.sonrakiNo <= MAKS_TALEP_NO && s.talepler.varMi(s.sonrakiNo)) ++s.sonrakiNo;
        no = s.sonrakiNo;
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
int DayanismaMotoru::destekciSayisi() const { return static_cast<int>(ic_->destekciler.boyut()); }
std::size_t DayanismaMotoru::geriAlDerinligi() const { return ic_->undo.boyut(); }

bool DayanismaMotoru::oner(OneriSonucu& r, std::uint32_t talepNo) {
    Ic& s = *ic_;
    r = OneriSonucu{};
    if (talepNo == 0u) {
        // Oncelik sirasinda, uygun adayi olan ilk ACIK talep. Adayi olmayan talep kuyrukta kalir.
        std::vector<TalepBilgisi> l(s.acik.boyut());
        const int n = l.empty() ? 0 : acikTalepler(l.data(), static_cast<int>(l.size()));
        bool ilkVar = false;
        OneriSonucu ilk;
        for (int i = 0; i < n; ++i) {
            if (l[static_cast<std::size_t>(i)].durum != TalepDurumu::ACIK) continue;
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
    yz::Aday a[yz::MAKS_ADAY];
    std::uint32_t no[yz::MAKS_ADAY];
    int n = s.listele(*t, gun_, a, no, r.elenen);
    r.elenen.haftalikSinir = yz::HaftalikSinirUygula(a, n);
    r.uygunAday = n;
    t->kartSayisi = 0;
    t->durum = TalepDurumu::ACIK;
    if (n == 0) {
        r.mesaj = (r.elenen.yolYok > 0 && (asm_cekirdek::Coz_ASM(t->paket).bayrak & BAYRAK_REFAKAT) != 0u)
            ? "Uygun destekçi yok; bazı destekçilere engelsiz yol bulunamadı. Buluşma binasını değiştirebilirsin."
            : "Şu anda uygun destekçi yok. Talebin sırada bekliyor.";
        hata_ = r.mesaj;
        return false;
    }
    std::vector<std::int8_t> oz(static_cast<std::size_t>(n * yz::OZNITELIK_SAYISI));
    for (int i = 0; i < n; ++i) std::copy(a[i].oz, a[i].oz + yz::OZNITELIK_SAYISI, oz.begin() + i * yz::OZNITELIK_SAYISI);
    std::int32_t z[yz::MAKS_ADAY];
    std::uint8_t puan[yz::MAKS_ADAY];
    if (!yz::AgPuanla(s.model, oz.data(), n, z, puan, s.dizi, &r.olcum)) { hata_ = r.mesaj = "Uyum puanı hesaplanamadı."; return false; }
    // z'ye gore ilk uc; esitlikte yakin olan, sonra kayit sirasi.
    bool alindi[yz::MAKS_ADAY] = {};
    for (; r.kartSayisi < 3 && r.kartSayisi < n; ++r.kartSayisi) {
        int en = -1;
        for (int i = 0; i < n; ++i)
            if (!alindi[i] && (en < 0 || z[i] > z[en] || (z[i] == z[en] && a[i].mesafe < a[en].mesafe))) en = i;
        alindi[en] = true;
        const Destekci& d = *s.destekciler.bul(no[a[en].indeks]);
        OneriKarti& k = r.kartlar[r.kartSayisi];
        k.ogrNo = d.k.ogrNo;
        k.bina = asm_cekirdek::Coz_ASM(d.paket).bina;
        k.mesafe = a[en].mesafe;
        k.ortakSaat = a[en].ortakSaat;
        k.aktifGorev = d.k.aktifGorev;
        k.yeniGonullu = d.k.oneri == 0u;
        k.kabulYuzde = k.yeniGonullu ? 50 : static_cast<int>(100ull * d.k.kabul / d.k.oneri);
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
    if (d->k.aktifGorev >= yz::AKTIF_GOREV_SINIRI) { hata_ = "Destekçinin görev sınırı doldu; öneriyi yenile."; return false; }
    Undo u;
    u.tur = Is::ESLESTIR; u.talepNo = talepNo; u.destekci = destekciNo; u.talep = *t; u.kayit = d->k; u.gbEklendi = true;
    GeriBildirim g;
    g.talepNo = talepNo; g.ogrNo = destekciNo; g.sonuc = Sonuc::BEKLIYOR;
    g.kategori = asm_cekirdek::Coz_ASM(t->paket).kategori;
    std::copy(k->oz, k->oz + yz::OZNITELIK_SAYISI, g.oz);
    const std::uint32_t id = s.gbEkle(g);
    if (id == YOK) { hata_ = "Geri bildirim defteri dolu."; return false; }
    u.gbId = id;
    s.undo.it(u);
    ++d->k.oneri; ++d->k.kabul; ++d->k.aktifGorev; ++s.katOneri[g.kategori];
    d->k.kabulGun[0] = d->k.kabulGun[1];
    d->k.kabulGun[1] = static_cast<std::uint16_t>(gun_);
    t->durum = TalepDurumu::ESLESTI;
    t->destekci = destekciNo;
    t->gbId = id;
    t->kartSayisi = 0;
    hata_.clear();
    return true;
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
    t->denenen.sonaEkle(veri::ListeOgesi{destekciNo, 0u});
    t->durum = TalepDurumu::ACIK;
    t->kartSayisi = 0;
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
    if (d->k.aktifGorev > 0u) --d->k.aktifGorev;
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
    // Bu arada guncellenmis profil bilgileri (saat, yetkinlik) korunur; yalnizca sayaclar geri yuklenir.
    d->k.aktifGorev = u.kayit.aktifGorev;
    d->k.oneri = u.kayit.oneri; d->k.kabul = u.kayit.kabul; d->k.tamam = u.kayit.tamam;
    std::copy(u.kayit.kabulGun, u.kayit.kabulGun + 2, d->k.kabulGun);
    std::copy(u.kayit.deneyim, u.kayit.deneyim + yz::DENEYIM_SAYISI, d->k.deneyim);
    if (u.gbEklendi) --s.gbSayi;                    // LIFO: eklenen kayit defterin sonundadir
    else if (GeriBildirim* g = s.gbBul(u.gbId)) *g = u.gb;
    s.sayaclariKur();
    s.egitilenSonuc = (std::min)(s.egitilenSonuc, s.etiketli());
    ozet = ad + (u.tur == Is::ESLESTIR ? " eşleşmesi" : u.tur == Is::RET ? " reddi" : " sonucu") + " geri alındı.";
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
    // Gercek sonuclarin her besincisi egitime girmez, karsilastirma icin ayrilir.
    const std::uint32_t t = 40000u + 100u * s.model.surum;
    std::vector<yz::Ornek> egitim = s.sim(t, 4000u), dogrulama = s.sim(t + 20u, 1000u), ayrilmis = s.sim(t + 40u, 2000u);
    int n = 0;
    for (int i = 0; i < s.gbSayi; ++i) {
        if (s.gb[i].sonuc == Sonuc::BEKLIYOR) continue;
        yz::Ornek o;
        std::copy(s.gb[i].oz, s.gb[i].oz + yz::OZNITELIK_SAYISI, o.oz);
        o.etiket = s.gb[i].sonuc == Sonuc::TAMAMLANDI ? 1u : 0u;
        std::vector<yz::Ornek>& hedef = (n++ % 5 == 4) ? ayrilmis : egitim;
        hedef.insert(hedef.end(), 8u, o);          // az sayidaki gercek sonuc 8 kez sayilir
    }
    yz::UyumModeli aday = s.model;
    yz::EgitimAyari ayar;
    ayar.gecis = 5;
    ayar.ogrenme = 0.005f;
    aday.tohum = t;
    yz::AgEgit(aday, egitim, dogrulama, ayar, t);
    const bool donustu = yz::Int8Donustur(aday, dogrulama);
    r.kabulEdildi = yz::ModelKabul(s.model, aday, ayrilmis, r.eskiHata, r.yeniHata) && donustu;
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
        k.komut32 = asm_cekirdek::KomutPaketle_ASM(0u, static_cast<std::uint16_t>(t->ogrNo & 0x0FFFu), static_cast<std::uint16_t>(no), static_cast<std::uint8_t>(dr));
        k.paket32 = t->paket; k.acilisGun = t->acilis; k.ogrNo = t->ogrNo; k.destekciNo = t->destekci;
        k.geriBildirimSirasi = (t->gbId == YOK || t->gbId < s.gbTaban) ? YOK : t->gbId - s.gbTaban;
        a.talepler.push_back(k);
    };
    for (std::uint32_t no : s.kimlikler(s.acik)) yaz(no);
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
    // Once denetle, sonra degistir.
    if (a.geriBildirimler.size() > static_cast<std::size_t>(GB_KAPASITE)) { hata_ = "Geri bildirim sayısı sınırı aşıyor."; return false; }
    for (const kalicilik::Talep2Kaydi& k : a.talepler) {
        const UygulamaKomutAlanlari c = asm_cekirdek::KomutCoz_ASM(k.komut32);
        if (static_cast<TalepDurumu>(c.durum) != TalepDurumu::ESLESTI) continue;
        const std::uint32_t i = k.geriBildirimSirasi;
        if (i >= a.geriBildirimler.size() || a.geriBildirimler[i].sonuc != Sonuc::BEKLIYOR ||
            a.geriBildirimler[i].ogrNo != k.destekciNo || a.geriBildirimler[i].talepNo != c.kaynakId) {
            hata_ = "Eşleşmiş talebin geri bildirim kaydı tutarsız.";
            return false;
        }
    }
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
    for (const kalicilik::Talep2Kaydi& k : a.talepler) {
        const UygulamaKomutAlanlari c = asm_cekirdek::KomutCoz_ASM(k.komut32);
        Talep t;
        t.no = c.kaynakId; t.ogrNo = k.ogrNo; t.paket = k.paket32; t.destekci = k.destekciNo;
        t.acilis = (std::min)(k.acilisGun, gun_);
        t.durum = static_cast<TalepDurumu>(c.durum);
        if (t.durum == TalepDurumu::ONERILDI) t.durum = TalepDurumu::ACIK;
        if (a.surum1denGeldi) {
            if (const std::uint32_t tam = numaraBul(k.ogrNo & 0x0FFFu)) t.ogrNo = tam;
            t.acilis = gun_;
            t.durum = TalepDurumu::ACIK;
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
        uyari = "Dosyada model yok; başlangıç ağırlıkları kullanılıyor.";
    }
    s.egitilenSonuc = 0;                           // egitim siniri dosyada tutulmaz: hepsi yeni sayilir
    if (a.surum1denGeldi) uyari += " Eski sürüm dosya açıldı; destekçilerin boş saatlerini girmesi gerekiyor.";
    hata_.clear();
    return true;
}

} // namespace kampus::uygulama
