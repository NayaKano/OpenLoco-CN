#include <OpenLoco/Graphics/TextRenderer.h>
#include <OpenLoco/Localisation/Formatting.h>
#include <gtest/gtest.h>

using namespace OpenLoco;

TEST(LocoStrings, BoundedCopyPreservesWholeControlCodesAndTerminator)
{
    const char src[] = { 'A', ControlCodes::inlineSpriteStr, 1, 0, 2, 0, 'B', 0 };
    char dst[8] = {};
    dst[6] = '!';
    StringManager::locoStrcpyS(dst, 6, src, sizeof(src));
    EXPECT_STREQ(dst, "A");
    EXPECT_EQ(dst[6], '!');
    StringManager::locoStrcpyS(dst, 7, src, sizeof(src));
    EXPECT_EQ(StringManager::locoStrlen(dst), 6u);
    EXPECT_EQ(dst[4], 2);
    EXPECT_EQ(dst[6], 0);
    StringManager::locoStrcpyS(dst, 0, src, 0);
    EXPECT_EQ(dst[0], 'A');
    EXPECT_EQ(StringManager::locoStrlenS(src, 4), 1u);
}

#include <OpenLoco/Localisation/Conversion.h>
#include <OpenLoco/Ui/TextInput.h>
#include <SDL3/SDL_keycode.h>

TEST(LocoStrings, MixedTextRoundTripsWithoutEmbeddedNulls)
{
    const auto name = Localisation::convertUnicodeToLoco("A中文，铁路42");
    EXPECT_EQ(name.size(), 18u);
    EXPECT_EQ(name.size(), StringManager::locoStrlen(name.c_str()));
    EXPECT_EQ(Localisation::toUtf8(name), "A中文，铁路42");
    char limited[6]{};
    StringManager::locoStrcpyS(limited, sizeof(limited), name.data(), name.size());
    EXPECT_EQ(Localisation::toUtf8(limited), "A中");
}

TEST(LocoStrings, EditAndLimitWholeGlyphs)
{
    Ui::TextInput::InputSession input("", 7);
    for (const auto ch : std::u32string(U"中A文！"))
    {
        input.handleInput(ch, 0);
    }
    EXPECT_EQ(Localisation::toUtf8(input.buffer), "中A文");
    input.handleInput(0, SDLK_LEFT);
    input.handleInput(SDLK_BACKSPACE, SDLK_BACKSPACE);
    input.handleInput(0, SDLK_DELETE);
    input.handleInput(U'站', 0);
    input.sanitizeInput();
    EXPECT_EQ(Localisation::toUtf8(input.buffer), "中站");
    EXPECT_EQ(input.cursorPosition, 6u);
}


TEST(LocoStrings, WrapAtGlyphBoundariesWithinCapacity)
{
    using namespace Gfx;
    const auto glyph = Localisation::convertUnicodeToLoco("站");
    char text[16]{};
    const auto in = glyph + glyph + glyph;
    std::memcpy(text, in.data(), in.size());
    const auto w = TextRenderer::getStringWidth(Font::medium_bold, glyph.c_str());
#ifdef _WIN32
    ASSERT_GT(w, 0u);
    {
        const auto [maxWidth, breaks] = TextRenderer::wrapString(Font::medium_bold, text, w);
        EXPECT_EQ(maxWidth, w);
        EXPECT_EQ(breaks, 2);
        EXPECT_EQ(std::string(text + 4), glyph);
        EXPECT_EQ(std::string(text + 8), glyph);
    }
#endif
    char limited[] = { 'a', ControlCodes::newline, 'b', 0, '!' };
    TextRenderer::wrapString(Font::medium_bold, std::span<char>(limited, 4), 1);
    EXPECT_EQ(limited[4], '!');
}

TEST(LocoStrings, ChineseScenarioNamesAreSafeUtf8FileStems)
{
    EXPECT_EQ(Localisation::toFileStem(Localisation::convertUnicodeToLoco("天气世界 2")), "天气世界 2");
    EXPECT_EQ(Localisation::toFileStem(Localisation::convertUnicodeToLoco("北/南:线? ")), "北_南_线_");
    EXPECT_EQ(Localisation::toFileStem(".."), "OpenLoco");
}
