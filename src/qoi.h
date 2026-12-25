#pragma once
// a small decoder for QOI images (qoiformat.org)
#include <SDL.h>
#include <cstring>
#include <vector>
inline bool qoiDecode(const unsigned char* d, unsigned len, int& w, int& h, std::vector<Uint8>& out) {
    if (len < 22 || std::memcmp(d, "qoif", 4) != 0) return false;
    w = (d[4] << 24) | (d[5] << 16) | (d[6] << 8) | d[7]; h = (d[8] << 24) | (d[9] << 16) | (d[10] << 8) | d[11];
    if (w <= 0 || h <= 0 || w > 8192 || h > 8192) return false;
    out.assign((size_t)w * h * 4, 0);
    Uint8 idx[64][4] = {}; Uint8 px[4] = {0, 0, 0, 255};
    size_t p = 14, end = len - 8; int run = 0;
    for (size_t o = 0; o < out.size(); o += 4) {
        if (run > 0) run--;
        else if (p < end) {
            int b = d[p++];
            if (b == 0xFE) { px[0] = d[p]; px[1] = d[p + 1]; px[2] = d[p + 2]; p += 3; }
            else if (b == 0xFF) { px[0] = d[p]; px[1] = d[p + 1]; px[2] = d[p + 2]; px[3] = d[p + 3]; p += 4; }
            else if ((b & 0xC0) == 0x00) { std::memcpy(px, idx[b], 4); }
            else if ((b & 0xC0) == 0x40) { px[0] += ((b >> 4) & 3) - 2; px[1] += ((b >> 2) & 3) - 2; px[2] += (b & 3) - 2; }
            else if ((b & 0xC0) == 0x80) { int b2 = d[p++], dg = (b & 0x3F) - 32; px[0] += dg - 8 + ((b2 >> 4) & 15); px[1] += dg; px[2] += dg - 8 + (b2 & 15); }
            else run = b & 0x3F;
            Uint8* e = idx[(px[0] * 3 + px[1] * 5 + px[2] * 7 + px[3] * 11) % 64]; std::memcpy(e, px, 4);
        }
        std::memcpy(&out[o], px, 4);
    }
    return true;
}

