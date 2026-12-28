#include "HotkeyManager.h"
#include "TSFIntegration.h"
#include "Win32HotkeyBackend.h"

#include <iostream>
#include <string>
#include <vector>

namespace {

using namespace probhat_feri;
using namespace probhat_feri::ime;

int g_failures = 0;

void Expect(bool condition, const char* description) {
    if (!condition) {
        std::cerr << "[FAIL] " << description << '\n';
        ++g_failures;
    }
}

class MockOsHotkeyBackend final : public IHotkeyBackend {
public:
    void SetOccupiedChord(std::uint32_t vk, ModifierFlags mods) {
        occupiedVk_ = vk;
        occupiedMods_ = HotkeyManager::NormalizeChordModifiers(mods);
        hasOccupied_ = true;
    }

    Status RegisterSystemHotkey(const HotkeyBinding& binding) override {
        if (hasOccupied_ && binding.virtualKey == occupiedVk_ &&
            HotkeyManager::NormalizeChordModifiers(binding.modifiers) == occupiedMods_) {
            return Status::MakeError(StatusCode::Conflict, "Occupied by mock OS");
        }
        for (const auto& [eng, existing] : active_) {
            if (eng == binding.targetEngine || HotkeyManager::SameChord(existing, binding)) {
                return Status::MakeError(StatusCode::Conflict, "Duplicate mock OS registration");
            }
        }
        active_.emplace(binding.targetEngine, binding);
        return Status::Ok();
    }

    void UnregisterSystemHotkey(EngineId targetEngine) override {
        active_.erase(targetEngine);
    }

    bool IsRegistered(EngineId engine) const noexcept {
        return active_.contains(engine);
    }

    const HotkeyBinding* GetRegistered(EngineId engine) const noexcept {
        const auto it = active_.find(engine);
        return (it != active_.end()) ? &it->second : nullptr;
    }

private:
    std::map<EngineId, HotkeyBinding> active_;
    std::uint32_t occupiedVk_ = 0;
    ModifierFlags occupiedMods_ = ModifierFlags::None;
    bool hasOccupied_ = false;
};

InputEvent MakeChord(std::uint32_t vk,
                     bool ctrl,
                     bool alt,
                     bool rightAltAsAltGr = false,
                     bool shift = false) {
    KeySnapshot snap;
    snap.virtualKey = vk;
    snap.isKeyDown = true;
    snap.leftCtrlDown = ctrl;
    snap.leftAltDown = alt && !rightAltAsAltGr;
    snap.rightAltDown = alt && rightAltAsAltGr;
    snap.shiftDown = shift;
    return BuildInputEvent(snap);
}

void TestRepeatedSwitchingAndZeroCompositionLeak() {
    TSFIntegration integration;
    Expect(integration.Initialize(EngineId::English, true).IsOk(),
           "TSFIntegration initializes with all 3 real engines");

    Controller& controller = integration.GetController();
    EngineManager& engines = controller.GetEngineManager();
    Expect(engines.GetEngineCount() == 3u, "Exactly 3 engines registered");
    Expect(integration.GetActiveEngineDisplayNameUtf16() == u"English",
           "Initial display name is English");

    const InputEvent toProvat = MakeChord(HotkeyManager::kVirtualKeyP, true, true);
    const InputEvent toBijoy = MakeChord(HotkeyManager::kVirtualKeyB, true, true);
    const InputEvent toEnglish = MakeChord(HotkeyManager::kVirtualKeyE, true, true);

    // 120 repeated switching cycles with unfinished Bengali compositions mid-word.
    for (int i = 0; i < 120; ++i) {
        // Switch -> PROBHAT FERI
        OutputEvent out = controller.ProcessInput(toProvat);
        Expect(out.consumed && integration.GetActiveEngineId() == EngineId::ProvatFeri,
               "Cycle switch to PROBHAT FERI");
        Expect(integration.GetActiveEngineDisplayNameUtf16() == u"প্রভাতফেরী",
               "PROBHAT FERI display name");

        // Start unfinished pre-kar composition in PROBHAT FERI: D (ি) + J (ক) -> কি
        (void)controller.ProcessInput(MakeChord('D', false, false));
        out = controller.ProcessInput(MakeChord('J', false, false));
        Expect(out.compositionText == u"কি", "PROBHAT FERI pending composition is কি");

        // Verify strictly 1 engine is Active.
        int activeCount = 0;
        for (EngineId id : engines.GetRegisteredEngineIds()) {
            if (engines.FindEngine(id)->GetState() == EngineState::Active) {
                ++activeCount;
            }
        }
        Expect(activeCount == 1, "Exactly one engine Active during PROBHAT FERI typing");

        // Switch -> BIJOY 52 (must flush PROBHAT FERI কি without leaking)
        out = controller.ProcessInput(toBijoy);
        Expect(out.consumed && integration.GetActiveEngineId() == EngineId::Bijoy52,
               "Cycle switch to BIJOY 52");
        Expect(out.commitText == u"কি", "PROBHAT FERI pending কি flushed on switch");
        Expect(!engines.FindEngine(EngineId::ProvatFeri)->HasPendingComposition(),
               "PROBHAT FERI buffer cleared after switch");
        Expect(!engines.FindEngine(EngineId::Bijoy52)->HasPendingComposition(),
               "BIJOY 52 starts with clean empty buffer");

        // Start unfinished pre-kar + link composition in BIJOY 52: D (ি) + J (ক) + G (্) -> ক্ি
        (void)controller.ProcessInput(MakeChord('D', false, false));
        (void)controller.ProcessInput(MakeChord('J', false, false));
        out = controller.ProcessInput(MakeChord('G', false, false));
        Expect(out.compositionText == u"ক\u09CD\u09BF", "BIJOY 52 pending composition is ক্ি");

        // Switch -> ENGLISH (must flush BIJOY 52 ক্ি without leaking)
        out = controller.ProcessInput(toEnglish);
        Expect(out.consumed && integration.GetActiveEngineId() == EngineId::English,
               "Cycle switch to ENGLISH");
        Expect(out.commitText == u"ক\u09CD\u09BF", "BIJOY 52 pending ক্ি flushed on switch");
        Expect(!engines.FindEngine(EngineId::Bijoy52)->HasPendingComposition(),
               "BIJOY 52 buffer cleared after switch");
        Expect(!engines.FindEngine(EngineId::English)->HasPendingComposition(),
               "ENGLISH has no composition buffer");
    }

    integration.Shutdown();
}

void TestAltGrSafetyAcrossAllShortcuts() {
    TSFIntegration integration;
    Expect(integration.Initialize(EngineId::English, true).IsOk(), "Initialize TSFIntegration");

    // LCtrl + RAlt simulates AltGr on international keyboards; must NOT switch engines.
    const std::uint32_t shortcutKeys[] = {
        HotkeyManager::kVirtualKeyP,
        HotkeyManager::kVirtualKeyB,
        HotkeyManager::kVirtualKeyE,
    };
    for (std::uint32_t vk : shortcutKeys) {
        const InputEvent altGrChord = MakeChord(vk, true, true, true);
        Expect(altGrChord.IsAltGrPressed(), "LCtrl+RAlt detected as AltGr");
        Expect(!integration.ShouldEatKey(altGrChord), "ShouldEatKey ignores AltGr shortcut chord");
        const OutputEvent out = integration.GetController().ProcessInput(altGrChord);
        Expect(!out.consumed && integration.GetActiveEngineId() == EngineId::English,
               "AltGr chord never triggers engine switching");
    }

    integration.Shutdown();
}

void TestHotkeyRebindConflictRollbackAndDefaults() {
    MockOsHotkeyBackend backend;
    HotkeyManager manager(&backend);

    Expect(manager.RegisterDefaultBindings().IsOk(), "Register default bindings on mock backend");
    Expect(backend.IsRegistered(EngineId::ProvatFeri) &&
               backend.IsRegistered(EngineId::Bijoy52) &&
               backend.IsRegistered(EngineId::English),
           "All 3 defaults registered on OS backend");

    // Default bindings match final requirements exactly.
    Expect(HotkeyManager::GetDefaultBinding(EngineId::ProvatFeri).displayText == "Ctrl + Alt + P",
           "PROBHAT FERI default is Ctrl + Alt + P");
    Expect(HotkeyManager::GetDefaultBinding(EngineId::Bijoy52).displayText == "Ctrl + Alt + B",
           "BIJOY 52 default is Ctrl + Alt + B");
    Expect(HotkeyManager::GetDefaultBinding(EngineId::English).displayText == "Ctrl + Alt + E",
           "ENGLISH default is Ctrl + Alt + E");

    const ModifierFlags ctrlAlt = ModifierFlags::Ctrl | ModifierFlags::Alt;
    const ModifierFlags ctrlShift = ModifierFlags::Ctrl | ModifierFlags::Shift;

    // Rebinding to another engine's chord fails with Conflict and preserves original binding.
    const Status conflictSelf = manager.RebindHotkey(
        HotkeyBinding{EngineId::Bijoy52, ctrlAlt, HotkeyManager::kVirtualKeyP, "Ctrl + Alt + P"});
    Expect(conflictSelf.code == StatusCode::Conflict, "Conflict with another engine rejected");
    Expect(manager.GetBinding(EngineId::Bijoy52)->virtualKey == HotkeyManager::kVirtualKeyB,
           "Original Bijoy52 binding preserved after conflict");

    // Rebinding to an OS-occupied shortcut rolls back old binding cleanly!
    backend.SetOccupiedChord(0x51u, ctrlShift);
    const Status conflictOs = manager.RebindHotkey(
        HotkeyBinding{EngineId::Bijoy52, ctrlShift, 0x51u, "Ctrl + Shift + Q"});
    Expect(conflictOs.code == StatusCode::Conflict, "OS-occupied shortcut returns Conflict");
    Expect(manager.GetBinding(EngineId::Bijoy52)->virtualKey == HotkeyManager::kVirtualKeyB,
           "Original Bijoy52 binding preserved after OS failure");
    Expect(backend.IsRegistered(EngineId::Bijoy52) &&
               backend.GetRegistered(EngineId::Bijoy52)->virtualKey == HotkeyManager::kVirtualKeyB,
           "OS backend rolled back to original Bijoy52 shortcut");

    // Valid custom rebind succeeds.
    const Status okRebind = manager.RebindHotkey(
        HotkeyBinding{EngineId::Bijoy52, ctrlShift, 0x59u, "Ctrl + Shift + Y"});
    Expect(okRebind.IsOk(), "Valid custom rebind succeeds");
    Expect(manager.GetBinding(EngineId::Bijoy52)->virtualKey == 0x59u,
           "Bijoy52 now bound to custom chord");

    // ResetToDefaultBindings restores all 3 official shortcuts.
    Expect(manager.ResetToDefaultBindings().IsOk(), "ResetToDefaultBindings succeeds");
    Expect(manager.GetBinding(EngineId::Bijoy52)->virtualKey == HotkeyManager::kVirtualKeyB,
           "Bijoy52 restored to default Ctrl + Alt + B");
}

void TestWin32HotkeyBackendHelpers() {
    const std::uint32_t mods = Win32HotkeyBackend::ToWin32Modifiers(
        ModifierFlags::Ctrl | ModifierFlags::Alt, true);
    Expect(mods == (0x0001u | 0x0002u | 0x4000u),
           "Ctrl+Alt maps to MOD_ALT | MOD_CONTROL | MOD_NOREPEAT");

    Expect(Win32HotkeyBackend::EngineIdFromWin32HotkeyId(
               Win32HotkeyBackend::GetWin32HotkeyId(EngineId::ProvatFeri)) ==
               EngineId::ProvatFeri,
           "ProvatFeri Win32 hotkey ID round-trips");
    Expect(Win32HotkeyBackend::EngineIdFromWin32HotkeyId(
               Win32HotkeyBackend::GetWin32HotkeyId(EngineId::Bijoy52)) ==
               EngineId::Bijoy52,
           "Bijoy52 Win32 hotkey ID round-trips");
    Expect(Win32HotkeyBackend::EngineIdFromWin32HotkeyId(
               Win32HotkeyBackend::GetWin32HotkeyId(EngineId::English)) ==
               EngineId::English,
           "English Win32 hotkey ID round-trips");
    Expect(Win32HotkeyBackend::EngineIdFromWin32HotkeyId(9999) == EngineId::None,
           "Unknown Win32 hotkey ID returns None");
}

void TestShouldEatKeyPerEngine() {
    TSFIntegration integration;
    Expect(integration.Initialize(EngineId::English, true).IsOk(), "Initialize TSFIntegration");

    const InputEvent letterA = MakeChord('A', false, false);
    const InputEvent ctrlS = MakeChord('S', true, false);

    Expect(!integration.ShouldEatKey(letterA), "English pass-through leaves A untouched");
    Expect(!integration.ShouldEatKey(ctrlS), "Ctrl+S preserved in English");

    Expect(integration.GetController().SwitchEngine(EngineId::ProvatFeri).IsOk(),
           "Switch to ProvatFeri");
    Expect(integration.ShouldEatKey(letterA), "ProvatFeri eats A");
    Expect(!integration.ShouldEatKey(ctrlS), "Ctrl+S preserved in ProvatFeri");

    Expect(integration.GetController().SwitchEngine(EngineId::Bijoy52).IsOk(),
           "Switch to Bijoy52");
    Expect(integration.ShouldEatKey(letterA), "Bijoy52 eats A");
    Expect(!integration.ShouldEatKey(ctrlS), "Ctrl+S preserved in Bijoy52");

    // Verify Activate -> Shutdown -> Activate idempotency.
    integration.Shutdown();
    Expect(integration.Initialize(EngineId::English, true).IsOk(),
           "Re-initializing TSFIntegration after Shutdown succeeds cleanly");
    Expect(integration.GetController().GetEngineManager().GetEngineCount() == 3u,
           "Re-initialize does not duplicate engines");
    integration.Shutdown();
}

}  // namespace

int main() {
    TestRepeatedSwitchingAndZeroCompositionLeak();
    TestAltGrSafetyAcrossAllShortcuts();
    TestHotkeyRebindConflictRollbackAndDefaults();
    TestWin32HotkeyBackendHelpers();
    TestShouldEatKeyPerEngine();

    if (g_failures == 0) {
        std::cout << "[PASS] EngineSwitchingTests (0 failures)\n";
        return 0;
    }

    std::cerr << "[FAIL] EngineSwitchingTests (" << g_failures << " failure(s))\n";
    return 1;
}
