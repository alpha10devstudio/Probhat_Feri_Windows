#pragma once

#include "CommonTypes.h"

#include <string>

namespace probhat_feri::settings {

// Platform abstraction for per-user Windows auto-start registration.
// On Windows, this maps strictly to HKCU\Software\Microsoft\Windows\CurrentVersion\Run
// (safe per-user mechanism, no admin escalation, never touched without user consent).
class IAutoStartBackend {
public:
    virtual ~IAutoStartBackend() = default;

    [[nodiscard]] virtual Status SetEnabled(bool enabled, const std::string& commandLine) = 0;
    [[nodiscard]] virtual Status IsEnabled(bool& outEnabled) const = 0;
};

class StartupManager {
public:
    static constexpr const char* kRunValueName = "ProbhatFeri";

    StartupManager();
    explicit StartupManager(IAutoStartBackend& backend);

    [[nodiscard]] static std::string GetCurrentExecutablePath();
    [[nodiscard]] static std::string BuildStartupCommand(const std::string& exePath);

    [[nodiscard]] Status SetAutoStartEnabled(bool enabled, const std::string& exePath = {});
    [[nodiscard]] Status IsAutoStartEnabled(bool& outEnabled) const;

private:
    IAutoStartBackend* backend_ = nullptr;
};

}  // namespace probhat_feri::settings
