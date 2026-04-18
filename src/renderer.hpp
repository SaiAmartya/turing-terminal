#pragma once
#include <cstdio>
#include <string>
#include <vector>

#include "colormap.hpp"
#include "grid.hpp"

// Render the grid using the Unicode upper-half-block character "▀".
// Foreground = top row's cell color, background = bottom row's cell color.
// This doubles vertical resolution: one terminal row shows two grid rows.
class Renderer {
public:
    Renderer(const std::string& colormap, bool color)
        : colormap_(colormap), color_(color) {
        buf_.reserve(1 << 16);
    }

    // Moves the cursor to (1,1) and redraws the whole frame.
    // Uses a single buffered fwrite so we don't flicker-fight the TTY.
    void draw(const Grid& g, const std::string& status_line) {
        buf_.clear();
        buf_ += "\x1b[H"; // cursor home

        const std::size_t w = g.width();
        const std::size_t h = g.height();

        if (color_) {
            for (std::size_t y = 0; y + 1 < h; y += 2) {
                RGB last_fg{255, 255, 255};
                RGB last_bg{0, 0, 0};
                bool first = true;
                for (std::size_t x = 0; x < w; ++x) {
                    RGB fg = apply_colormap(colormap_, g.v_at(x, y)     * 3.0);
                    RGB bg = apply_colormap(colormap_, g.v_at(x, y + 1) * 3.0);
                    if (first || fg.r != last_fg.r || fg.g != last_fg.g || fg.b != last_fg.b) {
                        append_fg(fg);
                        last_fg = fg;
                    }
                    if (first || bg.r != last_bg.r || bg.g != last_bg.g || bg.b != last_bg.b) {
                        append_bg(bg);
                        last_bg = bg;
                    }
                    first = false;
                    buf_ += "\xe2\x96\x80"; // U+2580 ▀
                }
                buf_ += "\x1b[0m\n";
            }
        } else {
            for (std::size_t y = 0; y < h; ++y) {
                for (std::size_t x = 0; x < w; ++x) {
                    buf_ += shade_char(g.v_at(x, y) * 3.0);
                }
                buf_ += '\n';
            }
        }

        buf_ += "\x1b[0m";
        buf_ += status_line;
        std::fwrite(buf_.data(), 1, buf_.size(), stdout);
        std::fflush(stdout);
    }

private:
    void append_fg(RGB c) {
        char tmp[32];
        int n = std::snprintf(tmp, sizeof(tmp), "\x1b[38;2;%u;%u;%um", c.r, c.g, c.b);
        buf_.append(tmp, n);
    }
    void append_bg(RGB c) {
        char tmp[32];
        int n = std::snprintf(tmp, sizeof(tmp), "\x1b[48;2;%u;%u;%um", c.r, c.g, c.b);
        buf_.append(tmp, n);
    }

    std::string colormap_;
    bool color_;
    std::string buf_;
};
