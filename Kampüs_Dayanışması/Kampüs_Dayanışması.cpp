#include <cstdio>

// Fonksiyonlarin test dosyalarinda oldugunu derleyiciye bildiriyoruz
void PaketTestleriniCalistir();
void AsmKarsilastirmaTesti();
void BooleTestleriniCalistir();
void BooleAsmTestleriniCalistir();
void PuanTestleriniCalistir();
void HashTestleriniCalistir();

int main() {
    PaketTestleriniCalistir();
    AsmKarsilastirmaTesti();
    BooleTestleriniCalistir();
    BooleAsmTestleriniCalistir();
    PuanTestleriniCalistir();
    HashTestleriniCalistir();
    return 0;
}