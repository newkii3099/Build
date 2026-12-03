//
// Created by traw-GG on 05.08.2025.
//

#include "gta-reversed/game_sa/Mobile/MobileMenu/MobileMenu.h"
#include "gta-reversed/game_sa/Mobile/MobileSettings/MobileSettings.h"
#include "samp/Utils/JNIUtil.h"
#include "vendor/patch/patch.h"

#include <algorithm>
#include <atomic>
#include <limits>

class CNetGame;
extern CNetGame* pNetGame;
extern CJavaWrapper* pJavaWrapper;

CMobileMenu* gMobileMenu;
bool MobileMenuBool = false;

void (*InitForPause)(uintptr* thiz);
void (*CMobileMenu__Unload)(uintptr* thiz);
void (*CMobileMenu__Initiliaze)(uintptr* thiz);
void (*CMobileMenu__0CMobileMenu)(uintptr* thiz);

bool bAFKInitialized = false;

namespace {
enum class PauseAction : uint32_t {
    Resume = 1,
    Map,
    EditTouchLayout,
    Controls,
    Audio,
    Display,
    Gameplay,
    NativeMenu,
    SaveVolume
};

std::atomic<uint32_t> activeSession{0};
std::atomic<uint64_t> pendingAction{0};
uint32_t nextSession = 0;
void (*updateMobileMenu)(CMobileMenu*);

bool HasVolumeRange(const MobileSettings& setting)
{
    return setting.min >= 0 && setting.max <= 127 && setting.max > setting.min;
}

void SaveVolume(int effectsPercent, int musicPercent)
{
    const auto apply = [](eMobileSettings id, int percent) {
        const auto& setting = CMobileSettings::ms_MobileSettings[id];
        if (HasVolumeRange(setting)) {
            const int volume = setting.min + ((setting.max - setting.min) * percent + 50) / 100;
            CHook::CallFunction<void>("_ZN14MobileSettings3SetE13MobileSettingi", id, volume);
        }
    };
    apply(MS_SFXVolume, effectsPercent);
    apply(MS_MusicVolume, musicPercent);
    CHook::CallFunction<void>("_Z23Menu_ApplyAudioSettingsv");
    CHook::CallFunction<void>("_Z17Menu_SaveSettingsv");
}

void UpdateMobileMenuHook(CMobileMenu* menu)
{
    const auto request = pendingAction.exchange(0);
    if (request != 0 && (request >> 32) == activeSession.load()) {
        const auto action = static_cast<PauseAction>(request & 0xff);
        if (action == PauseAction::SaveVolume) {
            SaveVolume((request >> 8) & 0xff, (request >> 16) & 0xff);
            updateMobileMenu(menu);
            return;
        }
        activeSession.store(0);
        if (action == PauseAction::Resume) {
            CHook::CallFunction<void>("_ZN10MobileMenu4ExitEv", menu);
            return;
        }

        menu->isMapMode = action == PauseAction::Map;
        switch (action) {
            case PauseAction::EditTouchLayout:
                CHook::CallFunction<void>("_ZN14CAdjustableHUD6ToggleEv");
                break;
            case PauseAction::Controls:
                CHook::CallFunction<void>("_ZN14SettingsScreen16OnAdjustControlsEv");
                break;
            case PauseAction::Audio:
                CHook::CallFunction<void>("_ZN14SettingsScreen14OnSoundOptionsEv");
                break;
            case PauseAction::Display:
                CHook::CallFunction<void>("_ZN14SettingsScreen16OnDisplayOptionsEv");
                break;
            case PauseAction::Gameplay:
                CHook::CallFunction<void>("_ZN14SettingsScreen13OnGameOptionsEv");
                break;
            default:
                break;
        }
    }
    updateMobileMenu(menu);
}
}

void InitForPause_hook(uintptr* thiz)
{
    const bool enteringPause = !bAFKInitialized;
    if (enteringPause) {
        MobileMenuBool = true;
        bAFKInitialized = true;
    }

    InitForPause(thiz);
    if (enteringPause && bAFKInitialized && pNetGame && pJavaWrapper && updateMobileMenu) {
        nextSession = nextSession == std::numeric_limits<int32_t>::max() ? 1 : nextSession + 1;
        activeSession.store(nextSession);
        const auto percent = [](eMobileSettings id) {
            const auto& setting = CMobileSettings::ms_MobileSettings[id];
            if (!HasVolumeRange(setting)) return -1;
            const int range = setting.max - setting.min;
            return ((std::clamp(setting.value, setting.min, setting.max) - setting.min) * 100 + range / 2) / range;
        };
        pJavaWrapper->SetCryzenPauseMenu(static_cast<int>(nextSession), percent(MS_SFXVolume), percent(MS_MusicVolume));
    }
}

void CMobileMenu__Unload_hook(uintptr* thiz)
{
    MobileMenuBool = false;
    bAFKInitialized = false;
    pendingAction.store(0);
    if (activeSession.exchange(0) != 0 && pJavaWrapper) {
        pJavaWrapper->SetCryzenPauseMenu(0, -1, -1);
    }
    CMobileMenu__Unload(thiz);
}

void CMobileMenu__Initiliaze_hook(uintptr* thiz)
{
    MobileMenuBool = false;
    bAFKInitialized = false;
    CMobileMenu__Initiliaze(thiz);
}

void CMobileMenu__0CMobileMenu_hook(uintptr* thiz)
{
    MobileMenuBool = false;
    bAFKInitialized = false;
    CMobileMenu__0CMobileMenu(thiz);
}

void CMobileMenu::InjectHooks()
{
    /* เพิ่มจาก sasamp-main: CMobileMenu::InjectHooks */
    gMobileMenu = reinterpret_cast<CMobileMenu*>(g_libGTASA + 0xD0DB20);

    CHook::InlineHook("_ZN10MobileMenu12InitForPauseEv", &InitForPause_hook, &InitForPause);
    CHook::InlineHook("_ZN10MobileMenu6UnloadEv", &CMobileMenu__Unload_hook, &CMobileMenu__Unload);
    // Route the game's PLT calls without modifying MobileMenu::Update's entry instructions.
    const auto updateSlot = g_libGTASA + 0x846208;
    if (*reinterpret_cast<const uintptr_t*>(updateSlot) == CHook::getSym("_ZN10MobileMenu6UpdateEv")) {
        CHook::InstallPLT(updateSlot, &UpdateMobileMenuHook, &updateMobileMenu);
    }

    /*
    รอ MAP 2.11: CMobileMenu destructor/Initialize hooks
    CHook::InlineHook("_ZN10MobileMenuD2Ev", &CMobileMenu__0CMobileMenu_hook, &CMobileMenu__0CMobileMenu);
    CHook::InlineHook("j__ZN10MobileMenu10InitializeEv", &CMobileMenu__Initiliaze_hook, &CMobileMenu__Initiliaze);
    */
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_kurdish_roleplay_game_SAMP_selectCryzenPauseAction(
    JNIEnv*, jobject, jint session, jint action, jint effectsPercent, jint musicPercent)
{
    if (session <= 0 || static_cast<uint32_t>(session) != activeSession.load()
        || action < static_cast<jint>(PauseAction::Resume)
        || action > static_cast<jint>(PauseAction::SaveVolume)
        || effectsPercent < 0 || effectsPercent > 100
        || musicPercent < 0 || musicPercent > 100) {
        return JNI_FALSE;
    }
    uint64_t empty = 0;
    const auto request = (static_cast<uint64_t>(session) << 32)
        | (static_cast<uint32_t>(musicPercent) << 16)
        | (static_cast<uint32_t>(effectsPercent) << 8) | static_cast<uint32_t>(action);
    return pendingAction.compare_exchange_strong(empty, request) ? JNI_TRUE : JNI_FALSE;
}
