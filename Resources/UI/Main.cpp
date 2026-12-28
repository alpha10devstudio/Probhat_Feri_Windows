#ifdef _WIN32

#include "AppViewModel.h"
#include "DesktopWindow.h"

#include <windows.h>
#include <commctrl.h>

#ifdef _MSC_VER
#pragma comment(linker, \
    "\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' " \
    "version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
#endif

int APIENTRY wWinMain(HINSTANCE hInstance,
                      HINSTANCE,
                      LPWSTR,
                      int nCmdShow) {
    HANDLE mutex = CreateMutexW(nullptr, TRUE, L"Local\\ProbhatFeriSettingsAppMutex");
    if (mutex != nullptr && GetLastError() == ERROR_ALREADY_EXISTS) {
        if (HWND existing = FindWindowW(L"ProbhatFeriDesktopWindowClass", nullptr)) {
            ShowWindow(existing, SW_RESTORE);
            SetForegroundWindow(existing);
        }
        CloseHandle(mutex);
        return 0;
    }

    INITCOMMONCONTROLSEX icc{};
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_STANDARD_CLASSES | ICC_WIN95_CLASSES;
    InitCommonControlsEx(&icc);

    probhat_feri::ui::AppViewModel viewModel;
    // Load saved preferences and scan installed Windows fonts before displaying the window.
    (void)viewModel.LoadPreferences();
    (void)viewModel.RefreshFonts();

    probhat_feri::ui::DesktopWindow window(viewModel);
    const int exitCode = window.CreateAndShow(hInstance, nCmdShow)
                             ? window.RunMessageLoop()
                             : 1;

    if (mutex != nullptr) {
        ReleaseMutex(mutex);
        CloseHandle(mutex);
    }
    return exitCode;
}

#endif  // _WIN32
