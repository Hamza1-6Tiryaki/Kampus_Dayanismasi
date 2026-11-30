#include <cstdio>

// Fonksiyonlarin test dosyalarinda oldugunu derleyiciye bildiriyoruz
void PaketTestleriniCalistir();
void AsmKarsilastirmaTesti();
void BooleTestleriniCalistir();
void BooleAsmTestleriniCalistir();
void PuanTestleriniCalistir();

int main() {
    PaketTestleriniCalistir();
    AsmKarsilastirmaTesti();
    BooleTestleriniCalistir();
    BooleAsmTestleriniCalistir();
    PuanTestleriniCalistir();
    return 0;
}