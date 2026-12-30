#include "Localisation/LanguageFiles.h"
#include "Config.h"
#include "Environment.h"
#include "Localisation/Conversion.h"
#include "Localisation/Formatting.h"
#include "Localisation/StringManager.h"
#include "Localisation/Unicode.h"
#include "Logging.h"
#include "Ui.h"

#include <OpenLoco/Core/Exception.hpp>
#include <OpenLoco/Platform/Platform.h>
#include <OpenLoco/Utility/LookupTable.hpp>
#include <cassert>
#include <fstream>
#include <iostream>
#include <unordered_map>
#include <stdexcept>
#include <yaml-cpp/yaml.h>

using namespace OpenLoco::Diagnostics;

namespace OpenLoco::Localisation
{
    static std::vector<std::unique_ptr<char[]>> _stringsOwner;

    static constexpr auto kBasicCommands = Utility::buildLookupTable<std::string_view, uint8_t>({
        { "INT16_1DP", ControlCodes::int16_decimals },
        { "INT32_2DP", ControlCodes::int32_decimals },
        { "INT16", ControlCodes::int16_grouped },
        { "UINT16", ControlCodes::uint16_ungrouped },
        { "SMALLFONT", ControlCodes::Font::regular },
        { "BIGFONT", ControlCodes::Font::large },
        { "TINYFONT", ControlCodes::Font::small },
        { "NEWLINE_SMALLER", ControlCodes::newlineSmaller },
        { "OUTLINE", OpenLoco::ControlCodes::Font::outline },
        { "VELOCITY", ControlCodes::velocity },
        { "CURRENCY32", ControlCodes::currency32 },
        { "HEIGHT", ControlCodes::height },
        { "CURRENCY48", ControlCodes::currency48 },
        { "STRING", ControlCodes::string_ptr },
        { "POP16", ControlCodes::pop16 },
        { "POWER", ControlCodes::power },
    });

    static constexpr auto kTextColourNames = Utility::buildLookupTable<std::string_view, uint8_t>({
        { "BLACK", ControlCodes::Colour::black },
        { "WINDOW_1", ControlCodes::windowColour1 },
        { "WINDOW_2", ControlCodes::windowColour2 },
        { "WINDOW_3", ControlCodes::windowColour3 },
        { "WINDOW_4", ControlCodes::windowColour4 },
        { "WHITE", ControlCodes::Colour::white },
        { "YELLOW", ControlCodes::Colour::yellow },
        { "TOPAZ", ControlCodes::Colour::topaz },
        { "RED", ControlCodes::Colour::red },
        { "GREEN", ControlCodes::Colour::green },
    });

    static std::unique_ptr<char[]> readString(const char* value, size_t size)
    {
        // Take terminating NULL character in account
        auto str = std::make_unique<char[]>(size * 2 + 1);
        char* out = str.get();

        const utf8_t* ptr = (utf8_t*)value;
        while (true)
        {
            utf32_t codepoint = readCodePoint(&ptr);
            if (codepoint == UnicodeChar::superscript_minus || codepoint == UnicodeChar::variation_selector)
            {
                continue;
            }

            if (codepoint == '{')
            {
                std::vector<std::string_view> commands = {};
                char* start = nullptr;
                while (true)
                {
                    char* pos = (char*)ptr;
                    codepoint = readCodePoint(&ptr);

                    if (codepoint == ' ')
                    {
                        if (start != nullptr)
                        {
                            commands.emplace_back(start, pos - start);
                        }
                        start = nullptr;
                        continue;
                    }

                    if (codepoint == '}')
                    {
                        if (start != nullptr)
                        {
                            commands.emplace_back(start, pos - start);
                        }
                        break;
                    }

                    if (start == nullptr)
                    {
                        start = pos;
                    }
                }

                auto search = kBasicCommands.find(commands[0]);
                if (search != kBasicCommands.end())
                {
                    *out = search->second;
                    out++;
                }
                else if (commands[0] == "STRINGID")
                {
                    if (commands.size() == 1)
                    {
                        *out = (char)ControlCodes::stringidArgs;
                        out++;
                    }
                    else
                    {
                        *out++ = static_cast<char>(ControlCodes::stringidStr);
                        const auto id = static_cast<StringId>(std::atoi(commands[1].data()));
                        std::memcpy(out, &id, sizeof(id));
                        out += sizeof(id);
                    }
                }
                else if (commands[0] == "UINT16")
                {
                    *out = (char)ControlCodes::uint16_ungrouped;
                    out++;
                }
                else if (commands[0] == "SPRITE")
                {
                    if (commands.size() == 1)
                    {
                        *out++ = (char)ControlCodes::inlineSpriteArgs;
                    }
                    else
                    {
                        *out++ = (char)ControlCodes::inlineSpriteStr;
                        int32_t spriteId = std::atoi(commands[1].data());
                        memcpy(out, &spriteId, 4);
                        out += 4;
                    }
                }
                else if (commands[0] == "INT32")
                {
                    if (commands.size() == 2 && commands[1] == "RAW")
                    {
                        *out++ = (char)ControlCodes::int32_ungrouped;
                    }
                    else
                    {
                        *out++ = (char)ControlCodes::int32_grouped;
                    }
                }
                else if (commands[0] == "RAWDATE" && commands.size() >= 2)
                {
                    *out++ = (char)ControlCodes::date;
                    if (commands.size() == 3 && commands[1] == "MY" && commands[2] == "SHORT")
                    {
                        *out++ = DateModifier::raw_my_abbr;
                    }
                }
                else if (commands[0] == "DATE" && commands.size() == 2)
                {
                    *out++ = (char)ControlCodes::date;
                    if (commands[1] == "DMY")
                    {
                        *out++ = DateModifier::dmy_full;
                    }
                    else if (commands[1] == "MY")
                    {
                        *out++ = DateModifier::my_full;
                    }
                }
                else if (commands[0] == "COLOUR")
                {
                    auto colour = kTextColourNames.find(commands[1]);
                    if (colour != kTextColourNames.end())
                    {
                        *out = colour->second;
                        out++;
                    }
                    else
                    {
                        *out++ = static_cast<char>(ControlCodes::stringidStr);
                        const auto id = static_cast<StringId>(std::atoi(commands[1].data()));
                        std::memcpy(out, &id, sizeof(id));
                        out += sizeof(id);
                    }
                }
                else if (commands[0] == "MOVE_X")
                {
                    *out++ = (char)ControlCodes::moveX;
                    uint8_t pixelsToMoveBy = std::atoi(commands[1].data());
                    *out++ = pixelsToMoveBy;
                }
                else if (commands[0] == "NEWLINE")
                {
                    if (commands.size() == 1)
                    {
                        *out++ = (char)ControlCodes::newline;
                    }
                    else if (commands.size() == 3)
                    {
                        *out++ = (char)ControlCodes::newlineXY;

                        uint8_t xPixelsToMoveBy = std::atoi(commands[1].data());
                        *out++ = xPixelsToMoveBy;

                        uint8_t yPixelsToMoveBy = std::atoi(commands[2].data());
                        *out++ = yPixelsToMoveBy;
                    }
                }
                else
                {
                    Logging::error("{}", commands[0]);
                }

                continue;
            }
            else
            {
                out += encodeCharacter(out, codepoint);
            }

            if (codepoint == '\0')
            {
                break;
            }
        }

        return str;
    }

    // Keep object translations in the same owner arena as regular language
    // strings. The original object StringIds and save references stay intact.
    static std::unordered_map<std::string, std::vector<const char*>> _objectStrings;

    const char* getObjectString(std::string_view name, uint8_t index)
    {
        const auto it = _objectStrings.find(std::string(name.substr(0, name.find_last_not_of(' ') + 1)));
        if (it == _objectStrings.end() || index >= it->second.size())
        {
            return nullptr;
        }
        return it->second[index];
    }

    static bool loadLanguageStringTable(const fs::path& languageFile)
    {
        try
        {
            std::ifstream stream(languageFile);
            const auto document = YAML::Load(stream);
            for (const auto& entry : document["objects"])
            {
                auto& strings = _objectStrings[entry.first.as<std::string>()];
                for (const auto& item : entry.second)
                {
                    if (item.IsNull())
                    {
                        strings.push_back(nullptr);
                        continue;
                    }
                    const auto value = item.as<std::string>();
                    _stringsOwner.emplace_back(readString(value.data(), value.size()));
                    strings.push_back(_stringsOwner.back().get());
                }
            }
            const auto node = document["strings"];
            if (!node.IsMap())
            {
                return false;
            }

            for (YAML::const_iterator it = node.begin(); it != node.end(); ++it)
            {
                int id = it->first.as<int>();
                if (id < 0 || id >= 0x2000)
                {
                    return false;
                }
                std::string new_string = it->second.as<std::string>();
                _stringsOwner.emplace_back(readString(new_string.data(), new_string.length()));
                char* processedString = _stringsOwner.back().get();

                if (processedString != nullptr)
                {
                    StringManager::swapString(id, processedString);
                }
            }

            return true;
        }
        catch (const std::exception& e)
        {
            Logging::error("{}", e.what());
            Ui::showMessageBox("Exception", e.what());
            return false;
        }
    }

    void loadLanguageFile()
    {
        _objectStrings.clear();
        // First, load en-GB for fallback strings.
        fs::path languageDir = Environment::getPath(Environment::PathId::languageFiles);
        fs::path languageFile = languageDir / "en-GB.yml";
        if (!loadLanguageStringTable(languageFile))
        {
            throw Exception::RuntimeError("Could not load the en-GB language file!");
        }

        // Determine the language currently selected.
        auto& config = Config::get();
        if (config.language == "en-GB")
        {
            return;
        }

        // Now, load the language table for the language currently selected.
        languageFile = languageDir / (config.language + ".yml");
        if (!loadLanguageStringTable(languageFile))
        {
            throw Exception::RuntimeError("Could not load the " + config.language + " language file!");
        }
    }

    void unloadLanguageFile()
    {
        _objectStrings.clear();
        _stringsOwner.clear();
    }
}
