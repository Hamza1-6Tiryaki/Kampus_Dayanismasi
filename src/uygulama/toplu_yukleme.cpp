#include "toplu_yukleme.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <algorithm>
#include <cstdlib>
#include <map>

#include "../asm_cekirdek/paket_asm.h"

namespace kampus::uygulama {
namespace {

using Satir = std::vector<std::string>;
constexpr std::size_t MAKS_HATA = 20u;
constexpr int ILK_SAAT = 8, SON_SAAT = 24;       // gunde 16 saatlik dilim

std::string Utf8(const wchar_t* w, int n) {
    if (n <= 0) return {};
    const int b = WideCharToMultiByte(CP_UTF8, 0, w, n, nullptr, 0, nullptr, nullptr);
    std::string s(static_cast<std::size_t>(b), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w, n, s.data(), b, nullptr, nullptr);
    return s;
}
// Excel'in kaydettigi bicimlerin hepsi UTF-8'e cevrilir.
std::string MetniAc(const std::string& h) {
    if (h.size() >= 2u && h[0] == '\xFF' && h[1] == '\xFE') {
        std::wstring w((h.size() - 2u) / 2u, L'\0');
        for (std::size_t i = 0u; i < w.size(); ++i)
            w[i] = static_cast<wchar_t>(static_cast<unsigned char>(h[2u + 2u * i]) | (static_cast<unsigned char>(h[3u + 2u * i]) << 8));
        return Utf8(w.data(), static_cast<int>(w.size()));
    }
    if (h.compare(0u, 3u, "\xEF\xBB\xBF") == 0) return h.substr(3u);
    if (h.empty() || MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, h.data(), static_cast<int>(h.size()), nullptr, 0) > 0) return h;
    const int n = MultiByteToWideChar(1254, 0, h.data(), static_cast<int>(h.size()), nullptr, 0);
    std::wstring w(static_cast<std::size_t>(n), L'\0');
    MultiByteToWideChar(1254, 0, h.data(), static_cast<int>(h.size()), w.data(), n);
    return Utf8(w.data(), n);
}

// Kucuk harf, Turkce harfler ASCII, bosluk ve alt cizgi tek bosluk; bas ve sondaki bosluklar atilir.
std::string Sade(const std::string& s) {
    static const std::pair<const char*, char> H[] = {{"ç", 'c'}, {"Ç", 'c'}, {"ğ", 'g'}, {"Ğ", 'g'}, {"ı", 'i'}, {"İ", 'i'}, {"ö", 'o'}, {"Ö", 'o'}, {"ş", 's'}, {"Ş", 's'}, {"ü", 'u'}, {"Ü", 'u'}};
    std::string r;
    for (std::size_t i = 0u; i < s.size();) {
        char c = s[i];
        std::size_t uz = 1u;
        for (const auto& h : H) if (s.compare(i, 2u, h.first) == 0) { c = h.second; uz = 2u; }
        i += uz;
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
        if (c == '_' || c == '\t' || c == '\r') c = ' ';
        if (c == ' ' && (r.empty() || r.back() == ' ')) continue;
        r += c;
    }
    while (!r.empty() && r.back() == ' ') r.pop_back();
    return r;
}
bool Sayi(const std::string& s, std::uint32_t& n) {
    const std::string t = Sade(s);
    if (t.empty() || t.size() > 9u || !std::all_of(t.begin(), t.end(), [](char c) { return c >= '0' && c <= '9'; })) return false;
    n = static_cast<std::uint32_t>(std::strtoul(t.c_str(), nullptr, 10));
    return true;
}
std::vector<std::string> Parcala(const std::string& s) {      // hucre icindeki liste: | , + ; /
    std::vector<std::string> r;
    std::string p;
    for (std::size_t i = 0u; i <= s.size(); ++i) {
        if (i == s.size() || s[i] == '|' || s[i] == ',' || s[i] == '+' || s[i] == ';' || s[i] == '/') {
            p = Sade(p);
            if (!p.empty() && p != "-" && p != "yok") r.push_back(p);
            p.clear();
        } else p += s[i];
    }
    return r;
}

struct Tablo {
    std::vector<std::pair<int, Satir>> satir;     // dosyadaki satir no, hucreler
    std::map<std::string, std::size_t> sutun;     // sade baslik -> sira
};
Tablo Oku(const std::string& metin) {
    Tablo t;
    const std::string bas = metin.substr(0u, metin.find('\n'));
    char ayrac = ';';
    for (char a : {',', '\t'}) if (std::count(bas.begin(), bas.end(), a) > std::count(bas.begin(), bas.end(), ayrac)) ayrac = a;
    Satir s;
    std::string h;
    bool tirnak = false, baslik = true;
    int no = 1, ilk = 1;
    for (std::size_t i = 0u; i <= metin.size(); ++i) {
        const char c = i < metin.size() ? metin[i] : '\n';
        if (tirnak && i < metin.size()) {
            if (c == '"' && i + 1u < metin.size() && metin[i + 1u] == '"') { h += '"'; ++i; }
            else if (c == '"') tirnak = false;
            else { h += c; no += c == '\n'; }
            continue;
        }
        if (c == '"') { tirnak = true; continue; }
        if (c != ayrac && c != '\n') { h += c; continue; }
        s.push_back(h);
        h.clear();
        if (c != '\n') continue;
        const bool bos = std::all_of(s.begin(), s.end(), [](const std::string& x) { return Sade(x).empty(); });
        if (!bos && baslik) {
            static const std::map<std::string, std::string> ESLER = {{"no", "ogrenci no"}, {"numara", "ogrenci no"}, {"ogrenci", "ogrenci no"}, {"ogrenci numarasi", "ogrenci no"}, {"ogr no", "ogrenci no"},
                {"bos saatler", "bos saat"}, {"saat", "bos saat"}, {"yetkinlikler", "yetkinlik"}, {"sinav gunleri", "sinav gunu"}, {"sinav", "sinav gunu"}, {"lab", "lab yetkisi"}, {"bekleme", "bekleme gunu"}, {"gelen teklif", "teklif"}, {"tamam", "tamamlanan"}};
            for (std::size_t k = 0u; k < s.size(); ++k) {
                std::string ad = Sade(s[k]);
                const auto e = ESLER.find(ad);
                if (e != ESLER.end()) ad = e->second;
                if (!ad.empty()) t.sutun.emplace(ad, k);
            }
            baslik = false;
        } else if (!bos) t.satir.push_back({ilk, s});
        s.clear();
        ilk = ++no;
    }
    return t;
}

int Kategori(const std::string& sade) {
    static const char* const AD[yz::KATEGORI_SAYISI][4] = {{"ders kitabi", "kitap", "0", ""}, {"lab malzemesi", "lab", "1", "laboratuvar"}, {"ders notu", "not", "2", ""},
        {"akran mentorluk", "mentorluk", "3", "mentor"}, {"askida yemek", "yemek", "4", "askida"}, {"engelsiz refakat", "refakat", "5", "engelsiz"}};
    for (int k = 0; k < yz::KATEGORI_SAYISI; ++k) for (const char* a : AD[k]) if (*a != '\0' && sade == a) return k;
    return -1;
}
int Gun(const std::string& sade) {
    static const char* const AD[5][3] = {{"pzt", "pazartesi", "pts"}, {"sal", "sali", "sa"}, {"car", "carsamba", "crs"}, {"per", "persembe", "prs"}, {"cum", "cuma", "cu"}};
    for (int g = 0; g < 5; ++g) for (const char* a : AD[g]) if (sade == a) return g;
    return -1;
}
bool Saat(std::string s, int& h) {               // "8", "08", "08:00"
    s = Sade(s);
    if (s.size() > 3u && s.compare(s.size() - 3u, 3u, ":00") == 0) s.resize(s.size() - 3u);
    std::uint32_t n = 0u;
    if (!Sayi(s, n) || n > static_cast<std::uint32_t>(SON_SAAT)) return false;
    h = static_cast<int>(n);
    return true;
}
bool BosSaat(const std::string& hucre, std::uint32_t (&m)[3], std::string& neden) {   // "Pzt 08-12 | Car 13-17" veya "hepsi"
    m[0] = m[1] = m[2] = 0u;
    for (const std::string& p : Parcala(hucre)) {
        if (p == "hepsi") { m[0] = m[1] = 0xFFFFFFFFu; m[2] = 0xFFFFu; continue; }
        const std::size_t b = p.find(' ');
        const int g = Gun(p.substr(0u, b));
        int bas = ILK_SAAT, son = SON_SAAT;
        bool ok = g >= 0;
        if (ok && b != std::string::npos) {
            const std::string aralik = p.substr(b + 1u);
            const std::size_t t = aralik.find('-');
            ok = t != std::string::npos && Saat(aralik.substr(0u, t), bas) && Saat(aralik.substr(t + 1u), son) && bas >= ILK_SAAT && bas < son;
        }
        if (!ok) { neden = "boş saat anlaşılamadı: \"" + p + "\" (örnek: Pzt 08-12, saatler 8-24)"; return false; }
        for (int s = bas; s < son; ++s) { const int bit = g * 16 + s - ILK_SAAT; m[bit / 32] |= 1u << (bit % 32); }
    }
    return true;
}
} // namespace

CsvTuru CsvTuruBul(const std::string& icerik) {
    const std::string m = MetniAc(icerik);
    const Tablo t = Oku(m.substr(0u, m.find('\n')));
    if (t.sutun.count("ogrenci no") == 0u) return CsvTuru::GECERSIZ;
    if (t.sutun.count("aciliyet") != 0u) return CsvTuru::TALEP;
    return t.sutun.count("yetkinlik") != 0u ? CsvTuru::OGRENCI : CsvTuru::GECERSIZ;
}

TopluSonuc CsvYukle(KontrolBirimi& kontrol, const std::string& icerik, int binaSayisi) {
    TopluSonuc r;
    r.tur = CsvTuruBul(icerik);
    if (r.tur == CsvTuru::GECERSIZ) {
        r.mesaj = "Başlık satırı tanınmadı. Öğrenci dosyasında ogrenci_no ve yetkinlik, talep dosyasında ogrenci_no ve aciliyet sütunları olmalı.";
        return r;
    }
    const Tablo t = Oku(MetniAc(icerik));
    const std::vector<std::string> zorunlu = r.tur == CsvTuru::OGRENCI ? std::vector<std::string>{"bina", "donem", "bos saat"} : std::vector<std::string>{"kategori", "bina"};
    for (const std::string& z : zorunlu) if (t.sutun.count(z) == 0u) { r.mesaj = "Eksik sütun: " + z; r.tur = CsvTuru::GECERSIZ; return r; }

    DayanismaMotoru& motor = kontrol.Motor();
    for (const auto& [no, s] : t.satir) {
        const auto al = [&, &hucreler = s](const char* ad) {
            const auto i = t.sutun.find(ad);
            return i == t.sutun.end() || i->second >= hucreler.size() ? std::string() : hucreler[i->second];
        };
        std::string neden;
        std::uint32_t ogr = 0u, bina = 0u, donem = 1u;
        std::string binaMetni = Sade(al("bina"));
        if (binaMetni.size() > 1u && binaMetni[0] == 'b') binaMetni.erase(0u, 1u);           // "B3" de olur
        const std::string donemMetni = al("donem");
        if (!Sayi(al("ogrenci no"), ogr) || ogr == 0u) neden = "öğrenci numarası geçersiz";
        else if (!Sayi(binaMetni, bina) || bina >= static_cast<std::uint32_t>(binaSayisi)) neden = "bina 0-" + std::to_string(binaSayisi - 1) + " arasında olmalı";
        else if (!(r.tur == CsvTuru::TALEP && Sade(donemMetni).empty()) && (!Sayi(donemMetni, donem) || donem < 1u || donem > 12u)) neden = "dönem 1-12 arasında olmalı";
        PaketVerisi p{};
        p.aciliyet = 1u;
        p.bina = static_cast<std::uint8_t>(bina);
        p.donem = static_cast<std::uint8_t>(donem);
        if (donem >= 5u) p.bayrak = BAYRAK_UST_DONEM;
        if (neden.empty() && r.tur == CsvTuru::OGRENCI) {
            yz::DestekciKaydi k;
            std::uint32_t eskiPaket = 0u;
            const bool var = motor.destekciGetir(ogr, k, eskiPaket);     // sayaclar ve deneyim korunur
            k.ogrNo = ogr;
            k.yetkinlik = 0u;
            k.sinavGun = 0u;
            for (const std::string& y : Parcala(al("yetkinlik"))) {
                const int kat = Kategori(y);
                if (y == "hepsi") k.yetkinlik = 0x3Fu;
                else if (kat < 0) neden = "yetkinlik anlaşılamadı: \"" + y + "\"";
                else k.yetkinlik = static_cast<std::uint16_t>(k.yetkinlik | (1u << kat));
            }
            for (const std::string& g : Parcala(al("sinav gunu"))) {
                if (Gun(g) < 0) neden = "sınav günü anlaşılamadı: \"" + g + "\"";
                else k.sinavGun = static_cast<std::uint8_t>(k.sinavGun | (1u << Gun(g)));
            }
            const std::string lab = Sade(al("lab yetkisi"));
            if (lab == "evet" || lab == "1" || lab == "var" || lab == "x") p.bayrak = static_cast<std::uint8_t>(p.bayrak | BAYRAK_LAB_YETKI);
            else if (!lab.empty() && lab != "hayir" && lab != "0" && lab != "yok" && lab != "-") neden = "lab yetkisi evet veya hayır olmalı";
            if (neden.empty()) BosSaat(al("bos saat"), k.saat, neden);
            // Istege bagli gecmis sutunlari; programda gecmisi olan ogrencinin sayaclari korunur.
            if (neden.empty() && t.sutun.count("teklif") != 0u && k.oneri == 0u) {
                std::uint32_t o = 0u, ka = 0u, ta = 0u, toplam = 0u;
                const auto say = [&](const char* ad, std::uint32_t& n) { return Sade(al(ad)).empty() || Sayi(al(ad), n); };
                bool ok = say("teklif", o) && say("kabul", ka) && say("tamamlanan", ta) && ta <= ka && ka <= o && o <= 1000u;
                for (const std::string& y : Parcala(al("deneyim"))) {      // "not:3 | lab:1"
                    const std::size_t i = y.find(':');
                    std::uint32_t n = 0u;
                    const int kat = i == std::string::npos ? -1 : Kategori(Sade(y.substr(0u, i)));
                    ok = ok && kat >= 0 && Sayi(y.substr(i + 1u), n) && n <= 15u;
                    if (!ok) break;
                    k.deneyim[kat] = static_cast<std::uint8_t>(n);
                    toplam += n;
                }
                if (!ok || toplam > ta) neden = "geçmiş geçersiz (tamamlanan ≤ kabul ≤ teklif; deneyim örneği: not:3 | lab:1)";
                k.oneri = o; k.kabul = ka; k.tamam = ta;
            }
            if (neden.empty()) {
                const std::uint32_t paket = asm_cekirdek::Paketle_ASM(p);
                kontrol.ProfilEkleVeyaGuncelle(ogr, paket);
                if (!motor.destekciKaydet(k, paket)) neden = motor.hata();
                else ++(var ? r.guncellenen : r.eklenen);
            }
        } else if (neden.empty()) {
            std::uint32_t acil = 0u, bekleme = 0u;
            const int kat = Kategori(Sade(al("kategori")));
            const std::string bek = al("bekleme gunu");
            if (kat < 0) neden = "kategori anlaşılamadı: \"" + al("kategori") + "\"";
            else if (!Sayi(al("aciliyet"), acil) || acil < 1u || acil > 15u) neden = "aciliyet 1-15 arasında olmalı";
            else if (!Sade(bek).empty() && !Sayi(bek, bekleme)) neden = "bekleme günü geçersiz";
            else {
                p.kategori = static_cast<std::uint8_t>(kat);
                p.aciliyet = static_cast<std::uint8_t>(acil);
                if (motor.talepAc(ogr, p, 0u, static_cast<int>(bekleme)) == 0u) neden = motor.hata();
                else ++r.talep;
            }
        }
        if (!neden.empty()) {
            ++r.hatali;
            if (r.hatalar.size() < MAKS_HATA) r.hatalar.push_back("Satır " + std::to_string(no) + ": " + neden);
        }
    }
    kontrol.SiralariYenile();
    return r;
}

} // namespace kampus::uygulama
