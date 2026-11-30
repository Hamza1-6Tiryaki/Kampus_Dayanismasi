#include <cstdio>

// Fonksiyonlarin test dosyalarinda oldugunu derleyiciye bildiriyoruz
void PaketTestleriniCalistir();
void AsmKarsilastirmaTesti();
void BooleTestleriniCalistir();
void BooleAsmTestleriniCalistir();
void PuanTestleriniCalistir();
void HashTestleriniCalistir();
void HeapTestleriniCalistir();
void StackTestleriniCalistir();
void QueueTestleriniCalistir();
void TekYonluListeTestleriniCalistir();

int main() {
    PaketTestleriniCalistir();
    AsmKarsilastirmaTesti();
    BooleTestleriniCalistir();
    BooleAsmTestleriniCalistir();
    PuanTestleriniCalistir();
    HashTestleriniCalistir();
    HeapTestleriniCalistir();
    StackTestleriniCalistir();
    QueueTestleriniCalistir();
    TekYonluListeTestleriniCalistir();
    return 0;
}