//
// Created by traw-GG on 14.07.2025.
//

#include "gta-reversed/game_sa/Mobile/MobileSettings/MobileSettings.h"
#include "vendor/patch/patch.h"

const MobileSettings& CMobileSettings::Get(eMobileSettings id) {
    // GTA 2.11 initializes 38 entries, including one after MS_ReplayKit.
    static const auto* const settings = reinterpret_cast<const MobileSettings*>(
        CHook::getSym("_ZN14MobileSettings8settingsE"));
    return settings[id];
}
