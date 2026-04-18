# turing-terminal

Gray-Scott reaction-diffusion patterns, rendered live in your terminal.

A single-binary C++17 simulation of one of the most beautiful objects in
mathematics: a system of two PDEs that, starting from a handful of random
perturbations, organizes itself into spots, stripes, mazes, coral, worms, and
self-replicating solitons — the same math Alan Turing proposed in *The
Chemical Basis of Morphogenesis* (1952) to explain how a zebra gets its
stripes.

No GPU. No ncurses. No X server. Just `stdout`, ANSI truecolor, and the
Unicode upper-half-block character doing the work of a framebuffer.

## The math

Gray-Scott is two coupled reaction-diffusion equations on a 2D grid:

```
  ∂U/∂t = Dᵤ ∇²U − U V²  +  F (1 − U)
  ∂V/∂t = Dᵥ ∇²V + U V²  −  (F + k) V
```

- `U` is a substrate that decays back toward 1 at rate `F` (the *feed* rate).
- `V` is an autocatalytic activator that eats `U` in the `U V²` term and
  decays at rate `F + k` (the *kill* rate).
- `Dᵤ` and `Dᵥ` are diffusion coefficients; the activator diffuses slower
  than the substrate, which is what makes the instability interesting.

Tiny perturbations in an otherwise uniform `(U=1, V=0)` field get amplified
by the non-linearity, and the ratio `F / k` decides what wins. A grid of the
same equations with different `(F, k)` produces wildly different worlds —
spots at `(0.037, 0.065)`, solitons at `(0.014, 0.054)`, zebra stripes at
`(0.022, 0.051)`.

Time is advanced with forward Euler, `dt = 1`. The Laplacian uses a 9-point
stencil (4 edges at weight 0.2, 4 corners at weight 0.05, center at −1) on a
toroidally-wrapped grid so patterns tile seamlessly at the edges.

## Install

Requires a C++17 compiler (`g++` or `clang++`) and `make`. No other deps.

```bash
git clone https://github.com/SaiAmartya/turing-terminal.git
cd turing-terminal
make
./build/turing-terminal
```

Or install system-wide:

```bash
sudo make install
turing-terminal
```

## Usage

```bash
turing-terminal                      # spots preset, full-terminal, 30 fps
turing-terminal -p mazes             # switch preset
turing-terminal -p solitons -c viridis
turing-terminal -w 80 -H 40 -s 20    # fixed size, 20 sim steps per frame
turing-terminal --no-color           # ASCII fallback (great for SSH / logs)
turing-terminal --ticks 300          # run 300 frames and exit (headless-friendly)
```

### Controls (while running)

| Key       | Action                                   |
|-----------|------------------------------------------|
| `space`   | pause / resume                           |
| `r`       | reseed with a new random perturbation    |
| `1`–`6`   | switch preset on the fly                 |
| `[` / `]` | slow down / speed up simulation          |
| `q`       | quit                                     |

### Presets

| # | Name     | F       | k       | Vibe                               |
|---|----------|---------|---------|------------------------------------|
| 1 | spots    | 0.0367  | 0.0649  | Isolated dots that divide and drift |
| 2 | stripes  | 0.022   | 0.051   | Parallel zebra stripes              |
| 3 | mazes    | 0.029   | 0.057   | Self-organizing maze corridors      |
| 4 | solitons | 0.014   | 0.054   | Self-replicating traveling blobs    |
| 5 | coral    | 0.0545  | 0.062   | Branching coral-like growth         |
| 6 | worms    | 0.046   | 0.063   | Wriggling worm-like structures      |

## Rendering trick

Each terminal row draws **two** grid rows: the foreground color of the half-
block character `▀` (U+2580) is the upper pixel, the background color is the
lower pixel. That doubles vertical resolution for free, and ANSI truecolor
(`\x1b[38;2;R;G;Bm`) gives you the full 24-bit palette from the Turbo
colormap. The whole frame is built into a single string buffer and flushed
with one `fwrite` to avoid tearing.

## Project layout

```
src/
  main.cpp        CLI, input handling, main loop, terminal setup
  grid.hpp        Gray-Scott step + 9-point Laplacian on a toroidal grid
  renderer.hpp    half-block truecolor ANSI renderer
  colormap.hpp    Turbo / Viridis / Inferno / grayscale
  presets.hpp     named (F, k) parameter sets
tests/
  test_simulation.cpp  unit tests — no external framework
  smoke_test.sh        end-to-end CLI smoke test
```

## Testing

```bash
make test    # unit tests: math invariants, determinism, preset sanity
make smoke   # runs the binary across every preset × colormap, 5 ticks each
```

CI runs both on Ubuntu and macOS via GitHub Actions on every push.

## Why

A reaction-diffusion simulator is one of those problems where the fun-to-lines
ratio is absurd. 200 lines of forward-Euler numerics, a 3-line ANSI trick,
and suddenly your terminal is a petri dish growing coral. I wanted something
a reader could clone, `make`, and run in under ten seconds — and leave
running in a split pane as an accidental lava lamp.

## License

MIT — see [LICENSE](LICENSE).

## References

- Turing, A. M. (1952). *The Chemical Basis of Morphogenesis*. Phil. Trans. R. Soc. B.
- Pearson, J. E. (1993). *Complex patterns in a simple system*. Science, 261(5118), 189–192.
- Mrob's Gray-Scott pattern gallery: <https://mrob.com/pub/comp/xmorphia/>
