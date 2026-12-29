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
 *
 * ---------------------------------------------------------------------------
 * Third-Party Notices:
 * Okhsl, Okhsv, and sRGB Gamut Intersection Math:
 * Copyright (c) 2021 Björn Ottosson (https://bottosson.github.io)
 * Licensed under the MIT License.
 * ---------------------------------------------------------------------------
 */

#pragma once

#include "ColorMathBasic.hpp"

namespace TokuColor {

// ============================================================================
// sRGB Transfer Functions (Gamma <-> Linear)
// ============================================================================

inline float srgbTransferToLinear(float c) {
    if (c <= 0.04045f) return c / 12.92f;
    return std::pow((c + 0.055f) / 1.055f, 2.4f);
}

inline float linearToSrgbTransfer(float c) {
    if (c <= 0.0031308f) return 12.92f * c;
    return 1.055f * std::pow(c, 1.0f / 2.4f) - 0.055f;
}

inline Vec3 srgbToLinear(Vec3 rgb) {
    return {
        srgbTransferToLinear(std::max(0.0f, rgb.x)),
        srgbTransferToLinear(std::max(0.0f, rgb.y)),
        srgbTransferToLinear(std::max(0.0f, rgb.z))
    };
}

inline Vec3 linearToSrgb(Vec3 lin) {
    return {
        linearToSrgbTransfer(std::max(0.0f, lin.x)),
        linearToSrgbTransfer(std::max(0.0f, lin.y)),
        linearToSrgbTransfer(std::max(0.0f, lin.z))
    };
}

// ============================================================================
// Core Oklab <-> Linear sRGB & Gamut Intersection Helpers
// ============================================================================

inline Vec3 linearSrgbToOklab(Vec3 c) {
    float l = 0.4122214708f * c.x + 0.5363325363f * c.y + 0.0514459929f * c.z;
    float m = 0.2119034982f * c.x + 0.6806995451f * c.y + 0.1073969566f * c.z;
    float s = 0.0883024619f * c.x + 0.2817188376f * c.y + 0.6299787005f * c.z;

    float l_ = std::cbrt(std::max(0.0f, l));
    float m_ = std::cbrt(std::max(0.0f, m));
    float s_ = std::cbrt(std::max(0.0f, s));

    return {
        0.2104542553f * l_ + 0.7936177850f * m_ - 0.0040720468f * s_,
        1.9779984951f * l_ - 2.4285922050f * m_ + 0.4505937099f * s_,
        0.0259040371f * l_ + 0.7827717662f * m_ - 0.8086757660f * s_
    };
}

inline Vec3 oklabToLinearSrgb(Vec3 c) {
    float l_ = c.x + 0.3963377774f * c.y + 0.2158037573f * c.z;
    float m_ = c.x - 0.1055613458f * c.y - 0.0638541728f * c.z;
    float s_ = c.x - 0.0894841775f * c.y - 1.2914855480f * c.z;

    float l = l_ * l_ * l_;
    float m = m_ * m_ * m_;
    float s = s_ * s_ * s_;

    return {
        +4.0767416621f * l - 3.3077115913f * m + 0.2309699292f * s,
        -1.2684380046f * l + 2.6097574011f * m - 0.3413193965f * s,
        -0.0041960863f * l - 0.7034186147f * m + 1.7076147010f * s
    };
}

inline float computeMaxSaturation(float a, float b) {
    float k0, k1, k2, k3, k4, wl, wm, ws;

    if (-1.88170328f * a - 0.80936493f * b > 1.0f) {
        k0 = +1.19086277f; k1 = +1.76576728f; k2 = +0.59662641f; k3 = +0.75515197f; k4 = +0.56771245f;
        wl = +4.0767416621f; wm = -3.3077115913f; ws = +0.2309699292f;
    } else if (1.81444104f * a - 1.19445276f * b > 1.0f) {
        k0 = +0.73956515f; k1 = -0.45954404f; k2 = +0.08285427f; k3 = +0.12541070f; k4 = +0.14503204f;
        wl = -1.2684380046f; wm = +2.6097574011f; ws = -0.3413193965f;
    } else {
        k0 = +1.35733652f; k1 = -0.00915799f; k2 = -1.15130210f; k3 = -0.50559606f; k4 = +0.00692167f;
        wl = -0.0041960863f; wm = -0.7034186147f; ws = +1.7076147010f;
    }

    float S = k0 + k1 * a + k2 * b + k3 * a * a + k4 * a * b;

    float k_l = +0.3963377774f * a + 0.2158037573f * b;
    float k_m = -0.1055613458f * a - 0.0638541728f * b;
    float k_s = -0.0894841775f * a - 1.2914855480f * b;

    float l_ = 1.0f + S * k_l;
    float m_ = 1.0f + S * k_m;
    float s_ = 1.0f + S * k_s;

    float l = l_ * l_ * l_;
    float m = m_ * m_ * m_;
    float s = s_ * s_ * s_;

    float l_dS = 3.0f * k_l * l_ * l_;
    float m_dS = 3.0f * k_m * m_ * m_;
    float s_dS = 3.0f * k_s * s_ * s_;

    float l_dS2 = 6.0f * k_l * k_l * l_;
    float m_dS2 = 6.0f * k_m * k_m * m_;
    float s_dS2 = 6.0f * k_s * s_ * s_;

    float f  = wl * l     + wm * m     + ws * s;
    float f1 = wl * l_dS  + wm * m_dS  + ws * s_dS;
    float f2 = wl * l_dS2 + wm * m_dS2 + ws * s_dS2;

    return S - f * f1 / (f1 * f1 - 0.5f * f * f2);
}

struct LC {
    float L;
    float C;
};

inline LC findCusp(float a, float b) {
    float S_cusp = computeMaxSaturation(a, b);
    Vec3 rgb_at_max = oklabToLinearSrgb({1.0f, S_cusp * a, S_cusp * b});
    float maxC = std::max({rgb_at_max.x, rgb_at_max.y, rgb_at_max.z, 1e-7f});
    float L_cusp = std::cbrt(1.0f / maxC);
    return {L_cusp, L_cusp * S_cusp};
}

inline float findGamutIntersection(float a, float b, float L1, float C1, float L0, LC cusp) {
    float t;
    if (((L1 - L0) * cusp.C - (cusp.L - L0) * C1) <= 0.0f) {
        t = cusp.C * L0 / std::max(C1 * cusp.L + cusp.C * (L0 - L1), 1e-7f);
    } else {
        t = cusp.C * (L0 - 1.0f) / (C1 * (cusp.L - 1.0f) + cusp.C * (L0 - L1));

        float dL = L1 - L0;
        float dC = C1;

        float k_l = +0.3963377774f * a + 0.2158037573f * b;
        float k_m = -0.1055613458f * a - 0.0638541728f * b;
        float k_s = -0.0894841775f * a - 1.2914855480f * b;

        float l_dt = dL + dC * k_l;
        float m_dt = dL + dC * k_m;
        float s_dt = dL + dC * k_s;

        float L = L0 * (1.0f - t) + t * L1;
        float C = t * C1;

        float l_ = L + C * k_l;
        float m_ = L + C * k_m;
        float s_ = L + C * k_s;

        float l = l_ * l_ * l_;
        float m = m_ * m_ * m_;
        float s = s_ * s_ * s_;

        float ldt = 3.0f * l_dt * l_ * l_;
        float mdt = 3.0f * m_dt * m_ * m_;
        float sdt = 3.0f * s_dt * s_ * s_;

        float ldt2 = 6.0f * l_dt * l_dt * l_;
        float mdt2 = 6.0f * m_dt * m_dt * m_;
        float sdt2 = 6.0f * s_dt * s_dt * s_;

        float r  = 4.0767416621f * l - 3.3077115913f * m + 0.2309699292f * s - 1.0f;
        float r1 = 4.0767416621f * ldt - 3.3077115913f * mdt + 0.2309699292f * sdt;
        float r2 = 4.0767416621f * ldt2 - 3.3077115913f * mdt2 + 0.2309699292f * sdt2;
        float denom_r = r1 * r1 - 0.5f * r * r2;
        float u_r = (std::abs(denom_r) > 1e-12f) ? (r1 / denom_r) : 0.0f;
        float t_r = -r * u_r;

        float g  = -1.2684380046f * l + 2.6097574011f * m - 0.3413193965f * s - 1.0f;
        float g1 = -1.2684380046f * ldt + 2.6097574011f * mdt - 0.3413193965f * sdt;
        float g2 = -1.2684380046f * ldt2 + 2.6097574011f * mdt2 - 0.3413193965f * sdt2;
        float denom_g = g1 * g1 - 0.5f * g * g2;
        float u_g = (std::abs(denom_g) > 1e-12f) ? (g1 / denom_g) : 0.0f;
        float t_g = -g * u_g;

        float b_val = -0.0041960863f * l - 0.7034186147f * m + 1.7076147010f * s - 1.0f;
        float b1 = -0.0041960863f * ldt - 0.7034186147f * mdt + 1.7076147010f * sdt;
        float b2 = -0.0041960863f * ldt2 - 0.7034186147f * mdt2 + 1.7076147010f * sdt2;
        float denom_b = b1 * b1 - 0.5f * b_val * b2;
        float u_b = (std::abs(denom_b) > 1e-12f) ? (b1 / denom_b) : 0.0f;
        float t_b = -b_val * u_b;

        t_r = (u_r >= 0.0f) ? t_r : 10000.0f;
        t_g = (u_g >= 0.0f) ? t_g : 10000.0f;
        t_b = (u_b >= 0.0f) ? t_b : 10000.0f;

        t += std::min({t_r, t_g, t_b});
    }
    return t;
}

// ============================================================================
// Oklab & Oklch (with OOG Gamut Clipping)
// ============================================================================

inline Vec3 srgbToOklab(Vec3 rgb) {
    return linearSrgbToOklab(srgbToLinear(rgb));
}

inline Vec3 oklabToSrgb(Vec3 lab, OOGMode mode) {
    float L = clamp01(lab.x);
    float a = lab.y;
    float b = lab.z;

    if (L <= 1e-7f) return {0.0f, 0.0f, 0.0f};
    if (L >= 1.0f - 1e-7f) return {1.0f, 1.0f, 1.0f};

    Vec3 lin = oklabToLinearSrgb({L, a, b});

    if (mode == OOGMode::GamutClip) {
        if (lin.x < 0.0f || lin.x > 1.0f ||
            lin.y < 0.0f || lin.y > 1.0f ||
            lin.z < 0.0f || lin.z > 1.0f) {
            float C = std::sqrt(a * a + b * b);
            if (C > 1e-7f) {
                float a_ = a / C;
                float b_ = b / C;
                LC cusp = findCusp(a_, b_);
                float t = findGamutIntersection(a_, b_, L, C, L, cusp);
                float C_clipped = C * clamp01(t);
                lin = oklabToLinearSrgb({L, C_clipped * a_, C_clipped * b_});
            }
        }
    }

    return linearToSrgb({clamp01(lin.x), clamp01(lin.y), clamp01(lin.z)});
}

constexpr float OKLCH_MAX_CHROMA = 0.4f;

inline Vec3 srgbToOklch(Vec3 rgb) {
    Vec3 lab = srgbToOklab(rgb);
    float C = std::sqrt(lab.y * lab.y + lab.z * lab.z);
    float H = (C <= 1e-7f) ? 0.0f : wrap01(std::atan2(lab.z, lab.y) / TWO_PI);
    return {clamp01(lab.x), clamp01(C / OKLCH_MAX_CHROMA), H};
}

inline Vec3 oklchToSrgb(Vec3 lch, OOGMode mode) {
    float L = clamp01(lch.x);
    float C = std::max(0.0f, lch.y) * OKLCH_MAX_CHROMA;
    float H = wrap01(lch.z) * TWO_PI;
    return oklabToSrgb({L, C * std::cos(H), C * std::sin(H)}, mode);
}
// ============================================================================
// Okhsl & Okhsv (Gamut-Bounded Parameterizations)
// ============================================================================

struct ST {
    float S;
    float T;
};

inline ST getSTMax(float a_, float b_) {
    LC cusp = findCusp(a_, b_);
    return {cusp.C / std::max(cusp.L, 1e-7f), cusp.C / std::max(1.0f - cusp.L, 1e-7f)};
}

inline ST getSTMid(float a_, float b_) {
    float S = 0.11516993f + 1.0f / (
        +7.44778970f + 4.15901240f * b_
        + a_ * (-2.19557347f + 1.75198401f * b_
        + a_ * (-2.13704948f - 10.02301043f * b_
        + a_ * (-4.24894561f + 5.38770819f * b_ + 4.69891013f * a_)))
    );

    float T = 0.11239642f + 1.0f / (
        +1.61320320f - 0.68124379f * b_
        + a_ * (+0.40370612f + 0.90148123f * b_
        + a_ * (-0.27087943f + 0.61223990f * b_
        + a_ * (+0.00299215f - 0.45399568f * b_ - 0.14661872f * a_)))
    );

    return {S, T};
}

struct Cs {
    float C_0;
    float C_mid;
    float C_max;
};

inline Cs getCs(float L, float a_, float b_) {
    LC cusp = findCusp(a_, b_);
    float C_max = findGamutIntersection(a_, b_, L, 1.0f, L, cusp);
    ST ST_max = getSTMax(a_, b_);

    float denom_k = std::max(std::min((L * ST_max.S), (1.0f - L) * ST_max.T), 1e-7f);
    float k = C_max / denom_k;

    ST ST_mid = getSTMid(a_, b_);
    float C_a = std::max(L * ST_mid.S, 1e-7f);
    float C_b = std::max((1.0f - L) * ST_mid.T, 1e-7f);
    float C_mid = 0.9f * k * std::sqrt(std::sqrt(1.0f / (1.0f / (C_a * C_a * C_a * C_a) + 1.0f / (C_b * C_b * C_b * C_b))));

    float C_0_a = std::max(L * 0.4f, 1e-7f);
    float C_0_b = std::max((1.0f - L) * 0.8f, 1e-7f);
    float C_0 = std::sqrt(1.0f / (1.0f / (C_0_a * C_0_a) + 1.0f / (C_0_b * C_0_b)));

    return {C_0, C_mid, C_max};
}

inline float toe(float x) {
    constexpr float k_1 = 0.206f;
    constexpr float k_2 = 0.03f;
    constexpr float k_3 = (1.0f + k_1) / (1.0f + k_2);
    return 0.5f * (k_3 * x - k_1 + std::sqrt((k_3 * x - k_1) * (k_3 * x - k_1) + 4.0f * k_2 * k_3 * x));
}

inline float toeInv(float x) {
    constexpr float k_1 = 0.206f;
    constexpr float k_2 = 0.03f;
    constexpr float k_3 = (1.0f + k_1) / (1.0f + k_2);
    return (x * x + k_1 * x) / (k_3 * (x + k_2));
}

inline Vec3 okhslToSrgb(Vec3 hsl) {
    float h = wrap01(hsl.x);
    float s = clamp01(hsl.y);
    float l = clamp01(hsl.z);

    if (l >= 1.0f - 1e-7f) return {1.0f, 1.0f, 1.0f};
    if (l <= 1e-7f) return {0.0f, 0.0f, 0.0f};

    float a_ = std::cos(TWO_PI * h);
    float b_ = std::sin(TWO_PI * h);
    float L = toeInv(l);

    Cs cs = getCs(L, a_, b_);
    constexpr float mid = 0.8f;
    constexpr float mid_inv = 1.25f;

    float C;
    if (s < mid) {
        float t = mid_inv * s;
        float k_1 = mid * cs.C_0;
        float k_2 = (1.0f - k_1 / std::max(cs.C_mid, 1e-7f));
        C = t * k_1 / std::max(1.0f - k_2 * t, 1e-7f);
    } else {
        float t = (s - mid) / (1.0f - mid);
        float k_0 = cs.C_mid;
        float k_1 = (1.0f - mid) * cs.C_mid * cs.C_mid * mid_inv * mid_inv / std::max(cs.C_0, 1e-7f);
        float k_2 = (1.0f - (k_1) / std::max(cs.C_max - cs.C_mid, 1e-7f));
        C = k_0 + t * k_1 / std::max(1.0f - k_2 * t, 1e-7f);
    }

    Vec3 lin = oklabToLinearSrgb({L, C * a_, C * b_});
    return linearToSrgb({clamp01(lin.x), clamp01(lin.y), clamp01(lin.z)});
}

inline Vec3 srgbToOkhsl(Vec3 rgb) {
    Vec3 lab = srgbToOklab(rgb);
    float C = std::sqrt(lab.y * lab.y + lab.z * lab.z);

    if (C <= 1e-7f) return {0.0f, 0.0f, clamp01(toe(lab.x))};

    float a_ = lab.y / C;
    float b_ = lab.z / C;
    float L = lab.x;
    float h = wrap01(0.5f + 0.5f * std::atan2(-lab.z, -lab.y) / PI);

    Cs cs = getCs(L, a_, b_);
    constexpr float mid = 0.8f;
    constexpr float mid_inv = 1.25f;

    float s;
    if (C < cs.C_mid) {
        float k_1 = mid * cs.C_0;
        float k_2 = (1.0f - k_1 / std::max(cs.C_mid, 1e-7f));
        float t = C / std::max(k_1 + k_2 * C, 1e-7f);
        s = t * mid;
    } else {
        float k_0 = cs.C_mid;
        float k_1 = (1.0f - mid) * cs.C_mid * cs.C_mid * mid_inv * mid_inv / std::max(cs.C_0, 1e-7f);
        float k_2 = (1.0f - (k_1) / std::max(cs.C_max - cs.C_mid, 1e-7f));
        float t = (C - k_0) / std::max(k_1 + k_2 * (C - k_0), 1e-7f);
        s = mid + (1.0f - mid) * t;
    }

    return {h, clamp01(s), clamp01(toe(L))};
}

inline Vec3 okhsvToSrgb(Vec3 hsv) {
    float h = wrap01(hsv.x);
    float s = clamp01(hsv.y);
    float v = clamp01(hsv.z);

    if (v <= 1e-7f) return {0.0f, 0.0f, 0.0f};

    float a_ = std::cos(TWO_PI * h);
    float b_ = std::sin(TWO_PI * h);

    ST ST_max = getSTMax(a_, b_);
    float S_0 = 0.5f;
    float k = 1.0f - S_0 / std::max(ST_max.S, 1e-7f);

    float denom = std::max(S_0 + ST_max.T - ST_max.T * k * s, 1e-7f);
    float L_v = 1.0f - s * S_0 / denom;
    float C_v = s * ST_max.T * S_0 / denom;

    float L = v * L_v;
    float C = v * C_v;

    float L_vt = toeInv(L_v);
    float C_vt = C_v * L_vt / std::max(L_v, 1e-7f);

    float L_new = toeInv(L);
    C = C * L_new / std::max(L, 1e-7f);
    L = L_new;

    Vec3 rgb_scale = oklabToLinearSrgb({L_vt, a_ * C_vt, b_ * C_vt});
    float max_rgb = std::max({rgb_scale.x, rgb_scale.y, rgb_scale.z, 0.0f});
    float scale_L = std::cbrt(1.0f / std::max(max_rgb, 1e-7f));

    L *= scale_L;
    C *= scale_L;

    Vec3 lin = oklabToLinearSrgb({L, C * a_, C * b_});
    return linearToSrgb({clamp01(lin.x), clamp01(lin.y), clamp01(lin.z)});
}

inline Vec3 srgbToOkhsv(Vec3 rgb) {
    Vec3 lab = srgbToOklab(rgb);
    float C = std::sqrt(lab.y * lab.y + lab.z * lab.z);

    if (C <= 1e-7f) return {0.0f, 0.0f, clamp01(toe(lab.x))};

    float a_ = lab.y / C;
    float b_ = lab.z / C;
    float L = lab.x;
    float h = wrap01(0.5f + 0.5f * std::atan2(-lab.z, -lab.y) / PI);

    ST ST_max = getSTMax(a_, b_);
    float S_0 = 0.5f;
    float k = 1.0f - S_0 / std::max(ST_max.S, 1e-7f);

    float t = ST_max.T / std::max(C + L * ST_max.T, 1e-7f);
    float L_v = t * L;
    float C_v = t * C;

    float L_vt = toeInv(L_v);
    float C_vt = C_v * L_vt / std::max(L_v, 1e-7f);

    Vec3 rgb_scale = oklabToLinearSrgb({L_vt, a_ * C_vt, b_ * C_vt});
    float max_rgb = std::max({rgb_scale.x, rgb_scale.y, rgb_scale.z, 0.0f});
    float scale_L = std::cbrt(1.0f / std::max(max_rgb, 1e-7f));

    L /= scale_L;
    C /= scale_L;

    C = C * toe(L) / std::max(L, 1e-7f);
    L = toe(L);

    float v = L / std::max(L_v, 1e-7f);
    float s = (S_0 + ST_max.T) * C_v / std::max((ST_max.T * S_0) + ST_max.T * k * C_v, 1e-7f);

    return {h, clamp01(s), clamp01(v)};
}

} // namespace TokuColor
