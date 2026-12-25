#if defined(_DEBUG)
#define _CRTDBG_MAP_ALLOC
#include <crtdbg.h>
#endif

#include <objbase.h>
#include <string>

#include "gui_pencere.h"
#include "../kalicilik/kalicilik_bin.h"

namespace {

std::wstring ScreenshotKlasoruCoz(const std::string& cmd) {
    const std::string anahtar = "--screenshot";
    const std::size_t pos = cmd.find(anahtar);
    if (pos == std::string::npos) {
        return L"";
    }
    std::size_t i = pos + anahtar.size();
    while (i < cmd.size() && (cmd[i] == ' ' || cmd[i] == '\t')) {
        ++i;
    }
    if (i >= cmd.size()) {
        return L"build\\screenshots";
    }
    std::string yol;
    if (cmd[i] == '"') {
        ++i;
        while (i < cmd.size() && cmd[i] != '"') {
            yol.push_back(cmd[i++]);
        }
    } else {
        while (i < cmd.size() && cmd[i] != ' ' && cmd[i] != '\t') {
            yol.push_back(cmd[i++]);
        }
    }
    return yol.empty() ? L"build\\screenshots" : gui::Utf8ToWide(yol);
}

} // namespace

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE /*hPrevInstance*/,
                   LPSTR lpCmdLine, int nCmdShow) {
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
    const std::string komutSatiri = (lpCmdLine != nullptr) ? std::string(lpCmdLine) : std::string();
    const std::wstring ssKlasor = ScreenshotKlasoruCoz(komutSatiri);
    if (!ssKlasor.empty()) {
        cikisKodu = gui::OffscreenRenderTest(ssKlasor);
    } else if (komutSatiri.find("--smoke") != std::string::npos) {
        cikisKodu = gui::OffscreenRenderTest(L"");
    } else {
        cikisKodu = gui::PencereCalistir(hInstance, nCmdShow);
    }

    CoUninitialize();
    return cikisKodu;
}
