#include <gtest/gtest.h>
#include "EDC15/EDC15FilePatch.h"
#include <vagedc15/EDC15/EDC15File.h>
#include <map>

class EDC15FileTest : public ::testing::TestWithParam<const char*> {
protected:
    std::string path() const {
        return std::string(TEST_DATA_DIR) + "/" + GetParam();
    }
};

TEST_P(EDC15FileTest, TableCoherente)
{
    if (!std::filesystem::exists(path())) GTEST_SKIP();

    EDC15File file{ path() };
    EDC15FilePatch f{ file };
    auto map = f.getMessageToRamAddrFromMap();

    ASSERT_FALSE(map.empty());
    EXPECT_GE(map.size(), 100u);
    EXPECT_LE(map.size(), 400u);
    for (auto& [key, addr] : map)
        EXPECT_TRUE(addr >= 0xC000 || addr == 0xFF1C) << std::hex << key;
}

TEST(EDC15FileTest, CheckMessageToRamAddrFound019NJ)
{

    EDC15File file{ std::string{ TEST_DATA_DIR } + "/" + "binaries/038906019NJ.bin" };
    EDC15FilePatch f{ file };
    auto map = f.getMessageToRamAddrFromMap();

    EXPECT_EQ(map.size(), 266u);
    EXPECT_EQ(map.at(0x0F10), 0xF94A);
}


TEST(EDC15FileTest, CheckMessageToRamAddrFound012FK)
{
    EDC15File file{ std::string{ TEST_DATA_DIR } + "/" + "binaries/012fk.bin" };
    EDC15FilePatch f{ file };
    auto map = f.getMessageToRamAddrFromMap();

    EXPECT_EQ(map.size(), 208);
    EXPECT_EQ(map.at(0x0F10), 0xF948);
}



INSTANTIATE_TEST_SUITE_P(Dumps, EDC15FileTest,
    ::testing::Values("binaries/038906019NJ.bin", "binaries/012fk.bin"));


TEST(EDC15FilePatchTest, CheckOkHookSiteAndEssentialRamAddrFor019NJ)
{
    EDC15File file{ std::string{ TEST_DATA_DIR } + "/binaries/038906019NJ.bin" };
    EDC15FilePatch f{ file };

    const auto hook = f.findHookSite();
    EXPECT_EQ(hook.hookPosition, 0x346CA);
    EXPECT_EQ(hook.nextHandlerAddr, 0x34710);
    EXPECT_EQ(hook.overWrittenCmpJmpAddr, 0x34702);
    EXPECT_EQ(hook.defaultTargetAddr, 0x34708);

    const auto replace = f.findEssentialsForHandler();
    EXPECT_EQ(replace.tx_ptr, 0xCF9A);
    EXPECT_EQ(replace.tx_end, 0xCF9C);
    EXPECT_EQ(replace.rx_ptr, 0xD510);
    EXPECT_EQ(replace.ecu_src, 0xC43C);
}

TEST(EDC15FilePatchTest, CheckOkHookSiteAndEssentialRamAddrFor019HK)
{
    EDC15File file{ std::string{ TEST_DATA_DIR } + "/binaries/038906019HK.bin" };
    EDC15FilePatch f{ file };

    const auto hook = f.findHookSite();
    EXPECT_EQ(hook.hookPosition, 0x33ED4);
    EXPECT_EQ(hook.nextHandlerAddr, 0x33F1A);
    EXPECT_EQ(hook.overWrittenCmpJmpAddr, 0x33F0C);
    EXPECT_EQ(hook.defaultTargetAddr, 0x33F12);

    const auto replace = f.findEssentialsForHandler();
    EXPECT_EQ(replace.tx_ptr, 0xCF5E);
    EXPECT_EQ(replace.tx_end, 0xCF60);
    EXPECT_EQ(replace.rx_ptr, 0xD500);
    EXPECT_EQ(replace.ecu_src, 0xC421);
}