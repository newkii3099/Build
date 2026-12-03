//
// Created by traw-GG on 05.08.2025.
//

#include "gta-reversed/game_sa/Mobile/MobileMenu/MobileMenu.h"
#include "gta-reversed/game_sa/Timer.h"
#include "samp/GUI/gui.h"
#include "vendor/patch/patch.h"

extern UI* pUI;
extern bool g_bPlaySAMP;

CMobileMenu* gMobileMenu;
bool MobileMenuBool = false;

void (*InitForPause)(uintptr* thiz);
void (*CMobileMenu__Unload)(uintptr* thiz);
void (*CMobileMenu__Initiliaze)(uintptr* thiz);
void (*CMobileMenu__0CMobileMenu)(uintptr* thiz);
void (*MainMenuScreen__OnSettings)(uintptr* thiz);

bool bAFKInitialized = false;
static bool g_bAllowNativePauseOnce = false;

static void ExitPauseToGame(uintptr* menuPtr)
{
    if (menuPtr) {
        ((void(*)(uintptr*))(g_libGTASA + 0x70DC14))(menuPtr); // MobileMenu::Exit
    }
    ((void(*)())(g_libGTASA + 0x4C4EA4))(); // CTimer::EndUserPause
    CTimer::m_UserPause = false;
    MobileMenuBool = false;
    bAFKInitialized = false;
}

void RequestOpenNativePauseMenu()
{
    if (!g_libGTASA || !gMobileMenu) return;
    g_bAllowNativePauseOnce = true;
    CTimer::m_UserPause = true;
    ((void(*)())(g_libGTASA + 0x4C4E90))(); // CTimer::StartUserPause
    if (InitForPause) {
        InitForPause(reinterpret_cast<uintptr*>(gMobileMenu));
    } else {
        ((void(*)(uintptr*))(g_libGTASA + 0x70DAF4))(reinterpret_cast<uintptr*>(gMobileMenu));
    }
}

void InitForPause_hook(uintptr* thiz)
{
    if (g_bAllowNativePauseOnce) {
        g_bAllowNativePauseOnce = false;
        if (!bAFKInitialized) {
            MobileMenuBool = true;
            bAFKInitialized = true;
        }
        InitForPause(thiz);
        return;
    }

    if (g_bPlaySAMP && pUI && pUI->settings()) {
        ExitPauseToGame(thiz);
        pUI->settings()->Show();
        return;
    }

    if (!bAFKInitialized) {
        MobileMenuBool = true;
        bAFKInitialized = true;
    }

    InitForPause(thiz);
}

void MainMenuScreen__OnSettings_hook(uintptr* thiz)
{
    if (g_bPlaySAMP && pUI && pUI->settings()) {
        ExitPauseToGame(reinterpret_cast<uintptr*>(gMobileMenu));
        pUI->settings()->Show();
        return;
    }
    if (MainMenuScreen__OnSettings) {
        MainMenuScreen__OnSettings(thiz);
    }
}

void CMobileMenu__Unload_hook(uintptr* thiz)
{
    MobileMenuBool = false;
    bAFKInitialized = false;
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
    CHook::InlineHook("_ZN14MainMenuScreen10OnSettingsEv", &MainMenuScreen__OnSettings_hook, &MainMenuScreen__OnSettings);

    /*
    รอ MAP 2.11: CMobileMenu destructor/Initialize hooks
    CHook::InlineHook("_ZN10MobileMenuD2Ev", &CMobileMenu__0CMobileMenu_hook, &CMobileMenu__0CMobileMenu);
    CHook::InlineHook("j__ZN10MobileMenu10InitializeEv", &CMobileMenu__Initiliaze_hook, &CMobileMenu__Initiliaze);
    */
}
