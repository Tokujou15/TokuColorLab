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

#include "ofxCore.h"
#include "ofxImageEffect.h"
#include "ofxParam.h"
#include "ofxPixels.h"
#include "ofxProperty.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include <algorithm>
#include <cstring>
#include <string>

namespace TokuOfx {

struct HostSuites {
    OfxHost* host = nullptr;
    OfxImageEffectSuiteV1* effectSuite = nullptr;
    OfxPropertySuiteV1* propSuite = nullptr;
    OfxParameterSuiteV1* paramSuite = nullptr;

    static void showLoadError(const char* pluginName, const char* detail) {
#ifdef _WIN32
        std::string msg = std::string(pluginName) + " failed to load:\n\n" + detail;
        MessageBoxA(nullptr, msg.c_str(), "TokuColorLab Load Error", MB_OK | MB_ICONERROR);
#else
        (void)pluginName;
        (void)detail;
#endif
    }

    bool fetch(OfxHost* inHost, const char* pluginName = "TokuColorLab") {
        host = inHost;
        if (!host || !host->fetchSuite) {
            showLoadError(pluginName, "Host did not provide a valid OfxHost::fetchSuite pointer.");
            return false;
        }
        effectSuite = static_cast<OfxImageEffectSuiteV1*>(
            const_cast<void*>(host->fetchSuite(host->host, kOfxImageEffectSuite, 1)));
        propSuite = static_cast<OfxPropertySuiteV1*>(
            const_cast<void*>(host->fetchSuite(host->host, kOfxPropertySuite, 1)));
        paramSuite = static_cast<OfxParameterSuiteV1*>(
            const_cast<void*>(host->fetchSuite(host->host, kOfxParameterSuite, 1)));

        if (!effectSuite || !propSuite || !paramSuite) {
            std::string missing;
            if (!effectSuite) missing += "- OfxImageEffectSuite v1\n";
            if (!propSuite)   missing += "- OfxPropertySuite v1\n";
            if (!paramSuite)  missing += "- OfxParameterSuite v1\n";
            showLoadError(pluginName, ("Missing required OpenFX host suites:\n" + missing).c_str());
            return false;
        }
        return true;
    }
};

// ============================================================================
// Parameter Creation Helpers
// ============================================================================

inline void defineChoiceParam(
    OfxParameterSuiteV1* paramSuite,
    OfxPropertySuiteV1* propSuite,
    OfxParamSetHandle paramSet,
    const char* name,
    const char* label,
    const char* const* options,
    int optionCount,
    int defaultVal = 0,
    bool animates = false)
{
    OfxPropertySetHandle props = nullptr;
    paramSuite->paramDefine(paramSet, kOfxParamTypeChoice, name, &props);
    if (!props) return;
    propSuite->propSetString(props, kOfxPropLabel, 0, label);
    propSuite->propSetInt(props, kOfxParamPropDefault, 0, defaultVal);
    propSuite->propSetInt(props, kOfxParamPropAnimates, 0, animates ? 1 : 0);
    for (int i = 0; i < optionCount; ++i) {
        propSuite->propSetString(props, kOfxParamPropChoiceOption, i, options[i]);
    }
}

inline void defineBoolParam(
    OfxParameterSuiteV1* paramSuite,
    OfxPropertySuiteV1* propSuite,
    OfxParamSetHandle paramSet,
    const char* name,
    const char* label,
    bool defaultVal = false,
    bool animates = true)
{
    OfxPropertySetHandle props = nullptr;
    paramSuite->paramDefine(paramSet, kOfxParamTypeBoolean, name, &props);
    if (!props) return;
    propSuite->propSetString(props, kOfxPropLabel, 0, label);
    propSuite->propSetInt(props, kOfxParamPropDefault, 0, defaultVal ? 1 : 0);
    propSuite->propSetInt(props, kOfxParamPropAnimates, 0, animates ? 1 : 0);
}

inline void defineDoubleParam(
    OfxParameterSuiteV1* paramSuite,
    OfxPropertySuiteV1* propSuite,
    OfxParamSetHandle paramSet,
    const char* name,
    const char* label,
    double defaultVal,
    double minVal,
    double maxVal,
    bool secret = false,
    bool animates = true)
{
    OfxPropertySetHandle props = nullptr;
    paramSuite->paramDefine(paramSet, kOfxParamTypeDouble, name, &props);
    if (!props) return;
    propSuite->propSetString(props, kOfxPropLabel, 0, label);
    propSuite->propSetDouble(props, kOfxParamPropDefault, 0, defaultVal);
    propSuite->propSetDouble(props, kOfxParamPropMin, 0, minVal);
    propSuite->propSetDouble(props, kOfxParamPropMax, 0, maxVal);
    propSuite->propSetDouble(props, kOfxParamPropDisplayMin, 0, minVal);
    propSuite->propSetDouble(props, kOfxParamPropDisplayMax, 0, maxVal);
    propSuite->propSetInt(props, kOfxParamPropSecret, 0, secret ? 1 : 0);
    propSuite->propSetInt(props, kOfxParamPropEnabled, 0, secret ? 0 : 1);
    propSuite->propSetInt(props, kOfxParamPropAnimates, 0, animates ? 1 : 0);
    propSuite->propSetInt(props, kOfxParamPropEvaluateOnChange, 0, 1);
}

// ============================================================================
// Runtime Parameter Get/Set & UI Visibility Helpers
// ============================================================================

inline void setParamLabel(
    OfxParameterSuiteV1* paramSuite,
    OfxPropertySuiteV1* propSuite,
    OfxParamSetHandle paramSet,
    const char* name,
    const char* label)
{
    OfxParamHandle h = nullptr;
    OfxPropertySetHandle p = nullptr;
    paramSuite->paramGetHandle(paramSet, name, &h, &p);
    if (p) propSuite->propSetString(p, kOfxPropLabel, 0, label);
}

inline void setParamEnabled(
    OfxParameterSuiteV1* paramSuite,
    OfxPropertySuiteV1* propSuite,
    OfxParamSetHandle paramSet,
    const char* name,
    bool enabled)
{
    OfxParamHandle h = nullptr;
    OfxPropertySetHandle p = nullptr;
    paramSuite->paramGetHandle(paramSet, name, &h, &p);
    if (p) propSuite->propSetInt(p, kOfxParamPropEnabled, 0, enabled ? 1 : 0);
}

inline void setParamVisibleEnabled(
    OfxParameterSuiteV1* paramSuite,
    OfxPropertySuiteV1* propSuite,
    OfxParamSetHandle paramSet,
    const char* name,
    bool visible,
    bool enabled)
{
    OfxParamHandle h = nullptr;
    OfxPropertySetHandle p = nullptr;
    paramSuite->paramGetHandle(paramSet, name, &h, &p);
    if (p) {
        propSuite->propSetInt(p, kOfxParamPropSecret, 0, visible ? 0 : 1);
        propSuite->propSetInt(p, kOfxParamPropEnabled, 0, enabled ? 1 : 0);
    }
}

inline int getChoice(OfxParameterSuiteV1* paramSuite, OfxParamSetHandle paramSet, const char* name) {
    OfxParamHandle param = nullptr;
    paramSuite->paramGetHandle(paramSet, name, &param, nullptr);
    int val = 0;
    if (param) paramSuite->paramGetValue(param, &val);
    return val;
}

inline int getChoiceAtTime(OfxParameterSuiteV1* paramSuite, OfxParamSetHandle paramSet, const char* name, OfxTime time) {
    OfxParamHandle param = nullptr;
    paramSuite->paramGetHandle(paramSet, name, &param, nullptr);
    int val = 0;
    if (param) {
        unsigned int numKeys = 0;
        if (paramSuite->paramGetNumKeys && paramSuite->paramGetNumKeys(param, &numKeys) == kOfxStatOK && numKeys > 0) {
            paramSuite->paramGetValueAtTime(param, time, &val);
        } else {
            paramSuite->paramGetValue(param, &val);
        }
    }
    return val;
}

inline bool getBool(OfxParameterSuiteV1* paramSuite, OfxParamSetHandle paramSet, const char* name) {
    OfxParamHandle param = nullptr;
    paramSuite->paramGetHandle(paramSet, name, &param, nullptr);
    int val = 0;
    if (param) paramSuite->paramGetValue(param, &val);
    return val != 0;
}

inline bool getBoolAtTime(OfxParameterSuiteV1* paramSuite, OfxParamSetHandle paramSet, const char* name, OfxTime time) {
    OfxParamHandle param = nullptr;
    paramSuite->paramGetHandle(paramSet, name, &param, nullptr);
    int val = 0;
    if (param) {
        unsigned int numKeys = 0;
        if (paramSuite->paramGetNumKeys && paramSuite->paramGetNumKeys(param, &numKeys) == kOfxStatOK && numKeys > 0) {
            paramSuite->paramGetValueAtTime(param, time, &val);
        } else {
            paramSuite->paramGetValue(param, &val);
        }
    }
    return val != 0;
}

inline double getDouble(OfxParameterSuiteV1* paramSuite, OfxParamSetHandle paramSet, const char* name) {
    OfxParamHandle param = nullptr;
    paramSuite->paramGetHandle(paramSet, name, &param, nullptr);
    double val = 0.0;
    if (param) paramSuite->paramGetValue(param, &val);
    return val;
}

inline double getDoubleAtTime(OfxParameterSuiteV1* paramSuite, OfxParamSetHandle paramSet, const char* name, OfxTime time) {
    OfxParamHandle param = nullptr;
    paramSuite->paramGetHandle(paramSet, name, &param, nullptr);
    double val = 0.0;
    if (param) {
        unsigned int numKeys = 0;
        if (paramSuite->paramGetNumKeys && paramSuite->paramGetNumKeys(param, &numKeys) == kOfxStatOK && numKeys > 0) {
            paramSuite->paramGetValueAtTime(param, time, &val);
        } else {
            paramSuite->paramGetValue(param, &val);
        }
    }
    return val;
}

// ============================================================================
// Image Buffer Wrapper (Supports 8-bit UByte and 32-bit Float RGBA)
// ============================================================================

struct ImageView {
    void* data = nullptr;
    int rowBytes = 0;
    OfxRectI bounds = {0, 0, 0, 0};
    bool isFloat = false;
    bool valid = false;

    static ImageView fromPropertySet(OfxPropertySuiteV1* propSuite, OfxPropertySetHandle imgProps) {
        ImageView view;
        if (!imgProps) return view;

        char* bitDepth = nullptr;
        propSuite->propGetString(imgProps, kOfxImageEffectPropPixelDepth, 0, &bitDepth);
        if (!bitDepth) return view;

        if (std::strcmp(bitDepth, kOfxBitDepthFloat) == 0) {
            view.isFloat = true;
        } else if (std::strcmp(bitDepth, kOfxBitDepthByte) == 0) {
            view.isFloat = false;
        } else {
            return view;
        }

        propSuite->propGetPointer(imgProps, kOfxImagePropData, 0, &view.data);
        propSuite->propGetInt(imgProps, kOfxImagePropRowBytes, 0, &view.rowBytes);
        propSuite->propGetIntN(imgProps, kOfxImagePropBounds, 4, &view.bounds.x1);
        view.valid = (view.data != nullptr);
        return view;
    }

    inline void readPixel(int x, int y, float& r, float& g, float& b, float& a) const {
        if (!valid || x < bounds.x1 || x >= bounds.x2 || y < bounds.y1 || y >= bounds.y2) {
            r = g = b = a = 0.0f;
            return;
        }
        unsigned char* row = static_cast<unsigned char*>(data) + (y - bounds.y1) * rowBytes;
        int col = x - bounds.x1;
        if (isFloat) {
            const float* px = reinterpret_cast<const float*>(row) + col * 4;
            r = px[0]; g = px[1]; b = px[2]; a = px[3];
        } else {
            const unsigned char* px = row + col * 4;
            r = px[0] / 255.0f;
            g = px[1] / 255.0f;
            b = px[2] / 255.0f;
            a = px[3] / 255.0f;
        }
    }

    inline void writePixel(int x, int y, float r, float g, float b, float a) const {
        if (!valid || x < bounds.x1 || x >= bounds.x2 || y < bounds.y1 || y >= bounds.y2) {
            return;
        }
        unsigned char* row = static_cast<unsigned char*>(data) + (y - bounds.y1) * rowBytes;
        int col = x - bounds.x1;
        if (isFloat) {
            float* px = reinterpret_cast<float*>(row) + col * 4;
            px[0] = r;
            px[1] = g;
            px[2] = b;
            px[3] = a;
        } else {
            unsigned char* px = row + col * 4;
            px[0] = static_cast<unsigned char>(std::max(0.0f, std::min(1.0f, r)) * 255.0f + 0.5f);
            px[1] = static_cast<unsigned char>(std::max(0.0f, std::min(1.0f, g)) * 255.0f + 0.5f);
            px[2] = static_cast<unsigned char>(std::max(0.0f, std::min(1.0f, b)) * 255.0f + 0.5f);
            px[3] = static_cast<unsigned char>(std::max(0.0f, std::min(1.0f, a)) * 255.0f + 0.5f);
        }
    }
};

} // namespace TokuOfx
