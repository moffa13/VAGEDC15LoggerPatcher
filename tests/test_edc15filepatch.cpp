#include <gtest/gtest.h>
#include "EDC15/EDC15FilePatch.h"

TEST(EDC15FilePatchTest, CheckOkHookSiteAndEssentialRamAddrFor019NJ)
{
    EDC15FilePatch f{ std::string{ TEST_DATA_DIR } + "/binaries/038906019NJ.bin" };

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
    EDC15FilePatch f{ std::string{ TEST_DATA_DIR } + "/binaries/038906019HK.bin" };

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