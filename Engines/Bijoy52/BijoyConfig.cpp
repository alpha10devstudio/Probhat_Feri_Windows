#include "BijoyConfig.h"

namespace probhat_feri::bijoy {

BijoyConfig BijoyConfig::CreateDefault() {
    return BijoyConfig{};
}

bool BijoyConfig::Validate() const noexcept {
    if (outputMode != BijoyOutputMode::Unicode &&
        outputMode != BijoyOutputMode::ClassicAnsi) {
        return false;
    }
    return !defaultFontFamily.empty();
}

}  // namespace probhat_feri::bijoy
