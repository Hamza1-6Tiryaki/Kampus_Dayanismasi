# Kampüs Dayanışma Ağı (MYM203 + MYM205)

Engelsiz ve öncelik tabanlı kampüs içi dayanışma, kaynak eşleştirme ve eğitim amaçlı bilgisayar mimarisi simülasyonu sunan **Win32 x86 C++17** konsol uygulamasıdır.

---

## 1. Proje Özeti ve İki Katmanlı Mimari

Sistem, ders gereksinimlerini net biçimde ayırmak için **iki ayrı donanım/yazılım katmanı** üzerine kuruludur:

1. **Gerçek x86 `__asm` Çekirdek (`src/asm_cekirdek/`) — Fiziksel CPU Üzerinde Çalışan Makine Kodu**
   - MSVC Win32 (`x86`, `_M_IX86`) satır içi assembly (`__asm`) bloklarıyla gerçek işlemcide çalışır.
   - 32-bit bit paketleme/çözme (`Paketle_ASM` / `Coz_ASM`: `(3, 12, 45, 6, 5) -> 0x3C2D0605`), Karnaugh sadeleştirmeli Boole eşleşme fonksiyonu (`F(A,B,C,D) = B·(A + C·D')`), `SUB/NEG/IMUL/ADD` ve 64-bit `ADD/ADC` öncelik puanı, `CMP/JE/JMP` MUX/DEMUX ve `INC/DEC` Flip-Flop sayaçları ile 16 satırlı Doğrudan Eşlemeli L1 Ön Bellek içerir.
   - Her assembly işlevinin birebir eşdeğer C++ ikizi bulunur; doğrulama ve performans kıyaslaması bu ikizler üzerinden yapılır.

2. **Yazılım Tabanlı KDA-32 RISC Simülatörü (`src/kda32/`) — Sanal 32-bit Mimari ve Derleyici**
   - 16 yazmaçlı (`R0..R15`, `R0 = 0`), ayrı komut/veri bellekli (Harvard, `1024 × 32-bit` veri belleği), 20 komutluk (`Op 0x00..0x13`) özel RISC mimarisidir.
   - Kampüs Komut Dili (`.kkd`) için Tokenizer + Recursive Descent AST + Postorder kod üretici (`cevirici.h/.cpp`), RAW/WAR/WAW/Kontrol tehlike analizörü ve Temel Blok/DAG Liste Çizelgeleme optimizer'ı (`hazard_opt.h/.cpp`), Tek Çevrimli altın referans işlemci (`islemci.h/.cpp`) ve 5 Aşamalı Çevrim-Doğru Boru Hattı simülatörü (`boru_hatti.h/.cpp`) içerir.

Ek olarak `src/veri_yapilari/` altında **sıfır STL kapsayıcısı** (özel ham işaretçi/dizi ve RAII yıkıcılarla) ile yazılmış Yığın, Dairesel Kuyruk, Tek/Çift/Dairesel Bağlı Listeler, Hiyerarşik Ağaç, BST, 4 rotasyonlu AVL, Max-Heap, Zincirlemeli Hash Tablosu (`N = 101`, otomatik rehash) ve Engelsiz Dijkstra/BFS destekli 256 düğümlü Kampüs Grafı yer alır.

---

## 2. Klasör ve Modül Yapısı

```text
.
├── build_x86.bat                   # Win32 x86 Debug (tum hedefler) + Release (/MT) derleme betigi
├── KampusDayanisma.sln             # Visual Studio 18 (Win32) cozum dosyasi
├── KampusDayanisma.vcxproj         # Visual Studio Win32 proje dosyasi
├── README.md                       # Bu dokuman
├── src/
│   ├── main.cpp                    # Giris noktasi, _CrtSetDbgFlag sizinti denetimi, --ozet modu
│   ├── ortak/
│   │   └── turler.h                # _M_IX86 kilidi, 32-bit paket/komut maskeleri ve sabitler
│   ├── asm_cekirdek/               # Gercek x86 __asm modulleri + C++ ikizleri
│   │   ├── paket_asm.h/.cpp        # 32-bit paketleme ve cozme
│   │   ├── boole_asm.h/.cpp        # F(A,B,C,D) Boole eslesme + 16 durum Karnaugh ciktisi
│   │   ├── oncelik_asm.h/.cpp      # Oncelik puani + 64-bit ADD/ADC elde bayragi bonusu
│   │   ├── mux_sayac_asm.h/.cpp    # UygulamaKomutKelimesi, MUX/DEMUX, Flip-Flop sayaclar
│   │   └── onbellek_l1.h/.cpp      # 16 satirli Dogrudan Eslemeli L1 On Bellek
│   ├── veri_yapilari/              # %100 STL kapsayicisiz, RAII ozel veri yapilari
│   │   ├── yigin_kuyruk.h          # Yigin<T> ve DaireselQueue<T>
│   │   ├── bagli_listeler.h/.cpp   # TekYonluListe, CiftYonluListe, DaireselListe
│   │   ├── agaclar.h/.cpp          # HiyerarsikAgac, BST, 4 rotasyonlu AVLAgaci
│   │   ├── max_heap.h/.cpp         # MaxHeap (ve Min-Heap yardimcisi)
│   │   ├── hash_tablosu.h          # HashTablosu<K,V> (N=101, zincirleme + rehash)
│   │   └── kampus_grafi.h/.cpp     # 256 dugum, engelsiz Dijkstra O(V^2) + BFS
│   ├── kalicilik/
│   │   └── kalicilik_bin.h/.cpp    # KDA1 Little-Endian uint32_t serilestirme, FNV-1a, atomik .tmp + 5 yedek
│   ├── log/
│   │   └── sistem_gunlugu.h/.cpp   # RAII zaman damgali [BILGI]/[UYARI]/[HATA] log, 1 MB / 3 yedek rotasyon
│   ├── kda32/                      # Yazilim tabanli KDA-32 RISC mimarisi ve derleyici
│   │   ├── isa.h                   # 20 komutluk ISA (Op 0x00..0x13), R/I/J kodlayici-cozucu
│   │   ├── islemci.h/.cpp          # TekCevrimIslemci (altin referans) + 100.000 watchdog
│   │   ├── cevirici.h/.cpp         # .kkd Tokenizer, AST Parser, Postorder kod uretici (-ozel_komut_yok)
│   │   ├── hazard_opt.h/.cpp       # RAW/WAR/WAW/Kontrol analizoru + Temel Blok/DAG Liste Cizelgeleme
│   │   └── boru_hatti.h/.cpp       # 5 Asamali (IF-ID-EX-MEM-WB) boru hatti, forwarding, CSV, CPI
│   └── uygulama/
│       ├── kontrol_birimi.h/.cpp   # 5 asamali uygulama boru hatti ve oturum ici Stack Undo
│       ├── menuler.h/.cpp          # Ana Menu (1-11 + 0) ve Menu 9 KDA-32 alt menusu
│       └── demo_sunum.h/.cpp       # Menu 10 (Demo & 5 Adimli Sunum) ve Menu 11 (T-01..T-16 & Benchmark)
├── test/
│   ├── test_ortak.h                # Ortak test yardimcilari
│   ├── test_faz1_agy.cpp           # ASM cekirdek ve L1 on bellek dogrulama testi
│   ├── test_veri_yapilari.cpp      # Veri yapilari birim testleri (1194 kontrol)
│   ├── test_kalicilik_log.cpp      # .bin kalicilik, yedekleme ve 1 MB log rotasyon testleri
│   ├── test_derleyici_opt.cpp      # .kkd cevirici, hazard dedektoru ve DAG optimizer testleri
│   ├── test_pipeline.cpp           # 5 asamali boru hatti, forwarding ve dallanma testleri
│   └── test_kabul.cpp              # T-01..T-16 resmi kabul test matrisi + dayaniklilik testleri
└── veri/                           # Calisma aninda otomatik olusur
    ├── kampus_dayanisma_bellek.bin # Atomik ikili kalicilik dosyasi ('KDA1')
    ├── sistem_gunlugu.log          # Donen sistem gunlugu (.1, .2, .3)
    └── yedek/                      # Son 5 zaman damgali .bin yedegi
```

---

## 3. Derleme ve Çalıştırma

### Ön Koşul (Win32 x86 Zorunluluğu)
- **Visual Studio 18 (Community) — MSVC C++17 Win32 (`x86`) araç takımı** gereklidir.
- Satır içi `__asm` blokları nedeniyle proje **yalnızca Win32 (`x86`)** platformunda derlenir (`src/ortak/turler.h` içinde `_M_IX86` kilidi vardır).

### Komut Satırından Derleme (`build_x86.bat`)
Proje kök dizininde:

```bat
build_x86.bat
```

Bu betik `vcvars32.bat` ile Win32 x86 ortamını başlatır ve `/std:c++17 /W4 /EHsc` bayraklarıyla şu çıktıları üretir:

- **Debug Ana Uygulama:** `build\KampusDayanisma.exe` (`/MTd`, Debug CRT bellek sızıntısı denetimi aktif)
- **Release Tekil Bağımsız Çalıştırılabilir:** `build\release\KampusDayanisma.exe` (`/O2 /MT /GS /link /SAFESEH /NXCOMPAT /OPT:REF`)
- **Test Hedefleri:**
  1. `build\test_faz1_agy.exe`
  2. `build\test_veri_yapilari.exe`
  3. `build\test_kalicilik_log.exe`
  4. `build\test_derleyici_opt.exe`
  5. `build\test_pipeline.exe`
  6. `build\test_kabul.exe` (T-01..T-16 kabul matrisi + fuzz/edge-case testleri)

### Visual Studio IDE Üzerinden Derleme
1. `KampusDayanisma.sln` dosyasını Visual Studio 18 ile açın.
2. Üst araç çubuğundan platformu **`Win32`** (kesinlikle `x64` değil), yapılandırmayı **`Debug`** veya **`Release`** seçin.
3. **Build Solution** (`Ctrl+Shift+B`) ile derleyin.

### Hızlı Çalıştırma
```bat
REM Interaktif ana menu
build\KampusDayanisma.exe

REM Hizli ozet / duman testi modu
build\KampusDayanisma.exe --ozet

REM Tekil Release calistirilabilir
build\release\KampusDayanisma.exe
```

---

## 4. Ana Menü (1–11 + 0) ve 5 Adımlı Canlı Sunum Akışı

| Seçenek | İşlev |
| :---: | :--- |
| **1** | Yeni Talep Ekle (`Paketle_ASM` + 5 Aşamalı Uygulama Boru Hattı) |
| **2** | En Öncelikli Talebi Eşleştir (`Max-Heap` + `OncelikPuani_ASM`) |
| **3** | Son İşlemi Geri Al (`Stack` tabanlı oturum içi atomik Undo) |
| **4** | Öğrenci / L1 Ön Bellek Ara (`HashTablosu` + 16 satırlı L1 Cache) |
| **5** | Kampüs Engelsiz Rota Bul (Dijkstra / BFS, merdivenli ve engelsiz ayrımı) |
| **6** | BST vs AVL (`1..100` sıralı ekleme yüksekliği: `100` vs `7`) ve İstatistikler |
| **7** | ASM / Karnaugh Haritası / 3-Talep Saat Darbesi Görünümü |
| **8** | Kalıcılık (`.bin`) Kaydet / Yükle (atomik `.tmp` + dönen yedek) |
| **9** | **KDA-32 İşlemci, Derleyici ve Veri Akımı** Alt Menüsü (`.kkd` çevirici, Hazard raporu, DAG Optimizer, 5 Aşamalı Boru Hattı, 4 Senaryolu CPI, CSV dışa aktarma) |
| **10** | **Hazır Demo Verisi Yükle & 5 Adımlı Canlı Sunum Senaryosu** |
| **11** | **16 Maddelik Öz-Doğrulama (`T-01..T-16`) & 100.000 Tekrarlı C++ vs x86 `__asm` Benchmark** |
| **0** | Çıkış |

### 5 Adımlı Canlı Sunum Akışı (Menü 10)
Tek komutla 12 öğrenci profili, 9 binalı kampüs grafı (`B0..B8`, merdivenli/engelsiz kenarlar) ve 6 örnek talep yüklenir; ardından 5 adım sırayla gösterilir:
1. **Paketleme ve Erişim:** `Paketle_ASM(3, 12, 45, 6, 5) -> 0x3C2D0605`, Hash Tablosu ve L1 Ön Bellek sorgusu.
2. **Eşleştirme ve Rota:** 16 durumlu Boole doğrulama, `OncelikPuani_ASM -> 118` (`+30` refakat), Max-Heap eşleştirme ve Engelsiz Dijkstra (`B0->B3` normal `90m` vs engelsiz `B0->B4->B3` `260m`).
3. **Ağaç Dengesi, Önbellek ve Geri Alma:** `1..100` sıralı eklemede `BST = 100` vs `AVL = 7`, L1 Hit/Miss ve Stack Undo.
4. **Kalıcılık:** `veri/kampus_dayanisma_bellek.bin` atomik kayıt, doğrulamalı yeniden yükleme ve yedek rotasyonu.
5. **KDA-32 Derleyici ve Boru Hattı:** `ornek.kkd` (`s1=118, u1=1, k1=12`), 6 komutluk zincirde `16 -> 10` çevrim ve 4 senaryolu CPI tablosu.

---

## 5. KDA-32 `.kkd` Örnek Programı ve 4 Senaryolu CPI Özeti

### Örnek `.kkd` Programı (`OrnekKkdMetni()`)
```text
t1 = PAKETLE(3, 12, 45, 6, 7)
d1 = PAKETLE(3, 10, 40, 4, 3)
s1 = ONCELIK(t1, d1) + 3
u1 = ESLES(t1)
k1 = COZ(t1, 1)
```
- Normal mod (özel KDA-32 komutları aktif) ve `-ozel_komut_yok` (temel RISC açılımı) modlarının ikisinde de `TekCevrimIslemci` üzerinde aynı sonuçları üretir: **`s1 = 118`**, **`u1 = 1`**, **`k1 = 12`**.

### 4 Senaryolu Boru Hattı CPI Özeti (`HALT_IS_KOMUTU_SAYILIR = false`)
- **6 Komutluk Referans Zincir** (`ADDI/ADD` bağımlı çiftleri, `N = 6`):
  - `Forwarding = 0, Optimizer = 0`: **16 çevrim**, **6 bekleme**, **CPI = 2.67**
  - `Forwarding = 0, Optimizer = 1`: **10 çevrim**, **0 bekleme**, **CPI = 1.67** (DAG Liste Çizelgeleme ile tüm RAW beklemeleri giderilir)
  - `Forwarding = 1, Optimizer = 0`: **10 çevrim**, **0 bekleme**, **CPI = 1.67**
  - `Forwarding = 1, Optimizer = 1`: **10 çevrim**, **0 bekleme**, **CPI = 1.67**
- **Load-Use Senaryosu** (`LW` ardından hemen okuyan `ADD` + bağımsız `ADDI` komutları, `N = 6`, `Forwarding = 1`):
  - `Optimizer = 0`: **11 çevrim**, **1 zorunlu load-use bekleme (`S`)**, **CPI = 1.83**
  - `Optimizer = 1`: **10 çevrim**, **0 bekleme** (`LW` ile `ADD` arasına bağımsız komut yerleştirilir), **CPI = 1.67**

---

## 6. Sorun Giderme Rehberi

- **`x64` seçilirse `__asm` derleme hatası (`_M_IX86` kilidi):**
  - MSVC `x64` derleyicisi satır içi `__asm` bloklarını desteklemez. `src/ortak/turler.h` yanlış platformu derleme başında yakalar. Çözüm: Visual Studio'da platformu **`Win32`** yapın veya komut satırında `vcvars32.bat` / `build_x86.bat` kullanın.
- **Windows konsolunda Türkçe karakter / UTF-8 bozulması:**
  - Uygulama açılışta `SetConsoleOutputCP(CP_UTF8)` ve `SetConsoleCP(CP_UTF8)` çağırır. Eski Windows `cmd.exe` penceresinde yazı tipi desteklemiyorsa önce `chcp 65001` çalıştırın veya Windows Terminal kullanın.
- **Bozuk `.bin` dosyası veya `veri/yedek/` üzerinden kurtarma:**
  - `kalicilik_bin.cpp` yükleme sırasında önce geçici bellek tamponunda imza (`KDA1`), sürüm (`1`), tam dosya boyutu (eksik/fazla bayt reddi), üst sınır (`100000` kayıt) ve FNV-1a 32-bit checksum doğrulaması yapar; başarısız olursa mevcut belleği bozmaz.
  - Eski bir anlık görüntüye dönmek için `veri/yedek/kampus_dayanisma_YYYYMMDD_HHMMSS.bin` dosyalarından en güncel sağlam kopyayı `veri/kampus_dayanisma_bellek.bin` üzerine kopyalayın (son 5 yedek otomatik saklanır). Yarım kalmış `.tmp` dosyaları açılışta `sahipsizTmpTemizle()` ile otomatik silinir.
- **100.000 komut Watchdog koruması:**
  - KDA-32 işlemci ve boru hattı simülatöründe sonsuz döngüye giren programlar `WATCHDOG_LIMIT = 100000` adım/çevrim sınırında güvenle durdurulur ve program çökmeden `watchdogTetiklendi = true` bayrağıyla raporlanır.
