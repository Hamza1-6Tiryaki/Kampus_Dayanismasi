# Kampüs Dayanışma Ağı (MYM203 + MYM205)

Öğrencilerin kitap, not, laboratuvar malzemesi, mentörlük, askıda destek ve engelsiz refakat taleplerini uygun destekçilerle buluşturan, veri tabansız ve çevrimdışı çalışan Win32 x86 C++17 uygulaması.

**Akış:** talep → Assembly öncelik puanı → Max-Heap → Boole kapısı → 32 öznitelik (kişi ve kampüs geçmişi dahil) → **Uyum Ağı (KDA-S sistolik dizisinde)** → en uygun kişiye teklif → kabul veya ret → yardım → onay → geri bildirim → geçmişten öğrenme. Talep, serbest cümleden **Anlam Ağı** ile çıkarılır.

> Uyum Ağı, geliştirici varsayımlarına dayanan **sentetik veriyle** eğitilmiştir. Ölçümler gerçek kampüs başarımı değildir. KDA-S ve KDA-32 yazılım benzetimidir.

## Derleme

Gerekenler: Visual Studio (MSVC, Win32 x86) ve Python 3.

```bat
python -X utf8 derle.py test       rem Debug derle, bütün testleri paralel çalıştır
python -X utf8 derle.py release    rem Release hedefleri
build_x86.bat                      rem ikisi birden
```

Visual Studio'da `KampusDayanisma.sln` dosyasını açıp platformu **Win32** seçin; satır içi `__asm` x64'te derlenmez.

## Çalıştırma

| Program | İçerik |
|---|---|
| `build\KampusDayanismaGUI.exe` | Öğrenci ekranları; F9 ile sunum modu (KDA-S, model, KDA-32) |
| `build\KampusDayanisma.exe` | Konsol; 12. menü yapay zeka, 10. menü sunum |
| `build\release\olcum_yz.exe` | Eğitim ve YZ-2, YZ-6, YZ-10 ölçümleri |
| `build\release\olcum_uyum_saglama.exe` | Yeniden eğitim deneyi |
| `build\release\olcum_basarim.exe` | Assembly/C++ süresi, NG-04, KDA-32/KDA-S kıyası |

**Toplu veri:** Arayüzde *Dosyadan Veri Yükle…* düğmesi `.csv` ve `.bin` dosyalarını açar. Örnekler ve sütunlar: `ornek_veri/OKUBENI.md`.

`KampusDayanismaGUI.exe --ekran-goruntusu <klasör>` bütün ekranları PNG olarak kaydeder.
`olcum_yz.exe model-yaz src\yapay_zeka\baslangic_model.cpp` modeli baştan eğitip programa gömer.

## Dizinler

| Dizin | İçerik |
|---|---|
| `src/asm_cekirdek` | Paketleme, Boole, öncelik, MUX/DEMUX, L1, nöron ve ortak saat (Assembly + C++ karşılıkları) |
| `src/veri_yapilari` | Yığın, kuyruk, listeler, ağaçlar, heap, hash, graf |
| `src/kda_s` | 8×8 sistolik dizi, iş tanımlayıcısı, durum makinesi |
| `src/yapay_zeka` | Aday denetimi, öznitelikler, eğitim, int8, yeniden eğitim |
| `src/simulator` | Öğrenci davranışı simülatörü |
| `src/uygulama` | Dayanışma motoru, kontrol birimi, menüler, mimari kıyas |
| `src/kalicilik` | `.bin` sürüm 3 yazma, sürüm 1–3 okuma |
| `src/kda32` | KDA-32 RISC benzetimi (karşılaştırma) |
| `src/gui` | Direct2D arayüz |
| `test` | Testler ve ölçüm programları |
| `ornek_veri` | Toplu yükleme için örnek CSV dosyaları ve üretici |
| `eski_surum` | Kasım 2026'daki ilk sürüm ve sprint raporları; derlemeye katılmaz |

Tasarım: `sistem_analizi_v2.md`. Test ve ölçüm sonuçları: `gerceklestirme_raporu.md`. İkisinin PDF'ini `python -X utf8 rapor_olustur.py` üretir.

## Sorun giderme

- **`_M_IX86` hatası:** Hedef Win32 olmalı.
- **Öneri çıkmıyor:** Konsol ve arayüz elenme nedenlerini gösterir (yetkinlik, saat, sınav, görev sınırı, yol).
- **`.bin` açılmıyor:** Bellekteki veri korunur; `veri/yedek/` altındaki son yedeği `veri/kampus_dayanisma_bellek.bin` üzerine kopyalayın.
