#include "EnglishConfig.h"

namespace probhat_feri::english {

EnglishConfig EnglishConfig::CreateDefault() {
    return EnglishConfig{};
}

bool EnglishConfig::Validate() const noexcept {
    return !defaultFontFamily.empty();
}

}  // namespace probhat_feri::english
