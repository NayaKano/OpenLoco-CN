#include "Localisation/Conversion.h"
#include "Ui/TextInput.h"
#include "Graphics/TextRenderer.h"
#include "Localisation/Formatting.h"
#include "Localisation/StringManager.h"

#include <SDL3/SDL_keycode.h>

namespace OpenLoco::Ui::TextInput
{
    static size_t previousCharacter(std::string_view text, size_t cursor)
    {
        if (cursor >= 3 && Localisation::characterLength(text.substr(cursor - 3)) == 3)
        {
            return cursor - 3;
        }
        return cursor == 0 ? 0 : cursor - 1;
    }

    bool InputSession::handleInput(uint32_t charCode, uint32_t keyCode)
    {
        if (charCode >= SDLK_SPACE && charCode != SDLK_DELETE)
        {
            char bytes[3];
            const auto count = Localisation::encodeCharacter(bytes, charCode);
            if (inputLenLimit == 0 || buffer.size() + count <= inputLenLimit)
            {
                buffer.insert(cursorPosition, bytes, count);
                cursorPosition += count;
            }
        }
        else if (charCode == SDLK_BACKSPACE || keyCode == SDLK_LEFT)
        {
            const auto prev = previousCharacter(buffer, cursorPosition);
            if (charCode == SDLK_BACKSPACE)
            {
                buffer.erase(prev, cursorPosition - prev);
            }
            cursorPosition = prev;
        }
        else if (keyCode == SDLK_DELETE || keyCode == SDLK_RIGHT)
        {
            const auto n = Localisation::characterLength(std::string_view(buffer).substr(cursorPosition));
            if (keyCode == SDLK_DELETE)
            {
                buffer.erase(cursorPosition, n);
            }
            else
            {
                cursorPosition += n;
            }
        }
        else if (keyCode == SDLK_HOME)
        {
            cursorPosition = 0;
        }
        else if (keyCode == SDLK_END)
        {
            cursorPosition = buffer.size();
        }

        cursorFrame = 0;
        return true;
    }

    bool InputSession::needsReoffsetting(int16_t containerWidth)
    {
        std::string cursorStr = buffer.substr(0, cursorPosition);

        const auto font = Gfx::Font::medium_bold;
        const auto stringWidth = Gfx::TextRenderer::getStringWidth(font, buffer.c_str());
        const auto cursorX = Gfx::TextRenderer::getStringWidth(font, cursorStr.c_str());

        const int x = xOffset + cursorX;

        if (x < textboxPadding)
        {
            return true;
        }

        if (x > containerWidth - textboxPadding)
        {
            return true;
        }

        if (xOffset + stringWidth < containerWidth - textboxPadding)
        {
            return true;
        }

        return false;
    }

    /**
     * 0x004CEB67
     *
     * @param containerWidth @<edx>
     */
    void InputSession::calculateTextOffset(int16_t containerWidth)
    {
        std::string cursorStr = buffer.substr(0, cursorPosition);

        const auto font = Gfx::Font::medium_bold;
        const auto stringWidth = Gfx::TextRenderer::getStringWidth(font, buffer.c_str());
        const auto cursorX = Gfx::TextRenderer::getStringWidth(font, cursorStr.c_str());

        const auto midX = containerWidth / 2;

        // Prefer to centre cursor
        xOffset = -1 * (cursorX - midX);

        // Make sure that text will always be at the left edge
        int16_t minOffset = textboxPadding;
        int16_t maxOffset = textboxPadding;

        if (stringWidth + textboxPadding * 2 > containerWidth)
        {
            // Make sure that the whole textbox is filled up
            minOffset = -stringWidth + containerWidth - textboxPadding;
        }
        xOffset = std::clamp<int16_t>(xOffset, minOffset, maxOffset);
    }

    void InputSession::clearInput()
    {
        buffer.clear();
        cursorPosition = 0;
        cursorFrame = 0;
        xOffset = 0;
    }

    // 0x004CEBFB
    void InputSession::sanitizeInput()
    {
        std::string cleaned;
        std::string_view rest(buffer);
        while (!rest.empty())
        {
            const auto count = Localisation::characterLength(rest);
            const auto chr = static_cast<uint8_t>(rest.front());
            if (count == 3 || (chr >= ' ' && chr <= 'z') || chr == 171 || chr == 187 || chr >= 191)
            {
                cleaned.append(rest.substr(0, count));
            }
            rest.remove_prefix(count);
        }
        buffer = std::move(cleaned);
        cursorPosition = buffer.size();
    }
}
