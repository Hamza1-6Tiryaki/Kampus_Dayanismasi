#include "dosya_yukle.h"

#include <shobjidl.h>

#include <algorithm>
#include <cwctype>
#include <filesystem>
#include <fstream>
#include <iterator>

#include "ekran_kdas.h"
#include "ekran_oneri.h"
#include "../uygulama/toplu_yukleme.h"

namespace gui {
namespace {
using kampus::uygulama::CsvTuru;
constexpr int BINA_SAYISI = 9;                       // B0..B8 (Sekil 3.4)
constexpr std::uintmax_t MAKS_BOYUT = 64u * 1024u * 1024u;

std::string Dar(const std::wstring& w, UINT kod, BOOL* kayip) {
    const int n = WideCharToMultiByte(kod, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    std::string s(static_cast<std::size_t>(n), '\0');
    WideCharToMultiByte(kod, kayip != nullptr ? WC_NO_BEST_FIT_CHARS : 0, w.data(), static_cast<int>(w.size()), s.data(), n, nullptr, kayip);
    return s;
}
std::wstring Uzanti(const std::wstring& y) {
    std::wstring u = std::filesystem::path(y).extension().wstring();
    std::transform(u.begin(), u.end(), u.begin(), [](wchar_t c) { return static_cast<wchar_t>(std::towlower(c)); });
    return u;
}
bool Oku(const std::wstring& yol, std::string& icerik) {
    std::error_code ec;
    if (std::filesystem::file_size(yol, ec) > MAKS_BOYUT || ec) return false;
    std::ifstream f(std::filesystem::path(yol), std::ios::binary);
    if (!f) return false;
    icerik.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
    return !f.bad();
}
void EkraniYenile(GuiDurum& d) {
    const auto& m = d.sistem.Motor();
    const auto yok = [&m](std::uint32_t no) { kampus::yz::DestekciKaydi k; std::uint32_t p = 0u; return !m.destekciGetir(no, k, p); };
    for (auto* l : {&d.canliKuyruk, &d.canliNobetListesi}) l->erase(std::remove_if(l->begin(), l->end(), yok), l->end());
    if (yok(d.aktifNobetci)) d.aktifNobetci = d.canliNobetListesi.empty() ? 0u : d.canliNobetListesi.front();
    d.seciliTalepNo = 0u;
    d.seciliTalepVar = false;
    d.sonOneriVar = false;
    d.sonOneri = {};
    d.oneriDurumMesaji.clear();
    d.aramaSonucMetni.clear();
    d.talepSayfa = 0;
    CanliOzetYenile(d);
    FormProfilYukle(d);
    KdasBasaDon(d);
}
struct Dosya { std::wstring yol; std::string ad, icerik; bool bin = false; CsvTuru tur = CsvTuru::GECERSIZ; };
} // namespace

YuklemeSonucu DosyadanYukle(GuiDurum& d, const std::vector<std::wstring>& yollar, bool temizle) {
    YuklemeSonucu r;
    const auto hata = [&r](const std::string& m) { r.ozet = "Yükleme hatası: " + m; r.ayrinti = m; return r; };
    // Once butun dosyalar okunup taninir: biri uygun degilse hicbir veri degismez.
    std::vector<Dosya> l;
    int binSayisi = 0;
    for (const std::wstring& y : yollar) {
        Dosya f;
        f.yol = y;
        f.ad = Dar(std::filesystem::path(y).filename().wstring(), CP_UTF8, nullptr);
        const std::wstring u = Uzanti(y);
        f.bin = u == L".bin";
        if (u == L".xlsx" || u == L".xls") return hata(f.ad + " bir Excel çalışma kitabı. Excel'de Farklı Kaydet > \"CSV UTF-8\" seçip o dosyayı yükle.");
        if (!f.bin) {
            if (!Oku(y, f.icerik)) return hata(f.ad + " okunamadı (açılamıyor veya 64 MB'tan büyük).");
            f.tur = kampus::uygulama::CsvTuruBul(f.icerik);
            if (f.tur == CsvTuru::GECERSIZ) return hata(f.ad + " tanınmadı. İlk satırda sütun adları olmalı: öğrenci dosyasında ogrenci_no, bina, donem, yetkinlik, bos_saat; talep dosyasında ogrenci_no, kategori, aciliyet, bina.");
        }
        binSayisi += f.bin;
        l.push_back(f);
    }
    if (l.empty()) return hata("Dosya seçilmedi.");
    if (binSayisi > 1) return hata("Aynı anda yalnızca bir .bin dosyası yüklenebilir.");
    // Sira: .bin, ogrenciler, talepler (talep acmak icin ogrenci kayitli olmalidir)
    const auto oncelik = [](const Dosya& f) { return f.bin ? 0 : (f.tur == CsvTuru::OGRENCI ? 1 : 2); };
    std::stable_sort(l.begin(), l.end(), [&](const Dosya& a, const Dosya& b) { return oncelik(a) < oncelik(b); });

    auto& motor = d.sistem.Motor();
    kampus::kalicilik::Anlik2 onceki;
    motor.anlikAl(onceki);
    const std::uint32_t oncekiGun = motor.bugun();
    if (temizle && binSayisi == 0) {
        d.sistem.VeriyiTemizle();
        motor.gunAyarla(kampus::uygulama::KontrolBirimi::Bugun());     // demo takvimi (gun 10) yerine bugun
    }
    int ogrenci = 0, guncel = 0, talep = 0, hatali = 0;
    for (const Dosya& f : l) {
        if (f.bin) {
            BOOL kayip = FALSE;
            const std::string yol = Dar(f.yol, CP_ACP, &kayip);
            if (kayip) return hata(f.ad + ": klasör veya dosya adında desteklenmeyen karakter var. Dosyayı başka bir klasöre kopyala.");
            const auto s = d.sistem.Yukle(yol);
            if (!s.basarili()) {
                r.ozet = "Kayıt dosyası açılamadı. Mevcut verilerin korunuyor.";
                r.ayrinti = r.ozet + "\n\nDosya: " + f.ad + "\nNeden: " + s.mesaj + "\n\nSon beş yedek veri\\yedek klasöründedir; aynı düğmeyle seçip açabilirsin.";
                return r;
            }
            r.ayrinti += f.ad + ": " + std::to_string(motor.destekciSayisi()) + " öğrenci yüklendi.\n";
            r.basarili = true;
            continue;
        }
        const auto s = kampus::uygulama::CsvYukle(d.sistem, f.icerik, BINA_SAYISI);
        ogrenci += s.eklenen; guncel += s.guncellenen; talep += s.talep; hatali += s.hatali;
        r.ayrinti += f.ad + ": ";
        if (!s.mesaj.empty()) r.ayrinti += s.mesaj;
        else if (s.tur == CsvTuru::OGRENCI) r.ayrinti += std::to_string(s.eklenen) + " yeni öğrenci, " + std::to_string(s.guncellenen) + " güncellenen";
        else r.ayrinti += std::to_string(s.talep) + " talep açıldı";
        if (s.hatali > 0) r.ayrinti += ", " + std::to_string(s.hatali) + " satır atlandı";
        r.ayrinti += "\n";
        for (std::size_t i = 0u; i < s.hatalar.size() && i < 8u; ++i) r.ayrinti += "   " + s.hatalar[i] + "\n";
        if (s.hatali > 8) r.ayrinti += "   ...\n";
    }
    if (binSayisi == 0 && ogrenci + guncel + talep == 0) {
        std::string u;
        motor.gunAyarla(oncekiGun);
        if (temizle) d.sistem.AnlikUygula(onceki, u);
        r.ayrinti += "\nHiçbir kayıt eklenemedi; önceki veriler korundu.";
        r.ozet = "Yükleme hatası: hiçbir kayıt eklenemedi.";
    } else {
        r.basarili = true;
        r.ozet = binSayisi > 0 ? "Veriler yüklendi" : "Dosyadan yüklendi";
        if (ogrenci + guncel > 0) r.ozet += ", " + std::to_string(ogrenci + guncel) + " öğrenci";
        if (talep > 0) r.ozet += ", " + std::to_string(talep) + " talep";
        if (hatali > 0) r.ozet += ", " + std::to_string(hatali) + " satır atlandı";
        r.ozet += ".";
    }
    EkraniYenile(d);
    return r;
}

bool AcilisVerisiYukle(GuiDurum& d, const std::vector<std::wstring>& yerler) {
    namespace fs = std::filesystem;
    for (const std::wstring& yer : yerler) {
        fs::path k(yer);
        for (int i = 0; i < 4 && !k.empty(); ++i) {
            std::error_code e1, e2;
            const fs::path o = k / L"ornek_veri" / L"ogrenciler.csv", t = k / L"ornek_veri" / L"talepler.csv";
            if (fs::is_regular_file(o, e1) && fs::is_regular_file(t, e2)) {
                const YuklemeSonucu r = DosyadanYukle(d, {o.wstring(), t.wstring()}, false);
                if (!r.basarili) { GunlukEkle(d, "Açılış verisi yüklenemedi. " + r.ozet); return false; }
                d.sistem.Motor().geriAlTemizle();
                GunlukEkle(d, "Açılış verisi hazır: " + std::to_string(d.sistem.Motor().destekciSayisi()) + " öğrenci, " + std::to_string(d.canliTalepler.size()) + " açık talep." +
                              (r.ozet.find("atlandı") != std::string::npos ? " " + r.ozet : ""));
                return true;
            }
            const fs::path ust = k.parent_path();
            if (ust == k) break;
            k = ust;
        }
    }
    return false;
}
bool AcilisVerisiYukle(GuiDurum& d) {
    std::vector<std::wstring> l;
    wchar_t y[1024] = {};
    if (const DWORD n = GetModuleFileNameW(nullptr, y, 1024u); n > 0u && n < 1024u) l.push_back(std::filesystem::path(y).parent_path().wstring());
    std::error_code e;
    if (const auto c = std::filesystem::current_path(e); !e) l.push_back(c.wstring());
    return AcilisVerisiYukle(d, l);
}

namespace {
std::vector<std::wstring> DosyaSec(HWND pencere) {
    std::vector<std::wstring> yollar;
    IFileOpenDialog* p = nullptr;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&p)))) return yollar;
    const COMDLG_FILTERSPEC tur[] = {{L"Veri dosyaları (*.csv; *.bin)", L"*.csv;*.txt;*.bin"}, {L"Tüm dosyalar", L"*.*"}};
    p->SetFileTypes(2u, tur);
    p->SetTitle(L"Yüklenecek dosyaları seç (öğrenci ve talep dosyası birlikte seçilebilir)");
    FILEOPENDIALOGOPTIONS o = 0;
    p->GetOptions(&o);
    p->SetOptions(o | FOS_ALLOWMULTISELECT | FOS_FILEMUSTEXIST | FOS_FORCEFILESYSTEM | FOS_NOCHANGEDIR);
    IShellItemArray* s = nullptr;
    if (SUCCEEDED(p->Show(pencere)) && SUCCEEDED(p->GetResults(&s))) {
        DWORD n = 0;
        s->GetCount(&n);
        for (DWORD i = 0; i < n; ++i) {
            IShellItem* e = nullptr;
            PWSTR y = nullptr;
            if (FAILED(s->GetItemAt(i, &e))) continue;
            if (SUCCEEDED(e->GetDisplayName(SIGDN_FILESYSPATH, &y))) { yollar.push_back(y); CoTaskMemFree(y); }
            e->Release();
        }
        s->Release();
    }
    p->Release();
    return yollar;
}
} // namespace

void DosyadanYukleSor(HWND pencere, GuiDurum& d) {
    const std::vector<std::wstring> yollar = DosyaSec(pencere);
    if (yollar.empty()) return;
    bool temizle = false;
    const bool binVar = std::any_of(yollar.begin(), yollar.end(), [](const std::wstring& y) { return Uzanti(y) == L".bin"; });
    if (!binVar && d.sistem.Motor().destekciSayisi() > 0) {
        const int c = MessageBoxW(pencere,
            L"Şu anda programdaki öğrenci ve talepler silinsin mi?\n\nEvet: yalnızca dosyadaki veriler kalır.\nHayır: dosyadaki veriler mevcutlara eklenir.",
            L"Dosyadan veri yükle", MB_YESNOCANCEL | MB_ICONQUESTION);
        if (c == IDCANCEL) return;
        temizle = c == IDYES;
    }
    const HCURSOR eski = SetCursor(LoadCursorW(nullptr, MAKEINTRESOURCEW(32514)));   // IDC_WAIT
    const YuklemeSonucu r = DosyadanYukle(d, yollar, temizle);
    SetCursor(eski);
    OlayEkle(d, r.ozet);
    InvalidateRect(pencere, nullptr, FALSE);
    MessageBoxW(pencere, Utf8ToWide(r.ayrinti).c_str(), r.basarili ? L"Yükleme tamamlandı" : L"Yüklenemedi", MB_OK | (r.basarili ? MB_ICONINFORMATION : MB_ICONWARNING));
}

} // namespace gui
