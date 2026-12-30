#pragma once

#include <cstdint>
#include <string_view>

namespace OpenLoco::Localisation
{
    const char* getObjectString(std::string_view name, uint8_t index);
    void loadLanguageFile();
    void unloadLanguageFile();
}
