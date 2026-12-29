/*
 * TokuColorLab - OpenFX Color Space & Channel Mixing Suite
 * Copyright (C) 2026 Tokujou15
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://gnu.org>.
 */

#pragma once

#include <algorithm>
#include <cmath>
#include <initializer_list>

namespace TokuColor {

constexpr float PI = 3.14159265358979323846f;
constexpr float TWO_PI = 6.28318530717958647692f;

struct Vec3 {
    float x, y, z;
};

enum class OOGMode {
    GamutClip = 0, // Preserve Hue & Lightness/Intensity by scaling Saturation/Chroma
    NaiveClamp = 1 // Simple per-channel [0, 1] RGB clamp
};

inline float clamp01(float v) {
    return std::max(0.0f, std::min(1.0f, v));
}

inline float wrap01(float v) {
    v = std::fmod(v, 1.0f);
    return (v < 0.0f) ? (v + 1.0f) : v;
}

// ============================================================================
// 1. Classic HSL (H, S, L in)
// ============================================================================

inline Vec3 rgbToHsl(Vec3 rgb) {
    float r = clamp01(rgb.x), g = clamp01(rgb.y), b = clamp01(rgb.z);
    float maxC = std::max({r, g, b});
    float minC = std::min({r, g, b});
    float l = 0.5f * (maxC + minC);
    float d = maxC - minC;

    if (d <= 1e-7f) return {0.0f, 0.0f, l};

    float s = (l > 0.5f) ? (d / (2.0f - maxC - minC)) : (d / (maxC + minC));
    float h = 0.0f;
    if (maxC == r)      h = (g - b) / d + (g < b ? 6.0f : 0.0f);
    else if (maxC == g) h = (b - r) / d + 2.0f;
    else                h = (r - g) / d + 4.0f;
    return {wrap01(h / 6.0f), clamp01(s), clamp01(l)};
}

inline float hueToRgbHelper(float p, float q, float t) {
    t = wrap01(t);
    if (t < 1.0f / 6.0f) return p + (q - p) * 6.0f * t;
    if (t < 0.5f)        return q;
    if (t < 2.0f / 3.0f) return p + (q - p) * (2.0f / 3.0f - t) * 6.0f;
    return p;
}

inline Vec3 hslToRgb(Vec3 hsl) {
    float h = wrap01(hsl.x), s = clamp01(hsl.y), l = clamp01(hsl.z);
    if (s <= 1e-7f) return {l, l, l};

    float q = (l < 0.5f) ? (l * (1.0f + s)) : (l + s - l * s);
    float p = 2.0f * l - q;
    return {
        clamp01(hueToRgbHelper(p, q, h + 1.0f / 3.0f)),
        clamp01(hueToRgbHelper(p, q, h)),
        clamp01(hueToRgbHelper(p, q, h - 1.0f / 3.0f))
    };
}

// ============================================================================
// 2. Classic HSV (H, S, V in)
// ============================================================================

inline Vec3 rgbToHsv(Vec3 rgb) {
    float r = clamp01(rgb.x), g = clamp01(rgb.y), b = clamp01(rgb.z);
    float maxC = std::max({r, g, b});
    float minC = std::min({r, g, b});
    float d = maxC - minC;
    float v = maxC;
    float s = (maxC <= 1e-7f) ? 0.0f : (d / maxC);

    if (d <= 1e-7f) return {0.0f, 0.0f, v};

    float h = 0.0f;
    if (maxC == r)      h = (g - b) / d + (g < b ? 6.0f : 0.0f);
    else if (maxC == g) h = (b - r) / d + 2.0f;
    else                h = (r - g) / d + 4.0f;
    return {wrap01(h / 6.0f), clamp01(s), clamp01(v)};
}

inline Vec3 hsvToRgb(Vec3 hsv) {
    float h = wrap01(hsv.x) * 6.0f;
    float s = clamp01(hsv.y);
    float v = clamp01(hsv.z);

    int i = static_cast<int>(std::floor(h));
    float f = h - i;
    float p = v * (1.0f - s);
    float q = v * (1.0f - f * s);
    float t = v * (1.0f - (1.0f - f) * s);

    switch (i % 6) {
        case 0: return {v, t, p};
        case 1: return {q, v, p};
        case 2: return {p, v, t};
        case 3: return {p, q, v};
        case 4: return {t, p, v};
        default: return {v, p, q};
    }
}

// ============================================================================
// 3. HSI with Out-of-Gamut (OOG) Saturation Scaling
// ============================================================================

inline Vec3 rgbToHsi(Vec3 rgb) {
    float r = clamp01(rgb.x), g = clamp01(rgb.y), b = clamp01(rgb.z);
    float i = (r + g + b) / 3.0f;
    float minC = std::min({r, g, b});

    if (i <= 1e-7f) return {0.0f, 0.0f, 0.0f};

    float s = 1.0f - (minC / i);
    if (s <= 1e-7f) return {0.0f, 0.0f, clamp01(i)};

    float num = 0.5f * ((r - g) + (r - b));
    float den = std::sqrt((r - g) * (r - g) + (r - b) * (g - b));
    float theta = (den <= 1e-7f) ? 0.0f : std::acos(std::max(-1.0f, std::min(1.0f, num / den)));
    if (b > g) theta = TWO_PI - theta;
    return {wrap01(theta / TWO_PI), clamp01(s), clamp01(i)};
}

inline Vec3 hsiToRgbRaw(float h, float s, float i) {
    float H = wrap01(h) * TWO_PI;
    constexpr float THIRD = TWO_PI / 3.0f;
    constexpr float SIXTH = PI / 3.0f;

    int sector = static_cast<int>(H / THIRD) % 3;
    float localH = std::max(0.0f, std::min(THIRD, H - sector * THIRD));

    float c0 = i * (1.0f - s);
    float c1 = i * (1.0f + (s * std::cos(localH)) / std::cos(SIXTH - localH));
    float c2 = 3.0f * i - (c0 + c1);

    if (sector == 0) return {c1, c2, c0};
    if (sector == 1) return {c0, c1, c2};
    return {c2, c0, c1};
}

inline Vec3 hsiToRgb(Vec3 hsi, OOGMode mode) {
    float h = wrap01(hsi.x);
    float s = clamp01(hsi.y);
    float i = clamp01(hsi.z);

    if (i <= 1e-7f) return {0.0f, 0.0f, 0.0f};
    if (i >= 1.0f - 1e-7f) return {1.0f, 1.0f, 1.0f};
    if (s <= 1e-7f) return {i, i, i};

    Vec3 raw = hsiToRgbRaw(h, s, i);

    if (mode == OOGMode::GamutClip) {
        float maxVal = std::max({raw.x, raw.y, raw.z});
        if (maxVal > 1.0f) {
            float scale = (1.0f - i) / (maxVal - i);
            s *= clamp01(scale);
            raw = hsiToRgbRaw(h, s, i);
        }
    }

    return {clamp01(raw.x), clamp01(raw.y), clamp01(raw.z)};
}

} // namespace TokuColor
