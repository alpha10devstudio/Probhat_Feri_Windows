#include "UiStrings.h"

namespace probhat_feri::ui {

namespace {

const UiStrings kEnglishStrings{
    "PROBHAT FERI",
    "Windows Bengali Input Method Editor",
    "Active Layout",

    "Layouts",
    "Fonts",
    "General",
    "Shortcuts",
    "About",

    "Save",
    "Reload",
    "Reset Section",
    "Reset All",
    "Switch Here",
    "Active",
    "Disabled",
    "Refresh Fonts",
    "Restore Default",
    "Apply Shortcut",

    "Input Layouts",
    "BIJOY 52 Output Mode:",
    "Unicode (Recommended)",
    "Classic ANSI (Requires SutonnyMJ Byte Table)",
    "Note: Classic ANSI mode requires a verified SutonnyMJ CP1252 byte-mapping table to be loaded.",

    "Independent Font Settings",
    "Preview:",
    "License Status:",
    "Windows IME Notice: Font selections configure IME previews and preferences. They do not force Notepad, Word, or browsers to change document fonts.",
    "Restricted (Proprietary): SutonnyMJ must NOT be bundled without written permission from Ananda Computers. Install licensed copies directly in Windows.",
    "Unverified: Nikosh redistribution terms must be verified before bundling into the installer.",
    "Redistributable license verified and bundled (Noto Sans Bengali, Hind Siliguri, Inter, Roboto).",

    "General Preferences",
    "Interface Language:",
    "Start PROBHAT FERI with Windows",
    "Startup & Interface Mode:",
    "Floating Bar Mode (Default)",
    "Taskbar Mode (Tray Logo Only)",
    "Show active layout status indicator",
    "Show composition preview bar",
    "Play subtle sound feedback on switch",
    "Commit pending composition on focus loss",
    "Commit pending composition when switching engines",
    "Default startup layout:",
    "Enable PROBHAT FERI (Unicode)",
    "Enable BIJOY 52",
    "Enable English (QWERTY)",
    "English native pass-through mode",

    "Engine Switching Shortcuts",
    "Key:",
    "AltGr-aware: right Alt combinations used on international layouts are preserved.",
    "Occupied shortcuts are reported as conflicts and are never silently overwritten.",

    "About PROBHAT FERI",
    "Version:",
    "Platform:",
    "Modular C++20 native Windows TSF IME with three independent input engines (PROBHAT FERI, BIJOY 52, ENGLISH).",
    "Bundles 4 license-verified open-source fonts (Noto Sans Bengali, Hind Siliguri, Inter, Roboto). SutonnyMJ and unverified Nikosh are excluded.",

    "Open PROBHAT FERI Settings",
    "Show Floating Bar",
    "Switch to Taskbar Mode",
    "Exit PROBHAT FERI",
    "PROBHAT FERI — Drag logo to move",
    "Exit PROBHAT FERI",
    "Are you sure you want to exit PROBHAT FERI? The Floating Bar, Taskbar icon, and helper session will be safely closed.",

    "Ready.",
    "Preferences saved.",
    "Preferences loaded.",
    "Installed font list refreshed.",
    "Shortcut updated.",
    "Defaults restored.",
    "Active layout switched.",
    "Cannot switch to a disabled layout.",
    "Windows auto-start enabled.",
    "Windows auto-start disabled.",
    "Failed to update Windows auto-start setting.",
    "Floating Bar Mode active.",
    "Taskbar Mode active."
};

const UiStrings kBengaliStrings{
    "প্রভাতফেরী",
    "উইন্ডোজ বাংলা ইনপুট মেথড এডিটর",
    "সক্রিয় লেআউট",

    "লেআউট",
    "ফন্ট",
    "সাধারণ",
    "শর্টকাট",
    "সম্পর্কে",

    "সংরক্ষণ",
    "পুনরায় লোড",
    "সেকশন রিসেট",
    "সব রিসেট",
    "চালু করুন",
    "সক্রিয়",
    "নিষ্ক্রিয়",
    "ফন্ট রিফ্রেশ",
    "ডিফল্ট ফিরিয়ে আনুন",
    "শর্টকাট প্রয়োগ",

    "ইনপুট লেআউটসমূহ",
    "বিজয় ৫২ আউটপুট মোড:",
    "ইউনিকোড (প্রস্তাবিত)",
    "ক্লাসিক ANSI (SutonnyMJ বাইট টেবিল প্রয়োজন)",
    "নোট: ক্লাসিক ANSI মোডের জন্য যাচাইকৃত SutonnyMJ CP1252 বাইট-ম্যাপিং টেবিল লোড থাকা আবশ্যক।",

    "স্বাধীন ফন্ট সেটিংস",
    "প্রিভিউ:",
    "লাইসেন্স অবস্থা:",
    "Windows IME নোট: এই ফন্ট সেটিংস IME প্রিভিউ ও পছন্দ নিয়ন্ত্রণ করে। এটি Notepad, Word বা ব্রাউজারের ডকুমেন্ট ফন্ট জোর করে পরিবর্তন করে না।",
    "সংরক্ষিত (প্রোপ্রাইটারি): লিখিত অনুমতি ছাড়া SutonnyMJ বান্ডেল করা নিষিদ্ধ। বৈধ কপি সরাসরি Windows-এ ইনস্টল করুন।",
    "অযাচাইকৃত: ইনস্টলারে যুক্ত করার আগে Nikosh-এর পুনর্বিতরণ লাইসেন্স যাচাই করা আবশ্যক।",
    "পুনর্বিতরণ লাইসেন্স যাচাইকৃত ও সংযুক্ত (Noto Sans Bengali, Hind Siliguri, Inter, Roboto)।",

    "সাধারণ সেটিংস",
    "ইন্টারফেস ভাষা:",
    "Start PROBHAT FERI with Windows (উইন্ডোজের সাথে চালু করুন)",
    "স্টার্টআপ ও ইন্টারফেস মোড:",
    "ফ্লোটিং বার মোড (ডিফল্ট)",
    "টাস্কবার মোড (শুধু লোগো আইকন)",
    "সক্রিয় লেআউট স্ট্যাটাস ইন্ডিকেটর দেখান",
    "কম্পোজিশন প্রিভিউ বার দেখান",
    "লেআউট পরিবর্তনে হালকা সাউন্ড ফিডব্যাক",
    "ফোকাস হারালে অসমাপ্ত কম্পোজিশন সম্পন্ন করুন",
    "ইঞ্জিন পরিবর্তনের সময় অসমাপ্ত কম্পোজিশন সম্পন্ন করুন",
    "শুরুতে ডিফল্ট লেআউট:",
    "প্রভাতফেরী (ইউনিকোড) চালু রাখুন",
    "বিজয় ৫২ চালু রাখুন",
    "English (QWERTY) চালু রাখুন",
    "English নেটিভ পাস-থ্রু মোড",

    "ইঞ্জিন সুইচিং শর্টকাট",
    "কী:",
    "AltGr-সচেতন: আন্তর্জাতিক কিবোর্ডে ডান Alt সমন্বয় সুরক্ষিত রাখা হয়।",
    "দখলকৃত শর্টকাট কনফ্লিক্ট হিসেবে জানানো হয় এবং কখনো নীরবে পরিবর্তন করা হয় না।",

    "প্রভাতফেরী সম্পর্কে",
    "সংস্করণ:",
    "প্ল্যাটফর্ম:",
    "তিনটি স্বাধীন ইনপুট ইঞ্জিনসহ (প্রভাতফেরী, বিজয় ৫২, English) মডুলার C++20 নেটিভ Windows TSF IME।",
    "৪টি লাইসেন্স-যাচাইকৃত ওপেন-সোর্স ফন্ট সংযুক্ত (Noto Sans Bengali, Hind Siliguri, Inter, Roboto)। SutonnyMJ ও অযাচাইকৃত Nikosh বাদ রাখা হয়েছে।",

    "প্রভাতফেরী সেটিংস খুলুন",
    "ফ্লোটিং বার দেখান",
    "টাস্কবার মোডে নিন",
    "প্রভাতফেরী বন্ধ করুন",
    "প্রভাতফেরী — সরাতে লোগো ড্র্যাগ করুন",
    "প্রভাতফেরী বন্ধ নিশ্চিতকরণ",
    "আপনি কি নিশ্চিত যে প্রভাতফেরী বন্ধ করতে চান? ফ্লোটিং বার, টাস্কবার আইকন এবং সংশ্লিষ্ট হেল্পার সেশন নিরাপদে বন্ধ করা হবে।",

    "প্রস্তুত।",
    "সেটিংস সংরক্ষিত হয়েছে।",
    "সেটিংস লোড হয়েছে।",
    "ইনস্টল করা ফন্টের তালিকা হালনাগাদ হয়েছে।",
    "শর্টকাট হালনাগাদ হয়েছে।",
    "ডিফল্ট সেটিংস ফিরিয়ে আনা হয়েছে।",
    "সক্রিয় লেআউট পরিবর্তিত হয়েছে।",
    "নিষ্ক্রিয় লেআউটে পরিবর্তন করা যাবে না।",
    "Windows অটো-স্টার্ট চালু হয়েছে।",
    "Windows অটো-স্টার্ট বন্ধ হয়েছে।",
    "Windows অটো-স্টার্ট সেটিং পরিবর্তন করা যায়নি।",
    "ফ্লোটিং বার মোড সক্রিয়।",
    "টাস্কবার মোড সক্রিয়।"
};

}  // namespace

UiLanguage ParseUiLanguage(std::string_view code) noexcept {
    if (code == "en-US" || code == "en") {
        return UiLanguage::English;
    }
    return UiLanguage::Bengali;
}

const UiStrings& GetUiStrings(UiLanguage language) noexcept {
    return (language == UiLanguage::English) ? kEnglishStrings : kBengaliStrings;
}

const UiStrings& GetUiStrings(std::string_view languageCode) noexcept {
    return GetUiStrings(ParseUiLanguage(languageCode));
}

}  // namespace probhat_feri::ui
