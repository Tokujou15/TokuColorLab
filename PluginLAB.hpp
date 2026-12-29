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

namespace TokuPluginLAB {

using namespace TokuColor;
using namespace TokuOfx;

inline HostSuites& suites() {
    static HostSuites s;
    return s;
}

inline void updateUIState(OfxParameterSuiteV1* paramSuite, OfxPropertySuiteV1* propSuite, OfxParamSetHandle paramSet) {
    bool isOklch = (getChoice(paramSuite, paramSet, "lab_mode") == 1);
    bool huePct = (getChoice(paramSuite, paramSet, "hue_unit") == 1);

    setParamEnabled(paramSuite, propSuite, paramSet, "hue_unit", isOklch);

    if (isOklch) {
        setParamLabel(paramSuite, propSuite, paramSet, "c2_offset",     "Chroma Offset (%)");
        setParamLabel(paramSuite, propSuite, paramSet, "c3_offset_deg", "Hue Offset (deg)");
        setParamLabel(paramSuite, propSuite, paramSet, "c3_offset_pct", "Hue Offset (%)");
        setParamLabel(paramSuite, propSuite, paramSet, "lock_c2",       "Lock Chroma");
        setParamLabel(paramSuite, propSuite, paramSet, "lock_c3",       "Lock Hue");
        setParamLabel(paramSuite, propSuite, paramSet, "inv_c2",        "Invert Chroma");
        setParamLabel(paramSuite, propSuite, paramSet, "inv_c3",        "Invert Hue (+180 deg)");

        setParamVisibleEnabled(paramSuite, propSuite, paramSet, "c3_offset_deg", true, !huePct);
        setParamVisibleEnabled(paramSuite, propSuite, paramSet, "c3_offset_pct", true, huePct);

        setParamVisibleEnabled(paramSuite, propSuite, paramSet, "over_c2_lab", false, false);
        setParamVisibleEnabled(paramSuite, propSuite, paramSet, "over_c2_lch", true, true);

        setParamVisibleEnabled(paramSuite, propSuite, paramSet, "over_c3_lab", false, false);
        setParamVisibleEnabled(paramSuite, propSuite, paramSet, "over_c3_deg", true, !huePct);
        setParamVisibleEnabled(paramSuite, propSuite, paramSet, "over_c3_pct", true, huePct);
    } else {
        setParamLabel(paramSuite, propSuite, paramSet, "c2_offset",     "a* Offset (Green-Red %)");
        setParamLabel(paramSuite, propSuite, paramSet, "c3_offset_pct", "b* Offset (Blue-Yellow %)");
        setParamLabel(paramSuite, propSuite, paramSet, "lock_c2",       "Lock a*");
        setParamLabel(paramSuite, propSuite, paramSet, "lock_c3",       "Lock b*");
        setParamLabel(paramSuite, propSuite, paramSet, "inv_c2",        "Invert a*");
        setParamLabel(paramSuite, propSuite, paramSet, "inv_c3",        "Invert b*");

        setParamVisibleEnabled(paramSuite, propSuite, paramSet, "c3_offset_deg", false, false);
        setParamVisibleEnabled(paramSuite, propSuite, paramSet, "c3_offset_pct", true, true);

        setParamVisibleEnabled(paramSuite, propSuite, paramSet, "over_c2_lab", true, true);
        setParamVisibleEnabled(paramSuite, propSuite, paramSet, "over_c2_lch", false, false);

        setParamVisibleEnabled(paramSuite, propSuite, paramSet, "over_c3_lab", true, true);
        setParamVisibleEnabled(paramSuite, propSuite, paramSet, "over_c3_deg", false, false);
        setParamVisibleEnabled(paramSuite, propSuite, paramSet, "over_c3_pct", false, false);
    }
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

    const char* modes[] = {"Oklab (L, a, b)", "Oklch (L, C, H)"};
    defineChoiceParam(s.paramSuite, s.propSuite, paramSet, "lab_mode", "Color Space", modes, 2, 0, false);

    const char* oogModes[] = {"Gamut Clip (Preserve L & Hue)", "Naive RGB Clamp"};
    defineChoiceParam(s.paramSuite, s.propSuite, paramSet, "oog_mode", "OOG Handling", oogModes, 2, 0, false);

    const char* mapViews[] = {"Final Output", "Lightness (L) Map", "a* / Chroma Map", "b* / Hue Map"};
    defineChoiceParam(s.paramSuite, s.propSuite, paramSet, "map_view", "Output View", mapViews, 4, 0, false);

    const char* hueUnits[] = {"Degrees (360)", "Percentage (100% = 360)"};
    defineChoiceParam(s.paramSuite, s.propSuite, paramSet, "hue_unit", "Hue Unit", hueUnits, 2, 0, true);

    // Channel Offsets
    defineDoubleParam(s.paramSuite, s.propSuite, paramSet, "l_offset",      "Lightness (L) Offset (%)", 0.0, -100.0, 100.0, false, true);
    defineDoubleParam(s.paramSuite, s.propSuite, paramSet, "c2_offset",     "a* Offset (Green-Red %)", 0.0, -100.0, 100.0, false, true);
    defineDoubleParam(s.paramSuite, s.propSuite, paramSet, "c3_offset_deg", "Hue Offset (deg)", 0.0, -360.0, 360.0, true, true);
    defineDoubleParam(s.paramSuite, s.propSuite, paramSet, "c3_offset_pct", "b* Offset (Blue-Yellow %)", 0.0, -100.0, 100.0, false, true);

    // Global Overrides
    defineBoolParam(s.paramSuite, s.propSuite, paramSet, "lock_l", "Lock Lightness (L)", false, true);
    defineDoubleParam(s.paramSuite, s.propSuite, paramSet, "over_l", "Override Lightness (L %)", 50.0, 0.0, 100.0, false, true);

    defineBoolParam(s.paramSuite, s.propSuite, paramSet, "lock_c2", "Lock a*", false, true);
    defineDoubleParam(s.paramSuite, s.propSuite, paramSet, "over_c2_lab", "Override a* (%)", 0.0, -100.0, 100.0, false, true);
    defineDoubleParam(s.paramSuite, s.propSuite, paramSet, "over_c2_lch", "Override Chroma (%)", 0.0, 0.0, 100.0, true, true);

    defineBoolParam(s.paramSuite, s.propSuite, paramSet, "lock_c3", "Lock b*", false, true);
    defineDoubleParam(s.paramSuite, s.propSuite, paramSet, "over_c3_lab", "Override b* (%)", 0.0, -100.0, 100.0, false, true);
    defineDoubleParam(s.paramSuite, s.propSuite, paramSet, "over_c3_deg", "Override Hue (deg)", 0.0, 0.0, 360.0, true, true);
    defineDoubleParam(s.paramSuite, s.propSuite, paramSet, "over_c3_pct", "Override Hue (%)", 0.0, 0.0, 100.0, true, true);

    // Channel Inversions
    defineBoolParam(s.paramSuite, s.propSuite, paramSet, "inv_l",  "Invert Lightness (L)", false, true);
    defineBoolParam(s.paramSuite, s.propSuite, paramSet, "inv_c2", "Invert a*",            false, true);
    defineBoolParam(s.paramSuite, s.propSuite, paramSet, "inv_c3", "Invert b*",            false, true);

    return kOfxStatOK;
}

inline OfxStatus instanceChanged(OfxImageEffectHandle effect, OfxPropertySetHandle inArgs) {
    auto& s = suites();
    char* propName = nullptr;
    s.propSuite->propGetString(inArgs, kOfxPropName, 0, &propName);
    if (!propName) return kOfxStatReplyDefault;

    if (std::strcmp(propName, "lab_mode") == 0 || std::strcmp(propName, "hue_unit") == 0) {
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

        bool isOklch = (getChoice(s.paramSuite, paramSet, "lab_mode") == 1);
        OOGMode oog  = (getChoice(s.paramSuite, paramSet, "oog_mode") == 0) ? OOGMode::GamutClip : OOGMode::NaiveClamp;
        int mapView  = getChoice(s.paramSuite, paramSet, "map_view");
        bool huePct  = (getChoiceAtTime(s.paramSuite, paramSet, "hue_unit", time) == 1);

        float lOff  = static_cast<float>(getDoubleAtTime(s.paramSuite, paramSet, "l_offset",  time) / 100.0);
        float c2Off = static_cast<float>(getDoubleAtTime(s.paramSuite, paramSet, "c2_offset", time) / 100.0);

        bool lockL  = getBoolAtTime(s.paramSuite, paramSet, "lock_l",  time);
        bool lockC2 = getBoolAtTime(s.paramSuite, paramSet, "lock_c2", time);
        bool lockC3 = getBoolAtTime(s.paramSuite, paramSet, "lock_c3", time);

        float overL = static_cast<float>(getDoubleAtTime(s.paramSuite, paramSet, "over_l", time) / 100.0);

        bool invL  = getBoolAtTime(s.paramSuite, paramSet, "inv_l",  time);
        bool invC2 = getBoolAtTime(s.paramSuite, paramSet, "inv_c2", time);
        bool invC3 = getBoolAtTime(s.paramSuite, paramSet, "inv_c3", time);

        // In Oklab, +/-100% slider maps to +/-0.4 a*/b* range
        constexpr float OKLAB_AXIS_SCALE = 0.4f;

        if (isOklch) {
            float c3Off = static_cast<float>(huePct
                ? (getDoubleAtTime(s.paramSuite, paramSet, "c3_offset_pct", time) / 100.0)
                : (getDoubleAtTime(s.paramSuite, paramSet, "c3_offset_deg", time) / 360.0));
            float overC2 = static_cast<float>(getDoubleAtTime(s.paramSuite, paramSet, "over_c2_lch", time) / 100.0);
            float overC3 = static_cast<float>(huePct
                ? (getDoubleAtTime(s.paramSuite, paramSet, "over_c3_pct", time) / 100.0)
                : (getDoubleAtTime(s.paramSuite, paramSet, "over_c3_deg", time) / 360.0));

            for (int y = renderWindow.y1; y < renderWindow.y2; ++y) {
                for (int x = renderWindow.x1; x < renderWindow.x2; ++x) {
                    float r, g, b, a;
                    src.readPixel(x, y, r, g, b, a);
                    Vec3 lch = srgbToOklch({r, g, b});

                    lch.x = lockL  ? clamp01(overL)  : clamp01(lch.x + lOff);
                    lch.y = lockC2 ? clamp01(overC2) : clamp01(lch.y + c2Off);
                    lch.z = lockC3 ? wrap01(overC3)  : wrap01(lch.z + c3Off);

                    if (invL)  lch.x = 1.0f - lch.x;
                    if (invC2) lch.y = 1.0f - lch.y;
                    if (invC3) lch.z = wrap01(lch.z + 0.5f);

                    Vec3 outRgb = {0.0f, 0.0f, 0.0f};
                    if (mapView == 1) {
                        outRgb = {lch.x, lch.x, lch.x};
                    } else if (mapView == 2) {
                        outRgb = {lch.y, lch.y, lch.y};
                    } else if (mapView == 3) {
                        outRgb = oklchToSrgb({0.75f, 0.14f, lch.z}, OOGMode::GamutClip);
                    } else {
                        outRgb = oklchToSrgb(lch, oog);
                    }
                    dst.writePixel(x, y, outRgb.x, outRgb.y, outRgb.z, a);
                }
            }
        } else {
            float c3Off  = static_cast<float>(getDoubleAtTime(s.paramSuite, paramSet, "c3_offset_pct", time) / 100.0);
            float overC2 = static_cast<float>(getDoubleAtTime(s.paramSuite, paramSet, "over_c2_lab",   time) / 100.0);
            float overC3 = static_cast<float>(getDoubleAtTime(s.paramSuite, paramSet, "over_c3_lab",   time) / 100.0);

            for (int y = renderWindow.y1; y < renderWindow.y2; ++y) {
                for (int x = renderWindow.x1; x < renderWindow.x2; ++x) {
                    float r, g, b, a;
                    src.readPixel(x, y, r, g, b, a);
                    Vec3 lab = srgbToOklab({r, g, b});

                    lab.x = lockL  ? clamp01(overL) : clamp01(lab.x + lOff);
                    lab.y = lockC2 ? (overC2 * OKLAB_AXIS_SCALE) : (lab.y + c2Off * OKLAB_AXIS_SCALE);
                    lab.z = lockC3 ? (overC3 * OKLAB_AXIS_SCALE) : (lab.z + c3Off * OKLAB_AXIS_SCALE);

                    if (invL)  lab.x = 1.0f - lab.x;
                    if (invC2) lab.y = -lab.y;
                    if (invC3) lab.z = -lab.z;

                    Vec3 outRgb = {0.0f, 0.0f, 0.0f};
                    if (mapView == 1) {
                        outRgb = {lab.x, lab.x, lab.x};
                    } else if (mapView == 2) {
                        float visA = clamp01(0.5f + (lab.y / OKLAB_AXIS_SCALE) * 0.5f);
                        outRgb = {visA, visA, visA};
                    } else if (mapView == 3) {
                        float visB = clamp01(0.5f + (lab.z / OKLAB_AXIS_SCALE) * 0.5f);
                        outRgb = {visB, visB, visB};
                    } else {
                        outRgb = oklabToSrgb(lab, oog);
                    }
                    dst.writePixel(x, y, outRgb.x, outRgb.y, outRgb.z, a);
                }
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
        suites().propSuite->propSetString(props, kOfxPropLabel, 0, "TokuColor LAB Adjust");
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
        "com.tokucolorlab.labadjust",
        1,
        0,
        setHost,
        mainEntry
    };
}

} // namespace TokuPluginLAB
