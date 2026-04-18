#pragma once
#include <cstddef>
#include <random>
#include <vector>

// Gray-Scott reaction-diffusion model.
//
//   dU/dt = Du * laplacian(U) - U*V^2 + F * (1 - U)
//   dV/dt = Dv * laplacian(V) + U*V^2 - (F + k) * V
//
// U is the "substrate" (decays to 1), V the "activator" (the thing we draw).
// Laplacian uses the standard 9-point stencil with toroidal wrap so patterns
// tile seamlessly at the edges.

class Grid {
public:
    Grid(std::size_t width, std::size_t height)
        : w_(width), h_(height),
          u_(width * height, 1.0),
          v_(width * height, 0.0),
          u_next_(width * height, 1.0),
          v_next_(width * height, 0.0) {}

    std::size_t width() const { return w_; }
    std::size_t height() const { return h_; }

    double v_at(std::size_t x, std::size_t y) const {
        return v_[y * w_ + x];
    }

    // Seed the grid: U=1 everywhere, then drop a handful of square "V blobs"
    // at random positions. Without a seed perturbation the system is stuck
    // at the uniform equilibrium (U=1, V=0) and nothing happens.
    void seed(std::uint64_t rng_seed, int n_blobs = 20, int blob_half = 3) {
        std::fill(u_.begin(), u_.end(), 1.0);
        std::fill(v_.begin(), v_.end(), 0.0);
        std::mt19937_64 rng(rng_seed);
        std::uniform_int_distribution<int> xdist(blob_half, int(w_) - blob_half - 1);
        std::uniform_int_distribution<int> ydist(blob_half, int(h_) - blob_half - 1);
        for (int i = 0; i < n_blobs; ++i) {
            int cx = xdist(rng);
            int cy = ydist(rng);
            for (int dy = -blob_half; dy <= blob_half; ++dy) {
                for (int dx = -blob_half; dx <= blob_half; ++dx) {
                    std::size_t idx = std::size_t(cy + dy) * w_ + std::size_t(cx + dx);
                    u_[idx] = 0.5;
                    v_[idx] = 0.25;
                }
            }
        }
    }

    // Advance `steps` simulation timesteps using forward Euler.
    // dt=1 is fine for Gray-Scott at these diffusion rates; the stability
    // limit is dt < 0.5 / max(Du, Dv) with a 5-point stencil, and we're at
    // 0.16 — plenty of headroom.
    void step(int steps, double feed, double kill,
              double du = 0.16, double dv = 0.08, double dt = 1.0) {
        for (int s = 0; s < steps; ++s) {
            for (std::size_t y = 0; y < h_; ++y) {
                std::size_t ym = (y + h_ - 1) % h_;
                std::size_t yp = (y + 1) % h_;
                for (std::size_t x = 0; x < w_; ++x) {
                    std::size_t xm = (x + w_ - 1) % w_;
                    std::size_t xp = (x + 1) % w_;

                    std::size_t i  = y  * w_ + x;
                    std::size_t iN = ym * w_ + x;
                    std::size_t iS = yp * w_ + x;
                    std::size_t iW = y  * w_ + xm;
                    std::size_t iE = y  * w_ + xp;
                    std::size_t iNW = ym * w_ + xm;
                    std::size_t iNE = ym * w_ + xp;
                    std::size_t iSW = yp * w_ + xm;
                    std::size_t iSE = yp * w_ + xp;

                    // 9-point laplacian: 0.2 * edges + 0.05 * corners - 1 * center.
                    // Produces smoother, less axis-biased patterns than the 5-point form.
                    double lu =
                        0.20 * (u_[iN] + u_[iS] + u_[iW] + u_[iE]) +
                        0.05 * (u_[iNW] + u_[iNE] + u_[iSW] + u_[iSE]) -
                        1.00 * u_[i];
                    double lv =
                        0.20 * (v_[iN] + v_[iS] + v_[iW] + v_[iE]) +
                        0.05 * (v_[iNW] + v_[iNE] + v_[iSW] + v_[iSE]) -
                        1.00 * v_[i];

                    double uv2 = u_[i] * v_[i] * v_[i];
                    u_next_[i] = u_[i] + dt * (du * lu - uv2 + feed * (1.0 - u_[i]));
                    v_next_[i] = v_[i] + dt * (dv * lv + uv2 - (feed + kill) * v_[i]);
                }
            }
            u_.swap(u_next_);
            v_.swap(v_next_);
        }
    }

private:
    std::size_t w_, h_;
    std::vector<double> u_, v_, u_next_, v_next_;
};
