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

TEST(Glow, HalfwayThroughTheFadeInAKeysLightIsAtLevel7F) {
    glow_t glow;
    glow_init(&glow);
    glow_press(&glow, 0, 1000);

    // Rises 255 per 150 ms: 255 * 75 / 150, rounded down, is 0x7F.
    EXPECT_EQ(hex(glow_frame(&glow, 1075).key[0]), "7F0000");
}

TEST(Glow, HalfwayThroughTheFadeOutFromFullAKeysLightIsAtLevel80) {
    glow_t glow;
    glow_init(&glow);
    glow_press(&glow, 0, 0);
    glow_release(&glow, 0, 1000);

    // Falls 255 per 500 ms: 255 - 255 * 250 / 500, rounded down, is 0x80.
    EXPECT_EQ(hex(glow_frame(&glow, 1250).key[0]), "800000");
}

TEST(Glow, AKeyReleasedMidFadeInFadesOutFromTheLevelItReached) {
    glow_t glow;
    glow_init(&glow);
    glow_press(&glow, 0, 0);
    glow_release(&glow, 0, 75);

    // Reached 0x7F at 75 ms; 100 ms later it has fallen 255 * 100 / 500 = 51,
    // rounded down, to 0x4C.
    EXPECT_EQ(hex(glow_frame(&glow, 175).key[0]), "4C0000");
}

TEST(Glow, AKeyPressedAgainMidFadeOutRisesFromTheLevelItHad) {
    glow_t glow;
    glow_init(&glow);
    glow_press(&glow, 0, 0);
    glow_release(&glow, 0, 1000);
    glow_press(&glow, 0, 1250);

    // Had fallen to 0x80 at 1250 ms; 30 ms later it has risen 255 * 30 / 150
    // = 51, to 0xB3.
    EXPECT_EQ(hex(glow_frame(&glow, 1280).key[0]), "B30000");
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

    // Key 1 is full red; key 2 is halfway through its fade-in, 0x7F green.
    EXPECT_EQ(hex(glow_frame(&glow, 1075).underglow), "FF7F00");
}
