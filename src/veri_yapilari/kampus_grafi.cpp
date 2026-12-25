#include "kampus_grafi.h"

#include <limits>
#include <new>
#include <utility>

namespace kampus::veri
{
    KampusGrafi::KampusGrafi() noexcept
        : komsular{}, dugumSayisi_(0)
    {
    }

    KampusGrafi::KampusGrafi(const KampusGrafi& diger)
        : komsular{}, dugumSayisi_(0)
    {
        for (int kaynak = 0; kaynak < MAKS_DUGUM; ++kaynak)
        {
            Kenar** son = &komsular[kaynak];
            for (const Kenar* kenar = diger.komsular[kaynak];
                 kenar != nullptr; kenar = kenar->sonraki)
            {
                Kenar* yeni = new Kenar{ kenar->hedef, kenar->mesafe,
                                         kenar->engelsiz, nullptr };
                *son = yeni;
                son = &yeni->sonraki;
            }
        }
        dugumSayisi_ = diger.dugumSayisi_;
    }

    KampusGrafi& KampusGrafi::operator=(const KampusGrafi& diger)
    {
        if (this != &diger)
        {
            KampusGrafi kopya(diger);
            *this = std::move(kopya);
        }
        return *this;
    }

    KampusGrafi::KampusGrafi(KampusGrafi&& diger) noexcept
        : komsular{}, dugumSayisi_(0)
    {
        sahipligiAl(diger);
    }

    KampusGrafi& KampusGrafi::operator=(KampusGrafi&& diger) noexcept
    {
        if (this != &diger)
        {
            temizle();
            sahipligiAl(diger);
        }
        return *this;
    }

    KampusGrafi::~KampusGrafi()
    {
        temizle();
    }

    void KampusGrafi::sahipligiAl(KampusGrafi& diger) noexcept
    {
        for (int i = 0; i < MAKS_DUGUM; ++i)
        {
            komsular[i] = diger.komsular[i];
            diger.komsular[i] = nullptr;
        }
        dugumSayisi_ = diger.dugumSayisi_;
        diger.dugumSayisi_ = 0;
    }

    bool KampusGrafi::dugumGecerliMi(int dugum) const noexcept
    {
        return dugum >= 0 && dugum < MAKS_DUGUM;
    }

    bool KampusGrafi::kenarEkleTekYonlu(int kaynak, int hedef, int mesafe, bool engelsiz)
    {
        Kenar* yeni = new (std::nothrow) Kenar{ hedef, mesafe, engelsiz, nullptr };
        if (yeni == nullptr)
        {
            return false;
        }

        yeni->sonraki = komsular[kaynak];
        komsular[kaynak] = yeni;

        if (kaynak + 1 > dugumSayisi_)
        {
            dugumSayisi_ = kaynak + 1;
        }
        if (hedef + 1 > dugumSayisi_)
        {
            dugumSayisi_ = hedef + 1;
        }
        return true;
    }

    bool KampusGrafi::kenarEkle(int kaynak, int hedef, int mesafe, bool engelsiz, bool yonsuz)
    {
        if (!dugumGecerliMi(kaynak) || !dugumGecerliMi(hedef) || mesafe < 0)
        {
            return false;
        }

        if (!yonsuz || kaynak == hedef)
        {
            return kenarEkleTekYonlu(kaynak, hedef, mesafe, engelsiz);
        }

        Kenar* ileri = new (std::nothrow) Kenar{ hedef, mesafe, engelsiz, nullptr };
        if (ileri == nullptr)
        {
            return false;
        }
        Kenar* geri = new (std::nothrow) Kenar{ kaynak, mesafe, engelsiz, nullptr };
        if (geri == nullptr)
        {
            delete ileri;
            return false;
        }

        ileri->sonraki = komsular[kaynak];
        geri->sonraki = komsular[hedef];
        komsular[kaynak] = ileri;
        komsular[hedef] = geri;

        if (kaynak + 1 > dugumSayisi_)
        {
            dugumSayisi_ = kaynak + 1;
        }
        if (hedef + 1 > dugumSayisi_)
        {
            dugumSayisi_ = hedef + 1;
        }
        return true;
    }

    void KampusGrafi::temizle() noexcept
    {
        for (int i = 0; i < MAKS_DUGUM; ++i)
        {
            Kenar* kenar = komsular[i];
            while (kenar != nullptr)
            {
                Kenar* sonraki = kenar->sonraki;
                delete kenar;
                kenar = sonraki;
            }
            komsular[i] = nullptr;
        }
        dugumSayisi_ = 0;
    }

    void KampusGrafi::sonucSifirla(YolSonucu& sonuc) const noexcept
    {
        for (int i = 0; i < MAKS_DUGUM; ++i)
        {
            sonuc.yol[i] = -1;
        }
        sonuc.yolUzunlugu = 0;
        sonuc.toplamMesafe = 0;
        sonuc.bulundu = false;
    }

    bool KampusGrafi::yolOlustur(int baslangic, int hedef,
                                 const int onceki[MAKS_DUGUM],
                                 int toplamMesafe, YolSonucu& sonuc) const
    {
        int tersYol[MAKS_DUGUM];
        int uzunluk = 0;
        int dugum = hedef;

        while (dugum != -1 && uzunluk < MAKS_DUGUM)
        {
            tersYol[uzunluk] = dugum;
            ++uzunluk;
            if (dugum == baslangic)
            {
                break;
            }
            dugum = onceki[dugum];
        }

        if (uzunluk == 0 || tersYol[uzunluk - 1] != baslangic)
        {
            sonucSifirla(sonuc);
            return false;
        }

        sonuc.yolUzunlugu = uzunluk;
        for (int i = 0; i < uzunluk; ++i)
        {
            sonuc.yol[i] = tersYol[uzunluk - i - 1];
        }
        sonuc.toplamMesafe = toplamMesafe;
        sonuc.bulundu = true;
        return true;
    }

    bool KampusGrafi::tumMesafeler(int baslangic, bool sadeceEngelsiz,
                                   int (&uzaklik)[MAKS_DUGUM], int (&onceki)[MAKS_DUGUM]) const
    {
        bool ziyaretEdildi[MAKS_DUGUM]{};
        for (int i = 0; i < MAKS_DUGUM; ++i)
        {
            uzaklik[i] = ULASILMAZ;
            onceki[i] = -1;
        }
        if (!dugumGecerliMi(baslangic))
        {
            return false;
        }
        uzaklik[baslangic] = 0;

        for (int tur = 0; tur < MAKS_DUGUM; ++tur)
        {
            int enYakin = -1;
            int enKisa = ULASILMAZ;
            for (int i = 0; i < MAKS_DUGUM; ++i)
            {
                if (!ziyaretEdildi[i] && uzaklik[i] < enKisa)
                {
                    enKisa = uzaklik[i];
                    enYakin = i;
                }
            }
            if (enYakin == -1)
            {
                break;
            }
            ziyaretEdildi[enYakin] = true;

            for (const Kenar* kenar = komsular[enYakin]; kenar != nullptr; kenar = kenar->sonraki)
            {
                if ((sadeceEngelsiz && !kenar->engelsiz) || ziyaretEdildi[kenar->hedef] ||
                    enKisa > ULASILMAZ - kenar->mesafe)
                {
                    continue;
                }
                const int yeniMesafe = enKisa + kenar->mesafe;
                if (yeniMesafe < uzaklik[kenar->hedef])
                {
                    uzaklik[kenar->hedef] = yeniMesafe;
                    onceki[kenar->hedef] = enYakin;
                }
            }
        }
        return true;
    }

    bool KampusGrafi::dijkstra(int baslangic, int hedef, YolSonucu& sonuc, bool sadeceEngelsiz) const
    {
        sonucSifirla(sonuc);
        int uzaklik[MAKS_DUGUM];
        int onceki[MAKS_DUGUM];
        if (!dugumGecerliMi(hedef) || !tumMesafeler(baslangic, sadeceEngelsiz, uzaklik, onceki) ||
            uzaklik[hedef] == ULASILMAZ)
        {
            return false;
        }
        return yolOlustur(baslangic, hedef, onceki, uzaklik[hedef], sonuc);
    }

    bool KampusGrafi::engelsizDijkstra(int baslangic, int hedef, YolSonucu& sonuc) const
    {
        return dijkstra(baslangic, hedef, sonuc, true);
    }

    bool KampusGrafi::bfs(int baslangic, int hedef, YolSonucu& sonuc, bool sadeceEngelsiz) const
    {
        sonucSifirla(sonuc);
        if (!dugumGecerliMi(baslangic) || !dugumGecerliMi(hedef))
        {
            return false;
        }

        int kuyruk[MAKS_DUGUM];
        int onceki[MAKS_DUGUM];
        int uzaklik[MAKS_DUGUM];
        bool ziyaretEdildi[MAKS_DUGUM]{};

        for (int i = 0; i < MAKS_DUGUM; ++i)
        {
            onceki[i] = -1;
            uzaklik[i] = -1;
        }

        int bas = 0;
        int son = 0;
        kuyruk[son] = baslangic;
        ++son;
        ziyaretEdildi[baslangic] = true;
        uzaklik[baslangic] = 0;

        while (bas < son)
        {
            const int mevcut = kuyruk[bas];
            ++bas;
            if (mevcut == hedef)
            {
                break;
            }

            for (const Kenar* kenar = komsular[mevcut];
                 kenar != nullptr; kenar = kenar->sonraki)
            {
                if ((sadeceEngelsiz && !kenar->engelsiz) || ziyaretEdildi[kenar->hedef])
                {
                    continue;
                }
                ziyaretEdildi[kenar->hedef] = true;
                onceki[kenar->hedef] = mevcut;
                uzaklik[kenar->hedef] = uzaklik[mevcut] + kenar->mesafe;
                kuyruk[son] = kenar->hedef;
                ++son;
            }
        }

        if (!ziyaretEdildi[hedef])
        {
            return false;
        }
        return yolOlustur(baslangic, hedef, onceki, uzaklik[hedef], sonuc);
    }
}
