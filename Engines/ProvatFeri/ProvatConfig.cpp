#include "ProvatConfig.h"

namespace probhat_feri::provat {

ProvatConfig ProvatConfig::CreateDefault() {
    return ProvatConfig{};
}

bool ProvatConfig::Validate() const noexcept {
    return !defaultFontFamily.empty();
}

}  // namespace probhat_feri::provat
