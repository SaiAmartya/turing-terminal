#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <iostream>
#include <string>
#include <thread>

#include <fcntl.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>

#include "grid.hpp"
#include "presets.hpp"
#include "renderer.hpp"

namespace {

termios g_saved_tios;
bool g_tios_saved = false;
std::atomic<bool> g_running{true};

void restore_terminal() {
    if (g_tios_saved) {
        tcsetattr(STDIN_FILENO, TCSANOW, &g_saved_tios);
    }
    std::fputs("\x1b[0m\x1b[?25h\x1b[?1049l", stdout); // reset, show cursor, leave alt screen
    std::fflush(stdout);
}

void handle_signal(int) {
    g_running.store(false);
}

void enter_raw_mode() {
    if (!isatty(STDIN_FILENO)) return;
    tcgetattr(STDIN_FILENO, &g_saved_tios);
    g_tios_saved = true;
    termios t = g_saved_tios;
    t.c_lflag &= ~(ICANON | ECHO);
    t.c_cc[VMIN] = 0;
    t.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSANOW, &t);
}

struct WinSize { int cols; int rows; };

WinSize detect_winsize(int w_override, int h_override) {
    WinSize ws{120, 40};
    winsize sz{};
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &sz) == 0 && sz.ws_col > 0 && sz.ws_row > 0) {
        ws.cols = sz.ws_col;
        ws.rows = sz.ws_row;
    }
    if (w_override > 0) ws.cols = w_override;
    if (h_override > 0) ws.rows = h_override;
    return ws;
}

void print_help() {
    std::puts(
        "turing-terminal — Gray-Scott reaction-diffusion in your terminal\n"
        "\n"
        "USAGE:\n"
        "  turing-terminal [OPTIONS]\n"
        "\n"
        "OPTIONS:\n"
        "  -p, --preset NAME     spots|stripes|mazes|solitons|coral|worms (default: spots)\n"
        "  -w, --width N         grid width  (default: auto from TTY)\n"
        "  -H, --height N        grid height (default: auto from TTY, doubled internally)\n"
        "  -s, --speed N         simulation steps per frame (default: 10)\n"
        "  -c, --colormap NAME   turbo|viridis|inferno|grayscale (default: turbo)\n"
        "  -t, --ticks N         exit after N frames (0 = run until 'q'; default: 0)\n"
        "      --fps N           target frames per second (default: 30)\n"
        "      --seed N          RNG seed (default: time-based)\n"
        "      --no-color        disable truecolor; fall back to ASCII shading\n"
        "      --no-alt-screen   render inline instead of in alternate screen\n"
        "  -h, --help            show this message\n"
        "\n"
        "CONTROLS (while running):\n"
        "  space    pause / resume\n"
        "  r        reseed with a new random perturbation\n"
        "  1-6      switch preset on the fly\n"
        "  [ / ]    slow down / speed up simulation\n"
        "  q        quit\n"
    );
}

struct Args {
    std::string preset = "spots";
    std::string colormap = "turbo";
    int width = 0;
    int height = 0;
    int speed = 10;
    int ticks = 0;
    int fps = 30;
    std::uint64_t seed = 0;
    bool seed_set = false;
    bool color = true;
    bool alt_screen = true;
    bool show_help = false;
};

bool parse_int(const char* s, int& out) {
    if (!s || !*s) return false;
    char* end = nullptr;
    long v = std::strtol(s, &end, 10);
    if (end == s || *end != '\0') return false;
    out = int(v);
    return true;
}

bool parse_u64(const char* s, std::uint64_t& out) {
    if (!s || !*s) return false;
    char* end = nullptr;
    unsigned long long v = std::strtoull(s, &end, 10);
    if (end == s || *end != '\0') return false;
    out = std::uint64_t(v);
    return true;
}

int parse_args(int argc, char** argv, Args& a) {
    auto need_value = [&](int& i, const char* flag) -> const char* {
        if (i + 1 >= argc) {
            std::fprintf(stderr, "error: %s requires a value\n", flag);
            return nullptr;
        }
        return argv[++i];
    };
    for (int i = 1; i < argc; ++i) {
        std::string f = argv[i];
        if (f == "-h" || f == "--help") { a.show_help = true; }
        else if (f == "-p" || f == "--preset")   { auto v = need_value(i, argv[i - 0]); if (!v) return 2; a.preset = v; }
        else if (f == "-c" || f == "--colormap") { auto v = need_value(i, argv[i - 0]); if (!v) return 2; a.colormap = v; }
        else if (f == "-w" || f == "--width")    { auto v = need_value(i, argv[i - 0]); if (!v) return 2; if (!parse_int(v, a.width))  return 2; }
        else if (f == "-H" || f == "--height")   { auto v = need_value(i, argv[i - 0]); if (!v) return 2; if (!parse_int(v, a.height)) return 2; }
        else if (f == "-s" || f == "--speed")    { auto v = need_value(i, argv[i - 0]); if (!v) return 2; if (!parse_int(v, a.speed))  return 2; }
        else if (f == "-t" || f == "--ticks")    { auto v = need_value(i, argv[i - 0]); if (!v) return 2; if (!parse_int(v, a.ticks))  return 2; }
        else if (f == "--fps")                   { auto v = need_value(i, argv[i - 0]); if (!v) return 2; if (!parse_int(v, a.fps))    return 2; }
        else if (f == "--seed")                  { auto v = need_value(i, argv[i - 0]); if (!v) return 2; if (!parse_u64(v, a.seed))   return 2; a.seed_set = true; }
        else if (f == "--no-color")              { a.color = false; }
        else if (f == "--no-alt-screen")         { a.alt_screen = false; }
        else {
            std::fprintf(stderr, "error: unknown option '%s'\n", f.c_str());
            return 2;
        }
    }
    return 0;
}

// Non-blocking key read. Returns 0 if no key is pending.
char read_key() {
    char c = 0;
    ssize_t n = read(STDIN_FILENO, &c, 1);
    return (n == 1) ? c : 0;
}

} // namespace

int main(int argc, char** argv) {
    Args a;
    int rc = parse_args(argc, argv, a);
    if (rc != 0) return rc;
    if (a.show_help) { print_help(); return 0; }

    const Preset* preset = find_preset(a.preset);
    if (!preset) {
        std::fprintf(stderr, "error: unknown preset '%s'. Try: spots stripes mazes solitons coral worms\n",
                     a.preset.c_str());
        return 2;
    }

    WinSize ws = detect_winsize(a.width, a.height);
    // Subtract 1 row for the status line.
    int rows = std::max(6, ws.rows - 1);
    int cols = std::max(10, ws.cols);
    // Internal grid is 2x vertical resolution because each terminal row
    // renders two grid rows via the half-block trick.
    std::size_t grid_w = std::size_t(cols);
    std::size_t grid_h = std::size_t(rows) * 2;

    std::uint64_t seed = a.seed_set ? a.seed :
        std::uint64_t(std::chrono::steady_clock::now().time_since_epoch().count());

    Grid grid(grid_w, grid_h);
    grid.seed(seed);
    Renderer renderer(a.colormap, a.color);

    std::signal(SIGINT,  handle_signal);
    std::signal(SIGTERM, handle_signal);
    std::atexit(restore_terminal);

    bool interactive = isatty(STDIN_FILENO) && a.ticks == 0;
    if (interactive) enter_raw_mode();

    if (a.alt_screen) {
        std::fputs("\x1b[?1049h\x1b[?25l\x1b[2J\x1b[H", stdout); // alt screen, hide cursor, clear
        std::fflush(stdout);
    } else {
        std::fputs("\x1b[2J\x1b[H", stdout);
    }

    bool paused = false;
    int speed = a.speed;
    std::string current_preset = preset->name;
    double feed = preset->feed;
    double kill = preset->kill;
    int frame = 0;

    const auto frame_dur = std::chrono::microseconds(
        a.fps > 0 ? 1'000'000 / a.fps : 33'333);

    while (g_running.load()) {
        auto t0 = std::chrono::steady_clock::now();

        if (interactive) {
            char k;
            while ((k = read_key()) != 0) {
                if (k == 'q' || k == 'Q' || k == 3 /*C-c*/) g_running.store(false);
                else if (k == ' ') paused = !paused;
                else if (k == 'r' || k == 'R') {
                    seed = std::uint64_t(std::chrono::steady_clock::now().time_since_epoch().count());
                    grid.seed(seed);
                } else if (k == '[') speed = std::max(1, speed - 1);
                else if (k == ']') speed = std::min(200, speed + 1);
                else if (k >= '1' && k <= '9') {
                    std::size_t idx = std::size_t(k - '1');
                    if (idx < presets().size()) {
                        const Preset& p = presets()[idx];
                        current_preset = p.name;
                        feed = p.feed;
                        kill = p.kill;
                    }
                }
            }
        }

        if (!paused) grid.step(speed, feed, kill);

        char status[256];
        std::snprintf(status, sizeof(status),
            "\x1b[0m turing-terminal ▸ %s  F=%.4f k=%.4f  speed=%d  frame=%d%s  [q] quit  [space] pause  [r] reseed  [1-6] preset  ",
            current_preset.c_str(), feed, kill, speed, frame, paused ? "  [PAUSED]" : "");
        renderer.draw(grid, status);

        ++frame;
        if (a.ticks > 0 && frame >= a.ticks) break;

        auto elapsed = std::chrono::steady_clock::now() - t0;
        auto remaining = frame_dur - elapsed;
        if (remaining.count() > 0) std::this_thread::sleep_for(remaining);
    }

    return 0;
}
