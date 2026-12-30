#include <OpenLoco/ConfigConvert.hpp>
#include <gtest/gtest.h>

using namespace OpenLoco;

TEST(ConfigObjects, EmptyObjectDoesNotEmitRawFF)
{
    const auto text = YAML::Dump(YAML::Node(kEmptyObjectHeader));
    EXPECT_EQ(text.find('\xFF'), std::string::npos);
    EXPECT_TRUE(YAML::Load(text).as<ObjectHeader>().isEmpty());
}

TEST(ConfigObjects, RejectShortNamesAndPreservePadding)
{
    const auto invalid = YAML::Load("{flags: 130, name: USD, checksum: 0}");
    EXPECT_TRUE(invalid.as<ObjectHeader>(kEmptyObjectHeader).isEmpty());
    const auto valid = YAML::Load("{flags: 130, name: 'USD     ', checksum: 0}");
    EXPECT_EQ(valid.as<ObjectHeader>().getName(), "USD     ");
}
