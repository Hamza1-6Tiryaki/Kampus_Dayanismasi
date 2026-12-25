@echo off
setlocal EnableExtensions

set "VCVARS=C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars32.bat"
if not exist "%VCVARS%" (
    echo [HATA] vcvars32.bat bulunamadi: %VCVARS%
    exit /b 1
)

call "%VCVARS%" >nul
if errorlevel 1 (
    echo [HATA] MSVC Win32 ortami baslatilamadi.
    exit /b 1
)

if not exist build\obj_app      mkdir build\obj_app
if not exist build\obj_asm      mkdir build\obj_asm
if not exist build\obj_vy       mkdir build\obj_vy
if not exist build\obj_kl       mkdir build\obj_kl
if not exist build\obj_opt      mkdir build\obj_opt
if not exist build\obj_pipe     mkdir build\obj_pipe
if not exist build\obj_kabul    mkdir build\obj_kabul
if not exist build\release      mkdir build\release
if not exist build\obj_rel      mkdir build\obj_rel
if not exist build\obj_gui_dbg  mkdir build\obj_gui_dbg
if not exist build\obj_gui_rel  mkdir build\obj_gui_rel

set "ORTAK_ASM=src\asm_cekirdek\paket_asm.cpp src\asm_cekirdek\boole_asm.cpp src\asm_cekirdek\oncelik_asm.cpp src\asm_cekirdek\mux_sayac_asm.cpp src\asm_cekirdek\onbellek_l1.cpp"
set "ORTAK_VY=src\veri_yapilari\bagli_listeler.cpp src\veri_yapilari\agaclar.cpp src\veri_yapilari\max_heap.cpp src\veri_yapilari\kampus_grafi.cpp"
set "ORTAK_KL=src\kalicilik\kalicilik_bin.cpp src\log\sistem_gunlugu.cpp"
set "ORTAK_KDA=src\kda32\islemci.cpp src\kda32\cevirici.cpp src\kda32\hazard_opt.cpp src\kda32\boru_hatti.cpp"
set "ORTAK_UYG=src\uygulama\kontrol_birimi.cpp src\uygulama\menuler.cpp src\uygulama\demo_sunum.cpp"
set "ORTAK_GUI_UYG=src\uygulama\kontrol_birimi.cpp src\uygulama\demo_sunum.cpp"
set "ORTAK_GUI=src\gui\gui_durum.cpp src\gui\gui_pencere.cpp src\gui\ekran_paket_boole.cpp src\gui\ekran_graf_veri.cpp src\gui\ekran_kda32.cpp src\gui\ekran_ogrenci_akis.cpp src\gui\ekran_ogrenci_form.cpp src\gui\main_gui.cpp"
set "GUI_LIBS=d2d1.lib dwrite.lib dwmapi.lib windowscodecs.lib ole32.lib user32.lib gdi32.lib"
set "CL_FLAGS=/nologo /utf-8 /std:c++17 /W4 /EHsc /Od /Z7 /Isrc"

echo [1/10] KampusDayanisma.exe Debug Win32 x86 derleniyor...
cl.exe %CL_FLAGS% /MTd /D_DEBUG /Fe:build\KampusDayanisma.exe /Fo:build\obj_app\ ^
    %ORTAK_ASM% %ORTAK_VY% %ORTAK_KL% %ORTAK_KDA% %ORTAK_UYG% src\main.cpp
if errorlevel 1 (
    echo [HATA] KampusDayanisma.exe Debug derlemesi basarisiz.
    exit /b 1
)

echo [2/10] test_faz1_agy.exe derleniyor...
cl.exe %CL_FLAGS% /Fe:build\test_faz1_agy.exe /Fo:build\obj_asm\ ^
    %ORTAK_ASM% test\test_faz1_agy.cpp
if errorlevel 1 (
    echo [HATA] test_faz1_agy.exe derlemesi basarisiz.
    exit /b 1
)

echo [3/10] test_veri_yapilari.exe derleniyor...
cl.exe %CL_FLAGS% /Fe:build\test_veri_yapilari.exe /Fo:build\obj_vy\ ^
    %ORTAK_VY% test\test_veri_yapilari.cpp
if errorlevel 1 (
    echo [HATA] test_veri_yapilari.exe derlemesi basarisiz.
    exit /b 1
)

echo [4/10] test_kalicilik_log.exe derleniyor...
cl.exe %CL_FLAGS% /Fe:build\test_kalicilik_log.exe /Fo:build\obj_kl\ ^
    %ORTAK_KL% test\test_kalicilik_log.cpp
if errorlevel 1 (
    echo [HATA] test_kalicilik_log.exe derlemesi basarisiz.
    exit /b 1
)

echo [5/10] test_derleyici_opt.exe derleniyor...
cl.exe %CL_FLAGS% /Fe:build\test_derleyici_opt.exe /Fo:build\obj_opt\ ^
    src\kda32\islemci.cpp src\kda32\cevirici.cpp src\kda32\hazard_opt.cpp test\test_derleyici_opt.cpp
if errorlevel 1 (
    echo [HATA] test_derleyici_opt.exe derlemesi basarisiz.
    exit /b 1
)

echo [6/10] test_pipeline.exe derleniyor...
cl.exe %CL_FLAGS% /Fe:build\test_pipeline.exe /Fo:build\obj_pipe\ ^
    src\kda32\islemci.cpp src\kda32\boru_hatti.cpp test\test_pipeline.cpp
if errorlevel 1 (
    echo [HATA] test_pipeline.exe derlemesi basarisiz.
    exit /b 1
)

if exist test\test_kabul.cpp (
    echo [7/10] test_kabul.exe derleniyor...
    cl.exe %CL_FLAGS% /MTd /D_DEBUG /Fe:build\test_kabul.exe /Fo:build\obj_kabul\ ^
        %ORTAK_ASM% %ORTAK_VY% %ORTAK_KL% %ORTAK_KDA% test\test_kabul.cpp
    if errorlevel 1 (
        echo [HATA] test_kabul.exe derlemesi basarisiz.
        exit /b 1
    )
) else (
    echo [7/10] test\test_kabul.cpp henuz yok, atlandi.
)

echo [8/10] build\release\KampusDayanisma.exe Release /O2 /MT derleniyor...
cl.exe /nologo /utf-8 /O2 /MT /std:c++17 /W4 /EHsc /GS /DNDEBUG /Isrc ^
    /Fe:build\release\KampusDayanisma.exe /Fo:build\obj_rel\ ^
    %ORTAK_ASM% %ORTAK_VY% %ORTAK_KL% %ORTAK_KDA% %ORTAK_UYG% src\main.cpp ^
    /link /SAFESEH /NXCOMPAT /OPT:REF
if errorlevel 1 (
    echo [HATA] KampusDayanisma.exe Release derlemesi basarisiz.
    exit /b 1
)

if exist src\gui\ekran_paket_boole.cpp if exist src\gui\ekran_graf_veri.cpp if exist src\gui\ekran_kda32.cpp if exist src\gui\ekran_ogrenci_akis.cpp if exist src\gui\ekran_ogrenci_form.cpp (
    echo [9/10] build\KampusDayanismaGUI.exe Debug Win32 x86 Direct2D derleniyor...
    cl.exe %CL_FLAGS% /MTd /D_DEBUG /Fe:build\KampusDayanismaGUI.exe /Fo:build\obj_gui_dbg\ ^
        %ORTAK_ASM% %ORTAK_VY% %ORTAK_KL% %ORTAK_KDA% %ORTAK_GUI_UYG% %ORTAK_GUI% ^
        /link /SUBSYSTEM:WINDOWS %GUI_LIBS%
    if errorlevel 1 (
        echo [HATA] KampusDayanismaGUI.exe Debug derlemesi basarisiz.
        exit /b 1
    )

    echo [10/10] build\release\KampusDayanismaGUI.exe Release /O2 /MT Direct2D derleniyor...
    cl.exe /nologo /utf-8 /O2 /MT /std:c++17 /W4 /EHsc /GS /DNDEBUG /Isrc ^
        /Fe:build\release\KampusDayanismaGUI.exe /Fo:build\obj_gui_rel\ ^
        %ORTAK_ASM% %ORTAK_VY% %ORTAK_KL% %ORTAK_KDA% %ORTAK_GUI_UYG% %ORTAK_GUI% ^
        /link /SUBSYSTEM:WINDOWS /SAFESEH /NXCOMPAT /OPT:REF %GUI_LIBS%
    if errorlevel 1 (
        echo [HATA] KampusDayanismaGUI.exe Release derlemesi basarisiz.
        exit /b 1
    )
) else (
    echo [9-10/10] GUI ekran modulleri henuz tamamlanmadi, atlandi.
)

echo [TAMAM] Tum Win32 x86 Debug + Release hedefleri build\ altinda hazir.
exit /b 0
