// The firmware's QMK hooks: what the computer receives for each key, and what
// the LEDs show at power-on.

#include <cstdio>
#include <string>

#include "keyboard_report_util.hpp"
#include "test_common.hpp"

extern "C" {
#include "fake_ws2812.h"
#include "thekey.h"
}

using testing::_;
using testing::InSequence;

class TheKey : public TestFixture {};

namespace {

std::string all_leds() {
    std::string text;
    for (int i = 0; i < 5; i++) {
        fake_ws2812_colour_t c = fake_ws2812_shown(i);
        char                 hex[8];
        std::snprintf(hex, sizeof hex, "%02X%02X%02X", c.red, c.green, c.blue);
        text += (i ? " " : "") + std::string(hex);
    }
    return text;
}

} // namespace

TEST_F(TheKey, AtPowerOnEveryLedShowsOff) {
    fake_ws2812_reset();

    keyboard_post_init_user();

    EXPECT_EQ(all_leds(), "000000 000000 000000 000000 000000");
}

TEST_F(TheKey, HoldingKey1HoldsGlobeUntilItIsReleased) {
    TestDriver driver;
    KeymapKey  key1(0, 0, 0, THEKEY_KEY1);
    set_keymap({key1});

    std::string usages;
    EXPECT_CALL(driver, send_keyboard_mock(_)).Times(testing::AnyNumber());
    EXPECT_CALL(driver, send_extra_mock(_)).WillRepeatedly(testing::Invoke([&](report_extra_t& r) {
        char hex[8];
        std::snprintf(hex, sizeof hex, "%04X", r.usage);
        usages += (usages.empty() ? "" : " ") + std::string(hex);
    }));

    key1.press();
    run_one_scan_loop();
    key1.release();
    run_one_scan_loop();

    // Globe is consumer usage 0x029D, "AC Keyboard Layout Select" (Apple
    // Accessory Design Guidelines, table 13-3); 0x0000 releases it.
    EXPECT_EQ(usages, "029D 0000");
}

namespace {

// What the computer sees held: the modifier bits and the first key.
std::string held(const report_keyboard_t& r) {
    char text[24];
    std::snprintf(text, sizeof text, "mods=%02X keys=%02X", r.mods, r.keys[0]);
    return text;
}

} // namespace

TEST_F(TheKey, HoldingKey2HoldsRightOptionPlusMUntilItIsReleased) {
    TestDriver driver;
    KeymapKey  key2(0, 1, 0, THEKEY_KEY2);
    set_keymap({key2});

    report_keyboard_t last = {};
    EXPECT_CALL(driver, send_keyboard_mock(_)).WillRepeatedly(testing::Invoke([&](report_keyboard_t& r) { last = r; }));

    key2.press();
    run_one_scan_loop();
    std::string journey = "held: " + held(last);
    key2.release();
    run_one_scan_loop();
    journey += " released: " + held(last);

    // Right Alt (Option) is HID modifier bit 0x40; M is keyboard usage 0x10.
    EXPECT_EQ(journey, "held: mods=40 keys=10 released: mods=00 keys=00");
}

TEST_F(TheKey, HoldingKey3HoldsRightOptionPlusCommaUntilItIsReleased) {
    TestDriver driver;
    KeymapKey  key3(0, 2, 0, THEKEY_KEY3);
    set_keymap({key3});

    report_keyboard_t last = {};
    EXPECT_CALL(driver, send_keyboard_mock(_)).WillRepeatedly(testing::Invoke([&](report_keyboard_t& r) { last = r; }));

    key3.press();
    run_one_scan_loop();
    std::string journey = "held: " + held(last);
    key3.release();
    run_one_scan_loop();
    journey += " released: " + held(last);

    // Right Alt (Option) is HID modifier bit 0x40; Comma is keyboard usage 0x36.
    EXPECT_EQ(journey, "held: mods=40 keys=36 released: mods=00 keys=00");
}
