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

namespace TokuPluginHSL {

using namespace TokuColor;
using namespace TokuOfx;

inline HostSuites& suites() {
    static HostSuites s;
    return s;
}

inline void updateUIState(OfxParameterSuiteV1* paramSuite, OfxPropertySuiteV1* propSuite, OfxParamSetHandle paramSet) {
    int space = getChoice(paramSuite, paramSet, "color_space");
    bool huePct = (getChoice(paramSuite, paramSet, "hue_unit") == 1);
    bool isClassic = (space <= 2); // HSL, HSV, HSI
    bool oogRelevant = (space == 2); // Only HSI uses OOG clipping here

    const char* c3GainLabel = "Lightness (%)";
    if (space == 1 || space == 4) { // HSV or Okhsv
        c3GainLabel = "Value (%)";
    } else if (space == 2) { // HSI
        c3GainLabel = "Intensity (%)";
    }

    setParamLabel(paramSuite, propSuite, paramSet, "c3_gain", c3GainLabel);
    setParamEnabled(paramSuite, propSuite, paramSet, "h_offset_deg", !huePct);
    setParamEnabled(paramSuite, propSuite, paramSet, "h_offset_pct", huePct);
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

    const char* spaces[] = {"HSL", "HSV", "HSI", "Okhsl", "Okhsv"};
    defineChoiceParam(s.paramSuite, s.propSuite, paramSet, "color_space", "Color Space", spaces, 5, 0, false);

    const char* encodings[] = {"Linear Light", "sRGB (Gamma-Encoded)"};
    defineChoiceParam(s.paramSuite, s.propSuite, paramSet, "encoding_mode", "Working Encoding", encodings, 2, 1, false);

    const char* oogModes[] = {"Gamut Clip (Preserve H & I)", "Naive RGB Clamp"};
    defineChoiceParam(s.paramSuite, s.propSuite, paramSet, "oog_mode", "HSI OOG Handling", oogModes, 2, 0, false);

    const char* mapViews[] = {"Final Output", "Hue Map", "Saturation Map", "L / V / I Map"};
    defineChoiceParam(s.paramSuite, s.propSuite, paramSet, "map_view", "Output View", mapViews, 4, 0, false);

    const char* hueUnits[] = {"Degrees (360)", "Percentage (100% = 360)"};
    defineChoiceParam(s.paramSuite, s.propSuite, paramSet, "hue_unit", "Hue Unit", hueUnits, 2, 0, true);

    defineDoubleParam(s.paramSuite, s.propSuite, paramSet, "h_offset_deg", "Hue Offset (deg)", 0.0, -360.0, 360.0, false, true);
    defineDoubleParam(s.paramSuite, s.propSuite, paramSet, "h_offset_pct", "Hue Offset (%)", 0.0, -100.0, 100.0, false, true);
    defineDoubleParam(s.paramSuite, s.propSuite, paramSet, "s_gain", "Saturation (%)", 100.0, 0.0, 200.0, false, true);
    defineDoubleParam(s.paramSuite, s.propSuite, paramSet, "c3_gain", "Lightness (%)", 100.0, 0.0, 200.0, false, true);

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
        int mapView    = getChoice(s.paramSuite, paramSet, "map_view");
        bool huePct    = (getChoiceAtTime(s.paramSuite, paramSet, "hue_unit", time) == 1);

        float hOff = static_cast<float>(huePct
            ? (getDoubleAtTime(s.paramSuite, paramSet, "h_offset_pct", time) / 100.0)
            : (getDoubleAtTime(s.paramSuite, paramSet, "h_offset_deg", time) / 360.0));
        float sGain  = static_cast<float>(getDoubleAtTime(s.paramSuite, paramSet, "s_gain",  time) / 100.0);
        float c3Gain = static_cast<float>(getDoubleAtTime(s.paramSuite, paramSet, "c3_gain", time) / 100.0);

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
                    default: ch = rgbToHsl(rgb); break;
                }

                ch.x = wrap01(ch.x + hOff);
                ch.y = clamp01(ch.y * sGain);
                ch.z = clamp01(ch.z * c3Gain);

                Vec3 outRgb = {0.0f, 0.0f, 0.0f};
                if (mapView == 1) {
                    switch (space) {
                        case 0: outRgb = hslToRgb({ch.x, 1.0f, 0.5f}); break;
                        case 1: outRgb = hsvToRgb({ch.x, 1.0f, 1.0f}); break;
                        case 2: outRgb = hsiToRgb({ch.x, 1.0f, 1.0f / 3.0f}, OOGMode::GamutClip); break;
                        case 3: outRgb = okhslToSrgb({ch.x, 1.0f, 0.65f}); break;
                        case 4: outRgb = okhsvToSrgb({ch.x, 1.0f, 1.0f}); break;
                        default: outRgb = hslToRgb({ch.x, 1.0f, 0.5f}); break;
                    }
                } else if (mapView == 2) {
                    outRgb = {ch.y, ch.y, ch.y};
                } else if (mapView == 3) {
                    outRgb = {ch.z, ch.z, ch.z};
                } else {
                    switch (space) {
                        case 0: outRgb = hslToRgb(ch); break;
                        case 1: outRgb = hsvToRgb(ch); break;
                        case 2: outRgb = hsiToRgb(ch, oog); break;
                        case 3: outRgb = okhslToSrgb(ch); break;
                        case 4: outRgb = okhsvToSrgb(ch); break;
                        default: outRgb = hslToRgb(ch); break;
                    }
                    if (useLinear) {
                        outRgb = linearToSrgb(outRgb);
                    }
                }
                dst.writePixel(x, y, outRgb.x, outRgb.y, outRgb.z, a);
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
        suites().propSuite->propSetString(props, kOfxPropLabel, 0, "TokuColor HSL Adjust");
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
        "com.tokucolorlab.hsladjust",
        1,
        0,
        setHost,
        mainEntry
    };
}

} // namespace TokuPluginHSL
