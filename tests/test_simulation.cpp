// Unit tests for the Gray-Scott simulation and colormap helpers.
// Zero deps — just a tiny handwritten assertion harness, because a reaction-
// diffusion simulator should not need to pull in GoogleTest to prove it works.

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>

#include "colormap.hpp"
#include "grid.hpp"
#include "presets.hpp"

static int g_failed = 0;
static int g_passed = 0;

#define CHECK(cond, msg) do { \
    if (!(cond)) { std::printf("  FAIL  %s  (%s:%d)\n", msg, __FILE__, __LINE__); ++g_failed; } \
    else         { std::printf("  pass  %s\n", msg); ++g_passed; } \
} while (0)

static double total_v(const Grid& g) {
    double s = 0.0;
    for (std::size_t y = 0; y < g.height(); ++y)
        for (std::size_t x = 0; x < g.width(); ++x)
            s += g.v_at(x, y);
    return s;
}

static double max_v(const Grid& g) {
    double m = 0.0;
    for (std::size_t y = 0; y < g.height(); ++y)
        for (std::size_t x = 0; x < g.width(); ++x)
            m = std::max(m, g.v_at(x, y));
    return m;
}

static void test_grid_initial_state() {
    std::printf("test: grid starts at uniform equilibrium before seed()\n");
    Grid g(32, 32);
    CHECK(g.width() == 32, "width");
    CHECK(g.height() == 32, "height");
    CHECK(total_v(g) == 0.0, "V is zero everywhere initially");
}

static void test_seed_places_perturbations() {
    std::printf("test: seed() places V perturbations\n");
    Grid g(64, 64);
    g.seed(42, 10, 3);
    double tv = total_v(g);
    CHECK(tv > 0.0, "total V > 0 after seed");
    CHECK(max_v(g) > 0.2, "max V is a real perturbation, not noise");
}

static void test_step_conserves_or_grows_plausibly() {
    std::printf("test: stepping produces non-degenerate evolution\n");
    Grid g(64, 64);
    g.seed(1234);
    double v_before = total_v(g);
    g.step(200, 0.0367, 0.0649);
    double v_after = total_v(g);
    CHECK(v_after > 0.0, "V doesn't collapse to zero after 200 steps");
    CHECK(std::isfinite(v_after), "V stays finite");
    CHECK(max_v(g) <= 1.5, "V stays within physical bounds");
    std::printf("    v_before=%.3f v_after=%.3f\n", v_before, v_after);
}

static void test_determinism() {
    std::printf("test: identical seed + steps -> identical state\n");
    Grid a(48, 48), b(48, 48);
    a.seed(7777);
    b.seed(7777);
    a.step(100, 0.0367, 0.0649);
    b.step(100, 0.0367, 0.0649);
    bool match = true;
    for (std::size_t y = 0; y < a.height() && match; ++y)
        for (std::size_t x = 0; x < a.width() && match; ++x)
            if (std::fabs(a.v_at(x, y) - b.v_at(x, y)) > 1e-12) match = false;
    CHECK(match, "two runs with the same seed are bit-identical");
}

static void test_seed_sensitivity() {
    std::printf("test: different seeds diverge\n");
    Grid a(48, 48), b(48, 48);
    a.seed(1);
    b.seed(2);
    a.step(50, 0.0367, 0.0649);
    b.step(50, 0.0367, 0.0649);
    double diff = 0.0;
    for (std::size_t y = 0; y < a.height(); ++y)
        for (std::size_t x = 0; x < a.width(); ++x)
            diff += std::fabs(a.v_at(x, y) - b.v_at(x, y));
    CHECK(diff > 1.0, "different seeds produce visibly different patterns");
}

static void test_all_presets_evolve() {
    std::printf("test: every preset produces a non-degenerate pattern\n");
    for (const auto& p : presets()) {
        Grid g(48, 48);
        g.seed(0xC0FFEE);
        g.step(300, p.feed, p.kill);
        double tv = total_v(g);
        std::printf("    %-10s  F=%.4f k=%.4f  totalV=%.2f\n",
                    p.name.c_str(), p.feed, p.kill, tv);
        CHECK(std::isfinite(tv), (p.name + " stays finite").c_str());
        CHECK(tv > 0.0, (p.name + " doesn't die out").c_str());
    }
}

static void test_find_preset() {
    std::printf("test: preset lookup\n");
    CHECK(find_preset("spots") != nullptr, "spots exists");
    CHECK(find_preset("solitons") != nullptr, "solitons exists");
    CHECK(find_preset("nonexistent") == nullptr, "missing preset returns null");
}

static void test_colormap_output_range() {
    std::printf("test: colormaps stay in valid RGB range\n");
    for (int i = 0; i <= 20; ++i) {
        double t = i / 20.0;
        RGB c1 = colormap_turbo(t);
        RGB c2 = colormap_viridis(t);
        RGB c3 = colormap_inferno(t);
        RGB c4 = colormap_grayscale(t);
        // Any uint8 is valid; we just want no UB / no exceptions.
        (void)c1; (void)c2; (void)c3; (void)c4;
    }
    CHECK(true, "colormaps evaluated across full range without crashing");
    RGB black = colormap_grayscale(0.0);
    RGB white = colormap_grayscale(1.0);
    CHECK(black.r == 0 && black.g == 0 && black.b == 0, "grayscale(0) is black");
    CHECK(white.r == 255 && white.g == 255 && white.b == 255, "grayscale(1) is white");
}

static void test_shade_char() {
    std::printf("test: ASCII shade ramp\n");
    CHECK(shade_char(0.0) == ' ', "zero is blank");
    CHECK(shade_char(1.0) == '@', "one is solid");
}

int main() {
    std::printf("turing-terminal unit tests\n\n");
    test_grid_initial_state();
    test_seed_places_perturbations();
    test_step_conserves_or_grows_plausibly();
    test_determinism();
    test_seed_sensitivity();
    test_all_presets_evolve();
    test_find_preset();
    test_colormap_output_range();
    test_shade_char();

    std::printf("\n%d passed, %d failed\n", g_passed, g_failed);
    return g_failed == 0 ? 0 : 1;
}
