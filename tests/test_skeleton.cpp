// The walking skeleton: the whole firmware, end to end, in its naive form.
// It drives the real QMK key handling and the firmware's own code, and reads
// what the computer would receive and what the LEDs would show.

#include <cstdio>
#include <string>

#include "gtest/gtest-spi.h"
#include "keyboard_report_util.hpp"
#include "test_common.hpp"

extern "C" {
#include "fake_ws2812.h"
#include "thekey.h"
}

using testing::_;
using testing::Invoke;

class Skeleton : public TestFixture {};

namespace {

// The journey the test drove, kept where the expected-to-fail check can read it.
std::string journey;

std::string colour(int led) {
    fake_ws2812_colour_t c = fake_ws2812_shown(led);
    char                 text[8];
    std::snprintf(text, sizeof text, "%02X%02X%02X", c.red, c.green, c.blue);
    return text;
}

std::string lights() {
    return "key1=" + colour(THEKEY_LED_KEY1) + " key2=" + colour(THEKEY_LED_KEY2) + " key3=" + colour(THEKEY_LED_KEY3) + " under=" + colour(THEKEY_LED_UNDERGLOW_A) + "," + colour(THEKEY_LED_UNDERGLOW_B);
}

std::string keys(const report_keyboard_t& r) {
    char text[64];
    std::snprintf(text, sizeof text, "mods=%02X keys=%02X,%02X,%02X", r.mods, r.keys[0], r.keys[1], r.keys[2]);
    return text;
}

std::string globe(uint16_t usage) {
    char text[16];
    std::snprintf(text, sizeof text, "extra=%04X", usage);
    return text;
}

} // namespace

TEST_F(Skeleton, StartingWithEveryLedOffHoldingKeys1To3SendsTheirKeystrokesAndLightsThemThenReleasingClearsEverything) {
    // "Starting with every LED off, holding key 1, then key 2, then key 3
    // sends Globe, Right Option + M and Right Option + Comma, fades each key's
    // own LED up to red, green and blue, and fades the two underglow LEDs up to
    // white. Releasing all three releases every key and fades every LED back
    // to off."
    TestDriver driver;
    KeymapKey  key1(0, 0, 0, THEKEY_KEY1);
    KeymapKey  key2(0, 1, 0, THEKEY_KEY2);
    KeymapKey  key3(0, 2, 0, THEKEY_KEY3);
    set_keymap({key1, key2, key3});

    report_keyboard_t last_keys  = {};
    uint16_t          last_extra = 0;
    EXPECT_CALL(driver, send_keyboard_mock(_)).WillRepeatedly(Invoke([&](report_keyboard_t& r) { last_keys = r; }));
    EXPECT_CALL(driver, send_extra_mock(_)).WillRepeatedly(Invoke([&](report_extra_t& r) { last_extra = r.usage; }));

    journey = "power-on: " + lights() + "\n";

    key1.press();
    run_one_scan_loop();
    key2.press();
    run_one_scan_loop();
    key3.press();
    run_one_scan_loop();
    idle_for(1000);
    journey += "held: " + globe(last_extra) + " " + keys(last_keys) + " " + lights() + "\n";

    key1.release();
    run_one_scan_loop();
    key2.release();
    run_one_scan_loop();
    key3.release();
    run_one_scan_loop();
    idle_for(3000);
    journey += "released: " + globe(last_extra) + " " + keys(last_keys) + " " + lights() + "\n";
    std::fprintf(stderr, "JOURNEY\n%s", journey.c_str());

    // RAlt is HID modifier bit 0x40; M is usage 0x10; Comma is usage 0x36;
    // Globe is consumer usage 0x029D (Apple Accessory Design Guidelines,
    // table 13-3, "AC Keyboard Layout Select").
    //
    // Expected to fail until the whole firmware is built: the check below
    // passes only while the assertion fails, and reports the moment the
    // skeleton walks. Remove the wrapper then.
    EXPECT_NONFATAL_FAILURE(EXPECT_EQ(journey,
                                      "power-on: key1=000000 key2=000000 key3=000000 under=000000,000000\n"
                                      "held: extra=029D mods=40 keys=10,36,00 key1=FF0000 key2=00FF00 key3=0000FF under=FFFFFF,FFFFFF\n"
                                      "released: extra=0000 mods=00 keys=00,00,00 key1=000000 key2=000000 key3=000000 under=000000,000000\n"),
                            "journey");
}
