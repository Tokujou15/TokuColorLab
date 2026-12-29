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
 *
 * 1. Okhsl, Okhsv, and sRGB Gamut Intersection Math:
 *    Copyright (c) 2021 Björn Ottosson (https://bottosson.github.io)
 *    Licensed under the MIT License.
 *
 * 2. OpenFX API Headers:
 *    Copyright (c) Academy Software Foundation / OpenFX Contributors
 *    Licensed under the BSD 3-Clause License.
 * ---------------------------------------------------------------------------
 */

#include "PluginHSL.hpp"
#include "PluginLAB.hpp"
#include "PluginMixer.hpp"

extern "C" {

OfxExport int OfxGetNumberOfPlugins(void) {
    return 3;
}

OfxExport OfxPlugin* OfxGetPlugin(int nth) {
    static OfxPlugin plugins[3] = {
        TokuPluginHSL::getDescriptor(),
        TokuPluginLAB::getDescriptor(),
        TokuPluginMixer::getDescriptor()
    };

    if (nth >= 0 && nth < 3) {
        return &plugins[nth];
    }
    return nullptr;
}

} // extern "C"