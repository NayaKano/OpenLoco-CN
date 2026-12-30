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
