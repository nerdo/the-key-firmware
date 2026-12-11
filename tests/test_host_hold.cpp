// The CLI's hold on a key: what a raw HID report does to The Key's lights.

#include <cstdio>
#include <string>

#include "keyboard_report_util.hpp"
#include "test_common.hpp"

extern "C" {
#include "fake_ws2812.h"
#include "thekey.h"
void raw_hid_receive(uint8_t *data, uint8_t length);
}

using testing::_;
using testing::Invoke;

class HostHold : public TestFixture {};

namespace {

std::string colour(int led) {
    fake_ws2812_colour_t c = fake_ws2812_shown(led);
    char                 text[8];
    std::snprintf(text, sizeof text, "%02X%02X%02X", c.red, c.green, c.blue);
    return text;
}

// Byte 0 is the opcode, byte 1 the held keys, byte 2 the locked keys.
void send_report(uint8_t opcode, uint8_t hold, uint8_t lock) {
    uint8_t data[32] = {0};
    data[0]           = opcode;
    data[1]           = hold;
    data[2]           = lock;
    raw_hid_receive(data, sizeof data);
}

} // namespace

TEST_F(HostHold, AnUnknownOpcodeLeavesKey1Off) {
    TestDriver driver;
    fake_ws2812_reset();
    keyboard_post_init_user();

    send_report(THEKEY_HOST_SET + 1, 0x01, 0x00);
    run_one_scan_loop();
    idle_for(100);

    EXPECT_EQ(colour(THEKEY_LED_KEY1), "000000");
}

TEST_F(HostHold, HoldingKey1FromTheHostLightsKey1Red) {
    TestDriver driver;
    fake_ws2812_reset();
    keyboard_post_init_user();

    send_report(THEKEY_HOST_SET, 0x01, 0x00);
    run_one_scan_loop();
    idle_for(100);

    EXPECT_EQ(colour(THEKEY_LED_KEY1), "FF0000");
}

TEST_F(HostHold, HoldingKeys1And2FromTheHostMakesTheUnderglowYellow) {
    TestDriver driver;
    fake_ws2812_reset();
    keyboard_post_init_user();

    send_report(THEKEY_HOST_SET, 0x03, 0x00);
    run_one_scan_loop();
    idle_for(100);

    EXPECT_EQ(colour(THEKEY_LED_UNDERGLOW_A), "FFFF00");
}

// Spec: user report 2026-12-11: "hold just means hold that key as if I were
// pressing it"; holding other keys must not clear keys already held.
// "Holding key 2 after key 1 leaves key 1 lit."
TEST_F(HostHold, HoldingKey2AfterKey1LeavesKey1Lit) {
    TestDriver driver;
    fake_ws2812_reset();
    keyboard_post_init_user();

    send_report(THEKEY_HOST_SET, 0x01, 0x00);
    run_one_scan_loop();
    idle_for(100);
    send_report(THEKEY_HOST_SET, 0x02, 0x00);
    run_one_scan_loop();
    idle_for(1000);

    EXPECT_EQ(colour(THEKEY_LED_KEY1), "FF0000");
}

// Spec: user report 2026-12-11, as above: a hold touches only the keys it names.
// "A lock on key 1 survives holding key 2: pressing and releasing key 1 leaves it lit."
TEST_F(HostHold, ALockOnKey1SurvivesHoldingKey2) {
    TestDriver driver;
    KeymapKey  key1(0, 0, 0, THEKEY_KEY1);
    set_keymap({key1});
    fake_ws2812_reset();
    keyboard_post_init_user();

    send_report(THEKEY_HOST_SET, 0x01, 0x01);
    run_one_scan_loop();
    idle_for(100);
    send_report(THEKEY_HOST_SET, 0x02, 0x00);
    run_one_scan_loop();
    idle_for(100);

    key1.press();
    run_one_scan_loop();
    key1.release();
    run_one_scan_loop();
    idle_for(1000);

    EXPECT_EQ(colour(THEKEY_LED_KEY1), "FF0000");
}

TEST_F(HostHold, WithKey1LockedPressingAndReleasingItLeavesItsLightOn) {
    TestDriver driver;
    KeymapKey  key1(0, 0, 0, THEKEY_KEY1);
    set_keymap({key1});
    fake_ws2812_reset();
    keyboard_post_init_user();

    send_report(THEKEY_HOST_SET, 0x01, 0x01);
    run_one_scan_loop();
    idle_for(100);

    key1.press();
    run_one_scan_loop();
    key1.release();
    run_one_scan_loop();
    idle_for(100);

    EXPECT_EQ(colour(THEKEY_LED_KEY1), "FF0000");
}

TEST_F(HostHold, WithKey1UnlockedPressingAndReleasingItTurnsItsLightOff) {
    TestDriver driver;
    KeymapKey  key1(0, 0, 0, THEKEY_KEY1);
    set_keymap({key1});
    fake_ws2812_reset();
    keyboard_post_init_user();

    send_report(THEKEY_HOST_SET, 0x01, 0x00);
    run_one_scan_loop();
    idle_for(100);

    key1.press();
    run_one_scan_loop();
    key1.release();
    run_one_scan_loop();
    idle_for(1000);

    EXPECT_EQ(colour(THEKEY_LED_KEY1), "000000");
}

TEST_F(HostHold, AReportShorterThanThreeBytesLeavesKey1Off) {
    TestDriver driver;
    fake_ws2812_reset();
    keyboard_post_init_user();

    uint8_t data[2] = {THEKEY_HOST_SET, 0x01};
    raw_hid_receive(data, 2);
    run_one_scan_loop();
    idle_for(100);

    EXPECT_EQ(colour(THEKEY_LED_KEY1), "000000");
}

TEST_F(HostHold, ClearingKey1FromTheHostTurnsItsLightOff) {
    TestDriver driver;
    fake_ws2812_reset();
    keyboard_post_init_user();

    send_report(THEKEY_HOST_SET, 0x01, 0x00);
    run_one_scan_loop();
    idle_for(100);
    send_report(THEKEY_HOST_CLEAR, 0x01, 0x00);
    run_one_scan_loop();
    idle_for(1000);

    EXPECT_EQ(colour(THEKEY_LED_KEY1), "000000");
}

TEST_F(HostHold, ClearingKey1FromTheHostLeavesKey2Lit) {
    TestDriver driver;
    fake_ws2812_reset();
    keyboard_post_init_user();

    send_report(THEKEY_HOST_SET, 0x03, 0x00);
    run_one_scan_loop();
    idle_for(100);
    send_report(THEKEY_HOST_CLEAR, 0x01, 0x00);
    run_one_scan_loop();
    idle_for(100);

    EXPECT_EQ(colour(THEKEY_LED_KEY2), "00FF00");
}

TEST_F(HostHold, ClearingKey3FromTheHostTurnsItsLightOff) {
    TestDriver driver;
    fake_ws2812_reset();
    keyboard_post_init_user();

    send_report(THEKEY_HOST_SET, 0x04, 0x00);
    run_one_scan_loop();
    idle_for(100);
    send_report(THEKEY_HOST_CLEAR, 0x04, 0x00);
    run_one_scan_loop();
    idle_for(1000);

    EXPECT_EQ(colour(THEKEY_LED_KEY3), "000000");
}

TEST_F(HostHold, ReceivingAReportKeepsItForTheHostToRead) {
    TestDriver driver;
    fake_ws2812_reset();
    keyboard_post_init_user();

    send_report(THEKEY_HOST_SET, 0x05, 0x00);

    uint8_t        length = 0;
    const uint8_t *last   = thekey_last_report(&length);

    EXPECT_EQ(length, 32);
    EXPECT_EQ(last[0], 1);
    EXPECT_EQ(last[1], 5);
    EXPECT_EQ(last[2], 0);
}
