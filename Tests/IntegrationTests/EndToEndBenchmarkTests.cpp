#include "AppViewModel.h"
#include "../../Engines/Bijoy52/Composer.h"
#include "TSFIntegration.h"

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace {

int gFailures = 0;

void Expect(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "[FAIL] " << message << '\n';
        ++gFailures;
    }
}

using probhat_feri::CompositionFlushMode;
using probhat_feri::EngineId;
using probhat_feri::FontLicenseStatus;
using probhat_feri::HotkeyBinding;
using probhat_feri::HotkeyManager;
using probhat_feri::IHotkeyBackend;
using probhat_feri::InputEvent;
using probhat_feri::KeyEventType;
using probhat_feri::ModifierFlags;
using probhat_feri::OutputAction;
using probhat_feri::Status;
using probhat_feri::StatusCode;
using probhat_feri::bijoy::Composer;
using probhat_feri::ime::TSFIntegration;
using probhat_feri::ui::AppViewModel;

InputEvent MakeKey(std::uint32_t vk, ModifierFlags mods = ModifierFlags::None) {
    InputEvent ev;
    ev.virtualKey = vk;
    ev.modifiers = mods;
    ev.eventType = KeyEventType::KeyDown;
    return ev;
}

class SelectiveConflictBackend final : public IHotkeyBackend {
public:
    std::uint32_t blockedKey = 0;

    Status RegisterSystemHotkey(const HotkeyBinding& binding) override {
        if (binding.virtualKey == blockedKey) {
            return Status::MakeError(StatusCode::Conflict, "Occupied by external app.");
        }
        return Status::Ok();
    }

    void UnregisterSystemHotkey(EngineId) override {}
};

void TestBijoyZwjHasantaBackspaceFix() {
    // Cursor right after "র + ZWJ + ্" must delete both ZWJ and hasanta (2 units), leaving "র".
    Composer composer;
    std::u16string buf = u"\u09B0\u200D\u09CD";
    composer.ApplyBackspace(buf);
    Expect(buf == u"\u09B0",
           "Bijoy backspace right after র + ZWJ + ্ must leave clean র without orphan ZWJ.");
}

void TestHotkeyResetRollbackSafety() {
    SelectiveConflictBackend backend;
    HotkeyManager mgr(&backend);
    Expect(mgr.RegisterDefaultBindings().IsOk(), "RegisterDefaultBindings must succeed.");

    HotkeyBinding customProvat{
        EngineId::ProvatFeri, ModifierFlags::Ctrl | ModifierFlags::Shift, 'Q', "Ctrl + Shift + Q"};
    Expect(mgr.RebindHotkey(customProvat).IsOk(), "Custom rebind to Ctrl+Shift+Q must succeed.");

    // Simulate another Windows app grabbing Ctrl+Alt+P before user hits Reset Defaults.
    backend.blockedKey = HotkeyManager::kVirtualKeyP;
    Expect(mgr.ResetToDefaultBindings().code == StatusCode::Conflict,
           "ResetToDefaultBindings must report Conflict when default chord is occupied.");
    const auto* after = mgr.GetBinding(EngineId::ProvatFeri);
    Expect(after != nullptr && after->virtualKey == 'Q',
           "ResetToDefaultBindings must roll back to Ctrl+Shift+Q when reset fails.");
    Expect(mgr.HasBinding(EngineId::Bijoy52) && mgr.HasBinding(EngineId::English),
           "Rollback must preserve BIJOY 52 and ENGLISH shortcuts.");
}

void TestOversizedPreferencesFileRejected() {
    const std::filesystem::path tempDir =
        std::filesystem::temp_directory_path() / "probhat_feri_p11_test";
    std::error_code ec;
    std::filesystem::remove_all(tempDir, ec);
    std::filesystem::create_directories(tempDir, ec);
    const std::filesystem::path bigFile = tempDir / "huge.json";

    {
        std::ofstream out(bigFile, std::ios::binary | std::ios::trunc);
        const std::string chunk(65536, ' ');
        for (int i = 0; i < 18; ++i) {  // ~1.15 MiB > 1 MiB limit
            out.write(chunk.data(), static_cast<std::streamsize>(chunk.size()));
        }
    }

    probhat_feri::settings::UserPreferences prefs;
    const Status status =
        probhat_feri::settings::UserPreferences::LoadFromFile(bigFile.string(), prefs);
    Expect(status.code == StatusCode::InvalidArgument,
           "Preferences file exceeding 1 MiB limit must be rejected.");

    std::filesystem::remove_all(tempDir, ec);
}

void TestRapidSwitchStabilityAndIsolation() {
    TSFIntegration tsf;
    Expect(tsf.Initialize(EngineId::English, true).IsOk(),
           "TSFIntegration::Initialize must succeed.");

    // English pass-through fast path (cached pointer, no dynamic_cast).
    Expect(!tsf.ShouldEatKey(MakeKey('A')),
           "English pass-through mode must not eat plain letter keys.");
    Expect(tsf.ShouldEatKey(MakeKey('P', ModifierFlags::Ctrl | ModifierFlags::Alt)),
           "ShouldEatKey must eat Ctrl+Alt+P hotkey.");
    Expect(!tsf.ShouldEatKey(MakeKey('P', ModifierFlags::Ctrl | ModifierFlags::Alt | ModifierFlags::AltGr)),
           "ShouldEatKey must respect AltGr and not treat it as engine hotkey.");

    auto& ctrl = tsf.GetController();
    // 500 rapid switch cycles with live Bengali compositions in both engines.
    for (int i = 0; i < 500; ++i) {
        Expect(ctrl.SwitchEngine(EngineId::ProvatFeri, CompositionFlushMode::Commit).IsOk(),
               "Switch to PROBHAT FERI must succeed.");
        const auto pOut = ctrl.ProcessInput(MakeKey('K'));
        Expect(pOut.consumed && pOut.action == OutputAction::UpdateComposition,
               "PROBHAT FERI must compose keystroke cleanly.");

        const auto swB = ctrl.SwitchEngine(EngineId::Bijoy52, CompositionFlushMode::Commit);
        Expect(swB.IsOk() && swB.hadPendingComposition,
               "Switching out of PROBHAT FERI must report flushed pending composition.");

        const auto bOut = ctrl.ProcessInput(MakeKey('J'));
        Expect(bOut.consumed && bOut.action == OutputAction::UpdateComposition,
               "BIJOY 52 must compose keystroke independently.");

        const auto swE = ctrl.SwitchEngine(EngineId::English, CompositionFlushMode::Cancel);
        Expect(swE.IsOk() && swE.hadPendingComposition,
               "Switching out of BIJOY 52 must cancel/clear pending composition.");

        const auto eOut = ctrl.ProcessInput(MakeKey('A'));
        Expect(!eOut.consumed,
               "English pass-through must never inherit Bengali composition.");
    }

    // End-to-end ViewModel + Font licensing integrity check.
    AppViewModel vm;
    Expect(!vm.GetAppInfo().fontBinariesBundled,
           "Release audit must confirm unauthorized font binaries are not bundled.");
    Expect(vm.GetFontPreview(EngineId::Bijoy52).licenseStatus == FontLicenseStatus::Restricted,
           "SutonnyMJ must remain marked Restricted.");
    Expect(vm.SetEngineFont(EngineId::ProvatFeri, "Hind Siliguri").IsOk(),
           "Setting PROBHAT FERI font must succeed.");
    Expect(vm.GetFontPreview(EngineId::Bijoy52).selectedFont == "SutonnyMJ",
           "Engine font collections must remain strictly isolated.");

    tsf.Shutdown();
}

void RunPerformanceBenchmarks() {
    TSFIntegration tsf;
    Expect(tsf.Initialize(EngineId::English, true).IsOk(),
           "TSFIntegration::Initialize for benchmark must succeed.");

    // Benchmark 1: 50,000 English pass-through ShouldEatKey checks.
    constexpr int kEatChecks = 50000;
    const InputEvent plainA = MakeKey('A');
    int eatenCount = 0;
    const auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < kEatChecks; ++i) {
        if (tsf.ShouldEatKey(plainA)) {
            ++eatenCount;
        }
    }
    const auto t1 = std::chrono::steady_clock::now();
    const double eatUs =
        std::chrono::duration<double, std::micro>(t1 - t0).count() / kEatChecks;
    Expect(eatenCount == 0, "Zero plain keys should be eaten in English pass-through.");

    // Benchmark 2: 20,000 composed Bengali keystrokes (10k PROBHAT FERI + 10k BIJOY 52).
    auto& ctrl = tsf.GetController();
    constexpr int kKeysPerEngine = 10000;
    Expect(ctrl.SwitchEngine(EngineId::ProvatFeri).IsOk(), "Switch to PROBHAT FERI.");
    const auto pStart = std::chrono::steady_clock::now();
    for (int i = 0; i < kKeysPerEngine; ++i) {
        const std::uint32_t vk = (i % 6 == 5) ? 0x20u : ('A' + static_cast<std::uint32_t>(i % 20));
        (void)ctrl.ProcessInput(MakeKey(vk));
    }
    const auto pEnd = std::chrono::steady_clock::now();
    const double provatUs =
        std::chrono::duration<double, std::micro>(pEnd - pStart).count() / kKeysPerEngine;

    Expect(ctrl.SwitchEngine(EngineId::Bijoy52).IsOk(), "Switch to BIJOY 52.");
    const auto bStart = std::chrono::steady_clock::now();
    for (int i = 0; i < kKeysPerEngine; ++i) {
        const std::uint32_t vk = (i % 6 == 5) ? 0x20u : ('A' + static_cast<std::uint32_t>(i % 20));
        (void)ctrl.ProcessInput(MakeKey(vk));
    }
    const auto bEnd = std::chrono::steady_clock::now();
    const double bijoyUs =
        std::chrono::duration<double, std::micro>(bEnd - bStart).count() / kKeysPerEngine;

    std::cout << "[BENCH] ShouldEatKey (English pass-through): " << eatUs << " us/key\n";
    std::cout << "[BENCH] PROBHAT FERI ProcessInput: " << provatUs << " us/key\n";
    std::cout << "[BENCH] BIJOY 52 ProcessInput: " << bijoyUs << " us/key\n";

    // Generous regression guard so slow CI VMs never flake while catching pathological regressions.
    Expect(eatUs < 50.0, "ShouldEatKey latency exceeded 50 us/key.");
    Expect(provatUs < 500.0, "PROBHAT FERI latency exceeded 500 us/key.");
    Expect(bijoyUs < 500.0, "BIJOY 52 latency exceeded 500 us/key.");

    tsf.Shutdown();
}

}  // namespace

int main() {
    TestBijoyZwjHasantaBackspaceFix();
    TestHotkeyResetRollbackSafety();
    TestOversizedPreferencesFileRejected();
    TestRapidSwitchStabilityAndIsolation();
    RunPerformanceBenchmarks();

    if (gFailures != 0) {
        std::cerr << "EndToEndBenchmarkTests failed with " << gFailures << " error(s).\n";
        return 1;
    }
    std::cout << "EndToEndBenchmarkTests passed (0 failures).\n";
    return 0;
}
