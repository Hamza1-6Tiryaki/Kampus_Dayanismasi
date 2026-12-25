#include "gui_pencere.h"

#include <wincodec.h>

#include <filesystem>
#include <iomanip>
#include <sstream>
#include <string>

#include "../asm_cekirdek/mux_sayac_asm.h"
#include "../uygulama/demo_sunum.h"

namespace gui {

namespace {

constexpr float YAN_MENU_GENISLIK   = 236.0f;
constexpr float UST_CUBUK_YUKSEKLIK = 46.0f;
constexpr float ALT_CUBUK_YUKSEKLIK = 34.0f;
constexpr UINT_PTR OYNAT_TIMER_ID   = 101u;

// Sidebar Hit ID'leri
constexpr int HIT_NAV_0       = HIT_SIDEBAR_BASE + 0;
constexpr int HIT_NAV_7       = HIT_SIDEBAR_BASE + 7;
constexpr int HIT_TEMA        = HIT_SIDEBAR_BASE + 20;
constexpr int HIT_DEMO_YUKLE  = HIT_SIDEBAR_BASE + 21;
constexpr int HIT_BIN_KAYDET  = HIT_SIDEBAR_BASE + 22;
constexpr int HIT_BIN_YUKLE   = HIT_SIDEBAR_BASE + 23;
constexpr int HIT_GERI_AL     = HIT_SIDEBAR_BASE + 24;

// Ekran 7 (Test & Demo) Hit ID'leri
constexpr int HIT_SUNUM_CALISTIR = HIT_EKRAN1_BASE + 1;
constexpr int HIT_TEST_CALISTIR  = HIT_EKRAN6_BASE + 1;

struct PencereBaglami {
    GuiDurum durum;
    HitListesi hitler;
    ID2D1Factory* fabrika = nullptr;
    IDWriteFactory* dwFabrika = nullptr;
    ID2D1HwndRenderTarget* hwndRt = nullptr;
    D2dCizici cizici;
    bool fareIzleniyor = false;
    int genislik = 1360;
    int yukseklik = 840;

    ~PencereBaglami() {
        cizici.Temizle();
        if (hwndRt != nullptr) hwndRt->Release();
        if (dwFabrika != nullptr) dwFabrika->Release();
        if (fabrika != nullptr) fabrika->Release();
    }
};

void DwmBaslikTemasiUygula(HWND hwnd, bool koyuTema) {
    const BOOL deger = koyuTema ? TRUE : FALSE;
    DwmSetWindowAttribute(hwnd, 20u, &deger, sizeof(deger));
}

void YanMenuCiz(D2dCizici& c, float h, const GuiDurum& d,
                const TemaPaleti& tema, HitListesi& hitler) {
    c.Kutu(D2D1::RectF(0.0f, 0.0f, YAN_MENU_GENISLIK, h), 0.0f, tema.yuzey1, AlfaIle(tema.kenarlik, 0.0f), 0.0f);
    c.Cizgi(YAN_MENU_GENISLIK, 0.0f, YAN_MENU_GENISLIK, h, tema.kenarlik, 1.0f);

    // Logo / Uygulama kimligi
    const D2D1_RECT_F logo = D2D1::RectF(16.0f, 14.0f, YAN_MENU_GENISLIK - 16.0f, 76.0f);
    c.Kutu(logo, 10.0f, tema.yuzey2, tema.kenarlik, 1.0f);
    c.Kutu(D2D1::RectF(logo.left + 12.0f, logo.top + 12.0f, logo.left + 16.0f, logo.bottom - 12.0f),
           2.0f, d.sunumModu ? tema.mor : tema.mavi, AlfaIle(tema.mavi, 0.0f), 0.0f);
    c.Yazi(L"Kampüs Dayanışma",
           D2D1::RectF(logo.left + 26.0f, logo.top + 8.0f, logo.right - 10.0f, logo.top + 32.0f),
           c.altBaslik15, tema.yaziAna);
    c.Yazi(d.sunumModu ? L"Sunum / Donanım Modu" : L"Öğrenci Dayanışma Ağı",
           D2D1::RectF(logo.left + 26.0f, logo.top + 32.0f, logo.right - 10.0f, logo.bottom - 6.0f),
           c.mono11, d.sunumModu ? tema.mor : tema.yesil);

    // Ogrenci Modu: her zaman gorunen 4 sade sekme (0..3)
    const wchar_t* ogrenciAdlari[4] = {
        L"Aktif Talepler",
        L"Profil & Yeni Talep",
        L"Kampüs Rotası",
        L"Sıra, Nöbet & Geçmiş"
    };

    float y = 92.0f;
    c.Yazi(L"ÖĞRENCİ UYGULAMASI", D2D1::RectF(18.0f, y, YAN_MENU_GENISLIK - 14.0f, y + 18.0f),
           c.mono11, tema.yaziSoluk);
    y += 22.0f;

    for (int i = 0; i < 4; ++i) {
        const D2D1_RECT_F r = D2D1::RectF(14.0f, y, YAN_MENU_GENISLIK - 14.0f, y + 38.0f);
        const bool secili = (d.aktifEkran == i);
        const bool hover = hitler.HoverMi(HIT_NAV_0 + i);
        const D2D1_COLOR_F dolgu = secili ? AlfaIle(tema.mavi, 0.16f)
                                          : (hover ? tema.yuzey2 : AlfaIle(tema.yuzey1, 0.0f));
        const D2D1_COLOR_F kenar = secili ? AlfaIle(tema.mavi, 0.65f)
                                          : (hover ? tema.kenarlik : AlfaIle(tema.kenarlik, 0.0f));
        c.Kutu(r, 8.0f, dolgu, kenar, 1.0f);
        if (secili) {
            c.Kutu(D2D1::RectF(r.left + 4.0f, r.top + 9.0f, r.left + 7.0f, r.bottom - 9.0f),
                   1.5f, tema.mavi, AlfaIle(tema.mavi, 0.0f), 0.0f);
        }
        c.Yazi(ogrenciAdlari[i],
               D2D1::RectF(r.left + 16.0f, r.top, r.right - 10.0f, r.bottom),
               secili ? c.govde12Kalin : c.govde13,
               secili ? tema.mavi : tema.yaziAna);
        hitler.Ekle(r, HIT_NAV_0 + i);
        y += 42.0f;
    }

    // Sunum / Donanim Modu aciksa ek 4 sekme (4..7)
    if (d.sunumModu) {
        y += 6.0f;
        c.Cizgi(16.0f, y, YAN_MENU_GENISLIK - 16.0f, y, tema.kenarlik, 1.0f);
        y += 10.0f;
        c.Yazi(L"DONANIM & SUNUM (F9)", D2D1::RectF(18.0f, y, YAN_MENU_GENISLIK - 14.0f, y + 18.0f),
               c.mono11, tema.mor);
        y += 22.0f;

        const wchar_t* sunumAdlari[4] = {
            L"32-Bit & Karnaugh",
            L"L1 & Veri Yapıları",
            L"KDA-32 Boru Hattı",
            L"Test & Demo"
        };
        for (int i = 0; i < 4; ++i) {
            const int ekranNo = 4 + i;
            const D2D1_RECT_F r = D2D1::RectF(14.0f, y, YAN_MENU_GENISLIK - 14.0f, y + 36.0f);
            const bool secili = (d.aktifEkran == ekranNo);
            const bool hover = hitler.HoverMi(HIT_NAV_0 + ekranNo);
            const D2D1_COLOR_F dolgu = secili ? AlfaIle(tema.mor, 0.16f)
                                              : (hover ? tema.yuzey2 : AlfaIle(tema.yuzey1, 0.0f));
            const D2D1_COLOR_F kenar = secili ? AlfaIle(tema.mor, 0.65f)
                                              : (hover ? tema.kenarlik : AlfaIle(tema.kenarlik, 0.0f));
            c.Kutu(r, 8.0f, dolgu, kenar, 1.0f);
            if (secili) {
                c.Kutu(D2D1::RectF(r.left + 4.0f, r.top + 8.0f, r.left + 7.0f, r.bottom - 8.0f),
                       1.5f, tema.mor, AlfaIle(tema.mor, 0.0f), 0.0f);
            }
            c.Yazi(sunumAdlari[i],
                   D2D1::RectF(r.left + 16.0f, r.top, r.right - 10.0f, r.bottom),
                   secili ? c.govde12Kalin : c.govde13,
                   secili ? tema.mor : tema.yaziAna);
            hitler.Ekle(r, HIT_NAV_0 + ekranNo);
            y += 40.0f;
        }
    }

    // Alt hizli islemler (Tema, .bin Kaydet/Yukle, Geri Al + Sunum modunda Demo Yukle)
    const float altYukseklik = d.sunumModu ? 206.0f : 168.0f;
    const float altBas = (std::max)(y + 12.0f, h - altYukseklik);
    struct AltBtn { int id; const wchar_t* yazi; D2D1_COLOR_F renk; };
    const AltBtn butonlar[5] = {
        { HIT_TEMA,       d.koyuTema ? L"Aydınlık Tema (T)" : L"Koyu Tema (T)", tema.mor },
        { HIT_BIN_KAYDET, L"Verileri Kaydet (.bin)", tema.mavi },
        { HIT_BIN_YUKLE,  L"Verileri Yükle (.bin)",  tema.amber },
        { HIT_GERI_AL,    L"Son İşlemi Geri Al",     tema.kirmizi },
        { HIT_DEMO_YUKLE, L"Demo Verisini Sıfırla",  tema.yesil }
    };

    const int adet = d.sunumModu ? 5 : 4;
    float by = altBas;
    for (int i = 0; i < adet; ++i) {
        const auto& b = butonlar[i];
        const D2D1_RECT_F r = D2D1::RectF(14.0f, by, YAN_MENU_GENISLIK - 14.0f, by + 32.0f);
        c.TintButon(r, b.yazi, b.renk, false, hitler.HoverMi(b.id), hitler, b.id, false);
        by += 38.0f;
    }
}

void UstCubukCiz(D2dCizici& c, float w, const GuiDurum& d, const TemaPaleti& tema, HitListesi& hitler) {
    c.Kutu(D2D1::RectF(YAN_MENU_GENISLIK, 0.0f, w, UST_CUBUK_YUKSEKLIK), 0.0f,
           tema.yuzey1, AlfaIle(tema.kenarlik, 0.0f), 0.0f);
    c.Cizgi(YAN_MENU_GENISLIK, UST_CUBUK_YUKSEKLIK, w, UST_CUBUK_YUKSEKLIK, tema.kenarlik, 1.0f);

    const std::wstring modBilgi = d.sunumModu
        ? L"Aktif Kip: Sunum / Donanım İnceleme (F9 ile Öğrenci Moduna dön)"
        : L"Kampüs Dayanışma Ağı • Ücretsiz Kitap, Malzeme, Akran Ders ve Engelsiz Refakat";
    c.Yazi(modBilgi,
           D2D1::RectF(YAN_MENU_GENISLIK + 20.0f, 0.0f, w - 265.0f, UST_CUBUK_YUKSEKLIK),
           c.govde13, d.sunumModu ? tema.mor : tema.yaziIkincil);

    const D2D1_RECT_F modBtn = D2D1::RectF(w - 248.0f, 7.0f, w - 16.0f, UST_CUBUK_YUKSEKLIK - 7.0f);
    c.TintButon(modBtn,
                d.sunumModu ? L"Sunum Modu: AÇIK (F9)" : L"Sunum / Donanım Modu (F9)",
                tema.mor, d.sunumModu, hitler.HoverMi(HIT_SUNUM_MODU), hitler, HIT_SUNUM_MODU, false);
}

void AltDurumCubuguCiz(D2dCizici& c, float w, float h, const GuiDurum& d, const TemaPaleti& tema) {
    const float y = h - ALT_CUBUK_YUKSEKLIK;
    c.Kutu(D2D1::RectF(YAN_MENU_GENISLIK, y, w, h), 0.0f, tema.yuzey1, AlfaIle(tema.kenarlik, 0.0f), 0.0f);
    c.Cizgi(YAN_MENU_GENISLIK, y, w, y, tema.kenarlik, 1.0f);

    c.Yazi(Utf8ToWide(d.sonBildirim),
           D2D1::RectF(YAN_MENU_GENISLIK + 18.0f, y, w - 290.0f, h),
           c.govde13, tema.yaziIkincil);
    c.Yazi(d.sunumModu ? L"Direct2D • Win32 x86 • __asm + KDA-32"
                       : L"Çevrimdışı Bellek İçi • .bin Kalıcılık",
           D2D1::RectF(w - 285.0f, y, w - 16.0f, h),
           c.mono11, d.sunumModu ? tema.turkuaz : tema.yesil, DWRITE_TEXT_ALIGNMENT_TRAILING);
}

void TumSahneyiCiz(D2dCizici& c, float w, float h, GuiDurum& d, HitListesi& hitler) {
    const TemaPaleti tema = d.koyuTema ? KoyuTema() : AydinlikTema();
    c.tema = tema;
    hitler.Temizle();
    hitler.hoverId = d.hoverHitId;

    c.rt->BeginDraw();
    c.rt->Clear(tema.tuval);

    YanMenuCiz(c, h, d, tema, hitler);
    UstCubukCiz(c, w, d, tema, hitler);

    const D2D1_RECT_F icerik = D2D1::RectF(
        YAN_MENU_GENISLIK + 20.0f,
        UST_CUBUK_YUKSEKLIK + 14.0f,
        w - 20.0f,
        h - ALT_CUBUK_YUKSEKLIK - 14.0f);

    switch (d.aktifEkran) {
        case 0: EkranOgrenciAkisCiz(c, tema, d, icerik, hitler); break;
        case 1: EkranOgrenciFormCiz(c, tema, d, icerik, hitler); break;
        case 2: EkranGrafVeriCiz(c, tema, d, icerik, hitler); break;
        case 3: EkranOgrenciToplulukCiz(c, tema, d, icerik, hitler); break;
        case 4: EkranPaketBooleCiz(c, tema, d, icerik, hitler); break;
        case 5: {
            // ekran_graf_veri.cpp icinde L1 ekrani aktifEkran==3 ile tetikleniyor; gecici esle
            const int gercek = d.aktifEkran;
            d.aktifEkran = 3;
            EkranGrafVeriCiz(c, tema, d, icerik, hitler);
            d.aktifEkran = gercek;
            break;
        }
        case 6: EkranKda32Ciz(c, tema, d, icerik, hitler); break;
        case 7: EkranTestBenchmarkCiz(c, tema, d, icerik, hitler); break;
        default: EkranOgrenciAkisCiz(c, tema, d, icerik, hitler); break;
    }

    AltDurumCubuguCiz(c, w, h, d, tema);
    c.rt->EndDraw();
}

void SunumModuDegistir(GuiDurum& d) {
    d.sunumModu = !d.sunumModu;
    d.odakliGirdiId = -1;
    if (!d.sunumModu && d.aktifEkran > 3) {
        d.aktifEkran = 0;
    }
    GunlukEkle(d, d.sunumModu ? "Sunum / Donanım Modu açıldı (ek 4 teknik sekme aktif)."
                              : "Öğrenci Moduna dönüldü (4 sade öğrenci sekmesi).");
}

bool YanMenuTikla(HWND hwnd, int hitId, GuiDurum& d) {
    if (hitId == HIT_SUNUM_MODU) {
        SunumModuDegistir(d);
        return true;
    }
    if (hitId >= HIT_NAV_0 && hitId <= HIT_NAV_7) {
        const int hedef = hitId - HIT_NAV_0;
        if (hedef <= 3 || d.sunumModu) {
            d.aktifEkran = hedef;
            d.odakliGirdiId = -1;
            if (d.aktifEkran == 7 && d.testSonuclari.empty()) {
                TestVeBenchmarkCalistir(d);
            }
            return true;
        }
    }
    if (hitId == HIT_TEMA) {
        d.koyuTema = !d.koyuTema;
        if (hwnd != nullptr) {
            DwmBaslikTemasiUygula(hwnd, d.koyuTema);
        }
        GunlukEkle(d, d.koyuTema ? "Koyu tema aktif." : "Aydınlık tema aktif.");
        return true;
    }
    if (hitId == HIT_DEMO_YUKLE) {
        DemoBaslat(d);
        return true;
    }
    if (hitId == HIT_BIN_KAYDET) {
        const auto s = d.sistem.Kaydet();
        GunlukEkle(d, s.basarili() ? "Veriler .bin dosyasına kaydedildi." : ("Kaydetme hatası: " + s.mesaj));
        return true;
    }
    if (hitId == HIT_BIN_YUKLE) {
        const auto s = d.sistem.Yukle();
        CanliOzetYenile(d);
        GunlukEkle(d, s.basarili() ? "Veriler .bin dosyasından yüklendi." : ("Yükleme hatası: " + s.mesaj));
        return true;
    }
    if (hitId == HIT_GERI_AL) {
        const std::uint32_t k = kampus::asm_cekirdek::KomutPaketle_ASM(
            static_cast<std::uint8_t>(kampus::UygulamaOpcode::GERI_AL), 0u, 0u, 0u);
        std::ostringstream oss;
        const bool ok = d.sistem.KomutCalistir(k, 0u, 0u, false, oss);
        CanliOzetYenile(d);
        GunlukEkle(d, ok ? "Son işlem geri alındı (Undo)." : "Geri alınacak işlem yok.");
        return true;
    }
    return false;
}

bool WicBitmapPngKaydet(IWICImagingFactory* wic, IWICBitmap* bitmap, const std::wstring& dosyaYolu) {
    IWICStream* stream = nullptr;
    IWICBitmapEncoder* encoder = nullptr;
    IWICBitmapFrameEncode* frame = nullptr;
    bool ok = false;

    if (SUCCEEDED(wic->CreateStream(&stream)) &&
        SUCCEEDED(stream->InitializeFromFilename(dosyaYolu.c_str(), GENERIC_WRITE)) &&
        SUCCEEDED(wic->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder)) &&
        SUCCEEDED(encoder->Initialize(stream, WICBitmapEncoderNoCache)) &&
        SUCCEEDED(encoder->CreateNewFrame(&frame, nullptr)) &&
        SUCCEEDED(frame->Initialize(nullptr))) {
        UINT w = 0u, h = 0u;
        bitmap->GetSize(&w, &h);
        WICPixelFormatGUID format = GUID_WICPixelFormat32bppPBGRA;
        if (SUCCEEDED(frame->SetSize(w, h)) &&
            SUCCEEDED(frame->SetPixelFormat(&format)) &&
            SUCCEEDED(frame->WriteSource(bitmap, nullptr)) &&
            SUCCEEDED(frame->Commit()) &&
            SUCCEEDED(encoder->Commit())) {
            ok = true;
        }
    }

    if (frame != nullptr) frame->Release();
    if (encoder != nullptr) encoder->Release();
    if (stream != nullptr) stream->Release();
    return ok;
}

bool HwndRenderTargetHazirla(HWND hwnd, PencereBaglami& b) {
    if (b.hwndRt != nullptr) {
        return true;
    }
    RECT rc{};
    GetClientRect(hwnd, &rc);
    const D2D1_SIZE_U boyut = D2D1::SizeU(
        static_cast<UINT32>((std::max)(1L, rc.right - rc.left)),
        static_cast<UINT32>((std::max)(1L, rc.bottom - rc.top)));
    const HRESULT hr = b.fabrika->CreateHwndRenderTarget(
        D2D1::RenderTargetProperties(),
        D2D1::HwndRenderTargetProperties(hwnd, boyut),
        &b.hwndRt);
    if (FAILED(hr)) {
        return false;
    }
    return b.cizici.Baslat(b.fabrika, b.hwndRt, b.dwFabrika);
}

LRESULT CALLBACK PencereYordami(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    auto* b = reinterpret_cast<PencereBaglami*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));

    switch (msg) {
        case WM_NCCREATE: {
            const auto* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
            return TRUE;
        }
        case WM_GETMINMAXINFO: {
            auto* mmi = reinterpret_cast<MINMAXINFO*>(lp);
            mmi->ptMinTrackSize.x = 1200;
            mmi->ptMinTrackSize.y = 760;
            return 0;
        }
        case WM_SIZE: {
            if (b != nullptr) {
                b->genislik = LOWORD(lp);
                b->yukseklik = HIWORD(lp);
                if (b->hwndRt != nullptr && b->genislik > 0 && b->yukseklik > 0) {
                    b->hwndRt->Resize(D2D1::SizeU(static_cast<UINT32>(b->genislik),
                                                  static_cast<UINT32>(b->yukseklik)));
                }
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps{};
            BeginPaint(hwnd, &ps);
            if (b != nullptr && HwndRenderTargetHazirla(hwnd, *b)) {
                const D2D1_SIZE_F dip = b->hwndRt->GetSize();
                TumSahneyiCiz(b->cizici, dip.width, dip.height, b->durum, b->hitler);
            }
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_MOUSEMOVE: {
            if (b != nullptr) {
                if (!b->fareIzleniyor) {
                    TRACKMOUSEEVENT tme{};
                    tme.cbSize = sizeof(tme);
                    tme.dwFlags = TME_LEAVE;
                    tme.hwndTrack = hwnd;
                    TrackMouseEvent(&tme);
                    b->fareIzleniyor = true;
                }
                float dpiX = 96.0f, dpiY = 96.0f;
                if (b->hwndRt != nullptr) b->hwndRt->GetDpi(&dpiX, &dpiY);
                const float x = static_cast<float>(static_cast<short>(LOWORD(lp))) * (96.0f / dpiX);
                const float y = static_cast<float>(static_cast<short>(HIWORD(lp))) * (96.0f / dpiY);
                const int yeniHover = b->hitler.HitTest(x, y);
                if (yeniHover != b->durum.hoverHitId) {
                    b->durum.hoverHitId = yeniHover;
                    InvalidateRect(hwnd, nullptr, FALSE);
                }
            }
            return 0;
        }
        case WM_MOUSELEAVE: {
            if (b != nullptr) {
                b->fareIzleniyor = false;
                if (b->durum.hoverHitId != -1) {
                    b->durum.hoverHitId = -1;
                    InvalidateRect(hwnd, nullptr, FALSE);
                }
            }
            return 0;
        }
        case WM_SETCURSOR: {
            if (b != nullptr && LOWORD(lp) == HTCLIENT && b->durum.hoverHitId >= 0) {
                SetCursor(LoadCursorW(nullptr, MAKEINTRESOURCEW(32649))); // IDC_HAND
                return TRUE;
            }
            return DefWindowProcW(hwnd, msg, wp, lp);
        }
        case WM_LBUTTONDOWN:
        case WM_RBUTTONDOWN: {
            if (b != nullptr) {
                const bool sagTik = (msg == WM_RBUTTONDOWN);
                float dpiX = 96.0f, dpiY = 96.0f;
                if (b->hwndRt != nullptr) b->hwndRt->GetDpi(&dpiX, &dpiY);
                const float x = static_cast<float>(static_cast<short>(LOWORD(lp))) * (96.0f / dpiX);
                const float y = static_cast<float>(static_cast<short>(HIWORD(lp))) * (96.0f / dpiY);
                const int hitId = b->hitler.HitTest(x, y);
                if (hitId >= 0) {
                    bool degisti = (!sagTik) && YanMenuTikla(hwnd, hitId, b->durum);
                    if (!degisti) {
                        switch (b->durum.aktifEkran) {
                            case 0: degisti = EkranOgrenciAkisTikla(b->durum, hitId, sagTik); break;
                            case 1: degisti = EkranOgrenciFormTikla(b->durum, hitId, sagTik); break;
                            case 2: degisti = EkranGrafVeriTikla(b->durum, hitId, sagTik); break;
                            case 3: degisti = EkranOgrenciToplulukTikla(b->durum, hitId, sagTik); break;
                            case 4: degisti = EkranPaketBooleTikla(b->durum, hitId, sagTik); break;
                            case 5: {
                                const int gercek = b->durum.aktifEkran;
                                b->durum.aktifEkran = 3;
                                degisti = EkranGrafVeriTikla(b->durum, hitId, sagTik);
                                b->durum.aktifEkran = gercek;
                                break;
                            }
                            case 6: degisti = EkranKda32Tikla(b->durum, hitId, sagTik); break;
                            case 7: degisti = EkranTestBenchmarkTikla(b->durum, hitId, sagTik); break;
                            default: break;
                        }
                    }
                    if (degisti) {
                        if (b->durum.otomatikOynat) {
                            SetTimer(hwnd, OYNAT_TIMER_ID, 450u, nullptr);
                        } else {
                            KillTimer(hwnd, OYNAT_TIMER_ID);
                        }
                        InvalidateRect(hwnd, nullptr, FALSE);
                    }
                } else if (b->durum.odakliGirdiId != -1) {
                    b->durum.odakliGirdiId = -1;
                    InvalidateRect(hwnd, nullptr, FALSE);
                }
            }
            return 0;
        }
        case WM_CHAR: {
            if (b != nullptr) {
                if (KlavyeKarakterIsle(b->durum, static_cast<wchar_t>(wp))) {
                    InvalidateRect(hwnd, nullptr, FALSE);
                }
            }
            return 0;
        }
        case WM_KEYDOWN: {
            if (b != nullptr) {
                bool degisti = false;
                if (wp == VK_F9) {
                    SunumModuDegistir(b->durum);
                    degisti = true;
                } else if (wp == VK_F5) {
                    Kda32YenidenHesapla(b->durum);
                    CanliOzetYenile(b->durum);
                    degisti = true;
                } else if (b->durum.odakliGirdiId == -1) {
                    // Metin kutusuna odakli degilken kisayollar aktif
                    if (wp >= '1' && wp <= '8') {
                        const int hedef = static_cast<int>(wp - '1');
                        if (hedef <= 3 || b->durum.sunumModu) {
                            b->durum.aktifEkran = hedef;
                            if (b->durum.aktifEkran == 7 && b->durum.testSonuclari.empty()) {
                                TestVeBenchmarkCalistir(b->durum);
                            }
                            degisti = true;
                        }
                    } else if (wp == 'T' || wp == 't') {
                        degisti = YanMenuTikla(hwnd, HIT_TEMA, b->durum);
                    } else if (wp == VK_SPACE && b->durum.aktifEkran == 6) {
                        b->durum.otomatikOynat = !b->durum.otomatikOynat;
                        if (b->durum.otomatikOynat) {
                            if (b->durum.gosterilenCevrim < 0) b->durum.gosterilenCevrim = 0;
                            SetTimer(hwnd, OYNAT_TIMER_ID, 450u, nullptr);
                        } else {
                            KillTimer(hwnd, OYNAT_TIMER_ID);
                        }
                        degisti = true;
                    }
                }
                if (degisti) {
                    InvalidateRect(hwnd, nullptr, FALSE);
                }
            }
            return 0;
        }
        case WM_TIMER: {
            if (b != nullptr && wp == OYNAT_TIMER_ID && b->durum.otomatikOynat) {
                const int maks = static_cast<int>(b->durum.kdaSonuc.zamanUzay.size());
                if (maks > 0) {
                    if (b->durum.gosterilenCevrim < 0) {
                        b->durum.gosterilenCevrim = 0;
                    } else if (b->durum.gosterilenCevrim + 1 < maks) {
                        ++b->durum.gosterilenCevrim;
                    } else {
                        b->durum.otomatikOynat = false;
                        KillTimer(hwnd, OYNAT_TIMER_ID);
                    }
                    InvalidateRect(hwnd, nullptr, FALSE);
                }
            }
            return 0;
        }
        case WM_DESTROY:
            KillTimer(hwnd, OYNAT_TIMER_ID);
            PostQuitMessage(0);
            return 0;
        default:
            return DefWindowProcW(hwnd, msg, wp, lp);
    }
}

} // namespace

void EkranGenelBakisCiz(D2dCizici& c, const TemaPaleti& tema, const GuiDurum& d,
                        D2D1_RECT_F alan, HitListesi& hitler) {
    EkranTestBenchmarkCiz(c, tema, d, alan, hitler);
}

bool EkranGenelBakisTikla(GuiDurum& d, int hitId, bool sagTik) {
    return EkranTestBenchmarkTikla(d, hitId, sagTik);
}

void EkranTestBenchmarkCiz(D2dCizici& c, const TemaPaleti& tema, const GuiDurum& d,
                           D2D1_RECT_F alan, HitListesi& hitler) {
    c.Yazi(L"T-01..T-16 Kabul Matrisi, Benchmark ve 5 Adımlı Demo",
           D2D1::RectF(alan.left, alan.top, alan.right - 450.0f, alan.top + 32.0f),
           c.baslik20, tema.yaziAna);

    const D2D1_RECT_F sunumBtn = D2D1::RectF(alan.right - 442.0f, alan.top + 2.0f, alan.right - 234.0f, alan.top + 38.0f);
    c.TintButon(sunumBtn, L"5 Adımlı Sunumu Çalıştır", tema.mavi, false,
                hitler.HoverMi(HIT_SUNUM_CALISTIR), hitler, HIT_SUNUM_CALISTIR);

    const D2D1_RECT_F btn = D2D1::RectF(alan.right - 224.0f, alan.top + 2.0f, alan.right, alan.top + 38.0f);
    c.TintButon(btn, L"Testleri & Benchmarkı Çalıştır", tema.yesil, true,
                hitler.HoverMi(HIT_TEST_CALISTIR), hitler, HIT_TEST_CALISTIR);

    const float gridY = alan.top + 52.0f;
    const float gridH = (alan.bottom - gridY) * 0.54f;
    const float sutW = (alan.right - alan.left - 36.0f) / 4.0f;
    const float satH = gridH / 4.0f;

    int gecen = 0;
    for (std::size_t i = 0u; i < d.testSonuclari.size() && i < 16u; ++i) {
        const auto& t = d.testSonuclari[i];
        if (t.gecti) ++gecen;
        const int sut = static_cast<int>(i % 4u);
        const int sat = static_cast<int>(i / 4u);
        const float x = alan.left + static_cast<float>(sut) * (sutW + 12.0f);
        const float y = gridY + static_cast<float>(sat) * satH;
        const D2D1_RECT_F r = D2D1::RectF(x, y, x + sutW, y + satH - 10.0f);

        const D2D1_COLOR_F durumRenk = t.gecti ? tema.yesil : tema.kirmizi;
        c.Kutu(r, 9.0f, tema.yuzey1, tema.kenarlik, 1.0f);

        const D2D1_RECT_F rozet = D2D1::RectF(r.left + 10.0f, r.top + 10.0f, r.left + 62.0f, r.top + 32.0f);
        c.Kutu(rozet, 5.0f, AlfaIle(durumRenk, 0.16f), AlfaIle(durumRenk, 0.65f), 1.0f);
        c.Yazi(t.gecti ? L"PASS" : L"FAIL", rozet, c.mono11, durumRenk, DWRITE_TEXT_ALIGNMENT_CENTER);

        c.Yazi(Utf8ToWide(t.kod), D2D1::RectF(r.left + 70.0f, r.top + 10.0f, r.right - 10.0f, r.top + 32.0f),
               c.mono12, tema.yaziAna);
        c.Yazi(Utf8ToWide(t.ad), D2D1::RectF(r.left + 10.0f, r.top + 34.0f, r.right - 10.0f, r.bottom - 6.0f),
               c.govde13, tema.yaziIkincil);
    }

    const float benchY = gridY + gridH + 14.0f;
    const D2D1_RECT_F benchKutu = D2D1::RectF(alan.left, benchY, alan.right, alan.bottom);
    c.Kutu(benchKutu, 12.0f, tema.yuzey1, tema.kenarlik, 1.0f);

    std::wostringstream baslik;
    baslik << L"100.000 Tekrarlı C++ vs x86 __asm Performans (mikrosaniye)  •  Kabul: "
           << gecen << L"/" << d.testSonuclari.size() << L" PASS";
    c.Yazi(baslik.str(), D2D1::RectF(alan.left + 18.0f, benchY + 12.0f, alan.right - 18.0f, benchY + 36.0f),
           c.altBaslik15, tema.yaziAna);

    if (!d.benchmark.olculdu) {
        c.Yazi(L"Ölçüm için sağ üstteki butona tıklayın.",
               D2D1::RectF(alan.left + 18.0f, benchY + 52.0f, alan.right - 18.0f, benchY + 76.0f),
               c.govde13, tema.yaziIkincil);
        return;
    }

    struct BarVeri { const wchar_t* ad; double cppUs; double asmUs; };
    const BarVeri barlar[3] = {
        { L"Paketle", d.benchmark.paketCppUs, d.benchmark.paketAsmUs },
        { L"Boole",   d.benchmark.booleCppUs, d.benchmark.booleAsmUs },
        { L"Öncelik", d.benchmark.oncCppUs,   d.benchmark.oncAsmUs }
    };
    double maksUs = 1.0;
    for (const auto& b : barlar) {
        maksUs = (std::max)(maksUs, (std::max)(b.cppUs, b.asmUs));
    }

    const float barBasX = alan.left + 116.0f;
    const float maksBarW = (std::max)(160.0f, (alan.right - alan.left) - 410.0f);
    const float blokH = (alan.bottom - benchY - 52.0f) / 3.0f;

    for (int i = 0; i < 3; ++i) {
        const float y = benchY + 44.0f + static_cast<float>(i) * blokH;
        c.Yazi(barlar[i].ad, D2D1::RectF(alan.left + 18.0f, y, barBasX - 8.0f, y + blokH - 6.0f),
               c.govde12Kalin, tema.yaziAna);

        const float wCpp = static_cast<float>((barlar[i].cppUs / maksUs) * maksBarW);
        const float wAsm = static_cast<float>((barlar[i].asmUs / maksUs) * maksBarW);
        const float barH = (std::max)(14.0f, (std::min)(20.0f, blokH * 0.36f));
        const float y1 = y + 4.0f;
        const float y2 = y1 + barH + 6.0f;

        c.Kutu(D2D1::RectF(barBasX, y1, barBasX + (std::max)(8.0f, wCpp), y1 + barH),
               4.0f, AlfaIle(tema.mavi, 0.78f), tema.mavi, 1.0f);
        c.Kutu(D2D1::RectF(barBasX, y2, barBasX + (std::max)(8.0f, wAsm), y2 + barH),
               4.0f, AlfaIle(tema.yesil, 0.78f), tema.yesil, 1.0f);

        std::ostringstream s1, s2, oran;
        s1 << "C++   " << std::fixed << std::setprecision(1) << barlar[i].cppUs << " us";
        s2 << "__asm " << std::fixed << std::setprecision(1) << barlar[i].asmUs << " us";
        const double r = (barlar[i].asmUs > 0.0) ? (barlar[i].cppUs / barlar[i].asmUs) : 0.0;
        oran << std::fixed << std::setprecision(2) << r << "x";

        c.Yazi(Utf8ToWide(s1.str()),
               D2D1::RectF(barBasX + wCpp + 10.0f, y1 - 2.0f, alan.right - 110.0f, y1 + barH + 2.0f),
               c.mono11, tema.yaziIkincil);
        c.Yazi(Utf8ToWide(s2.str()),
               D2D1::RectF(barBasX + wAsm + 10.0f, y2 - 2.0f, alan.right - 110.0f, y2 + barH + 2.0f),
               c.mono11, tema.yaziIkincil);

        const D2D1_RECT_F oranKutu = D2D1::RectF(alan.right - 96.0f, y1 + 4.0f, alan.right - 18.0f, y2 + barH - 4.0f);
        c.Kutu(oranKutu, 6.0f, AlfaIle(tema.amber, 0.14f), AlfaIle(tema.amber, 0.55f), 1.0f);
        c.Yazi(Utf8ToWide(oran.str()), oranKutu, c.mono12, tema.amber, DWRITE_TEXT_ALIGNMENT_CENTER);
    }
}

bool EkranTestBenchmarkTikla(GuiDurum& d, int hitId, bool /*sagTik*/) {
    if (hitId == HIT_TEST_CALISTIR) {
        TestVeBenchmarkCalistir(d);
        return true;
    }
    if (hitId == HIT_SUNUM_CALISTIR) {
        std::ostringstream oss;
        kampus::uygulama::BesAdimliCanliSunum(d.sistem, oss);
        CanliOzetYenile(d);
        Kda32YenidenHesapla(d);
        GunlukEkle(d, "5 adımlı canlı sunum tamamlandı: 0x3C2D0605, 118/+30, BST 100->AVL 7, CPI 16->10.");
        return true;
    }
    return false;
}

int OffscreenRenderTest(const std::wstring& ciktiKlasoru) {
    ID2D1Factory* fabrika = nullptr;
    IDWriteFactory* dwFabrika = nullptr;
    IWICImagingFactory* wic = nullptr;
    IWICBitmap* bitmap = nullptr;
    ID2D1RenderTarget* wicRt = nullptr;
    D2dCizici cizici;
    int sonucKodu = 0;

    if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &fabrika)) ||
        FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
                                   reinterpret_cast<IUnknown**>(&dwFabrika))) ||
        FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                IID_PPV_ARGS(&wic))) ||
        FAILED(wic->CreateBitmap(1360u, 840u, GUID_WICPixelFormat32bppPBGRA,
                                 WICBitmapCacheOnLoad, &bitmap)) ||
        FAILED(fabrika->CreateWicBitmapRenderTarget(bitmap, D2D1::RenderTargetProperties(), &wicRt)) ||
        !cizici.Baslat(fabrika, wicRt, dwFabrika)) {
        sonucKodu = 1;
    } else {
        if (!ciktiKlasoru.empty()) {
            std::error_code ec;
            std::filesystem::create_directories(std::filesystem::path(ciktiKlasoru), ec);
        }

        GuiDurum durum;
        TestVeBenchmarkCalistir(durum);
        HitListesi hitler;

        const wchar_t* temaAdlari[2] = {L"koyu", L"aydinlik"};
        for (int t = 0; t < 2; ++t) {
            durum.koyuTema = (t == 0);
            for (int e = 0; e < 8; ++e) {
                durum.sunumModu = (e >= 4);
                durum.aktifEkran = e;
                TumSahneyiCiz(cizici, 1360.0f, 840.0f, durum, hitler);

                // Her ekranda sol menu nav + ust Sunum Modu anahtari hit-test korumasi
                const bool nav0Var = (hitler.HitTest(100.0f, 130.0f) == HIT_NAV_0);
                const bool sunumBtnVar = (hitler.HitTest(1260.0f, 22.0f) == HIT_SUNUM_MODU);
                if (!nav0Var || !sunumBtnVar) {
                    sonucKodu = 30 + e;
                }
                if (!ciktiKlasoru.empty()) {
                    const std::wstring onEk = (e < 4) ? L"\\ogrenci" : L"\\sunum";
                    const std::wstring yol = ciktiKlasoru + onEk +
                        std::to_wstring(e + 1) + L"_" + temaAdlari[t] + L".png";
                    if (!WicBitmapPngKaydet(wic, bitmap, yol)) {
                        sonucKodu = 50 + e;
                    }
                }
            }
        }
    }

    cizici.Temizle();
    if (wicRt != nullptr) wicRt->Release();
    if (bitmap != nullptr) bitmap->Release();
    if (wic != nullptr) wic->Release();
    if (dwFabrika != nullptr) dwFabrika->Release();
    if (fabrika != nullptr) fabrika->Release();
    return sonucKodu;
}

int PencereCalistir(HINSTANCE hInstance, int nCmdShow) {
    PencereBaglami baglam;
    if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &baglam.fabrika)) ||
        FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
                                   reinterpret_cast<IUnknown**>(&baglam.dwFabrika)))) {
        return 1;
    }

    const wchar_t* sinifAdi = L"KampusDayanismaD2DPencere";
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = PencereYordami;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    wc.lpszClassName = sinifAdi;

    if (RegisterClassExW(&wc) == 0) {
        return 2;
    }

    HWND hwnd = CreateWindowExW(
        0,
        sinifAdi,
        L"Kampüs Dayanışma Ağı",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        baglam.genislik, baglam.yukseklik,
        nullptr, nullptr, hInstance, &baglam);
    if (hwnd == nullptr) {
        return 3;
    }

    DwmBaslikTemasiUygula(hwnd, baglam.durum.koyuTema);
    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}

} // namespace gui
