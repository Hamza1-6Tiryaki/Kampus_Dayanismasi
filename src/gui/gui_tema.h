#ifndef KAMPUS_GUI_TEMA_H
#define KAMPUS_GUI_TEMA_H

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

#include <windows.h>
#ifdef DrawText
#undef DrawText
#endif
#include <d2d1.h>
#include <dwrite.h>
#include <dwmapi.h>

namespace gui {

// Ekranlar arasi cakismayan tiklama ID araliklari
constexpr int HIT_SIDEBAR_BASE      = 100;
constexpr int HIT_SUNUM_MODU        = 190;
constexpr int HIT_EKRAN1_BASE       = 1000;
constexpr int HIT_EKRAN2_BASE       = 2000;
constexpr int HIT_EKRAN3_BASE       = 3000;
constexpr int HIT_EKRAN4_BASE       = 4000;
constexpr int HIT_EKRAN5_BASE       = 5000;
constexpr int HIT_EKRAN6_BASE       = 6000;
constexpr int HIT_OGR_AKIS_BASE     = 7000;
constexpr int HIT_OGR_FORM_BASE     = 8000;
constexpr int HIT_OGR_TOPLULUK_BASE = 9000;
constexpr int HIT_ONERI_BASE        = 10000;
constexpr int HIT_KDAS_BASE         = 11000;
constexpr int HIT_MODEL_BASE        = 12000;
constexpr int HIT_YARDIM_BASE       = 13000;
constexpr int HIT_HESAP_BASE        = 14000;
constexpr int HIT_HESAP_GIRIS       = HIT_HESAP_BASE + 1;

inline D2D1_COLOR_F Renk(std::uint32_t rgb, float alfa = 1.0f) {
    return D2D1::ColorF(
        static_cast<float>((rgb >> 16) & 0xFFu) / 255.0f,
        static_cast<float>((rgb >> 8)  & 0xFFu) / 255.0f,
        static_cast<float>(rgb & 0xFFu) / 255.0f,
        alfa);
}

inline D2D1_COLOR_F AlfaIle(D2D1_COLOR_F c, float alfa) {
    c.a = alfa;
    return c;
}

struct TemaPaleti {
    bool koyuMu = true;
    D2D1_COLOR_F tuval{};
    D2D1_COLOR_F yuzey1{};
    D2D1_COLOR_F yuzey2{};
    D2D1_COLOR_F yukseltilmis{};
    D2D1_COLOR_F kenarlik{};
    D2D1_COLOR_F kenarlikVurgu{};
    D2D1_COLOR_F yaziAna{};
    D2D1_COLOR_F yaziIkincil{};
    D2D1_COLOR_F yaziSoluk{};
    D2D1_COLOR_F mavi{};
    D2D1_COLOR_F turkuaz{};
    D2D1_COLOR_F amber{};
    D2D1_COLOR_F yesil{};
    D2D1_COLOR_F kirmizi{};
    D2D1_COLOR_F mor{};
};

inline TemaPaleti KoyuTema() {
    TemaPaleti t{};
    t.koyuMu        = true;
    t.tuval         = Renk(0x0E1117u);
    t.yuzey1        = Renk(0x151A22u);
    t.yuzey2        = Renk(0x1C2430u);
    t.yukseltilmis  = Renk(0x242E3Cu);
    t.kenarlik      = Renk(0x2A3442u);
    t.kenarlikVurgu = Renk(0x3B4A60u);
    t.yaziAna       = Renk(0xE6EDF5u);
    t.yaziIkincil   = Renk(0x93A1B2u);
    t.yaziSoluk     = Renk(0x637083u);
    t.mavi          = Renk(0x58A6FFu);
    t.turkuaz       = Renk(0x42D3C5u);
    t.amber         = Renk(0xF2B84Bu);
    t.yesil         = Renk(0x49C984u);
    t.kirmizi       = Renk(0xF06B73u);
    t.mor           = Renk(0xA371F7u);
    return t;
}

inline TemaPaleti AydinlikTema() {
    TemaPaleti t{};
    t.koyuMu        = false;
    t.tuval         = Renk(0xF4F6F8u);
    t.yuzey1        = Renk(0xFFFFFFu);
    t.yuzey2        = Renk(0xEDF1F5u);
    t.yukseltilmis  = Renk(0xFFFFFFu);
    t.kenarlik      = Renk(0xD8DEE7u);
    t.kenarlikVurgu = Renk(0xB6C2D2u);
    t.yaziAna       = Renk(0x182230u);
    t.yaziIkincil   = Renk(0x566477u);
    t.yaziSoluk     = Renk(0x7D8B9Du);
    t.mavi          = Renk(0x1A6ED8u);
    t.turkuaz       = Renk(0x0E8A7Eu);
    t.amber         = Renk(0xB4690Eu);
    t.yesil         = Renk(0x1A7F37u);
    t.kirmizi       = Renk(0xCF222Eu);
    t.mor           = Renk(0x7C3AEDu);
    return t;
}

struct HitAlani {
    D2D1_RECT_F alan{};
    int id = -1;
};

class HitListesi {
public:
    int hoverId = -1;

    void Temizle() {
        alanlar_.clear();
    }

    void Ekle(D2D1_RECT_F alan, int id) {
        alanlar_.push_back(HitAlani{alan, id});
    }

    int HitTest(float x, float y) const {
        for (std::size_t i = alanlar_.size(); i > 0u; --i) {
            const HitAlani& h = alanlar_[i - 1u];
            if (x >= h.alan.left && x <= h.alan.right &&
                y >= h.alan.top  && y <= h.alan.bottom) {
                return h.id;
            }
        }
        return -1;
    }

    bool HoverMi(int id) const {
        return hoverId >= 0 && hoverId == id;
    }

    const std::vector<HitAlani>& Alanlar() const { return alanlar_; }

private:
    std::vector<HitAlani> alanlar_;
};

inline std::wstring Utf8ToWide(const std::string& s) {
    if (s.empty()) {
        return std::wstring();
    }
    const int gerekli = MultiByteToWideChar(
        CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
    if (gerekli <= 0) {
        return std::wstring(s.begin(), s.end());
    }
    std::wstring sonuc(static_cast<std::size_t>(gerekli), L'\0');
    MultiByteToWideChar(
        CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), &sonuc[0], gerekli);
    return sonuc;
}

struct D2dCizici {
    ID2D1Factory*         fabrika      = nullptr;
    ID2D1RenderTarget*    rt           = nullptr;
    IDWriteFactory*       dw           = nullptr;
    ID2D1SolidColorBrush* firca        = nullptr;
    ID2D1StrokeStyle*     kesikliStil  = nullptr;

    // 6 onbellekli DirectWrite metin bicimi (hicbir yerde 11px alti yok)
    IDWriteTextFormat* baslik20     = nullptr;
    IDWriteTextFormat* altBaslik15  = nullptr;
    IDWriteTextFormat* govde13      = nullptr;
    IDWriteTextFormat* govde12Kalin = nullptr;
    IDWriteTextFormat* mono12       = nullptr;
    IDWriteTextFormat* mono11       = nullptr;

    TemaPaleti tema{};

    bool Baslat(ID2D1Factory* fab, ID2D1RenderTarget* hedef, IDWriteFactory* dwFab) {
        fabrika = fab;
        dw = dwFab;
        if (fabrika == nullptr || dw == nullptr) {
            return false;
        }

        if (kesikliStil == nullptr) {
            const float desen[2] = {5.0f, 4.0f};
            D2D1_STROKE_STYLE_PROPERTIES props = D2D1::StrokeStyleProperties(
                D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_FLAT,
                D2D1_LINE_JOIN_ROUND, 10.0f, D2D1_DASH_STYLE_CUSTOM, 0.0f);
            fabrika->CreateStrokeStyle(props, desen, 2u, &kesikliStil);
        }

        auto formatOlustur = [&](const wchar_t* aile, DWRITE_FONT_WEIGHT agirlik,
                                 float boyut, IDWriteTextFormat** cikti) {
            if (*cikti != nullptr) return;
            dw->CreateTextFormat(aile, nullptr, agirlik, DWRITE_FONT_STYLE_NORMAL,
                                 DWRITE_FONT_STRETCH_NORMAL, boyut, L"tr-TR", cikti);
            if (*cikti != nullptr) {
                (*cikti)->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
                DWRITE_TRIMMING trim{DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0u, 0u};
                (*cikti)->SetTrimming(&trim, nullptr);
            }
        };

        formatOlustur(L"Segoe UI", DWRITE_FONT_WEIGHT_BOLD,      20.0f, &baslik20);
        formatOlustur(L"Segoe UI", DWRITE_FONT_WEIGHT_SEMI_BOLD, 15.0f, &altBaslik15);
        formatOlustur(L"Segoe UI", DWRITE_FONT_WEIGHT_REGULAR,   13.0f, &govde13);
        formatOlustur(L"Segoe UI", DWRITE_FONT_WEIGHT_SEMI_BOLD, 12.0f, &govde12Kalin);
        formatOlustur(L"Consolas", DWRITE_FONT_WEIGHT_REGULAR,   12.0f, &mono12);
        formatOlustur(L"Consolas", DWRITE_FONT_WEIGHT_REGULAR,   11.0f, &mono11);

        return HedefGuncelle(hedef);
    }

    bool HedefGuncelle(ID2D1RenderTarget* yeniRt) {
        if (firca != nullptr) {
            firca->Release();
            firca = nullptr;
        }
        rt = yeniRt;
        if (rt == nullptr) {
            return false;
        }
        rt->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_CLEARTYPE);
        const HRESULT hr = rt->CreateSolidColorBrush(D2D1::ColorF(D2D1::ColorF::White), &firca);
        return SUCCEEDED(hr);
    }

    void Temizle() {
        auto birak = [](auto*& p) {
            if (p != nullptr) {
                p->Release();
                p = nullptr;
            }
        };
        birak(firca);
        birak(kesikliStil);
        birak(baslik20);
        birak(altBaslik15);
        birak(govde13);
        birak(govde12Kalin);
        birak(mono12);
        birak(mono11);
        rt = nullptr;
        fabrika = nullptr;
        dw = nullptr;
    }

    void Kutu(D2D1_RECT_F r, float yaricap, D2D1_COLOR_F dolgu,
              D2D1_COLOR_F kenar, float kalinlik = 1.0f) {
        if (rt == nullptr || firca == nullptr) return;
        const D2D1_ROUNDED_RECT rr = D2D1::RoundedRect(r, yaricap, yaricap);
        if (dolgu.a > 0.001f) {
            firca->SetColor(dolgu);
            rt->FillRoundedRectangle(rr, firca);
        }
        if (kalinlik > 0.0f && kenar.a > 0.001f) {
            firca->SetColor(kenar);
            rt->DrawRoundedRectangle(rr, firca, kalinlik);
        }
    }

    void Yazi(const std::wstring& metin, D2D1_RECT_F r, IDWriteTextFormat* fmt,
              D2D1_COLOR_F renk,
              DWRITE_TEXT_ALIGNMENT h = DWRITE_TEXT_ALIGNMENT_LEADING,
              DWRITE_PARAGRAPH_ALIGNMENT v = DWRITE_PARAGRAPH_ALIGNMENT_CENTER,
              bool satirSar = false) {
        if (rt == nullptr || firca == nullptr || fmt == nullptr) return;
        fmt->SetTextAlignment(h);
        fmt->SetParagraphAlignment(v);
        fmt->SetWordWrapping(satirSar ? DWRITE_WORD_WRAPPING_WRAP : DWRITE_WORD_WRAPPING_NO_WRAP);
        firca->SetColor(renk);
        rt->DrawText(metin.c_str(), static_cast<UINT32>(metin.size()), fmt, r, firca,
                     D2D1_DRAW_TEXT_OPTIONS_CLIP);
    }

    void TintButon(D2D1_RECT_F r, const std::wstring& yazi, D2D1_COLOR_F vurgu,
                   bool aktif, bool hover, HitListesi& hit, int id, bool mono = false) {
        const float dolguAlfa = aktif ? (hover ? 0.28f : 0.20f) : (hover ? 0.16f : 0.08f);
        const float kenarAlfa = aktif ? 0.85f : (hover ? 0.65f : 0.25f);
        const D2D1_COLOR_F dolgu = AlfaIle(vurgu, dolguAlfa);
        const D2D1_COLOR_F kenar = aktif || hover ? AlfaIle(vurgu, kenarAlfa) : tema.kenarlik;
        const D2D1_COLOR_F yaziRenk = (aktif || hover) ? vurgu : tema.yaziAna;

        Kutu(r, 7.0f, dolgu, kenar, aktif ? 1.4f : 1.0f);
        Yazi(yazi, r, mono ? mono12 : govde12Kalin, yaziRenk,
             DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        hit.Ekle(r, id);
    }

    void MetinKutusuCiz(D2D1_RECT_F alan, const std::wstring& etiket,
                        const std::wstring& deger, const std::wstring& ipucu,
                        bool odakli, bool hover, HitListesi& hit, int id) {
        D2D1_RECT_F kutu = alan;
        if (!etiket.empty() && (alan.bottom - alan.top) >= 48.0f) {
            Yazi(etiket, D2D1::RectF(alan.left, alan.top, alan.right, alan.top + 18.0f),
                 govde12Kalin, odakli ? tema.mavi : tema.yaziIkincil);
            kutu.top = alan.top + 20.0f;
        }
        const D2D1_COLOR_F dolgu = odakli ? tema.yukseltilmis : tema.yuzey2;
        const D2D1_COLOR_F kenar = odakli ? tema.mavi : (hover ? tema.kenarlikVurgu : tema.kenarlik);
        Kutu(kutu, 7.0f, dolgu, kenar, odakli ? 1.5f : 1.0f);

        const D2D1_RECT_F ic = D2D1::RectF(kutu.left + 10.0f, kutu.top, kutu.right - 10.0f, kutu.bottom);
        if (deger.empty() && !odakli) {
            Yazi(ipucu, ic, govde13, tema.yaziSoluk);
        } else {
            const std::wstring goster = odakli ? (deger + L"|") : deger;
            Yazi(goster, ic, mono12, tema.yaziAna);
        }
        hit.Ekle(kutu, id);
    }

    void Cizgi(float x1, float y1, float x2, float y2,
               D2D1_COLOR_F renk, float kalinlik = 1.5f) {
        if (rt == nullptr || firca == nullptr) return;
        firca->SetColor(renk);
        rt->DrawLine(D2D1::Point2F(x1, y1), D2D1::Point2F(x2, y2), firca, kalinlik);
    }

    void KesikliCizgi(float x1, float y1, float x2, float y2,
                      D2D1_COLOR_F renk, float kalinlik = 1.5f) {
        if (rt == nullptr || firca == nullptr) return;
        firca->SetColor(renk);
        rt->DrawLine(D2D1::Point2F(x1, y1), D2D1::Point2F(x2, y2), firca, kalinlik, kesikliStil);
    }

    void Daire(float cx, float cy, float r, D2D1_COLOR_F dolgu,
               D2D1_COLOR_F kenar, float kalinlik = 1.5f) {
        if (rt == nullptr || firca == nullptr) return;
        const D2D1_ELLIPSE el = D2D1::Ellipse(D2D1::Point2F(cx, cy), r, r);
        if (dolgu.a > 0.001f) {
            firca->SetColor(dolgu);
            rt->FillEllipse(el, firca);
        }
        if (kalinlik > 0.0f && kenar.a > 0.001f) {
            firca->SetColor(kenar);
            rt->DrawEllipse(el, firca, kalinlik);
        }
    }

    void DotGrid(D2D1_RECT_F alan, float aralik, D2D1_COLOR_F renk) {
        if (rt == nullptr || firca == nullptr || aralik < 6.0f) return;
        firca->SetColor(renk);
        for (float y = alan.top + aralik * 0.5f; y < alan.bottom; y += aralik) {
            for (float x = alan.left + aralik * 0.5f; x < alan.right; x += aralik) {
                rt->FillRectangle(D2D1::RectF(x - 0.8f, y - 0.8f, x + 0.8f, y + 0.8f), firca);
            }
        }
    }
};

} // namespace gui

#endif // KAMPUS_GUI_TEMA_H
