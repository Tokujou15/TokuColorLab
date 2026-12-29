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

#include "ColorMathOklab.hpp"
#include "OfxBase.hpp"

namespace TokuPluginMixer {

using namespace TokuColor;
using namespace TokuOfx;

inline HostSuites& suites() {
    static HostSuites s;
    return s;
}

inline void updateUIState(OfxParameterSuiteV1* paramSuite, OfxPropertySuiteV1* propSuite, OfxParamSetHandle paramSet) {
    int space = getChoice(paramSuite, paramSet, "color_space");
    bool huePct = (getChoice(paramSuite, paramSet, "hue_unit") == 1);
    bool isClassic = (space <= 2);
    bool oogRelevant = (space == 2 || space == 5 || space == 6);
    bool c1IsHue = (space <= 4);
    bool c3IsHue = (space == 6);

    const char* c1Name = "Hue";
    const char* c2Name = "Saturation";
    const char* c3Name = "Lightness";

    if (space == 1 || space == 4) {
        c3Name = "Value";
    } else if (space == 2) {
        c3Name = "Intensity";
    } else if (space == 5) {
        c1Name = "Lightness (L)";
        c2Name = "a*";
        c3Name = "b*";
    } else if (space == 6) {
        c1Name = "Lightness (L)";
        c2Name = "Chroma";
        c3Name = "Hue";
    }

    const char* chNames[3] = {c1Name, c2Name, c3Name};
    const char* prefixes[3] = {"c1", "c2", "c3"};

    for (int i = 0; i < 3; ++i) {
        std::string pfx = prefixes[i];
        std::string title = chNames[i];
        setParamLabel(paramSuite, propSuite, paramSet, (pfx + "_src").c_str(),  (title + " From").c_str());
        setParamLabel(paramSuite, propSuite, paramSet, (pfx + "_inv").c_str(),  ("Invert " + title).c_str());
        setParamLabel(paramSuite, propSuite, paramSet, (pfx + "_gain").c_str(), (title + " Gain (%)").c_str());
    }

    // Channel 1 Offset: Degree vs Percentage when Hue; Percentage only when Lightness (L)
    if (c1IsHue) {
        setParamLabel(paramSuite, propSuite, paramSet, "c1_offset_deg", "Hue Offset (deg)");
        setParamLabel(paramSuite, propSuite, paramSet, "c1_offset_pct", "Hue Offset (%)");
        setParamVisibleEnabled(paramSuite, propSuite, paramSet, "c1_offset_deg", true, !huePct);
        setParamVisibleEnabled(paramSuite, propSuite, paramSet, "c1_offset_pct", true, huePct);
    } else {
        setParamLabel(paramSuite, propSuite, paramSet, "c1_offset_pct", "Lightness (L) Offset (%)");
        setParamVisibleEnabled(paramSuite, propSuite, paramSet, "c1_offset_deg", false, false);
        setParamVisibleEnabled(paramSuite, propSuite, paramSet, "c1_offset_pct", true, true);
    }

    // Channel 2 Offset
    setParamLabel(paramSuite, propSuite, paramSet, "c2_offset", (std::string(c2Name) + " Offset (%)").c_str());

    // Channel 3 Offset: Degree vs Percentage when Hue (OklchA); Percentage only otherwise
    if (c3IsHue) {
        setParamLabel(paramSuite, propSuite, paramSet, "c3_offset_deg", "Hue Offset (deg)");
        setParamLabel(paramSuite, propSuite, paramSet, "c3_offset_pct", "Hue Offset (%)");
        setParamVisibleEnabled(paramSuite, propSuite, paramSet, "c3_offset_deg", true, !huePct);
        setParamVisibleEnabled(paramSuite, propSuite, paramSet, "c3_offset_pct", true, huePct);
    } else {
        setParamLabel(paramSuite, propSuite, paramSet, "c3_offset_pct", (std::string(c3Name) + " Offset (%)").c_str());
        setParamVisibleEnabled(paramSuite, propSuite, paramSet, "c3_offset_deg", false, false);
        setParamVisibleEnabled(paramSuite, propSuite, paramSet, "c3_offset_pct", true, true);
    }

    setParamVisibleEnabled(paramSuite, propSuite, paramSet, "c1_inv", space >= 5, space >= 5);
    setParamVisibleEnabled(paramSuite, propSuite, paramSet, "c3_inv", space != 6, space != 6);
    setParamEnabled(paramSuite, propSuite, paramSet, "encoding_mode", isClassic);
    setParamEnabled(paramSuite, propSuite, paramSet, "oog_mode", oogRelevant);
}
inline OfxStatus describeInContext(OfxImageEffectHandle effect) {
    auto& s = suites();
    OfxPropertySetHandle props = nullptr;

    s.effectSuite->clipDefine(effect, kOfxImageEffectSimpleSourceClipName, &props);
    s.propSuite->propSetString(props, kOfxImageEffectPropSupportedComponents, 0, kOfxImageComponentRGBA);

    s.effectSuite->clipDefine(effect, kOfxImageEffectOutputClipName, &props);
    s.propSuite->propSetString(props, kOfxImageEffectPropSupportedComponents, 0, kOfxImageComponentRGBA);

    OfxParamSetHandle paramSet = nullptr;
    s.effectSuite->getParamSet(effect, &paramSet);

    const char* spaces[] = {"HSLA", "HSVA", "HSIA", "OkhslA", "OkhsvA", "OklabA", "OklchA"};
    defineChoiceParam(s.paramSuite, s.propSuite, paramSet, "color_space", "Color Space", spaces, 7, 0, false);

    const char* encodings[] = {"Linear Light", "sRGB (Gamma-Encoded)"};
    defineChoiceParam(s.paramSuite, s.propSuite, paramSet, "encoding_mode", "Working Encoding", encodings, 2, 1, false);

    const char* oogModes[] = {"Gamut Clip (Preserve L/I & Hue)", "Naive RGB Clamp"};
    defineChoiceParam(s.paramSuite, s.propSuite, paramSet, "oog_mode", "OOG Handling", oogModes, 2, 0, false);

        const char* hueUnits[] = {"Degrees (360)", "Percentage (100% = 360)"};
    defineChoiceParam(s.paramSuite, s.propSuite, paramSet, "hue_unit", "Hue Unit", hueUnits, 2, 0, true);

    const char* sources[] = {
        "Channel 1 (Hue / L)",
        "Channel 2 (Sat / a* / C)",
        "Channel 3 (L / V / I / b* / H)",
        "Alpha",
        "Constant 0",
        "Constant 1"
    };

    // Channel 1 (Default source = 0, Gain default = 100.0)
    defineChoiceParam(s.paramSuite, s.propSuite, paramSet, "c1_src", "Hue From", sources, 6, 0, false);
    defineBoolParam(s.paramSuite, s.propSuite, paramSet, "c1_inv", "Invert Lightness (L)", false, true);
    defineDoubleParam(s.paramSuite, s.propSuite, paramSet, "c1_gain", "Hue Gain (%)", 100.0, -200.0, 200.0, false, true);
    defineDoubleParam(s.paramSuite, s.propSuite, paramSet, "c1_offset_deg", "Hue Offset (deg)", 0.0, -360.0, 360.0, false, true);
    defineDoubleParam(s.paramSuite, s.propSuite, paramSet, "c1_offset_pct", "Hue Offset (%)", 0.0, -100.0, 100.0, false, true);

    // Channel 2 (Default source = 1, Gain default = 100.0)
    defineChoiceParam(s.paramSuite, s.propSuite, paramSet, "c2_src", "Saturation From", sources, 6, 1, false);
    defineBoolParam(s.paramSuite, s.propSuite, paramSet, "c2_inv", "Invert Saturation", false, true);
    defineDoubleParam(s.paramSuite, s.propSuite, paramSet, "c2_gain", "Saturation Gain (%)", 100.0, -200.0, 200.0, false, true);
    defineDoubleParam(s.paramSuite, s.propSuite, paramSet, "c2_offset", "Saturation Offset (%)", 0.0, -100.0, 100.0, false, true);

    // Channel 3 (Default source = 2, Gain default = 100.0)
    defineChoiceParam(s.paramSuite, s.propSuite, paramSet, "c3_src", "Lightness From", sources, 6, 2, false);
    defineBoolParam(s.paramSuite, s.propSuite, paramSet, "c3_inv", "Invert Lightness", false, true);
    defineDoubleParam(s.paramSuite, s.propSuite, paramSet, "c3_gain", "Lightness Gain (%)", 100.0, -200.0, 200.0, false, true);
    defineDoubleParam(s.paramSuite, s.propSuite, paramSet, "c3_offset_deg", "Hue Offset (deg)", 0.0, -360.0, 360.0, true, true);
    defineDoubleParam(s.paramSuite, s.propSuite, paramSet, "c3_offset_pct", "Lightness Offset (%)", 0.0, -100.0, 100.0, false, true);

    // Alpha Channel (Default source = 3, Gain default = 100.0)
    defineChoiceParam(s.paramSuite, s.propSuite, paramSet, "ca_src", "Alpha From", sources, 6, 3, false);
    defineBoolParam(s.paramSuite, s.propSuite, paramSet, "ca_inv", "Invert Alpha", false, true);
    defineDoubleParam(s.paramSuite, s.propSuite, paramSet, "ca_gain", "Alpha Gain (%)", 100.0, -200.0, 200.0, false, true);
    defineDoubleParam(s.paramSuite, s.propSuite, paramSet, "ca_offset", "Alpha Offset (%)", 0.0, -100.0, 100.0, false, true);

    return kOfxStatOK;
}

inline OfxStatus instanceChanged(OfxImageEffectHandle effect, OfxPropertySetHandle inArgs) {
    auto& s = suites();
    char* propName = nullptr;
    s.propSuite->propGetString(inArgs, kOfxPropName, 0, &propName);
    if (!propName) return kOfxStatReplyDefault;

    if (std::strcmp(propName, "color_space") == 0 || std::strcmp(propName, "hue_unit") == 0) {
        OfxParamSetHandle paramSet = nullptr;
        s.effectSuite->getParamSet(effect, &paramSet);
        updateUIState(s.paramSuite, s.propSuite, paramSet);
    }
    return kOfxStatOK;
}

inline float evalChannelMix(
    int srcIdx,
    bool inv,
    float gain,
    float offset,
    const float inCh[4],
    bool isHue,
    bool isSignedLabAxis)
{
    float v = 0.0f;
    if (srcIdx >= 0 && srcIdx <= 3) {
        v = inCh[srcIdx];
    } else if (srcIdx == 4) {
        v = 0.0f;
    } else {
        v = 1.0f;
    }

    if (inv && !isHue) {
        if (isSignedLabAxis) {
            v = -v;
        } else {
            v = 1.0f - v;
        }
    }

    v = v * gain + offset;

    if (isHue) {
        return wrap01(v);
    }
    if (isSignedLabAxis) {
        return std::max(-1.0f, std::min(1.0f, v));
    }
    return clamp01(v);
}
inline OfxStatus render(OfxImageEffectHandle effect, OfxPropertySetHandle inArgs) {
    auto& s = suites();
    OfxTime time = 0.0;
    OfxRectI renderWindow = {0, 0, 0, 0};
    s.propSuite->propGetDouble(inArgs, kOfxPropTime, 0, &time);
    s.propSuite->propGetIntN(inArgs, kOfxImageEffectPropRenderWindow, 4, &renderWindow.x1);

    OfxImageClipHandle srcClip = nullptr, dstClip = nullptr;
    s.effectSuite->clipGetHandle(effect, kOfxImageEffectSimpleSourceClipName, &srcClip, nullptr);
    s.effectSuite->clipGetHandle(effect, kOfxImageEffectOutputClipName, &dstClip, nullptr);

    OfxPropertySetHandle srcProps = nullptr, dstProps = nullptr;
    s.effectSuite->clipGetImage(srcClip, time, nullptr, &srcProps);
    s.effectSuite->clipGetImage(dstClip, time, nullptr, &dstProps);

    ImageView src = ImageView::fromPropertySet(s.propSuite, srcProps);
    ImageView dst = ImageView::fromPropertySet(s.propSuite, dstProps);

    if (src.valid && dst.valid) {
        OfxParamSetHandle paramSet = nullptr;
        s.effectSuite->getParamSet(effect, &paramSet);

        int space      = getChoice(s.paramSuite, paramSet, "color_space");
        bool useLinear = (space <= 2) && (getChoice(s.paramSuite, paramSet, "encoding_mode") == 0);
        OOGMode oog    = (getChoice(s.paramSuite, paramSet, "oog_mode") == 0) ? OOGMode::GamutClip : OOGMode::NaiveClamp;
        bool huePct    = (getChoiceAtTime(s.paramSuite, paramSet, "hue_unit", time) == 1);

        bool c1IsHue = (space <= 4);
        bool c3IsHue = (space == 6);

        int srcIdx[4] = {
            getChoice(s.paramSuite, paramSet, "c1_src"),
            getChoice(s.paramSuite, paramSet, "c2_src"),
            getChoice(s.paramSuite, paramSet, "c3_src"),
            getChoice(s.paramSuite, paramSet, "ca_src")
        };
        bool inv[4] = {
            getBoolAtTime(s.paramSuite, paramSet, "c1_inv", time),
            getBoolAtTime(s.paramSuite, paramSet, "c2_inv", time),
            getBoolAtTime(s.paramSuite, paramSet, "c3_inv", time),
            getBoolAtTime(s.paramSuite, paramSet, "ca_inv", time)
        };
        float gain[4] = {
            static_cast<float>(getDoubleAtTime(s.paramSuite, paramSet, "c1_gain", time) / 100.0),
            static_cast<float>(getDoubleAtTime(s.paramSuite, paramSet, "c2_gain", time) / 100.0),
            static_cast<float>(getDoubleAtTime(s.paramSuite, paramSet, "c3_gain", time) / 100.0),
            static_cast<float>(getDoubleAtTime(s.paramSuite, paramSet, "ca_gain", time) / 100.0)
        };

        float off1 = c1IsHue
            ? static_cast<float>(huePct
                ? (getDoubleAtTime(s.paramSuite, paramSet, "c1_offset_pct", time) / 100.0)
                : (getDoubleAtTime(s.paramSuite, paramSet, "c1_offset_deg", time) / 360.0))
            : static_cast<float>(getDoubleAtTime(s.paramSuite, paramSet, "c1_offset_pct", time) / 100.0);

        float off3 = c3IsHue
            ? static_cast<float>(huePct
                ? (getDoubleAtTime(s.paramSuite, paramSet, "c3_offset_pct", time) / 100.0)
                : (getDoubleAtTime(s.paramSuite, paramSet, "c3_offset_deg", time) / 360.0))
            : static_cast<float>(getDoubleAtTime(s.paramSuite, paramSet, "c3_offset_pct", time) / 100.0);

        float off[4] = {
            off1,
            static_cast<float>(getDoubleAtTime(s.paramSuite, paramSet, "c2_offset", time) / 100.0),
            off3,
            static_cast<float>(getDoubleAtTime(s.paramSuite, paramSet, "ca_offset", time) / 100.0)
        };

        bool isHue[4]    = {c1IsHue, false, c3IsHue, false};
        bool isSigned[4] = {false, (space == 5), (space == 5), false};
        constexpr float OKLAB_AXIS_SCALE = 0.4f;

        for (int y = renderWindow.y1; y < renderWindow.y2; ++y) {
            for (int x = renderWindow.x1; x < renderWindow.x2; ++x) {
                float r, g, b, a;
                src.readPixel(x, y, r, g, b, a);
                Vec3 rgb = {r, g, b};

                if (useLinear) {
                    rgb = srgbToLinear(rgb);
                }

                Vec3 ch = {0.0f, 0.0f, 0.0f};

                switch (space) {
                    case 0: ch = rgbToHsl(rgb); break;
                    case 1: ch = rgbToHsv(rgb); break;
                    case 2: ch = rgbToHsi(rgb); break;
                    case 3: ch = srgbToOkhsl(rgb); break;
                    case 4: ch = srgbToOkhsv(rgb); break;
                    case 5:
                        ch = srgbToOklab(rgb);
                        ch.y /= OKLAB_AXIS_SCALE;
                        ch.z /= OKLAB_AXIS_SCALE;
                        break;
                    case 6: ch = srgbToOklch(rgb); break;
                    default: ch = rgbToHsl(rgb); break;
                }

                float inCh[4] = {ch.x, ch.y, ch.z, a};
                float outCh[4];
                for (int i = 0; i < 4; ++i) {
                    outCh[i] = evalChannelMix(srcIdx[i], inv[i], gain[i], off[i], inCh, isHue[i], isSigned[i]);
                }

                Vec3 mixed = {outCh[0], outCh[1], outCh[2]};
                Vec3 outRgb = {0.0f, 0.0f, 0.0f};

                switch (space) {
                    case 0: outRgb = hslToRgb(mixed); break;
                    case 1: outRgb = hsvToRgb(mixed); break;
                    case 2: outRgb = hsiToRgb(mixed, oog); break;
                    case 3: outRgb = okhslToSrgb(mixed); break;
                    case 4: outRgb = okhsvToSrgb(mixed); break;
                    case 5:
                        mixed.y *= OKLAB_AXIS_SCALE;
                        mixed.z *= OKLAB_AXIS_SCALE;
                        outRgb = oklabToSrgb(mixed, oog);
                        break;
                    case 6: outRgb = oklchToSrgb(mixed, oog); break;
                    default: outRgb = hslToRgb(mixed); break;
                }

                if (useLinear) {
                    outRgb = linearToSrgb(outRgb);
                }

                dst.writePixel(x, y, outRgb.x, outRgb.y, outRgb.z, outCh[3]);
            }
        }
    }

    if (srcProps) s.effectSuite->clipReleaseImage(srcProps);
    if (dstProps) s.effectSuite->clipReleaseImage(dstProps);
    return kOfxStatOK;
}

inline OfxStatus mainEntry(const char* action, const void* handle, OfxPropertySetHandle inArgs, OfxPropertySetHandle outArgs) {
    (void)outArgs;
    OfxImageEffectHandle effect = (OfxImageEffectHandle)handle;

    if (std::strcmp(action, kOfxActionLoad) == 0) {
        return suites().fetch(suites().host) ? kOfxStatOK : kOfxStatErrFatal;
    }
    if (std::strcmp(action, kOfxActionDescribe) == 0) {
        OfxPropertySetHandle props = nullptr;
        suites().effectSuite->getPropertySet(effect, &props);
        suites().propSuite->propSetString(props, kOfxPropLabel, 0, "TokuColor Channel Mixer");
        suites().propSuite->propSetString(props, kOfxImageEffectPluginPropGrouping, 0, "TokuColorLab");
        suites().propSuite->propSetString(props, kOfxImageEffectPropSupportedContexts, 0, kOfxImageEffectContextFilter);
        suites().propSuite->propSetString(props, kOfxImageEffectPropSupportedPixelDepths, 0, kOfxBitDepthByte);
        suites().propSuite->propSetString(props, kOfxImageEffectPropSupportedPixelDepths, 1, kOfxBitDepthFloat);
        return kOfxStatOK;
    }
    if (std::strcmp(action, kOfxImageEffectActionDescribeInContext) == 0) {
        return describeInContext(effect);
    }
    if (std::strcmp(action, kOfxActionCreateInstance) == 0) {
        OfxParamSetHandle paramSet = nullptr;
        suites().effectSuite->getParamSet(effect, &paramSet);
        updateUIState(suites().paramSuite, suites().propSuite, paramSet);
        return kOfxStatOK;
    }
    if (std::strcmp(action, kOfxActionInstanceChanged) == 0) {
        return instanceChanged(effect, inArgs);
    }
    if (std::strcmp(action, kOfxImageEffectActionRender) == 0) {
        return render(effect, inArgs);
    }
    if (std::strcmp(action, kOfxActionSyncPrivateData) == 0) {
        return kOfxStatOK;
    }
    return kOfxStatReplyDefault;
}

inline void setHost(OfxHost* host) {
    suites().host = host;
}

inline OfxPlugin getDescriptor() {
    return {
        kOfxImageEffectPluginApi,
        1,
        "com.tokucolorlab.channelmixer",
        1,
        0,
        setHost,
        mainEntry
    };
}

} // namespace TokuPluginMixer
