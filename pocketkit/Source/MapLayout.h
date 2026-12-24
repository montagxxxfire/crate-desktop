// PocketKit - puts sounds on a 2-D map so that ones that sound alike sit next to each other.
// Nearest neighbours in fingerprint space, then a UMAP-style layout: neighbours pull together, everything
// else pushes apart. Framework-independent C++17, and repeatable (same sounds, same map).
#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <functional>
#include <thread>
#include <vector>

namespace pkit
{
inline float dist2 (const float* a, const float* b, int dims)
{
    float s[8] {};
    for (int i = 0; i < dims; i += 8) for (int k = 0; k < 8; ++k) { const float d = a[i + k] - b[i + k]; s[k] += d * d; }
    return s[0] + s[1] + s[2] + s[3] + s[4] + s[5] + s[6] + s[7];
}
// different kinds of drum sit a little further apart than sound alone says, so the map has readable regions
inline float typeGap (int a, int b) { return a == b ? 0.0f : 0.55f; }

struct MapInput
{
    int n = 0, dims = 0;
    const float* f = nullptr;            // n * dims
    const std::uint8_t* type = nullptr;
    const float* start = nullptr;        // n * 2, NaN where a sound has no place yet; may be null
};

inline std::vector<float> layoutMap (const MapInput& in, int threads, const std::function<bool()>& cancelled)
{
    const int n = in.n;
    std::vector<float> pos ((size_t) n * 2, 0.0f);
    if (n == 0) return pos;
    if (n < 4) { for (int i = 0; i < n; ++i) { pos[(size_t) i * 2] = (float) i * 0.3f; } return pos; }
    const int K = std::min (12, n - 1);
    std::vector<int> nn ((size_t) n * (size_t) K);
    std::vector<float> nd ((size_t) n * (size_t) K);

    std::atomic<int> next { 0 };
    std::atomic<bool> stop { false };
    auto work = [&] {
        std::vector<std::pair<float, int>> best;
        for (;;)
        {
            const int i0 = next.fetch_add (64);
            if (i0 >= n || stop) return;
            if (cancelled()) { stop = true; return; }
            for (int i = i0; i < std::min (n, i0 + 64); ++i)
            {
                best.clear();
                float worst = 1.0e30f;
                const float* a = in.f + (size_t) i * (size_t) in.dims;
                for (int j = 0; j < n; ++j)
                {
                    if (j == i) continue;
                    const float d = dist2 (a, in.f + (size_t) j * (size_t) in.dims, in.dims) + typeGap (in.type[i], in.type[j]);
                    if ((int) best.size() < K) { best.push_back ({ d, j }); std::push_heap (best.begin(), best.end()); worst = best.front().first; }
                    else if (d < worst) { std::pop_heap (best.begin(), best.end()); best.back() = { d, j }; std::push_heap (best.begin(), best.end()); worst = best.front().first; }
                }
                std::sort (best.begin(), best.end());
                for (int k = 0; k < K; ++k) { nn[(size_t) (i * K + k)] = best[(size_t) k].second; nd[(size_t) (i * K + k)] = std::sqrt (best[(size_t) k].first); }
            }
        }
    };
    {
        std::vector<std::thread> ts;
        for (int t = 1; t < threads; ++t) ts.emplace_back (work);
        work();
        for (auto& t : ts) t.join();
    }
    if (stop) return {};

    // how strongly each pair is linked
    std::vector<float> w ((size_t) n * (size_t) K);
    for (int i = 0; i < n; ++i)
    {
        const float* d = &nd[(size_t) (i * K)];
        const float rho = d[0], target = std::log2 ((float) K + 1.0f);
        float lo = 0, hi = 1.0e6f, sig = 1;
        for (int it = 0; it < 40; ++it)
        {
            float s = 0; for (int k = 0; k < K; ++k) s += std::exp (-std::max (0.0f, d[k] - rho) / sig);
            if (std::abs (s - target) < 1.0e-3f) break;
            if (s > target) { hi = sig; sig = (lo + hi) * 0.5f; } else { lo = sig; sig = hi > 1.0e5f ? sig * 2.0f : (lo + hi) * 0.5f; }
        }
        for (int k = 0; k < K; ++k) w[(size_t) (i * K + k)] = std::exp (-std::max (0.0f, d[k] - rho) / std::max (1.0e-4f, sig));
    }

    // starting places: where they were, or the two directions the sounds differ in most
    std::uint64_t seed = 0x51ed2701a4f1c39bull;
    auto rnd = [&seed] { seed ^= seed << 13; seed ^= seed >> 7; seed ^= seed << 17; return (std::uint32_t) (seed >> 32); };
    auto rf = [&] { return (float) (rnd() >> 8) / 16777216.0f - 0.5f; };
    int placed = 0;
    if (in.start != nullptr) for (int i = 0; i < n; ++i) if (! std::isnan (in.start[i * 2])) ++placed;
    const bool warm = placed > n / 3;
    {
        const int D = in.dims;
        std::vector<double> mean ((size_t) D, 0.0), cov ((size_t) (D * D), 0.0);
        const int stride = std::max (1, n / 4000);
        int m = 0;
        for (int i = 0; i < n; i += stride, ++m) for (int d = 0; d < D; ++d) mean[(size_t) d] += in.f[i * D + d];
        for (auto& v : mean) v /= m;
        for (int i = 0; i < n; i += stride) for (int a = 0; a < D; ++a) for (int b = 0; b < D; ++b) cov[(size_t) (a * D + b)] += (in.f[i * D + a] - mean[(size_t) a]) * (in.f[i * D + b] - mean[(size_t) b]) / m;
        std::vector<double> v1, v2;
        for (int c = 0; c < 2; ++c)
        {
            std::vector<double> v ((size_t) D);
            for (auto& x : v) x = rf();
            for (int it = 0; it < 120; ++it)
            {
                std::vector<double> u ((size_t) D, 0.0);
                for (int a = 0; a < D; ++a) for (int b = 0; b < D; ++b) u[(size_t) a] += cov[(size_t) (a * D + b)] * v[(size_t) b];
                if (c == 1) { double dt = 0; for (int a = 0; a < D; ++a) dt += u[(size_t) a] * v1[(size_t) a]; for (int a = 0; a < D; ++a) u[(size_t) a] -= dt * v1[(size_t) a]; }
                double l = 1.0e-12; for (double x : u) l += x * x; l = std::sqrt (l);
                for (int a = 0; a < D; ++a) v[(size_t) a] = u[(size_t) a] / l;
            }
            (c == 0 ? v1 : v2) = v;
        }
        double sx = 1.0e-9;
        for (int i = 0; i < n; ++i)
        {
            double a = 0, b = 0;
            for (int d = 0; d < D; ++d) { const double q = in.f[i * D + d] - mean[(size_t) d]; a += q * v1[(size_t) d]; b += q * v2[(size_t) d]; }
            pos[(size_t) i * 2] = (float) a; pos[(size_t) i * 2 + 1] = (float) b;
            sx = std::max (sx, std::max (std::abs (a), std::abs (b)));
        }
        for (auto& p : pos) p = (float) (p / sx * 10.0) + rf() * 0.01f;
    }
    if (warm)
    {
        for (int i = 0; i < n; ++i) if (! std::isnan (in.start[i * 2])) { pos[(size_t) i * 2] = in.start[i * 2] * 20.0f - 10.0f; pos[(size_t) i * 2 + 1] = in.start[i * 2 + 1] * 20.0f - 10.0f; }
        for (int i = 0; i < n; ++i)
            if (std::isnan (in.start[i * 2]))
            {
                float x = 0, y = 0; int c = 0;
                for (int k = 0; k < K; ++k) { const int j = nn[(size_t) (i * K + k)]; if (! std::isnan (in.start[j * 2])) { x += pos[(size_t) j * 2]; y += pos[(size_t) j * 2 + 1]; ++c; } }
                if (c > 0) { pos[(size_t) i * 2] = x / (float) c + rf() * 0.2f; pos[(size_t) i * 2 + 1] = y / (float) c + rf() * 0.2f; }
            }
    }

    // pull neighbours together, push random others apart
    const float A = 0.992f, Bp = 1.112f;
    const int epochs = (n < 2000 ? 400 : n < 10000 ? 220 : 110) / (warm ? 2 : 1);
    std::vector<int> order ((size_t) n * (size_t) K);
    for (size_t i = 0; i < order.size(); ++i) order[i] = (int) i;
    for (size_t i = order.size(); i > 1; --i) std::swap (order[i - 1], order[rnd() % i]);
    for (int ep = 0; ep < epochs; ++ep)
    {
        if (cancelled()) return {};
        const float lr = (warm ? 0.35f : 1.0f) * (1.0f - (float) ep / (float) epochs);
        for (int e : order)
        {
            const float we = w[(size_t) e];
            if (we < 1.0f && rf() + 0.5f > we) continue;
            const int i = e / K, j = nn[(size_t) e];
            float *p = &pos[(size_t) i * 2], *q = &pos[(size_t) j * 2];
            auto clampStep = [] (float g) { return std::max (-4.0f, std::min (4.0f, g)); };
            {
                const float dx = p[0] - q[0], dy = p[1] - q[1], r2 = dx * dx + dy * dy;
                if (r2 > 1.0e-9f)
                {
                    const float pb = std::pow (r2, Bp - 1.0f), g = -2.0f * A * Bp * pb / (1.0f + A * pb * r2);
                    const float gx = clampStep (g * dx) * lr, gy = clampStep (g * dy) * lr;
                    p[0] += gx; p[1] += gy; q[0] -= gx; q[1] -= gy;
                }
            }
            for (int s = 0; s < 4; ++s)
            {
                const int o = (int) (rnd() % (std::uint32_t) n);
                if (o == i) continue;
                const float* z = &pos[(size_t) o * 2];
                const float dx = p[0] - z[0], dy = p[1] - z[1], r2 = dx * dx + dy * dy;
                const float g = 2.0f * Bp / ((0.001f + r2) * (1.0f + A * std::pow (r2, Bp)));
                p[0] += clampStep (g * dx) * lr; p[1] += clampStep (g * dy) * lr;
            }
        }
    }

    // to 0..1, ignoring a few far-out strays; the same scale both ways so distances stay honest
    std::vector<float> xs ((size_t) n), ys ((size_t) n);
    for (int i = 0; i < n; ++i) { xs[(size_t) i] = pos[(size_t) i * 2]; ys[(size_t) i] = pos[(size_t) i * 2 + 1]; }
    std::sort (xs.begin(), xs.end()); std::sort (ys.begin(), ys.end());
    const size_t lo = (size_t) (n / 200), hi = (size_t) (n - 1 - n / 200);
    const float span = std::max (1.0e-3f, std::max (xs[hi] - xs[lo], ys[hi] - ys[lo])), cx = (xs[lo] + xs[hi]) * 0.5f, cy = (ys[lo] + ys[hi]) * 0.5f;
    for (int i = 0; i < n; ++i)
    {
        pos[(size_t) i * 2]     = std::clamp (0.5f + (pos[(size_t) i * 2] - cx) / span * 0.94f, 0.0f, 1.0f);
        pos[(size_t) i * 2 + 1] = std::clamp (0.5f + (pos[(size_t) i * 2 + 1] - cy) / span * 0.94f, 0.0f, 1.0f);
    }
    // use the whole map: close up the empty gaps between groups (part-way to evenly filled along each axis) ...
    for (int ax = 0; ax < 2; ++ax)
    {
        std::vector<int> by ((size_t) n);
        for (int i = 0; i < n; ++i) by[(size_t) i] = i;
        std::sort (by.begin(), by.end(), [&] (int a, int b) { return pos[(size_t) a * 2 + (size_t) ax] < pos[(size_t) b * 2 + (size_t) ax]; });
        for (int k = 0; k < n; ++k) { float& v = pos[(size_t) by[(size_t) k] * 2 + (size_t) ax]; v = v * 0.35f + 0.65f * (0.03f + 0.94f * ((float) k + 0.5f) / (float) n); }
    }
    // ... then nudge dots apart until each has room to be clicked
    const float room = 0.62f / std::sqrt ((float) n);
    const int G = std::max (1, std::min (1024, (int) (1.0f / room)));
    std::vector<int> head, nextIn ((size_t) n);
    for (int it = 0; it < 60; ++it)
    {
        if (cancelled()) return {};
        head.assign ((size_t) (G * G), -1);
        auto cellOf = [&] (float v) { return std::clamp ((int) (v * (float) G), 0, G - 1); };
        for (int i = 0; i < n; ++i) { const int c = cellOf (pos[(size_t) i * 2 + 1]) * G + cellOf (pos[(size_t) i * 2]); nextIn[(size_t) i] = head[(size_t) c]; head[(size_t) c] = i; }
        for (int i = 0; i < n; ++i)
        {
            const int gx = cellOf (pos[(size_t) i * 2]), gy = cellOf (pos[(size_t) i * 2 + 1]);
            for (int y = std::max (0, gy - 1); y <= std::min (G - 1, gy + 1); ++y)
                for (int x = std::max (0, gx - 1); x <= std::min (G - 1, gx + 1); ++x)
                    for (int j = head[(size_t) (y * G + x)]; j >= 0; j = nextIn[(size_t) j])
                    {
                        if (j <= i) continue;
                        float dx = pos[(size_t) i * 2] - pos[(size_t) j * 2], dy = pos[(size_t) i * 2 + 1] - pos[(size_t) j * 2 + 1], d = std::sqrt (dx * dx + dy * dy);
                        if (d >= room) continue;
                        if (d < 1.0e-6f) { dx = rf() * room; dy = rf() * room; d = std::sqrt (dx * dx + dy * dy) + 1.0e-6f; }
                        const float push = (room - d) * 0.25f / d;
                        pos[(size_t) i * 2] += dx * push; pos[(size_t) i * 2 + 1] += dy * push; pos[(size_t) j * 2] -= dx * push; pos[(size_t) j * 2 + 1] -= dy * push;
                    }
        }
        for (auto& v : pos) v = std::clamp (v, 0.0f, 1.0f);
    }
    return pos;
}
} // namespace pkit
