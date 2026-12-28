#include "Composer.h"
#include "Controller.h"
#include "KeyMapping.h"
#include "ProvatConfig.h"
#include "ProvatEngine.h"

#include <iostream>
#include <memory>
#include <string>
#include <string_view>

namespace {

using namespace probhat_feri;
using namespace probhat_feri::provat;

int g_failures = 0;

void Expect(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "[FAIL] " << message << '\n';
        ++g_failures;
    }
}

std::u16string ApplyCompose(const Composer& composer,
                            const std::u16string& before,
                            std::u16string_view nextInput) {
    const ComposeResult result = composer.ComposeBengaliInput(before, nextInput);
    Expect(result.deleteBefore <= before.size(), "deleteBefore must not exceed before.size()");
    std::u16string out = before.substr(0, before.size() - result.deleteBefore);
    out.append(result.commitText);
    return out;
}

std::u16string TypeSequence(const Composer& composer,
                            std::initializer_list<std::u16string_view> inputs) {
    std::u16string buffer;
    for (std::u16string_view item : inputs) {
        buffer = ApplyCompose(composer, buffer, item);
    }
    return buffer;
}

InputEvent MakeKey(std::uint32_t vk, ModifierFlags mods = ModifierFlags::None) {
    InputEvent event;
    event.virtualKey = vk;
    event.eventType = KeyEventType::KeyDown;
    event.modifiers = mods;
    return event;
}

class StubEngine final : public IEngine {
public:
    explicit StubEngine(EngineId id) : id_(id) {
        metadata_.id = id;
        metadata_.englishName = std::string(EngineIdToEnglishName(id));
        metadata_.displayNameUtf16 = std::u16string(EngineIdToDisplayNameUtf16(id));
        metadata_.languageTag = (id == EngineId::English) ? "en-US" : "bn-BD";
        metadata_.defaultEncoding = (id == EngineId::Bijoy52)
                                        ? EncodingType::BijoyLegacyAnsi
                                        : EncodingType::UnicodeUtf16;
        metadata_.version = "0.1.0";
    }

    EngineId GetId() const noexcept override { return id_; }
    const EngineMetadata& GetMetadata() const noexcept override { return metadata_; }
    EngineState GetState() const noexcept override { return state_; }

    Status Initialize() override {
        state_ = EngineState::Initialized;
        return Status::Ok();
    }

    Status Activate() override {
        state_ = EngineState::Active;
        return Status::Ok();
    }

    Status Deactivate() override {
        state_ = EngineState::Inactive;
        return Status::Ok();
    }

    OutputEvent ProcessKey(const InputEvent& input) override {
        if (!input.IsKeyDown()) {
            return OutputEvent::PassThrough();
        }
        return OutputEvent::PassThrough();
    }

    OutputEvent FlushComposition(CompositionFlushMode) override {
        return OutputEvent::PassThrough();
    }

    bool HasPendingComposition() const noexcept override { return false; }
    std::u16string GetPendingComposition() const override { return {}; }
    void ResetState() override {}

private:
    EngineId id_;
    EngineMetadata metadata_{};
    EngineState state_ = EngineState::Uninitialized;
};

void TestKeyMappings() {
    const auto& alpha = KeyMapping::GetAlphaMappings();
    Expect(alpha.size() == 26u, "All 26 alpha keys must be mapped");

    // Verify all 4 keys explicitly flagged under review in Android source stay unverified.
    const std::uint32_t unverifiedKeys[] = {0x51u, 0x57u, 0x50u, 0x46u};  // Q, W, P, F
    for (std::uint32_t vk : unverifiedKeys) {
        const BanglaKeyEntry* entry = KeyMapping::FindAlphaEntry(vk);
        Expect(entry != nullptr, "Unverified key entry must exist");
        if (entry != nullptr) {
            Expect(!entry->verified, "Android under-review keys must stay verified == false");
        }
    }

    int verifiedCount = 0;
    for (const auto& entry : alpha) {
        Expect(!entry.baseText.empty(), "Alpha key baseText must be non-empty");
        Expect(!entry.shiftText.empty(), "Alpha key shiftText must be non-empty");
        if (entry.verified) {
            ++verifiedCount;
        }
    }
    Expect(verifiedCount == 22, "Exactly 22 alpha keys should be marked verified");

    // Spot-check key mappings from ProbhatBanglaLayout.kt
    Expect(KeyMapping::MapVirtualKey('Q', false) == u"ঙ", "KeyQ base -> ঙ");
    Expect(KeyMapping::MapVirtualKey('Q', true) == u"ং", "KeyQ shift -> ং");
    Expect(KeyMapping::MapVirtualKey('W', false) == u"য", "KeyW base -> য");
    Expect(KeyMapping::MapVirtualKey('W', true) == u"য়", "KeyW shift -> য়");
    Expect(KeyMapping::MapVirtualKey('J', false) == u"ক", "KeyJ base -> ক");
    Expect(KeyMapping::MapVirtualKey('J', true) == u"খ", "KeyJ shift -> খ");
    Expect(KeyMapping::MapVirtualKey('V', false) == u"র", "KeyV base -> র");
    Expect(KeyMapping::MapVirtualKey('V', true) == u"ল", "KeyV shift -> ল");
    Expect(KeyMapping::MapVirtualKey('G', false) == u"্", "KeyG base -> ্");
    Expect(KeyMapping::MapVirtualKey('G', true) == u"।" , "KeyG shift -> ।");
    Expect(KeyMapping::MapVirtualKey('F', false) == u"া", "KeyF base -> া");
    Expect(KeyMapping::MapVirtualKey('F', true) == u"অ", "KeyF shift -> অ");
    Expect(KeyMapping::MapVirtualKey('A', false) == u"ৃ", "KeyA base -> ৃ");
    Expect(KeyMapping::MapVirtualKey('A', true) == u"ৎ", "KeyA shift -> ৎ");
    Expect(KeyMapping::MapVirtualKey('Z', false) == u"ঁ", "KeyZ base -> ঁ");
    Expect(KeyMapping::MapVirtualKey('Z', true) == u"ঃ", "KeyZ shift -> ঃ");
    Expect(KeyMapping::MapVirtualKey('X', false) == u"\u09CB", "KeyX base -> ো");
    Expect(KeyMapping::MapVirtualKey('X', true) == u"\u09CC", "KeyX shift -> ৌ");

    // Unshifted digits 1..9, 0 -> ১..৯, ০
    const std::u16string_view expectedDigits[] = {
        u"০", u"১", u"২", u"৩", u"৪", u"৫", u"৬", u"৭", u"৮", u"৯"
    };
    for (std::uint32_t d = 0; d <= 9; ++d) {
        Expect(KeyMapping::MapVirtualKey('0' + d, false, true) == expectedDigits[d],
               "Unshifted digit must map to Bengali digit");
        Expect(!KeyMapping::MapVirtualKey('0' + d, true, true).has_value(),
               "Shifted number row is unmapped and must pass through");
        Expect(!KeyMapping::MapVirtualKey('0' + d, false, false).has_value(),
               "Bengali digits disabled must return nullopt");
    }

    // Physical punctuation keys ([ ] \ ' ; , . /) are unmapped in Android source.
    const std::uint32_t punctuationVks[] = {0xDBu, 0xDDu, 0xDCu, 0xDEu, 0xBAu, 0xBCu, 0xBEu, 0xBFu};
    for (std::uint32_t vk : punctuationVks) {
        Expect(!KeyMapping::MapVirtualKey(vk, false).has_value(),
               "Unmapped punctuation base must return nullopt");
        Expect(!KeyMapping::MapVirtualKey(vk, true).has_value(),
               "Unmapped punctuation shift must return nullopt");
    }

    Expect(KeyMapping::GetUnverifiedItems().size() == 6u,
           "Unverified items list must match Android source");
}

void TestIndependentVowelsAndCompositeKars() {
    const Composer composer;

    // অ + া -> আ
    Expect(TypeSequence(composer, {u"অ", u"া"}) == u"আ", "অ + া -> আ");

    // All 10 independent vowels via link key (্) + kar
    Expect(TypeSequence(composer, {u"্", u"া"}) == u"আ", "্ + া -> আ");
    Expect(TypeSequence(composer, {u"্", u"ি"}) == u"ই", "্ + ি -> ই");
    Expect(TypeSequence(composer, {u"্", u"ী"}) == u"ঈ", "্ + ী -> ঈ");
    Expect(TypeSequence(composer, {u"্", u"ু"}) == u"উ", "্ + ু -> উ");
    Expect(TypeSequence(composer, {u"্", u"ূ"}) == u"ঊ", "্ + ূ -> ঊ");
    Expect(TypeSequence(composer, {u"্", u"ৃ"}) == u"ঋ", "্ + ৃ -> ঋ");
    Expect(TypeSequence(composer, {u"্", u"ে"}) == u"এ", "্ + ে -> এ");
    Expect(TypeSequence(composer, {u"্", u"ৈ"}) == u"ঐ", "্ + ৈ -> ঐ");
    Expect(TypeSequence(composer, {u"্", u"\u09CB"}) == u"ও", "্ + ো -> ও");
    Expect(TypeSequence(composer, {u"্", u"\u09CC"}) == u"ঔ", "্ + ৌ -> ঔ");

    // Also verify vowel O / au mark forms
    Expect(TypeSequence(composer, {u"্", u"ও"}) == u"ও", "্ + ও -> ও");
    Expect(TypeSequence(composer, {u"্", u"\u09D7"}) == u"ঔ", "্ + ৗ -> ঔ");

    // Legacy composite kars: ে + া -> ো (U+09CB), ে + ৗ -> ৌ (U+09CC)
    const std::u16string ko = TypeSequence(composer, {u"ক", u"ে", u"া"});
    Expect(ko == u"ক\u09CB", "ক + ে + া -> কো (U+09CB)");
    const std::u16string kou = TypeSequence(composer, {u"ক", u"ে", u"\u09D7"});
    Expect(kou == u"ক\u09CC", "ক + ে + ৗ -> কৌ (U+09CC)");
}

void TestPreKarReorderingAndRuleZero() {
    const Composer composer;

    // Basic pre-kar reordering
    Expect(TypeSequence(composer, {u"ি", u"ক"}) == u"কি", "ি + ক -> কি");
    Expect(TypeSequence(composer, {u"ে", u"ম"}) == u"মে", "ে + ম -> মে");
    Expect(TypeSequence(composer, {u"ৈ", u"ক"}) == u"কৈ", "ৈ + ক -> কৈ");

    // Conjunct with pre-kar
    Expect(TypeSequence(composer, {u"ি", u"ক", u"্"}) == u"ক\u09CD\u09BF", "ি + ক + ্ -> ক্ি");
    Expect(TypeSequence(composer, {u"ি", u"ক", u"্", u"ষ"}) == u"ক\u09CD\u09B7\u09BF",
           "ি + ক + ্ + ষ -> ক্ষি");

    // Rule 0: Pre-kar + hasanta + kar -> pre-kar + independent vowel
    Expect(TypeSequence(composer, {u"ক", u"ি", u"্", u"\u09CB"}) == u"কিও",
           "ক + ি + ্ + ো -> কিও");
    Expect(TypeSequence(composer, {u"ি", u"ক", u"্", u"ষ", u"্", u"\u09CB"}) == u"ক্ষিও",
           "ি + ক + ্ + ষ + ্ + ো -> ক্ষিও");
    Expect(TypeSequence(composer, {u"ব", u"ে", u"্", u"া"}) == u"বেআ",
           "ব + ে + ্ + া -> বেআ");
    Expect(TypeSequence(composer, {u"ক", u"ৈ", u"্", u"\u09CB"}) == u"কৈও",
           "ক + ৈ + ্ + ো -> কৈও");
}

void TestRaYaAndReph() {
    const Composer composer;
    const std::u16string expectedRaYa = u"\u09B0\u200D\u09CD\u09AF";  // র + ZWJ + ্ + য
    const std::u16string expectedReph = u"\u09B0\u09CD\u09AF";        // র + ্ + য (no ZWJ)

    // Single hasanta: standard Reph (no ZWJ)
    Expect(TypeSequence(composer, {u"র", u"্", u"য"}) == expectedReph,
           "Single র + ্ + য must remain Reph without ZWJ");
    Expect(TypeSequence(composer, {u"ম", u"র", u"্", u"য", u"া", u"দ", u"া"}) == u"মর্যাদা",
           "মর্যাদা must not insert ZWJ");
    Expect(TypeSequence(composer, {u"ক", u"া", u"র", u"্", u"য"}) == u"কার্য",
           "কার্য must not insert ZWJ");

    // Double hasanta: র-য ফলা (র + ZWJ + ্ + য)
    Expect(TypeSequence(composer, {u"র", u"্", u"্"}) == expectedRaYa,
           "Double র + ্ + ্ must produce র + ZWJ + ্ + য");
    Expect(TypeSequence(composer, {u"র", u"্", u"্", u"া"}) == expectedRaYa + u"া",
           "র‍্যা composition");
    Expect(TypeSequence(composer, {u"র", u"্", u"্", u"া", u"ম"}) == expectedRaYa + u"াম",
           "র‍্যাম composition");
    Expect(TypeSequence(composer, {u"র", u"্", u"্", u"া", u"ক"}) == expectedRaYa + u"াক",
           "র‍্যাক composition");
    Expect(TypeSequence(composer, {u"র", u"্", u"্", u"া", u"ল"}) == expectedRaYa + u"াল",
           "র‍্যাল composition");
    Expect(TypeSequence(composer, {u"র", u"্", u"্", u"ি"}) == expectedRaYa + u"ি",
           "র‍্যি composition");

    // Pre-kar before double-hasanta র
    Expect(TypeSequence(composer, {u"ি", u"র", u"্", u"্"}) == expectedRaYa + u"ি",
           "ি + র + ্ + ্ -> র‍্যি");

    // Non-র ya-phala and non-র double-hasanta never insert ZWJ
    const std::u16string kya = TypeSequence(composer, {u"ক", u"্", u"য"});
    const std::u16string bya = TypeSequence(composer, {u"ব", u"্", u"য"});
    const std::u16string sya = TypeSequence(composer, {u"স", u"্", u"য"});
    const std::u16string kDouble = TypeSequence(composer, {u"ক", u"্", u"্"});
    Expect(kya.find(u'\u200D') == std::u16string::npos, "ক্য must not contain ZWJ");
    Expect(bya.find(u'\u200D') == std::u16string::npos, "ব্য must not contain ZWJ");
    Expect(sya.find(u'\u200D') == std::u16string::npos, "স্য must not contain ZWJ");
    Expect(kDouble.find(u'\u200D') == std::u16string::npos, "ক + ্ + ্ must not contain ZWJ");
}

void TestBackspaceDeleteLength() {
    const Composer composer;

    Expect(composer.BackspaceDeleteLength(u"") == 0u, "Empty string -> 0");
    Expect(composer.BackspaceDeleteLength(u"ক") == 1u, "Single char -> 1");
    Expect(composer.BackspaceDeleteLength(u"ক\u09CD\u09B0") == 2u, "ক্র -> 2");
    Expect(composer.BackspaceDeleteLength(u"\u09B0\u09CD\u09AF") == 2u, "র্য (Reph) -> 2");
    Expect(composer.BackspaceDeleteLength(u"\u09B0\u200D\u09CD\u09AF") == 3u, "র‍্য -> 3");
    Expect(composer.BackspaceDeleteLength(u"\u09B0\u200D\u09CD\u09AF\u09BE") == 1u, "র‍্যা -> 1");
    Expect(composer.BackspaceDeleteLength(u"\u09B0\u200D\u09CD") == 2u, "র + ZWJ + ্ -> 2");
    Expect(composer.BackspaceDeleteLength(u"\u09B0\u200D") == 2u, "Orphan র + ZWJ -> 2");
    Expect(composer.BackspaceDeleteLength(u"\u09B0\u09CD\u200D\u09AF") == 3u,
           "Legacy র + ্ + ZWJ + য -> 3");
}

void TestProvatEngineAndControllerIntegration() {
    Controller controller;
    Expect(controller.RegisterEngine(std::make_unique<ProvatEngine>()).IsOk(),
           "Register ProvatEngine");
    Expect(controller.RegisterEngine(std::make_unique<StubEngine>(EngineId::Bijoy52)).IsOk(),
           "Register Bijoy52 stub");
    Expect(controller.RegisterEngine(std::make_unique<StubEngine>(EngineId::English)).IsOk(),
           "Register English stub");

    Expect(controller.Initialize(EngineId::ProvatFeri, true).IsOk(),
           "Initialize controller with ProvatFeri active");
    Expect(controller.GetActiveEngineId() == EngineId::ProvatFeri,
           "Active engine must be ProvatFeri");

    // Type "কি" using D (ি) then J (ক)
    OutputEvent out = controller.ProcessInput(MakeKey('D'));
    Expect(out.consumed && out.action == OutputAction::UpdateComposition,
           "First key should update composition");
    Expect(out.compositionText == u"ি", "D -> ি");

    out = controller.ProcessInput(MakeKey('J'));
    Expect(out.consumed && out.action == OutputAction::UpdateComposition,
           "Second key should update composition");
    Expect(out.compositionText == u"কি", "D + J -> কি");

    // CapsLock must not invert Shift layer for Bengali keys
    out = controller.ProcessInput(MakeKey('F', ModifierFlags::CapsLock));
    Expect(out.compositionText == u"কিা", "CapsLock alone must keep base layer (া)");

    // Backspace deletes last char inside composition
    out = controller.ProcessInput(MakeKey(0x08u));  // VK_BACK
    Expect(out.consumed && out.action == OutputAction::UpdateComposition,
           "Backspace inside multi-char composition updates composition");
    Expect(out.compositionText == u"কি", "After backspace -> কি");

    // Space commits composition + space and clears buffer
    out = controller.ProcessInput(MakeKey(0x20u));  // VK_SPACE
    Expect(out.consumed && out.action == OutputAction::CommitAndClearComposition,
           "Space commits and clears composition");
    Expect(out.commitText == u"কি ", "Space commit text -> 'কি '");

    // Backspace on empty buffer passes through
    out = controller.ProcessInput(MakeKey(0x08u));
    Expect(!out.consumed && out.action == OutputAction::PassThrough,
           "Backspace on empty buffer must pass through");

    // Ctrl/Alt/AltGr pass through untouched
    out = controller.ProcessInput(MakeKey('J', ModifierFlags::Ctrl));
    Expect(!out.consumed && out.action == OutputAction::PassThrough,
           "Ctrl+J must pass through");
    out = controller.ProcessInput(MakeKey('J', ModifierFlags::AltGr));
    Expect(!out.consumed && out.action == OutputAction::PassThrough,
           "AltGr+J must pass through");

    // Escape cancels active composition
    out = controller.ProcessInput(MakeKey('J'));
    Expect(out.compositionText == u"ক", "J -> ক");
    out = controller.ProcessInput(MakeKey(0x1Bu));  // VK_ESCAPE
    Expect(out.consumed && out.action == OutputAction::CancelComposition,
           "Escape cancels composition");
    out = controller.ProcessInput(MakeKey(0x1Bu));
    Expect(!out.consumed && out.action == OutputAction::PassThrough,
           "Escape on empty buffer passes through");

    // Enter commits composition and clears buffer
    out = controller.ProcessInput(MakeKey('J'));
    out = controller.ProcessInput(MakeKey('F'));
    Expect(out.compositionText == u"কা", "J + F -> কা");
    out = controller.ProcessInput(MakeKey(0x0Du));  // VK_RETURN
    Expect(out.consumed && out.action == OutputAction::CommitAndClearComposition,
           "Enter commits composition");
    Expect(out.commitText == u"কা", "Enter commit text -> কা");

    // Engine switching via Ctrl+Alt+E flushes pending composition without leaking into English
    out = controller.ProcessInput(MakeKey('V'));
    Expect(out.compositionText == u"র", "V -> র");

    const OutputEvent switchOut = controller.ProcessInput(
        MakeKey('E', ModifierFlags::Ctrl | ModifierFlags::Alt));
    Expect(switchOut.consumed, "Ctrl+Alt+E must be handled by controller");
    Expect(controller.GetActiveEngineId() == EngineId::English,
           "Ctrl+Alt+E switches active engine to English");
    Expect(switchOut.commitText == u"র", "Pending composition flushed on engine switch");

    // Verify switching back to ProvatFeri starts with a clean empty buffer
    const OutputEvent backOut = controller.ProcessInput(
        MakeKey('P', ModifierFlags::Ctrl | ModifierFlags::Alt));
    Expect(backOut.consumed && controller.GetActiveEngineId() == EngineId::ProvatFeri,
           "Ctrl+Alt+P switches back to ProvatFeri");

    out = controller.ProcessInput(MakeKey('J'));
    Expect(out.compositionText == u"ক", "Fresh composition after switching back");

    // Direct ProvatEngine ResetState check
    ProvatEngine standalone;
    Expect(standalone.GetConfig().Validate(), "Default ProvatConfig must be valid");
    Expect(standalone.Initialize().IsOk() && standalone.Activate().IsOk(),
           "Standalone ProvatEngine lifecycle");
    (void)standalone.ProcessKey(MakeKey('J'));
    Expect(standalone.HasPendingComposition(), "Standalone has pending composition");
    standalone.ResetState();
    Expect(!standalone.HasPendingComposition(), "ResetState clears pending composition");

    controller.Shutdown();
}

}  // namespace

int main() {
    TestKeyMappings();
    TestIndependentVowelsAndCompositeKars();
    TestPreKarReorderingAndRuleZero();
    TestRaYaAndReph();
    TestBackspaceDeleteLength();
    TestProvatEngineAndControllerIntegration();

    if (g_failures == 0) {
        std::cout << "[PASS] ProvatFeriEngineTests (0 failures)\n";
        return 0;
    }

    std::cerr << "[FAIL] ProvatFeriEngineTests (" << g_failures << " failure(s))\n";
    return 1;
}
