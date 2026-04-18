#pragma once
#include <string>
#include <vector>

struct Preset {
    std::string name;
    double feed;
    double kill;
    std::string description;
};

inline const std::vector<Preset>& presets() {
    static const std::vector<Preset> kPresets = {
        {"spots",    0.0367, 0.0649, "Isolated dots that divide and drift"},
        {"stripes",  0.022,  0.051,  "Zebra-like parallel stripes"},
        {"mazes",    0.029,  0.057,  "Self-organizing maze corridors"},
        {"solitons", 0.014,  0.054,  "Self-replicating traveling blobs"},
        {"coral",    0.0545, 0.062,  "Branching coral-like growth"},
        {"worms",    0.046,  0.063,  "Wriggling worm-like structures"},
    };
    return kPresets;
}

inline const Preset* find_preset(const std::string& name) {
    for (const auto& p : presets()) {
        if (p.name == name) return &p;
    }
    return nullptr;
}
