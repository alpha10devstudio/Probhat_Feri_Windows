#ifdef _WIN32

#include "AppLifecycle.h"
#include "AppViewModel.h"
#include "Controller.h"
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
                      int) {
    // Section 13.3 & 13.5: Prevent duplicate process & duplicate Floating Bar instances.
    HANDLE mutex = CreateMutexW(nullptr, TRUE, L"Local\\ProbhatFeriSettingsAppMutex");
    if (mutex != nullptr && GetLastError() == ERROR_ALREADY_EXISTS) {
        if (HWND existing = FindWindowW(L"ProbhatFeriDesktopWindowClass", nullptr)) {
            PostMessageW(existing, probhat_feri::ui::DesktopWindow::GetActivateMessageId(), 0, 0);
        }
        CloseHandle(mutex);
        return 0;
    }

    INITCOMMONCONTROLSEX icc{};
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_STANDARD_CLASSES | ICC_WIN95_CLASSES;
    InitCommonControlsEx(&icc);

    probhat_feri::Controller mainController;
    probhat_feri::ui::AppViewModel viewModel;
    probhat_feri::ui::DesktopWindow* windowPtr = nullptr;

    probhat_feri::ui::AppLifecycle::Hooks hooks;
    hooks.initController = [&mainController]() {
        return mainController.Initialize();
    };
    hooks.prepareSelectedEngine = [&mainController](probhat_feri::EngineId selected) {
        if (selected == probhat_feri::EngineId::None) {
            return probhat_feri::Status::Ok();
        }
        mainController.GetStateManager().SetControllerState(
            probhat_feri::ControllerState::Ready);
        return probhat_feri::Status::Ok();
    };
    hooks.applyInterfaceMode = [&windowPtr](probhat_feri::settings::InterfaceMode mode) {
        if (windowPtr != nullptr) {
            windowPtr->ApplyInterfaceMode(mode);
        }
    };
    hooks.shutdownController = [&mainController]() {
        mainController.Shutdown();
    };

    probhat_feri::ui::AppLifecycle lifecycle(viewModel, std::move(hooks));

    // Section 13.1: Ordered startup — loads saved InterfaceMode (default: FloatingBar),
    // initializes Controller & Engine Manager, prepares engine, never auto-opens Main Window.
    const probhat_feri::Status startStatus = lifecycle.Start();
    if (!startStatus.IsOk()) {
        MessageBoxW(
            nullptr,
            L"PROBHAT FERI failed to initialize its controller. Please check installation.",
            L"PROBHAT FERI",
            MB_OK | MB_ICONERROR);
        if (mutex != nullptr) {
            ReleaseMutex(mutex);
            CloseHandle(mutex);
        }
        return 1;
    }

    probhat_feri::ui::DesktopWindow window(viewModel, lifecycle);
    windowPtr = &window;

    const int exitCode = window.CreateAndStart(hInstance)
                             ? window.RunMessageLoop()
                             : 1;

    lifecycle.Shutdown(false);
    windowPtr = nullptr;

    if (mutex != nullptr) {
        ReleaseMutex(mutex);
        CloseHandle(mutex);
    }
    return exitCode;
}

#endif  // _WIN32
