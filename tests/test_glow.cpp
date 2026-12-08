// The light engine's contract: held keys and the time in, light colours out.

#include <cstdio>
#include <string>

#include "gtest/gtest.h"

extern "C" {
#include "glow.h"
}

namespace {

std::string hex(glow_colour_t c) {
    char text[8];
    std::snprintf(text, sizeof text, "%02X%02X%02X", c.red, c.green, c.blue);
    return text;
}

// Every light in a frame: the three keys' own LEDs, then the underglow.
std::string lights(glow_frame_t f) {
    return "key1=" + hex(f.key[0]) + " key2=" + hex(f.key[1]) + " key3=" + hex(f.key[2]) + " under=" + hex(f.underglow);
}

} // namespace

TEST(Glow, WithNoKeyPressedEveryLightIsOff) {
    glow_t glow;
    glow_init(&glow);

    EXPECT_EQ(lights(glow_frame(&glow, 5000)), "key1=000000 key2=000000 key3=000000 under=000000");
}

namespace {

// Only the three keys' own LEDs.
std::string key_lights(glow_frame_t f) {
    return "key1=" + hex(f.key[0]) + " key2=" + hex(f.key[1]) + " key3=" + hex(f.key[2]);
}

} // namespace

TEST(Glow, AKeyHeldPastItsFadeInShowsItsOwnColourAtFullBrightness) {
    glow_t glow;
    glow_init(&glow);
    glow_press(&glow, 0, 0);
    glow_press(&glow, 1, 0);
    glow_press(&glow, 2, 0);

    EXPECT_EQ(key_lights(glow_frame(&glow, 1000)), "key1=FF0000 key2=00FF00 key3=0000FF");
}

// The fades follow the Aurora Corne's glow at its default speed 3:
// Spec: rmk-aurora-corne/ripple/src/glow.rs:L9-L13,L115,L144-L158@jj:c2d3c9e1
//   rise over RISE_MS = 48 on x*x*(3 - 2x); a held key stays at its peak; a
//   release fades from the peak, or from when the peak arrives if later;
//   the fade lasts 3000 ms / speed and its level is left*left; the
//   brightness is 255 * level * level, rounded down.
// Spec: rmk-aurora-corne/underglow/src/lib.rs:L80@jj:c2d3c9e1 (speed: 3)
// Expected values computed in 32-bit float in the session's calculation.

// "rise ... on x*x*(3 - 2x)": at 24 of 48 ms the level is 0.5, and
// 255 * 0.5 * 0.5 rounds down to 0x3F.
TEST(Glow, HalfwayThroughTheFadeInAKeysLightIsAt3F) {
    glow_t glow;
    glow_init(&glow);
    glow_press(&glow, 0, 1000);

    EXPECT_EQ(hex(glow_frame(&glow, 1024).key[0]), "3F0000");
}

// "the fade lasts 3000 ms / speed and its level is left*left": 500 of
// 1000 ms leaves 0.5, a level of 0.25, and 255 * 0.25 * 0.25 rounds down to
// 0x0F.
TEST(Glow, HalfwayThroughTheFadeOutAKeysLightIsAt0F) {
    glow_t glow;
    glow_init(&glow);
    glow_press(&glow, 0, 0);
    glow_release(&glow, 0, 1000);

    EXPECT_EQ(hex(glow_frame(&glow, 1500).key[0]), "0F0000");
}

// "a release fades ... from when the peak arrives if later": released at
// 10 ms, it peaks at 48 ms, so 500 ms after that it is halfway through the
// fade, at 0x0F.
TEST(Glow, AKeyReleasedBeforeItsPeakFinishesRisingThenFades) {
    glow_t glow;
    glow_init(&glow);
    glow_press(&glow, 0, 0);
    glow_release(&glow, 0, 10);

    EXPECT_EQ(hex(glow_frame(&glow, 548).key[0]), "0F0000");
}

// Not in the Corne, which starts a second glow: here a key pressed again
// mid-fade rises from the level it had. Halfway through the fade the level
// is 0.25; 24 ms after the press it is 0.25 + 0.75 * 0.5 = 0.625, and
// 255 * 0.625 * 0.625 rounds down to 0x63.
TEST(Glow, AKeyPressedAgainMidFadeOutRisesFromTheLevelItHad) {
    glow_t glow;
    glow_init(&glow);
    glow_press(&glow, 0, 0);
    glow_release(&glow, 0, 1000);
    glow_press(&glow, 0, 1500);

    EXPECT_EQ(hex(glow_frame(&glow, 1524).key[0]), "630000");
}

TEST(Glow, AKeyHeldForHoursStillShowsFullBrightness) {
    glow_t glow;
    glow_init(&glow);
    glow_press(&glow, 0, 0);

    // 16,843,010 ms (about 4.7 hours) is the first time at which 255 times the
    // time held no longer fits in 32 bits.
    EXPECT_EQ(hex(glow_frame(&glow, 16843010).key[0]), "FF0000");
}

TEST(Glow, AKeyReleasedHoursAgoStaysOff) {
    glow_t glow;
    glow_init(&glow);
    glow_press(&glow, 0, 0);
    glow_release(&glow, 0, 1000);

    // 16,843,010 ms after the release, 255 times the time no longer fits in
    // 32 bits.
    EXPECT_EQ(hex(glow_frame(&glow, 1000 + 16843010).key[0]), "000000");
}

TEST(Glow, TheUnderglowShowsTheSumOfTheKeysLightsAsTheyAre) {
    glow_t glow;
    glow_init(&glow);
    glow_press(&glow, 0, 0);
    glow_press(&glow, 1, 1000);

    // Key 1 is full red; key 2 is halfway through its fade-in, 0x3F green.
    EXPECT_EQ(hex(glow_frame(&glow, 1024).underglow), "FF3F00");
}
