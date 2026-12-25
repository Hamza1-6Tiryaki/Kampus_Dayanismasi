@echo off
rem Butun Win32 x86 hedefleri: Debug + Release. Testleri de calistirir. Python 3 gerekir.
rem Visual Studio ile derlemek icin KampusDayanisma.sln dosyasini Win32 olarak acin.
setlocal
cd /d "%~dp0"
python -X utf8 derle.py test || exit /b 1
python -X utf8 derle.py release || exit /b 1
echo [TAMAM] build\KampusDayanisma.exe, build\KampusDayanismaGUI.exe ve build\release\ hazir.
