#ifndef KAMPUS_GUI_PENCERE_H
#define KAMPUS_GUI_PENCERE_H

#include <string>

#include "gui_durum.h"

namespace gui {

// Direct2D + DirectWrite + DWM Dark Title Bar ana penceresini calistirir.
int PencereCalistir(HINSTANCE hInstance, int nCmdShow);

// WIC + Direct2D offscreen 1360x840 ile 6 ekran x 2 tema (12 kare) cizer.
// ciktiKlasoru bos degilse 12 PNG dosyasini o klasore kaydeder (--screenshot).
int OffscreenRenderTest(const std::wstring& ciktiKlasoru);

// Ekran 1 (Genel Bakis & 5 Adimli Stepper) ve Ekran 6 (T-01..T-16 & Benchmark)
void EkranGenelBakisCiz(D2dCizici& c, const TemaPaleti& tema, const GuiDurum& d,
                        D2D1_RECT_F alan, HitListesi& hitler);
bool EkranGenelBakisTikla(GuiDurum& d, int hitId, bool sagTik);

void EkranTestBenchmarkCiz(D2dCizici& c, const TemaPaleti& tema, const GuiDurum& d,
                           D2D1_RECT_F alan, HitListesi& hitler);
bool EkranTestBenchmarkTikla(GuiDurum& d, int hitId, bool sagTik);

} // namespace gui

#endif // KAMPUS_GUI_PENCERE_H
