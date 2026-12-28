#include "BijoyEngine.h"
#include "Controller.h"
#include "EnglishConfig.h"
#include "EnglishEngine.h"
#include "ProvatEngine.h"

#include <iostream>
#include <memory>
#include <string>

namespace {

using namespace probhat_feri;
using namespace probhat_feri::english;

int g_failures = 0;

void Expect(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "[FAIL] " << message << '\n';
        ++g_failures;
    }
}

InputEvent MakeKey(std::uint32_t vk,
                   ModifierFlags mods = ModifierFlags::None,
                   char16_t unicodeHint = 0) {
    InputEvent event;
    event.virtualKey = vk;
    event.eventType = KeyEventType::KeyDown;
    event.modifiers = mods;
    event.unicodeHint = unicodeHint;
    return event;
}

void TestConfigAndMetadata() {
    const EnglishConfig defaults = EnglishConfig::CreateDefault();
    Expect(defaults.Validate(), "Default EnglishConfig must be valid");
    Expect(defaults.passThroughMode, "Default EnglishConfig uses native Windows pass-through");
    Expect(defaults.defaultFontFamily == "Inter", "Default English font must be Inter");
    Expect(defaults.secondaryFontFamily == "Roboto", "Secondary English font must be Roboto");

    EnglishConfig invalid = defaults;
    invalid.defaultFontFamily.clear();
    Expect(!invalid.Validate(), "Empty defaultFontFamily must fail validation");

    EnglishEngine engine;
    Expect(engine.GetId() == EngineId::English, "EngineId must be English");
    Expect(engine.GetMetadata().englishName == "English", "English name mismatch");
    Expect(engine.GetMetadata().displayNameUtf16 == u"English", "Display name mismatch");
    Expect(engine.GetMetadata().languageTag == "en-US", "Language tag must be en-US");
    Expect(engine.GetMetadata().defaultEncoding == EncodingType::UnicodeUtf16,
           "Default encoding must be UnicodeUtf16");
    Expect(!engine.HasPendingComposition(), "EnglishEngine must never report pending composition");
}

void TestPassThroughMode() {
    EnglishEngine engine;
    Expect(engine.Initialize().IsOk(), "Initialize EnglishEngine");
    Expect(engine.Activate().IsOk(), "Activate EnglishEngine");

    const OutputEvent letter = engine.ProcessKey(MakeKey('A'));
    Expect(!letter.consumed && letter.action == OutputAction::PassThrough,
           "Default pass-through mode lets letters pass to Windows");

    const OutputEvent punct = engine.ProcessKey(MakeKey(0xBFu, ModifierFlags::Shift));
    Expect(!punct.consumed && punct.action == OutputAction::PassThrough,
           "Default pass-through mode lets punctuation pass to Windows");

    const OutputEvent bs = engine.ProcessKey(MakeKey(0x08u));
    Expect(!bs.consumed && bs.action == OutputAction::PassThrough,
           "Backspace passes through");
}

void TestExplicitQwertyTranslationMode() {
    EnglishConfig cfg = EnglishConfig::CreateDefault();
    cfg.passThroughMode = false;
    EnglishEngine engine(cfg);
    Expect(engine.Initialize().IsOk() && engine.Activate().IsOk(),
           "Explicit QWERTY EnglishEngine lifecycle");

    // Letters: Shift XOR CapsLock
    OutputEvent out = engine.ProcessKey(MakeKey('A'));
    Expect(out.consumed && out.action == OutputAction::CommitText && out.commitText == u"a",
           "A -> a");
    out = engine.ProcessKey(MakeKey('A', ModifierFlags::Shift));
    Expect(out.commitText == u"A", "Shift+A -> A");
    out = engine.ProcessKey(MakeKey('A', ModifierFlags::CapsLock));
    Expect(out.commitText == u"A", "CapsLock+A -> A");
    out = engine.ProcessKey(MakeKey('A', ModifierFlags::Shift | ModifierFlags::CapsLock));
    Expect(out.commitText == u"a", "Shift+CapsLock+A -> a");

    // Digits 0-9 & shifted symbols (CapsLock must NOT shift digits)
    const char16_t shiftedDigits[] = {u')', u'!', u'@', u'#', u'$', u'%', u'^', u'&', u'*', u'('};
    for (std::uint32_t d = 0; d <= 9; ++d) {
        out = engine.ProcessKey(MakeKey('0' + d, ModifierFlags::CapsLock));
        Expect(out.commitText == std::u16string(1, static_cast<char16_t>('0' + d)),
               "CapsLock must not shift digits");
        out = engine.ProcessKey(MakeKey('0' + d, ModifierFlags::Shift));
        Expect(out.commitText == std::u16string(1, shiftedDigits[d]),
               "Shift+digit must match US-QWERTY symbol");
    }

    // Standard US-QWERTY punctuation
    struct PunctCase {
        std::uint32_t vk;
        char16_t base;
        char16_t shift;
    };
    const PunctCase cases[] = {
        {0xBAu, u';', u':'},
        {0xBBu, u'=', u'+'},
        {0xBCu, u',', u'<'},
        {0xBDu, u'-', u'_'},
        {0xBEu, u'.', u'>'},
        {0xBFu, u'/', u'?'},
        {0xC0u, u'`', u'~'},
        {0xDBu, u'[', u'{'},
        {0xDCu, u'\\', u'|'},
        {0xDDu, u']', u'}'},
        {0xDEu, u'\'', u'"'},
    };
    for (const auto& tc : cases) {
        out = engine.ProcessKey(MakeKey(tc.vk));
        Expect(out.commitText == std::u16string(1, tc.base), "Punctuation base mismatch");
        out = engine.ProcessKey(MakeKey(tc.vk, ModifierFlags::Shift));
        Expect(out.commitText == std::u16string(1, tc.shift), "Punctuation shift mismatch");
    }

    // Space
    out = engine.ProcessKey(MakeKey(0x20u));
    Expect(out.commitText == u" ", "Space -> ' '");

    // OS unicodeHint respected when printable
    out = engine.ProcessKey(MakeKey(0xDEu, ModifierFlags::None, u'\u00E9'));
    Expect(out.commitText == u"\u00E9", "Printable unicodeHint forwarded cleanly");

    // Ctrl, Alt, AltGr, Meta pass through
    Expect(engine.ProcessKey(MakeKey('C', ModifierFlags::Ctrl)).action == OutputAction::PassThrough,
           "Ctrl+C passes through");
    Expect(engine.ProcessKey(MakeKey('F', ModifierFlags::Alt)).action == OutputAction::PassThrough,
           "Alt+F passes through");
    Expect(engine.ProcessKey(MakeKey('E', ModifierFlags::AltGr)).action == OutputAction::PassThrough,
           "AltGr+E passes through");
    Expect(engine.ProcessKey(MakeKey('R', ModifierFlags::Meta)).action == OutputAction::PassThrough,
           "Meta+R passes through");

    // Non-printable editing/navigation keys pass through
    Expect(engine.ProcessKey(MakeKey(0x08u)).action == OutputAction::PassThrough,
           "VK_BACK passes through");
    Expect(engine.ProcessKey(MakeKey(0x0Du)).action == OutputAction::PassThrough,
           "VK_RETURN passes through");
    Expect(engine.ProcessKey(MakeKey(0x09u)).action == OutputAction::PassThrough,
           "VK_TAB passes through");
    Expect(engine.ProcessKey(MakeKey(0x1Bu)).action == OutputAction::PassThrough,
           "VK_ESCAPE passes through");

    // KeyUp ignored
    InputEvent keyUp = MakeKey('A');
    keyUp.eventType = KeyEventType::KeyUp;
    Expect(engine.ProcessKey(keyUp).action == OutputAction::PassThrough, "KeyUp ignored");
}

void TestThreeRealEnginesTogetherInController() {
    Controller controller;
    Expect(controller.RegisterEngine(std::make_unique<provat::ProvatEngine>()).IsOk(),
           "Register real ProvatEngine");
    Expect(controller.RegisterEngine(std::make_unique<bijoy::BijoyEngine>()).IsOk(),
           "Register real BijoyEngine");
    EnglishConfig engCfg = EnglishConfig::CreateDefault();
    engCfg.passThroughMode = false;
    Expect(controller.RegisterEngine(std::make_unique<EnglishEngine>(engCfg)).IsOk(),
           "Register real EnglishEngine");

    Expect(controller.Initialize(EngineId::English, true).IsOk(),
           "Initialize controller with English active");
    Expect(controller.GetActiveEngineId() == EngineId::English, "Starts in English");

    // Type "Hi" in English
    Expect(controller.ProcessInput(MakeKey('H', ModifierFlags::Shift)).commitText == u"H",
           "English Shift+H -> H");
    Expect(controller.ProcessInput(MakeKey('I')).commitText == u"i",
           "English I -> i");

    // Switch to PROBHAT FERI (Ctrl+Alt+P) and compose "কি"
    OutputEvent out = controller.ProcessInput(
        MakeKey('P', ModifierFlags::Ctrl | ModifierFlags::Alt));
    Expect(out.consumed && controller.GetActiveEngineId() == EngineId::ProvatFeri,
           "Ctrl+Alt+P -> PROBHAT FERI");
    (void)controller.ProcessInput(MakeKey('D'));
    out = controller.ProcessInput(MakeKey('J'));
    Expect(out.compositionText == u"কি", "PROBHAT FERI D+J -> কি");

    // Switch to BIJOY 52 (Ctrl+Alt+B) — flushes PROBHAT FERI "কি"
    out = controller.ProcessInput(MakeKey('B', ModifierFlags::Ctrl | ModifierFlags::Alt));
    Expect(out.consumed && controller.GetActiveEngineId() == EngineId::Bijoy52,
           "Ctrl+Alt+B -> BIJOY 52");
    Expect(out.commitText == u"কি", "PROBHAT FERI composition flushed before BIJOY 52");

    // Compose "বাংলা" in BIJOY 52 (h, f, Shift+Q, Shift+V, f)
    (void)controller.ProcessInput(MakeKey('H'));
    (void)controller.ProcessInput(MakeKey('F'));
    (void)controller.ProcessInput(MakeKey('Q', ModifierFlags::Shift));
    (void)controller.ProcessInput(MakeKey('V', ModifierFlags::Shift));
    out = controller.ProcessInput(MakeKey('F'));
    Expect(out.compositionText == u"বাংলা", "BIJOY 52 -> বাংলা");

    // Switch back to ENGLISH (Ctrl+Alt+E) — flushes BIJOY 52 "বাংলা"
    out = controller.ProcessInput(MakeKey('E', ModifierFlags::Ctrl | ModifierFlags::Alt));
    Expect(out.consumed && controller.GetActiveEngineId() == EngineId::English,
           "Ctrl+Alt+E -> ENGLISH");
    Expect(out.commitText == u"বাংলা", "BIJOY 52 composition flushed before ENGLISH");

    // Next key types clean English with zero Bengali leak
    out = controller.ProcessInput(MakeKey('A', ModifierFlags::Shift));
    Expect(out.commitText == u"A", "Clean English output after flushing Bijoy 52");

    controller.Shutdown();
}

}  // namespace

int main() {
    TestConfigAndMetadata();
    TestPassThroughMode();
    TestExplicitQwertyTranslationMode();
    TestThreeRealEnginesTogetherInController();

    if (g_failures == 0) {
        std::cout << "[PASS] EnglishEngineTests (0 failures)\n";
        return 0;
    }

    std::cerr << "[FAIL] EnglishEngineTests (" << g_failures << " failure(s))\n";
    return 1;
}
