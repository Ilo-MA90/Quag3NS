// (Quagmire 3, Switch) the blur between levels: one soft step at a time, on the picture of the level just left (RGBA,
// 8 bits a channel). Each step is a box blur of radius r across and then down, with the edges held; steps add up, so a
// few frames of them come out as a smooth (Gaussian-like) blur, with no blocks or shimmer. Kept on its own so the
// mock-up tool draws exactly what the game draws. (Both passes walk the picture row by row, for speed.)
#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>

inline void softBlurStep(uint8_t* pic, int w, int h, int r) {        // (h rows of w pixels from pic)
    if (r <= 0 || w <= 0 || h <= 0 || !pic) return;
    const int n = 2 * r + 1, inv = (1 << 16) / n;                      // (dividing by n as a multiply)
    const size_t row = (size_t)w * 4;
    static std::vector<uint8_t> src; src.assign(pic, pic + row * h);                         // (the picture before this pass)
    for (int y = 0; y < h; y++) {                                      // across
        const uint8_t* s = &src[y * row]; uint8_t* d = &pic[y * row];
        for (int c = 0; c < 3; c++) {
            int sum = 0;
            for (int k = -r; k <= r; k++) sum += s[std::min(w - 1, std::max(0, k)) * 4 + c];
            for (int x = 0; x < w; x++) {
                d[x * 4 + c] = (uint8_t)((sum * inv + (1 << 15)) >> 16);
                sum += s[std::min(w - 1, x + r + 1) * 4 + c] - s[std::max(0, x - r) * 4 + c];
            }
        }
    }
    src.assign(pic, pic + row * h);                                    // down: a running sum for every column at once
    static std::vector<int> sum; sum.assign((size_t)w * 3, 0);
    for (int k = -r; k <= r; k++) { const uint8_t* s = &src[std::min(h - 1, std::max(0, k)) * row];
        for (int x = 0; x < w; x++) for (int c = 0; c < 3; c++) sum[x * 3 + c] += s[x * 4 + c]; }
    for (int y = 0; y < h; y++) {
        uint8_t* d = &pic[y * row];
        const uint8_t* add = &src[std::min(h - 1, y + r + 1) * row]; const uint8_t* sub = &src[std::max(0, y - r) * row];
        for (int x = 0; x < w; x++) for (int c = 0; c < 3; c++) {
            int& s = sum[x * 3 + c]; d[x * 4 + c] = (uint8_t)((s * inv + (1 << 15)) >> 16); s += add[x * 4 + c] - sub[x * 4 + c];
        }
    }
}
