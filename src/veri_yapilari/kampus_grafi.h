#pragma once

namespace kampus::veri
{
    static constexpr int MAKS_DUGUM = 256;

    struct Kenar
    {
        int hedef;
        int mesafe;
        bool engelsiz;
        Kenar* sonraki;
    };

    struct YolSonucu
    {
        int yol[MAKS_DUGUM];
        int yolUzunlugu;
        int toplamMesafe;
        bool bulundu;
    };

    class KampusGrafi
    {
    public:
        KampusGrafi() noexcept;
        KampusGrafi(const KampusGrafi& diger);
        KampusGrafi& operator=(const KampusGrafi& diger);
        KampusGrafi(KampusGrafi&& diger) noexcept;
        KampusGrafi& operator=(KampusGrafi&& diger) noexcept;
        ~KampusGrafi();

        bool kenarEkle(int kaynak, int hedef, int mesafe, bool engelsiz, bool yonsuz = true);
        void temizle() noexcept;
        bool dugumGecerliMi(int dugum) const noexcept;
        // Tek kaynaktan butun dugumlere en kisa mesafe. Ulasilamayan dugum: ULASILMAZ, onceki -1.
        static constexpr int ULASILMAZ = 0x7FFFFFFF;
        bool tumMesafeler(int baslangic, bool sadeceEngelsiz, int (&uzaklik)[MAKS_DUGUM], int (&onceki)[MAKS_DUGUM]) const;
        // En kisa yol: butun kenarlar veya yalnizca engelsiz kenarlar.
        bool dijkstra(int baslangic, int hedef, YolSonucu& sonuc, bool sadeceEngelsiz = false) const;
        bool engelsizDijkstra(int baslangic, int hedef, YolSonucu& sonuc) const;
        bool bfs(int baslangic, int hedef, YolSonucu& sonuc, bool sadeceEngelsiz = false) const;

    private:
        Kenar* komsular[MAKS_DUGUM];
        int dugumSayisi_;

        bool kenarEkleTekYonlu(int kaynak, int hedef, int mesafe, bool engelsiz);
        void sonucSifirla(YolSonucu& sonuc) const noexcept;
        bool yolOlustur(int baslangic, int hedef, const int onceki[MAKS_DUGUM],
                        int toplamMesafe, YolSonucu& sonuc) const;
        void sahipligiAl(KampusGrafi& diger) noexcept;
    };
}
