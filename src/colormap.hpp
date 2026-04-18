#pragma once
#include <algorithm>
#include <cstdint>
#include <string>

struct RGB { std::uint8_t r, g, b; };

static inline std::uint8_t clamp_u8(double x) {
    return std::uint8_t(std::clamp(x, 0.0, 255.0));
}

// Turbo — Google AI Blog 2019 polynomial fit, public domain.
inline RGB colormap_turbo(double t) {
    t = std::clamp(t, 0.0, 1.0);
    double r = 34.61 + t * (1172.33 + t * (-10793.56 + t * (33300.12 + t * (-38394.49 + t * 14825.05))));
    double g = 23.31 + t * (557.33  + t * (1225.33   + t * (-3574.96 + t * (1073.77  + t * 707.56))));
    double b = 27.2  + t * (3211.1  + t * (-15327.97 + t * (27814.0  + t * (-22569.18 + t * 6838.66))));
    return { clamp_u8(r), clamp_u8(g), clamp_u8(b) };
}

// Viridis — cubic approximation (perceptually uniform, colorblind-safe).
inline RGB colormap_viridis(double t) {
    t = std::clamp(t, 0.0, 1.0);
    double r = std::clamp( 0.280 + t * (-0.590 + t * ( 2.400 + t * -1.440)), 0.0, 1.0);
    double g = std::clamp( 0.005 + t * ( 1.405 + t * (-0.920 + t *  0.410)), 0.0, 1.0);
    double b = std::clamp( 0.330 + t * ( 1.600 + t * (-3.100 + t *  0.760)), 0.0, 1.0);
    return { clamp_u8(r * 255.0), clamp_u8(g * 255.0), clamp_u8(b * 255.0) };
}

// Inferno — cubic approximation.
inline RGB colormap_inferno(double t) {
    t = std::clamp(t, 0.0, 1.0);
    double r = std::clamp(-0.0218 + t * ( 2.7582 + t * (-2.9312 + t *  1.4075)), 0.0, 1.0);
    double g = std::clamp(-0.0155 + t * (-0.3086 + t * ( 2.4537 + t * -1.0954)), 0.0, 1.0);
    double b = std::clamp( 0.0356 + t * ( 2.3247 + t * (-7.6889 + t *  5.4263)), 0.0, 1.0);
    return { clamp_u8(r * 255.0), clamp_u8(g * 255.0), clamp_u8(b * 255.0) };
}

inline RGB colormap_grayscale(double t) {
    t = std::clamp(t, 0.0, 1.0);
    std::uint8_t v = std::uint8_t(t * 255.0);
    return { v, v, v };
}

inline RGB apply_colormap(const std::string& name, double t) {
    if (name == "viridis")   return colormap_viridis(t);
    if (name == "inferno")   return colormap_inferno(t);
    if (name == "grayscale") return colormap_grayscale(t);
    return colormap_turbo(t);
}

// Map concentration to a printable ASCII shade (for --no-color mode).
inline char shade_char(double t) {
    static const char ramp[] = " .:-=+*#%@";
    constexpr int n = sizeof(ramp) - 2;
    t = std::clamp(t, 0.0, 1.0);
    int idx = int(t * n + 0.5);
    return ramp[idx];
}
