#ifndef KAMPUS_GUI_PENCERE_H
#define KAMPUS_GUI_PENCERE_H

#include <string>

#include "gui_durum.h"

namespace gui {

// Direct2D + DirectWrite + DWM Dark Title Bar ana penceresini calistirir.
int PencereCalistir(HINSTANCE hInstance, int nCmdShow);

// WIC + Direct2D offscreen 1280x800 ile tum ekranlari cizer.
// ciktiKlasoru bos degilse tum PNG dosyalarini o klasore kaydeder (--ekran-goruntusu / --screenshot).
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
