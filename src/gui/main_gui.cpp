#if defined(_DEBUG)
#define _CRTDBG_MAP_ALLOC
#include <crtdbg.h>
#endif

#include <objbase.h>
#include <string>

#include "gui_pencere.h"
#include "../kalicilik/kalicilik_bin.h"

namespace {

std::wstring ScreenshotKlasoruCoz(const std::wstring& cmd) {
    const std::wstring anahtar1 = L"--ekran-goruntusu";
    const std::wstring anahtar2 = L"--screenshot";
    std::size_t pos = cmd.find(anahtar1);
    std::size_t anahtarUz = anahtar1.size();
    if (pos == std::wstring::npos) {
        pos = cmd.find(anahtar2);
        anahtarUz = anahtar2.size();
    }
    if (pos == std::wstring::npos) {
        return L"";
    }
    std::size_t i = pos + anahtarUz;
    while (i < cmd.size() && (cmd[i] == L' ' || cmd[i] == L'\t')) {
        ++i;
    }
    if (i >= cmd.size()) {
        return L"build\\screenshots";
    }
    std::wstring yol;
    if (cmd[i] == L'"') {
        ++i;
        while (i < cmd.size() && cmd[i] != L'"') {
            yol.push_back(cmd[i++]);
        }
    } else {
        while (i < cmd.size() && cmd[i] != L' ' && cmd[i] != L'\t') {
            yol.push_back(cmd[i++]);
        }
    }
    return yol.empty() ? L"build\\screenshots" : yol;
}

} // namespace

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE /*hPrevInstance*/,
                   LPSTR /*lpCmdLine*/, int nCmdShow) {
#if defined(_DEBUG)
    _CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
#endif

    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    const HRESULT comHr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (FAILED(comHr)) {
        return 1;
    }

    bool tmpTemizlendi = false;
    kampus::kalicilik::sahipsizTmpTemizle(
        kampus::kalicilik::VARSAYILAN_BELLEK_YOLU, &tmpTemizlendi);

    int cikisKodu = 0;
    const wchar_t* hamCmd = GetCommandLineW();
    const std::wstring komutSatiri = (hamCmd != nullptr) ? std::wstring(hamCmd) : std::wstring();
    const std::wstring ssKlasor = ScreenshotKlasoruCoz(komutSatiri);
    if (!ssKlasor.empty()) {
        cikisKodu = gui::OffscreenRenderTest(ssKlasor);
    } else if (komutSatiri.find(L"--smoke") != std::wstring::npos) {
        cikisKodu = gui::OffscreenRenderTest(L"");
    } else {
        cikisKodu = gui::PencereCalistir(hInstance, nCmdShow);
    }

    CoUninitialize();
    return cikisKodu;
}
