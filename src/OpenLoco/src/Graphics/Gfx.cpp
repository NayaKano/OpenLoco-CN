#include "Graphics/Gfx.h"
#include "Config.h"
#include "Environment.h"
#include "Graphics/Colour.h"
#include "Graphics/DrawSprite.h"
#include "Graphics/DrawingContext.h"
#include "Graphics/Font.h"
#include "Graphics/ImageIds.h"
#include "Graphics/PaletteMap.h"
#include "Graphics/RenderTarget.h"
#include "Graphics/SoftwareDrawingEngine.h"
#include "Input.h"
#include "Localisation/Formatting.h"
#include "Localisation/LanguageFiles.h"
#include "Localisation/StringManager.h"
#include "Logging.h"
#include "Objects/CurrencyObject.h"
#include "Objects/ObjectManager.h"
#include "SceneManager.h"
#include "Ui.h"
#include "Ui/WindowManager.h"
#include <OpenLoco/Core/Exception.hpp>
#include <OpenLoco/Core/Stream.hpp>
#include <algorithm>
#include <cassert>
#include <fstream>
#include <iostream>
#include <memory>
#include <numeric>
#include <optional>
#include <unordered_map>
#include <vector>

#ifdef _WIN32
#    ifndef NOMINMAX
#        define NOMINMAX
#    endif
#    include <windows.h>
#    ifdef small
#        undef small
#    endif
#endif
#include <mutex>

using namespace OpenLoco::Utility;
using namespace OpenLoco::Gfx;
using namespace OpenLoco::Ui;
using namespace OpenLoco::Diagnostics;

namespace OpenLoco::Gfx
{
    // Keep font sprites outside both transient previews and installed objects.
    constexpr uint32_t kGlyphBase = G1ExpectedCount::kDisc + G1ExpectedCount::kTemporaryObjects + G1ExpectedCount::kObjects;
    constexpr uint32_t kGlyphLimit = kGlyphBase + 65536;
    static_assert(kGlyphLimit < 0x7FFFF);
    static std::mutex _glyphMutex;

    // 0x009E2424
    static std::array<G1Element, kGlyphLimit> _g1Elements;

    static std::unique_ptr<std::byte[]> _g1Buffer;

    // 0x0112C884
    static std::array<std::array<uint8_t, 224>, 4> _characterWidths;

    struct DynamicGlyph
    {
        uint32_t imageIndex = 0;
        int16_t advanceWidth = 0;
        int16_t bitmapWidth = 0;
        int16_t bitmapHeight = 0;
        int16_t xOffset = 0;
        int16_t yOffset = 0;
        std::unique_ptr<uint8_t[]> pixels;
    };

    static std::unordered_map<uint64_t, DynamicGlyph> _dynamicGlyphs;
    static uint32_t _nextDynamicGlyphIndex = kGlyphBase;

    // 0x0113ED20
    static std::array<PaletteEntry, 256> _rgbaPalette;

    // 0x004FFAE8
    ImageId applyGhostToImage(uint32_t imageIndex)
    {
        if (Config::get().constructionMarker)
        {
            return ImageId(imageIndex).withTranslucency(ExtColour::unk31);
        }
        else
        {
            return { imageIndex, ExtColour::unk2C };
        }
    }

    static std::vector<G1Element> convertElements(const std::vector<G1Element32>& elements32)
    {
        auto elements = std::vector<G1Element>();
        elements.reserve(elements32.size());
        std::transform(
            elements32.begin(),
            elements32.end(),
            std::back_inserter(elements),
            [](G1Element32 src) { return G1Element(src); });
        return elements;
    }

    // 0x0044733C
    void loadG1()
    {
        auto g1Path = Environment::getPath(Environment::PathId::g1);
        std::ifstream stream(g1Path, std::ios::in | std::ios::binary);
        if (!stream)
        {
            throw Exception::RuntimeError("Opening g1 file failed.");
        }

        G1Header header;
        if (!readData(stream, header))
        {
            throw Exception::RuntimeError("Reading g1 file header failed.");
        }

        if (header.numEntries != G1ExpectedCount::kDisc)
        {
            if (header.numEntries == G1ExpectedCount::kSteam)
            {
                Logging::verbose("Got Steam G1.DAT variant, will fix elements automatically.");
            }
            else
            {
                Logging::warn("G1 element count doesn't match expected value:\nExpected {}; Got {}", G1ExpectedCount::kDisc, header.numEntries);
            }
        }

        // Read element headers
        auto elements32 = std::vector<G1Element32>(header.numEntries);
        if (!readData(stream, elements32.data(), header.numEntries))
        {
            throw Exception::RuntimeError("Reading g1 element headers failed.");
        }
        auto elements = convertElements(elements32);

        // Read element data
        auto elementData = std::make_unique<std::byte[]>(header.totalSize);
        if (!readData(stream, elementData.get(), header.totalSize))
        {
            throw Exception::RuntimeError("Reading g1 elements failed.");
        }
        stream.close();

        // The steam G1.DAT is missing two localised tutorial icons, and a smaller font variant
        // This code copies the closest variants into their place, and moves other elements accordingly
        if (header.numEntries == G1ExpectedCount::kSteam)
        {
            // Temporarily convert offsets to absolute indexes
            for (size_t i = 0; i < elements.size(); i++)
            {
                if (elements[i].hasFlags(G1ElementFlags::hasZoomSprites))
                {
                    elements[i].zoomOffset = static_cast<int16_t>(i - elements[i].zoomOffset);
                }
            }

            elements.resize(G1ExpectedCount::kDisc);

            // Extra two tutorial images
            std::copy_n(&elements[3549], header.numEntries - 3549, &elements[3551]);
            std::copy_n(&elements[3551], 1, &elements[3549]);
            std::copy_n(&elements[3551], 1, &elements[3550]);

            // Extra font variant
            std::copy_n(&elements[1788], 223, &elements[3898]);

            // Restore relative offsets
            for (size_t i = 0; i < elements.size(); i++)
            {
                if (elements[i].hasFlags(G1ElementFlags::hasZoomSprites))
                {
                    elements[i].zoomOffset = static_cast<int16_t>(i - elements[i].zoomOffset);
                }
            }
        }

        // Adjust memory offsets
        for (auto& element : elements)
        {
            element.offset = reinterpret_cast<std::uint8_t*>(elementData.get()) + element.offset32;
        }

        _g1Buffer = std::move(elementData);
        std::copy(elements.begin(), elements.end(), _g1Elements.begin());
    }

    static int32_t getFontBaseIndex(Font font)
    {
        // The Font type currently encodes the index, this may change in the future.
        return enumValue(font);
    }

    static bool isBuiltinCharacter(char32_t character)
    {
        return character >= 32 && character <= 255;
    }

    static uint64_t getDynamicGlyphKey(Font font, char32_t character)
    {
        return (static_cast<uint64_t>(static_cast<uint16_t>(enumValue(font))) << 32) | character;
    }

    static uint32_t getImageIdForCharacter(Font font, uint8_t character)
    {
        return ImageIds::characters_medium_normal_space + (character - 32) + getFontBaseIndex(font);
    }

#ifdef _WIN32
    static std::vector<wchar_t> toUtf16(char32_t character)
    {
        if (character <= 0xFFFF)
        {
            return { static_cast<wchar_t>(character), L'\0' };
        }

        character -= 0x10000;
        return {
            static_cast<wchar_t>(0xD800 + ((character >> 10) & 0x3FF)),
            static_cast<wchar_t>(0xDC00 + (character & 0x3FF)),
            L'\0'
        };
    }

    struct DynamicGlyphFontSpec
    {
        int height;
        int weight;
        int luminanceThreshold;
        const wchar_t* primaryFamily;
    };

    static DynamicGlyphFontSpec getDynamicGlyphFontSpec(Font font)
    {
        DynamicGlyphFontSpec spec{};
        switch (font)
        {
            case Font::small:
                spec = { 11, FW_NORMAL, 0x68, L"Microsoft YaHei UI" };
                break;

            case Font::large:
                spec = { 19, FW_NORMAL, 0x84, L"Microsoft YaHei UI" };
                break;

            case Font::medium_bold:
                spec = { 12, FW_MEDIUM, 0x70, L"Microsoft YaHei UI" };
                break;

            case Font::medium_normal:
            default:
                spec = { 12, FW_NORMAL, 0x70, L"Microsoft YaHei UI" };
                break;
        }
        return spec;
    }

    static HFONT createDynamicGlyphFont(Font font, const wchar_t* family)
    {
        const auto spec = getDynamicGlyphFontSpec(font);
        return CreateFontW(
            -spec.height,
            0,
            0,
            0,
            spec.weight,
            FALSE,
            FALSE,
            FALSE,
            DEFAULT_CHARSET,
            OUT_TT_PRECIS,
            CLIP_DEFAULT_PRECIS,
            ANTIALIASED_QUALITY,
            DEFAULT_PITCH | FF_DONTCARE,
            family);
    }

    static std::optional<DynamicGlyph> rasterizeDynamicGlyph(Font font, char32_t character)
    {
        auto utf16 = toUtf16(character);

        HDC dc = CreateCompatibleDC(nullptr);
        if (dc == nullptr)
        {
            return std::nullopt;
        }

        const auto utf16Length = static_cast<int>(utf16.size() - 1);
        const auto fontSpec = getDynamicGlyphFontSpec(font);
        std::array<const wchar_t*, 12> fontFallbacks = {
            fontSpec.primaryFamily,
            L"Microsoft YaHei",
            L"Microsoft JhengHei UI",
            L"Microsoft JhengHei",
            L"SimSun",
            L"Noto Sans CJK SC",
            L"DengXian",
            L"Yu Gothic UI",
            L"Malgun Gothic",
            L"SimSun-ExtB",
            L"SimSunExtG",
            L"Segoe UI Symbol",
        };

        HFONT fontHandle = nullptr;
        HGDIOBJ previousFont = nullptr;
        for (const auto* family : fontFallbacks)
        {
            fontHandle = createDynamicGlyphFont(font, family);
            if (fontHandle == nullptr)
            {
                continue;
            }

            previousFont = SelectObject(dc, fontHandle);
            std::vector<WORD> glyphIndices(static_cast<size_t>(utf16Length));
            if (GetGlyphIndicesW(dc, utf16.data(), utf16Length, glyphIndices.data(), GGI_MARK_NONEXISTING_GLYPHS) != GDI_ERROR)
            {
                const auto hasMissingGlyph = std::ranges::any_of(glyphIndices, [](WORD glyph) { return glyph == 0xFFFF; });
                if (!hasMissingGlyph)
                {
                    break;
                }
            }

            SelectObject(dc, previousFont);
            DeleteObject(fontHandle);
            fontHandle = nullptr;
            previousFont = nullptr;
        }

        if (fontHandle == nullptr || previousFont == nullptr)
        {
            DeleteDC(dc);
            return std::nullopt;
        }

        SetBkMode(dc, OPAQUE);
        SetBkColor(dc, RGB(0, 0, 0));
        SetTextColor(dc, RGB(255, 255, 255));
        SetTextAlign(dc, TA_LEFT | TA_TOP | TA_NOUPDATECP);

        SIZE extent{};
        if (!GetTextExtentPoint32W(dc, utf16.data(), utf16Length, &extent))
        {
            SelectObject(dc, previousFont);
            DeleteObject(fontHandle);
            DeleteDC(dc);
            return std::nullopt;
        }

        TEXTMETRICW metrics{};
        if (!GetTextMetricsW(dc, &metrics))
        {
            SelectObject(dc, previousFont);
            DeleteObject(fontHandle);
            DeleteDC(dc);
            return std::nullopt;
        }

        const int dibWidth = std::max(extent.cx + 8, 8L);
        const int dibHeight = std::max(metrics.tmHeight + 8, 8L);

        BITMAPINFO info{};
        info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth = dibWidth;
        info.bmiHeader.biHeight = -dibHeight;
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        info.bmiHeader.biCompression = BI_RGB;

        void* bitmapPixels = nullptr;
        HBITMAP bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bitmapPixels, nullptr, 0);
        if (bitmap == nullptr || bitmapPixels == nullptr)
        {
            SelectObject(dc, previousFont);
            DeleteObject(fontHandle);
            DeleteDC(dc);
            return std::nullopt;
        }

        HGDIOBJ previousBitmap = SelectObject(dc, bitmap);

        RECT rect{ 0, 0, dibWidth, dibHeight };
        FillRect(dc, &rect, static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
        TextOutW(dc, 2, 2, utf16.data(), utf16Length);

        GdiFlush();
        const auto* pixels32 = static_cast<const uint32_t*>(bitmapPixels);
        int minX = dibWidth;
        int minY = dibHeight;
        int maxX = -1;
        int maxY = -1;

        for (int y = 0; y < dibHeight; ++y)
        {
            for (int x = 0; x < dibWidth; ++x)
            {
                const auto pixel = pixels32[y * dibWidth + x];
                if ((pixel & 0x00FFFFFF) != 0)
                {
                    minX = std::min(minX, x);
                    minY = std::min(minY, y);
                    maxX = std::max(maxX, x);
                    maxY = std::max(maxY, y);
                }
            }
        }

        DynamicGlyph glyph{};
        glyph.advanceWidth = static_cast<int16_t>(std::max<LONG>(extent.cx, 1));
        if (maxX >= minX && maxY >= minY)
        {
            glyph.bitmapWidth = static_cast<int16_t>(maxX - minX + 1);
            glyph.bitmapHeight = static_cast<int16_t>(maxY - minY + 1);
            glyph.xOffset = static_cast<int16_t>(minX - 2);
            glyph.yOffset = static_cast<int16_t>(minY - 2 - (font == Font::large ? 3 : 2));
            glyph.pixels = std::make_unique<uint8_t[]>(static_cast<size_t>(glyph.bitmapWidth) * glyph.bitmapHeight);

            for (int y = 0; y < glyph.bitmapHeight; ++y)
            {
                for (int x = 0; x < glyph.bitmapWidth; ++x)
                {
                    const auto pixel = pixels32[(minY + y) * dibWidth + (minX + x)];
                    const auto r = (pixel >> 16) & 0xFF;
                    const auto g = (pixel >> 8) & 0xFF;
                    const auto b = pixel & 0xFF;
                    const auto luminance = static_cast<uint8_t>((r * 54 + g * 183 + b * 19) >> 8);
                    glyph.pixels[static_cast<size_t>(y) * glyph.bitmapWidth + x] = luminance >= fontSpec.luminanceThreshold ? PaletteIndex::textRemap0 : PaletteIndex::transparent;
                }
            }
        }
        else
        {
            glyph.bitmapWidth = 1;
            glyph.bitmapHeight = 1;
            glyph.pixels = std::make_unique<uint8_t[]>(1);
            glyph.pixels[0] = PaletteIndex::transparent;
        }

        SelectObject(dc, previousBitmap);
        DeleteObject(bitmap);
        SelectObject(dc, previousFont);
        DeleteObject(fontHandle);
        DeleteDC(dc);

        return glyph;
    }
#endif

    static const DynamicGlyph* getOrCreateDynamicGlyph(Font font, char32_t character)
    {
        const std::scoped_lock lock(_glyphMutex);
        const auto key = getDynamicGlyphKey(font, character);
        if (const auto it = _dynamicGlyphs.find(key); it != _dynamicGlyphs.end())
        {
            return &it->second;
        }

#ifdef _WIN32
        if (_nextDynamicGlyphIndex >= kGlyphLimit)
        {
            Logging::error("Dynamic unicode glyph cache exhausted.");
            return nullptr;
        }

        auto glyph = rasterizeDynamicGlyph(font, character);
        if (!glyph.has_value())
        {
            return nullptr;
        }

        glyph->imageIndex = _nextDynamicGlyphIndex++;
        auto [it, inserted] = _dynamicGlyphs.emplace(key, std::move(*glyph));
        if (!inserted)
        {
            return &it->second;
        }

        auto& stored = it->second;
        _g1Elements[stored.imageIndex] = G1Element{};
        _g1Elements[stored.imageIndex].offset = stored.pixels.get();
        _g1Elements[stored.imageIndex].width = stored.bitmapWidth;
        _g1Elements[stored.imageIndex].height = stored.bitmapHeight;
        _g1Elements[stored.imageIndex].xOffset = stored.xOffset;
        _g1Elements[stored.imageIndex].yOffset = stored.yOffset;
        _g1Elements[stored.imageIndex].flags = G1ElementFlags::hasTransparency;
        _g1Elements[stored.imageIndex].zoomOffset = 0;

        return &stored;
#else
        return nullptr;
#endif
    }

    // 0x004949BC
    static void initialiseCharacterWidths()
    {
        struct FontEntry
        {
            Font offset;
            int8_t widthFudge;
        };

        constexpr std::array<FontEntry, 4> fonts = {
            FontEntry{ Font::medium_normal, -1 },
            FontEntry{ Font::medium_bold, -1 },
            FontEntry{ Font::small, -1 },
            FontEntry{ Font::large, 1 },
        };

        for (const auto& font : fonts)
        {
            // Supported character range is from 32 -> 255
            for (uint8_t i = 0; i < 224; ++i)
            {
                uint8_t chr = i + 32;
                auto* element = getG1Element(getImageIdForCharacter(font.offset, chr));
                if (element == nullptr)
                {
                    continue;
                }
                auto width = element->width + font.widthFudge;
                // Characters from 123 to 150 are unused
                // Unsure why this zeros it out though since a negative width isn't an issue
                if (chr >= 123 && chr <= 150)
                {
                    width = 0;
                }
                _characterWidths[enumValue(font.offset) / 224][i] = width;
            }
        }
        // Vanilla setup scrolling text related globals here (unused)
    }

    void initialise()
    {
        initialiseCharacterWidths();

        loadDefaultPalette();

        auto& drawingEngine = getDrawingEngine();
        auto& drawingCtx = drawingEngine.getDrawingContext();
        drawingCtx.clear(PaletteIndex::black0);
    }

    // 0x004CD406
    void invalidateScreen()
    {
        invalidateRegion(0, 0, Ui::width(), Ui::height());
    }

    static std::unique_ptr<Gfx::SoftwareDrawingEngine> engine;

    Gfx::SoftwareDrawingEngine& getDrawingEngine()
    {
        if (!engine)
        {
            engine = std::make_unique<Gfx::SoftwareDrawingEngine>();
        }
        return *engine;
    }

    void disposeDrawingEngine()
    {
        engine.reset();
    }

    /**
     * 0x004C5C69
     *
     * @param left @<ax>
     * @param top @<bx>
     * @param right @<dx>
     * @param bottom @<bp>
     */
    void invalidateRegion(int32_t left, int32_t top, int32_t right, int32_t bottom)
    {
        getDrawingEngine().invalidateRegion(left, top, right, bottom);
    }

    // 0x004C5CFA
    void render()
    {
        getDrawingEngine().render();
    }

    // 0x004CF63B
    // TODO: Split this into two functions, one for rendering and one for processing messages.
    void renderAndUpdate()
    {
        if (Ui::isInitialized())
        {
            auto& drawingEngine = Gfx::getDrawingEngine();

            // Clear the screen if the scene hasn't been initialised yet, since the game doesn't clear
            // the screen each frame it relies on overdrawing but with no tile elements or entities loaded
            // there is nothing to draw.
            if (!SceneManager::isSceneInitialised())
            {
                auto& ctx = drawingEngine.getDrawingContext();
                ctx.clear(PaletteIndex::black0);
            }

            drawingEngine.render();
            drawingEngine.present();
        }

        if (Input::hasFlag(Input::Flags::rightMousePressed))
        {
            Input::processMessagesMini();
        }
        else
        {
            Input::processMessages();
        }
    }

    void render(Rect rect)
    {
        getDrawingEngine().render(rect);
    }

    /**
     * 0x004C5DD5
     * rct2: window_draw_all
     *
     * @param left @<ax>
     * @param top @<bx>
     * @param right @<dx>
     * @param bottom @<bp>
     */
    void render(int16_t left, int16_t top, int16_t right, int16_t bottom)
    {
        render(Rect::fromLTRB(left, top, right, bottom));
    }

    G1Element* getG1Element(uint32_t imageId)
    {
        const auto id = getImageIndex(imageId);
        if (id < _g1Elements.size())
        {
            return &_g1Elements[id];
        }
        return nullptr;
    }

    // 0x0046E07B
    void loadCurrency()
    {
        const auto* currencyObject = ObjectManager::get<CurrencyObject>();
        if (currencyObject == nullptr)
        {
            return;
        }

        const auto loadCurrencySymbol = [](const auto font, const auto imageId, const auto dstImageId, int offsetWidth) {
            const auto* image = getG1Element(imageId);
            if (image == nullptr)
            {
                return;
            }

            auto* currencyElement = getG1Element(dstImageId);
            if (currencyElement == nullptr)
            {
                return;
            }

            Gfx::setCharacterWidth(font, U'£', image->width + offsetWidth);
            *currencyElement = *image;
        };

        loadCurrencySymbol(Gfx::Font::small, currencyObject->objectIcon, ImageIds::characters_small_currency_sign, -1);
        loadCurrencySymbol(Gfx::Font::medium_normal, currencyObject->objectIcon + 1, ImageIds::characters_medium_normal_currency_sign, -1);
        loadCurrencySymbol(Gfx::Font::medium_bold, currencyObject->objectIcon + 2, ImageIds::characters_medium_bold_currency_sign, -1);
        loadCurrencySymbol(Gfx::Font::large, currencyObject->objectIcon + 3, ImageIds::characters_large_currency_sign, 1);

        invalidateScreen();
    }

    // 0x00452457
    void loadPalette(uint32_t imageIndex, uint8_t modifier)
    {
        auto* g1Palette = getG1Element(imageIndex);
        if (g1Palette == nullptr)
        {
            return;
        }
        uint8_t* colourData = g1Palette->offset;
        for (auto i = g1Palette->xOffset; i < g1Palette->width + g1Palette->xOffset; ++i)
        {
            _rgbaPalette[i].b = (*colourData++ * modifier) / 256;
            _rgbaPalette[i].g = (*colourData++ * modifier) / 256;
            _rgbaPalette[i].r = (*colourData++ * modifier) / 256;
        }
        getDrawingEngine().updatePalette(_rgbaPalette.data(), 10, 236);
    }

    // 0x004523F4
    void loadDefaultPalette()
    {
        auto* g1Palette = getG1Element(ImageIds::default_palette);
        uint8_t* colourData = g1Palette->offset;
        for (auto i = g1Palette->xOffset; i < g1Palette->width + g1Palette->xOffset; ++i)
        {
            _rgbaPalette[i].b = *colourData++;
            _rgbaPalette[i].g = *colourData++;
            _rgbaPalette[i].r = *colourData++;
        }
        getDrawingEngine().updatePalette(_rgbaPalette.data(), 10, 236);
    }

    std::span<const PaletteEntry> getRgbaPalette()
    {
        return _rgbaPalette;
    }

    // 0x004530F8
    ImageExtents getImagesMaxExtent(const ImageId baseImageId, const size_t numImages)
    {
        uint8_t bitmap[200][200] = {};

        RenderTarget rt = {
            /*.bits = */ reinterpret_cast<uint8_t*>(bitmap),
            /*.x = */ -100,
            /*.y = */ -100,
            /*.width = */ 200,
            /*.height = */ 200,
            /*.pitch = */ 0,
        };

        auto& drawingCtx = Gfx::getDrawingEngine().getDrawingContext();
        drawingCtx.pushRenderTarget(rt);

        // Draw all the images on top of the one bitmap
        for (size_t i = 0; i < numImages; ++i)
        {
            drawingCtx.drawImage(ZoomLevel::full, { 0, 0 }, baseImageId.withIndexOffset(static_cast<int32_t>(i)));
        }

        drawingCtx.popRenderTarget();

        // Explore the bitmap to find the extents of the images drawn
        int32_t spriteWidth = -1;
        for (int32_t i = 99; i != 0; --i)
        {
            for (int32_t j = 0; j < 200; j++)
            {
                if (bitmap[j][100 - i] != 0)
                {
                    spriteWidth = i;
                    break;
                }
            }

            if (spriteWidth != -1)
            {
                break;
            }

            for (int32_t j = 0; j < 200; j++)
            {
                if (bitmap[j][100 + i] != 0)
                {
                    spriteWidth = i;
                    break;
                }
            }

            if (spriteWidth != -1)
            {
                break;
            }
        }

        spriteWidth++;
        int32_t spriteHeightNegative = -1;

        for (int32_t i = 99; i != 0; --i)
        {
            for (int32_t j = 0; j < 200; j++)
            {
                if (bitmap[100 - i][j] != 0)
                {
                    spriteHeightNegative = i;
                    break;
                }
            }

            if (spriteHeightNegative != -1)
            {
                break;
            }
        }
        spriteHeightNegative++;

        int32_t spriteHeightPositive = -1;

        for (int32_t i = 99; i != 0; --i)
        {
            for (int32_t j = 0; j < 200; j++)
            {
                if (bitmap[100 + i][j] != 0)
                {
                    spriteHeightPositive = i;
                    break;
                }
            }

            if (spriteHeightPositive != -1)
            {
                break;
            }
        }
        spriteHeightPositive++;

        return ImageExtents{ static_cast<uint8_t>(spriteWidth), static_cast<uint8_t>(spriteHeightNegative), static_cast<uint8_t>(spriteHeightPositive) };
    }

    int16_t getCharacterWidth(Font font, char32_t character)
    {
        if (!isBuiltinCharacter(character))
        {
            if (const auto* glyph = getOrCreateDynamicGlyph(font, character); glyph != nullptr)
            {
                return glyph->advanceWidth;
            }
            return getCharacterWidth(font, '?');
        }
        return _characterWidths[getFontBaseIndex(font) / 224][character - 32];
    }

    void setCharacterWidth(Font font, char32_t character, int16_t width)
    {
        _characterWidths[getFontBaseIndex(font) / 224][character - 32] = width;
    }

    ImageId getImageForCharacter(Font font, char32_t character)
    {
        if (!isBuiltinCharacter(character))
        {
            if (const auto* glyph = getOrCreateDynamicGlyph(font, character); glyph != nullptr)
            {
                return ImageId(glyph->imageIndex);
            }
            return getImageForCharacter(font, '?');
        }
        const auto imageId = getImageIdForCharacter(font, character);
        return ImageId(imageId);
    }

    // 0x00451DCB
    void movePixelsOnScreen(int16_t dstX, int16_t dstY, int16_t width, int16_t height, int16_t deltaX, int16_t deltaY)
    {
        auto& drawingEngine = getDrawingEngine();
        auto& screenRT = drawingEngine.getScreenRT();

        drawingEngine.movePixels(screenRT, dstX, dstY, width, height, deltaX, deltaY);
    }
}
