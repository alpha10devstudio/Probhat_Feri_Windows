#include "BijoyConfig.h"
#include "BijoyEngine.h"
#include "Composer.h"
#include "Controller.h"
#include "EncodingConverter.h"
#include "KeyMapping.h"
#include "ProvatEngine.h"

#include <iostream>
#include <memory>
#include <string>
#include <vector>

namespace {

using namespace probhat_feri;
using namespace probhat_feri::bijoy;

int g_failures = 0;

void Expect(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "[FAIL] " << message << '\n';
        ++g_failures;
    }
}

InputEvent MakeKey(std::uint32_t vk, ModifierFlags mods = ModifierFlags::None) {
    InputEvent event;
    event.virtualKey = vk;
    event.eventType = KeyEventType::KeyDown;
    event.modifiers = mods;
    return event;
}

struct KeyStroke {
    std::uint32_t vk;
    bool shift;
};

std::u16string TypeBijoy(std::initializer_list<KeyStroke> strokes,
                         const BijoyConfig& config = BijoyConfig::CreateDefault()) {
    Composer composer(config);
    std::u16string buffer;
    for (const auto& s : strokes) {
        const auto resolved = KeyMapping::ResolveVirtualKey(
            s.vk, s.shift, composer.IsLinkPending(),
            config.useBengaliDigits, config.enableLinkKeyVowels);
        Expect(resolved.has_value(), "Expected Bijoy key stroke to resolve");
        if (resolved.has_value()) {
            composer.ApplyKey(buffer, *resolved);
        }
    }
    return buffer;
}

void TestVerifiedKeyMappings() {
    Expect(KeyMapping::GetAlphaMappings().size() == 26u, "All 26 alpha keys mapped");
    Expect(KeyMapping::GetDigitMappings().size() == 10u, "All 10 digit keys mapped");
    Expect(KeyMapping::GetPunctuationMappings().size() == 11u, "All 11 punctuation keys mapped");

    // Verify Shift+6 is honestly unverified (omitted on PDF p. 11)
    Expect(!KeyMapping::ResolveVirtualKey('6', true, false).has_value(),
           "Plain Shift+6 must remain unmapped (unverified in PDF p. 11)");
    // g + Shift+6 = ৠ (U+09E0) is verified on PDF p. 11
    const auto gShift6 = KeyMapping::ResolveVirtualKey('6', true, true);
    Expect(gShift6.has_value() && gShift6->text == u"\u09E0",
           "g+Shift+6 must map to Vocalic RR (ৠ)");

    // Digits 0-9 & Shift+4 (৳), Shift+7 (ঁ)
    Expect(KeyMapping::ResolveVirtualKey('4', false, false)->text == u"৪", "Digit4 -> ৪");
    Expect(KeyMapping::ResolveVirtualKey('4', true, false)->text == u"৳", "Shift+4 -> ৳");
    Expect(KeyMapping::ResolveVirtualKey('7', true, false)->text == u"ঁ", "Shift+7 -> ঁ");

    // Punctuation keys verified from PDF pp. 5, 10-12
    Expect(KeyMapping::ResolveVirtualKey(KeyMapping::kVkOem5, false, false)->text == u"ৎ",
           "\\ -> ৎ");
    Expect(KeyMapping::ResolveVirtualKey(KeyMapping::kVkOem5, true, false)->text == u"ঃ",
           "Shift+\\ -> ঃ");
    Expect(KeyMapping::ResolveVirtualKey(KeyMapping::kVkOemComma, false, true)->text == u"ৱ",
           "g+, -> ৱ");
    Expect(KeyMapping::ResolveVirtualKey(KeyMapping::kVkOemPeriod, false, true)->text == u"ৰ",
           "g+. -> ৰ");
    Expect(KeyMapping::ResolveVirtualKey(KeyMapping::kVkOemMinus, false, true)->text == u"\u00D7",
           "g+- -> ×");
    Expect(KeyMapping::ResolveVirtualKey(KeyMapping::kVkOemMinus, true, true)->text == u"\u00F7",
           "g+_ -> ÷");

    // Link layer symbols
    Expect(KeyMapping::ResolveVirtualKey('G', true, false)->text == u"।", "Shift+G -> ।");
    Expect(KeyMapping::ResolveVirtualKey('G', true, true)->text == u"॥", "g+Shift+G -> ॥");
    Expect(KeyMapping::ResolveVirtualKey('A', true, false)->action == BijoyKeyAction::Reph,
           "Shift+A -> Reph action");
    Expect(KeyMapping::ResolveVirtualKey('X', false, false)->text == u"ও", "X -> ও");
    Expect(KeyMapping::ResolveVirtualKey('X', true, false)->text == u"\u09D7", "Shift+X -> ৗ");
    Expect(KeyMapping::ResolveVirtualKey('X', true, true)->text == u"ঔ", "g+Shift+X -> ঔ");
}

void TestBijoyVowelsAndPreKarRules() {
    // Independent vowels via link key 'g' (PDF p. 4)
    Expect(TypeBijoy({{'F', true}}) == u"অ", "Shift+F -> অ");
    Expect(TypeBijoy({{'F', true}, {'F', false}}) == u"আ", "অ + া -> আ");
    Expect(TypeBijoy({{'G', false}, {'F', false}}) == u"আ", "gf -> আ");
    Expect(TypeBijoy({{'G', false}, {'D', false}}) == u"ই", "gd -> ই");
    Expect(TypeBijoy({{'G', false}, {'D', true}}) == u"ঈ", "g+Shift+D -> ঈ");
    Expect(TypeBijoy({{'G', false}, {'S', false}}) == u"উ", "gs -> উ");
    Expect(TypeBijoy({{'G', false}, {'S', true}}) == u"ঊ", "g+Shift+S -> ঊ");
    Expect(TypeBijoy({{'G', false}, {'A', false}}) == u"ঋ", "ga -> ঋ");
    Expect(TypeBijoy({{'G', false}, {'C', false}}) == u"এ", "gc -> এ");
    Expect(TypeBijoy({{'G', false}, {'C', true}}) == u"ঐ", "g+Shift+C -> ঐ");
    Expect(TypeBijoy({{'X', false}}) == u"ও", "x -> ও");
    Expect(TypeBijoy({{'G', false}, {'X', true}}) == u"ঔ", "g+Shift+X -> ঔ");

    // Bijoy pre-kar order: kar typed BEFORE consonant
    Expect(TypeBijoy({{'D', false}, {'J', false}}) == u"কি", "d + j -> কি");
    Expect(TypeBijoy({{'C', false}, {'J', false}}) == u"কে", "c + j -> কে");
    Expect(TypeBijoy({{'C', true}, {'J', false}}) == u"কৈ", "Shift+C + j -> কৈ");

    // Composite kars: ে + া -> ো, ে + ৗ -> ৌ (PDF p. 4)
    Expect(TypeBijoy({{'C', false}, {'J', false}, {'F', false}}) == u"ক\u09CB",
           "c + j + f -> কো");
    Expect(TypeBijoy({{'C', false}, {'J', false}, {'X', true}}) == u"ক\u09CC",
           "c + j + Shift+X -> কৌ");
    Expect(TypeBijoy({{'C', false}, {'F', false}}) == u"\u09CB", "c + f -> ো");
    Expect(TypeBijoy({{'C', false}, {'X', true}}) == u"\u09CC", "c + Shift+X -> ৌ");

    // Real Bijoy words
    Expect(TypeBijoy({{'G', false}, {'F', false}, {'M', false}, {'F', false}, {'V', false}}) == u"আমার",
           "আমার");
    Expect(TypeBijoy({{'C', false}, {'N', false}, {'F', false}, {'B', false}, {'F', false}, {'V', false}}) == u"সোনার",
           "সোনার");
    Expect(TypeBijoy({{'H', false}, {'F', false}, {'Q', true}, {'V', true}, {'F', false}}) == u"বাংলা",
           "বাংলা");
    Expect(TypeBijoy({{'D', false}, {'H', false}, {'U', false}, {'W', true}}) == u"বিজয়",
           "বিজয়");
    Expect(TypeBijoy({{'C', false}, {'L', false}, {'M', true}}) == u"দেশ", "দেশ");
}

void TestBijoyConjunctsPhalasAndReph() {
    // Conjunct examples from PDF p. 5
    Expect(TypeBijoy({{'J', false}, {'G', false}, {'N', true}}) == u"ক্ষ", "ক্ষ = jg+Shift+N");
    Expect(TypeBijoy({{'U', false}, {'G', false}, {'I', true}}) == u"জ্ঞ", "জ্ঞ = ug+Shift+I");
    Expect(TypeBijoy({{'K', false}, {'G', false}, {'K', false}}) == u"ত্ত", "ত্ত = kgk");
    Expect(TypeBijoy({{'I', false}, {'G', false}, {'M', false}}) == u"হ্ম", "হ্ম = igm");
    Expect(TypeBijoy({{'J', false}, {'G', false}, {'V', true}}) == u"ক্ল", "ক্ল = jg+Shift+V");
    Expect(TypeBijoy({{'J', false}, {'A', false}, {'N', true}, {'G', false}, {'B', true}}) == u"কৃষ্ণ",
           "কৃষ্ণ");

    // Pre-kar + conjunct
    Expect(TypeBijoy({{'D', false}, {'J', false}, {'G', false}, {'N', true}}) == u"ক্ষি",
           "d + j + g + Shift+N -> ক্ষি");
    Expect(TypeBijoy({{'D', false}, {'J', false}, {'G', false}, {'V', true}}) == u"ক্লি",
           "d + j + g + Shift+V -> ক্লি");
    Expect(TypeBijoy({{'D', false}, {'H', false}, {'U', false}, {'G', false}, {'I', true},
                      {'F', false}, {'B', false}}) == u"বিজ্ঞান",
           "বিজ্ঞান");

    // Phalas: র-ফলা ('z'), য-ফলা ('Shift+Z')
    Expect(TypeBijoy({{'J', false}, {'Z', false}}) == u"ক্র", "ক্র = jz");
    Expect(TypeBijoy({{'D', false}, {'J', false}, {'Z', false}, {'C', false}, {'J', false}, {'T', false}}) == u"ক্রিকেট",
           "ক্রিকেট");
    Expect(TypeBijoy({{'J', false}, {'Z', true}}) == u"ক্য", "ক্য = j+Shift+Z");
    Expect(TypeBijoy({{'V', false}, {'Z', true}, {'F', false}, {'H', false}}) ==
               u"\u09B0\u200D\u09CD\u09AF\u09BE\u09AC",
           "র‍্যাব via v + Shift+Z + f + h (ZWJ)");
    // Direct Unicode reph via v + g + w stays standard Reph without ZWJ
    Expect(TypeBijoy({{'V', false}, {'G', false}, {'W', false}}) == u"\u09B0\u09CD\u09AF",
           "v + g + w -> standard Reph (no ZWJ)");

    // Bijoy post-consonant Reph (Shift+A, PDF pp. 9 & 27)
    Expect(TypeBijoy({{'J', false}, {'A', true}}) == u"\u09B0\u09CD\u0995", "j + Shift+A -> র্ক");
    Expect(TypeBijoy({{'M', false}, {'W', false}, {'A', true}, {'F', false}, {'L', false}, {'F', false}}) == u"মর্যাদা",
           "মর্যাদা via Shift+A");
    Expect(TypeBijoy({{'N', false}, {'S', true}, {'W', false}, {'A', true}}) == u"সূর্য",
           "সূর্য via Shift+A");
    Expect(TypeBijoy({{'J', false}, {'G', false}, {'N', true}, {'A', true}}) == u"\u09B0\u09CD\u0995\u09CD\u09B7",
           "Reph moves before conjunct cluster ক্ষ -> র্ক্ষ");
    Expect(TypeBijoy({{'D', false}, {'M', false}, {'A', true}}) == u"\u09B0\u09CD\u09AE\u09BF",
           "d + m + Shift+A -> র্মি");
}

void TestEncodingConverter() {
    EncodingConverter converter;
    Expect(converter.GetSourceEncoding() == EncodingType::BijoyLegacyAnsi, "Source = BijoyLegacyAnsi");
    Expect(converter.GetTargetEncoding() == EncodingType::UnicodeUtf16, "Target = UnicodeUtf16");
    Expect(!converter.HasVerifiedLegacyTable(), "No fabricated table loaded by default");

    // Without verified legacy table, Bengali conversions explicitly return Unsupported
    const auto failToUni = converter.ConvertToUnicode({0x6Bu});
    Expect(!failToUni.IsOk() && failToUni.status.code == StatusCode::Unsupported,
           "ConvertToUnicode must return Unsupported without verified table");
    const auto failFromUni = converter.ConvertFromUnicode(u"ক");
    Expect(!failFromUni.IsOk() && failFromUni.status.code == StatusCode::Unsupported,
           "ConvertFromUnicode must return Unsupported without verified table");

    // Whitespace passes cleanly even without a legacy table
    const auto ws = converter.ConvertToUnicode({' ', '\n'});
    Expect(ws.IsOk() && ws.unicodeText == u" \n", "Whitespace converts cleanly");

    // Visual <-> Logical pre-kar helpers (pure Unicode, always verified)
    Expect(EncodingConverter::ReorderLogicalToVisualPreKar(u"কি") == u"িক", "কি -> িক");
    Expect(EncodingConverter::ReorderVisualToLogicalPreKar(u"িক") == u"কি", "িক -> কি");
    Expect(EncodingConverter::ReorderLogicalToVisualPreKar(u"কো") == u"েকা", "কো -> েকা");
    Expect(EncodingConverter::ReorderVisualToLogicalPreKar(u"েকা") == u"কো", "েকা -> কো");
    Expect(EncodingConverter::ReorderLogicalToVisualPreKar(u"ক্ষি") == u"িক্ষ", "ক্ষি -> িক্ষ");
    Expect(EncodingConverter::ReorderVisualToLogicalPreKar(u"িক্ষ") == u"ক্ষি", "িক্ষ -> ক্ষি");
    Expect(EncodingConverter::ReorderLogicalToVisualPreKar(u"কৌ") == u"েক\u09D7", "কৌ -> েকৗ");
    Expect(EncodingConverter::ReorderVisualToLogicalPreKar(u"েক\u09D7") == u"কৌ", "েকৗ -> কৌ");

    // Verify pluggable custom table round-trip using a synthetic test-only table
    std::vector<LegacyEncodingEntry> testTable = {
        {{0x01u}, u"ক"},
        {{0x02u}, u"ি"},
        {{0x03u}, u"ে"},
        {{0x04u}, u"া"},
    };
    Expect(converter.LoadMappingTable(std::move(testTable)).IsOk(), "Load synthetic test table");
    Expect(converter.HasVerifiedLegacyTable() && converter.GetTableEntryCount() == 4u,
           "Table loaded count == 4");

    const auto roundTripFrom = converter.ConvertFromUnicode(u"কি কো");
    Expect(roundTripFrom.IsOk() && roundTripFrom.unmappedCount == 0u, "Round-trip encode ok");
    const std::vector<std::uint8_t> expectedBytes = {0x02u, 0x01u, 0x20u, 0x03u, 0x01u, 0x04u};
    Expect(roundTripFrom.legacyBytes == expectedBytes, "Encoded visual byte order matches");

    const auto roundTripTo = converter.ConvertToUnicode(roundTripFrom.legacyBytes);
    Expect(roundTripTo.IsOk() && roundTripTo.unicodeText == u"কি কো", "Round-trip decode matches");
}

void TestBijoyEngineAndIndependenceFromProvatFeri() {
    Controller controller;
    Expect(controller.RegisterEngine(std::make_unique<provat::ProvatEngine>()).IsOk(),
           "Register ProvatEngine");
    Expect(controller.RegisterEngine(std::make_unique<BijoyEngine>()).IsOk(),
           "Register BijoyEngine");
    Expect(controller.Initialize(EngineId::Bijoy52, true).IsOk(),
           "Initialize controller with Bijoy52");

    // Type "কি" in Bijoy52 (D then J)
    OutputEvent out = controller.ProcessInput(MakeKey('D'));
    Expect(out.consumed && out.compositionText == u"ি", "Bijoy D -> ি");
    out = controller.ProcessInput(MakeKey('J'));
    Expect(out.consumed && out.compositionText == u"কি", "Bijoy D+J -> কি");

    // CapsLock does not invert Shift
    out = controller.ProcessInput(MakeKey('F', ModifierFlags::CapsLock));
    Expect(out.compositionText == u"কিা", "CapsLock keeps base layer");

    // Backspace deletes inside composition
    out = controller.ProcessInput(MakeKey(0x08u));
    Expect(out.compositionText == u"কি", "Backspace removes া");

    // Ctrl+Alt+P safely flushes Bijoy52 composition before activating ProvatFeri
    const OutputEvent switchOut = controller.ProcessInput(
        MakeKey('P', ModifierFlags::Ctrl | ModifierFlags::Alt));
    Expect(switchOut.consumed && controller.GetActiveEngineId() == EngineId::ProvatFeri,
           "Ctrl+Alt+P switches to ProvatFeri");
    Expect(switchOut.commitText == u"কি", "Bijoy composition flushed without leak");

    // Verify ProvatFeri starts with a completely clean buffer
    out = controller.ProcessInput(MakeKey('J'));
    Expect(out.compositionText == u"ক", "ProvatFeri buffer is independent and clean");

    // AltGr and Ctrl pass through untouched in Bijoy52
    (void)controller.ProcessInput(MakeKey('B', ModifierFlags::Ctrl | ModifierFlags::Alt));
    Expect(controller.GetActiveEngineId() == EngineId::Bijoy52, "Ctrl+Alt+B switches back to Bijoy52");
    out = controller.ProcessInput(MakeKey('J', ModifierFlags::AltGr));
    Expect(!out.consumed && out.action == OutputAction::PassThrough, "AltGr passes through");

    // ClassicAnsi mode honestly reports Unsupported when no verified table is loaded
    BijoyConfig ansiConfig = BijoyConfig::CreateDefault();
    ansiConfig.outputMode = BijoyOutputMode::ClassicAnsi;
    BijoyEngine ansiEngine(ansiConfig);
    Expect(ansiEngine.Initialize().IsOk() && ansiEngine.Activate().IsOk(),
           "ClassicAnsi BijoyEngine lifecycle");
    (void)ansiEngine.ProcessKey(MakeKey('J'));
    const OutputEvent ansiCommit = ansiEngine.FlushComposition(CompositionFlushMode::Commit);
    Expect(ansiCommit.status.code == StatusCode::Unsupported && ansiCommit.commitText.empty(),
           "ClassicAnsi without table returns Unsupported and empty commitText");

    controller.Shutdown();
}

}  // namespace

int main() {
    TestVerifiedKeyMappings();
    TestBijoyVowelsAndPreKarRules();
    TestBijoyConjunctsPhalasAndReph();
    TestEncodingConverter();
    TestBijoyEngineAndIndependenceFromProvatFeri();

    if (g_failures == 0) {
        std::cout << "[PASS] Bijoy52EngineTests (0 failures)\n";
        return 0;
    }

    std::cerr << "[FAIL] Bijoy52EngineTests (" << g_failures << " failure(s))\n";
    return 1;
}
