package com.kurdish.roleplay.game;

import com.kurdish.roleplay.game.ui.inventory.InventoryManager;

import android.os.Build;
import android.os.Bundle;
import android.util.Log;
import android.view.Display;
import android.view.KeyEvent;
import android.view.WindowManager;
import android.widget.Toast;

import com.google.firebase.crashlytics.FirebaseCrashlytics;
import com.joom.paranoid.Obfuscate;
import com.kurdish.roleplay.game.ui.AttachEdit;
import com.kurdish.roleplay.game.ui.CustomKeyboard;
import com.kurdish.roleplay.game.ui.CryzenPauseMenu;
import com.kurdish.roleplay.game.ui.Hud;
import com.kurdish.roleplay.game.ui.LoadingScreen;
import com.kurdish.roleplay.game.ui.Speedometer;
import com.kurdish.roleplay.game.ui.dialog.DialogManager;
import com.kurdish.roleplay.game.ui.tab.Tab;
import com.kurdish.roleplay.launcher.util.GameStorage;
import com.kurdish.roleplay.launcher.util.Config;
import com.kurdish.roleplay.launcher.util.ConfigValidator;

import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.io.UnsupportedEncodingException;
import java.nio.charset.StandardCharsets;
import java.util.Locale;

@Obfuscate
public class SAMP extends GTASA implements CustomKeyboard.InputListener, HeightProvider.HeightListener {

    private static final String TAG = "SAMP";
    private static SAMP instance;

    private CustomKeyboard mKeyboard;
    private DialogManager mDialog;
    private HeightProvider mHeightProvider;

    private AttachEdit mAttachEdit;
    private LoadingScreen mLoadingScreen;
    private com.kurdish.roleplay.game.ui.ChatWebView mChatWeb;
    Tab mTab = null;
    Hud mHud = null;
    Speedometer mSpeedometer = null;
    private InventoryManager mInventory = null;
    private CryzenPauseMenu mCryzenPauseMenu;

    private float mLastDisplayRefreshRate = -1.0f;
    private int mLastEffectiveFPSLimit = -1;

    //java systems
    public void updateSpeedInfo(int speed, int fuel, int hp, int mileage, int engine, int light, int belt, int lock) { runOnUiThread(() -> { mSpeedometer.UpdateSpeedInfo(speed, fuel, hp, mileage, engine, light, belt, lock); }); }

    public void updateHudInfo(int health, int armour, int weaponid, int ammo, int ammoinclip,
                              int money, int eat, int drink, int bankMoney, int playerid) {
        runOnUiThread(() -> { mHud.UpdateHudInfo(health, armour, weaponid, ammo, ammoinclip,
                money, eat, drink, bankMoney, playerid);
        });
    }
    public void showHud() { runOnUiThread(() -> { mHud.ShowHud(); }); }
    public void hideHud() { runOnUiThread(() -> { mHud.HideHud(); }); }

    public void showSpeed() {
        // Permanently disabled
    }

    public void hideSpeed() { runOnUiThread(() -> { mSpeedometer.HideSpeed(); }); }
    public void showTabWindow() { runOnUiThread(() -> mTab.show(true)); }
    public void setTabStat(int id, String name, int score, int ping) { runOnUiThread(() -> mTab.setStat(id, name, score, ping) ); }

    public native void sendDialogResponse(int i, int i2, int i3, byte[] str);
    public native void sendCommand(String command);
    public native boolean selectCryzenPauseAction(int session, int action, int effectsPercent, int musicPercent);

    public void setCryzenPauseMenu(int session, int effectsPercent, int musicPercent) {
        runOnUiThread(() -> {
            if (isFinishing() || isDestroyed()) return;
            if (session == 0) {
                if (mCryzenPauseMenu != null) mCryzenPauseMenu.dismiss();
                return;
            }
            if (mCryzenPauseMenu == null) mCryzenPauseMenu = new CryzenPauseMenu(this);
            mCryzenPauseMenu.show(session, effectsPercent, musicPercent);
        });
    }

    public InventoryManager getInventory() {
        return mInventory;
    }

    public void toggleInventory() {
        runOnUiThread(() -> {
            if (mInventory != null) mInventory.toggle();
        });
    }

    public void showInventory() {
        runOnUiThread(() -> {
            if (mInventory != null) mInventory.show();
        });
    }

    public void hideInventory() {
        runOnUiThread(() -> {
            if (mInventory != null) mInventory.hide();
        });
    }

    public void clearInventorySync() {
        runOnUiThread(() -> {
            if (mInventory != null) mInventory.clearAllSlots();
        });
    }

    public void setInventoryBagSlot(int slot, int itemId, byte[] nameUtf8, int amount, int maxStack) {
        String name = "";
        if (nameUtf8 != null && nameUtf8.length > 0) {
            name = new String(nameUtf8, StandardCharsets.UTF_8);
        }
        final String finalName = name;
        runOnUiThread(() -> {
            if (mInventory != null) mInventory.setBagSlot(slot, itemId, finalName, amount, maxStack);
        });
    }

    public void setInventoryHotbarSlot(int hotbarSlot, int itemId, byte[] nameUtf8, int amount) {
        String name = "";
        if (nameUtf8 != null && nameUtf8.length > 0) {
            name = new String(nameUtf8, StandardCharsets.UTF_8);
        }
        final String finalName = name;
        runOnUiThread(() -> {
            if (mInventory != null) mInventory.setHotbarSlot(hotbarSlot, itemId, finalName, amount);
        });
    }

    public void refreshInventorySync() {
        runOnUiThread(() -> {
            if (mInventory != null) mInventory.refreshUI();
        });
    }

    public static SAMP getInstance() {
        return instance;
    }

    private native void setDisplayRefreshRate(float refreshRateHz);
    private native int getEffectiveFPSLimit();

    private float getCurrentDisplayRefreshRate() {
        try {
            Display display = null;

            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
                display = getDisplay();
            }

            if (display == null) {
                WindowManager windowManager = (WindowManager) getSystemService(WINDOW_SERVICE);
                if (windowManager != null) {
                    display = windowManager.getDefaultDisplay();
                }
            }

            if (display != null) {
                float refreshRate = display.getRefreshRate();
                if (refreshRate > 1.0f) {
                    return refreshRate;
                }
            }
        } catch (Throwable throwable) {
            Log.w(TAG, "Failed to read display refresh rate", throwable);
        }

        return 60.0f;
    }

    private void syncDisplayRefreshRateLimit(boolean forceShow) {
        float refreshRate = getCurrentDisplayRefreshRate();
        int fallbackLimit = refreshRate >= 119.0f ? 120 : 60;
        int effectiveLimit = fallbackLimit;

        try {
            setDisplayRefreshRate(refreshRate);
            effectiveLimit = getEffectiveFPSLimit();
        } catch (UnsatisfiedLinkError error) {
            Log.e(TAG, "FPS refresh-rate native sync failed: " + error.getMessage());
        }

        String status = String.format(Locale.US,
                "Display Hz: %.2f | FPS Limit: %d",
                refreshRate, effectiveLimit);
        Log.i(TAG, status);

        boolean changed = Math.abs(refreshRate - mLastDisplayRefreshRate) >= 0.5f
                || effectiveLimit != mLastEffectiveFPSLimit;

        if (forceShow || changed) {
            final String toastText = status;
            runOnUiThread(() -> Toast.makeText(this, toastText, Toast.LENGTH_SHORT).show());
        }

        mLastDisplayRefreshRate = refreshRate;
        mLastEffectiveFPSLimit = effectiveLimit;
    }


    private void showLoadingScreen() {
        runOnUiThread(new Runnable() {
            @Override
            public void run() {
                if (mLoadingScreen != null) {
                    mLoadingScreen.show();
                }
            }
        });
    }

    private void hideLoadingScreen() {
        runOnUiThread(new Runnable() {
            @Override
            public void run() {
                if (mLoadingScreen != null) {
                    mLoadingScreen.hide();
                }
            }
        });
    }

    public void setPauseState(boolean pause) {
        runOnUiThread(new Runnable() {
            @Override
            public void run() {
                if (pause) {
                    mKeyboard.HideInputLayout();
                    mHud.setPaused(true);
                    mSpeedometer.setPaused(true);
                    mTab.setPaused(true);
                    mDialog.hideWithoutReset();
                    mAttachEdit.hideWithoutReset();
                } else {
                    mHud.setPaused(false);
                    mSpeedometer.setPaused(false);
                    mTab.setPaused(false);
                    if (mDialog.isShow)
                        mDialog.showWithOldContent();
                    if (mAttachEdit.isShow)
                        mAttachEdit.showWithoutReset();
                }
            }
        });
    }

    public void exitGame() {
        FirebaseCrashlytics.getInstance().setCrashlyticsCollectionEnabled(false);
        finishAndRemoveTask();
        System.exit(0);
    }

    public void showDialog(int dialogId, int dialogTypeId, byte[] bArr, byte[] bArr2, byte[] bArr3, byte[] bArr4) {
        if (dialogId == -1 || dialogId == 65535 || (short) dialogId == -1) {
            runOnUiThread(() -> {
                if (this.mDialog != null) this.mDialog.Hide();
            });
            return;
        }
        final String caption     = new String(bArr,  StandardCharsets.UTF_8);
        final String content     = new String(bArr2, StandardCharsets.UTF_8);
        final String leftBtnText = new String(bArr3, StandardCharsets.UTF_8);
        final String rightBtnText= new String(bArr4, StandardCharsets.UTF_8);

        runOnUiThread(() -> {
            if (caption.trim().isEmpty() && content.trim().isEmpty() && leftBtnText.trim().isEmpty() && rightBtnText.trim().isEmpty()) {
                if (this.mDialog != null) this.mDialog.Hide();
                return;
            }
            if (this.mDialog != null) {
                this.mDialog.show(dialogId, dialogTypeId, caption, content, leftBtnText, rightBtnText);
            }
        });
    }

    public static byte[] encodeForSamp(String str) {
        if (str == null) return new byte[0];
        java.io.ByteArrayOutputStream baos = new java.io.ByteArrayOutputStream();
        for (int i = 0; i < str.length(); i++) {
            char c = str.charAt(i);
            if (c >= 0x0E01 && c <= 0x0E5B) {
                // Thai Unicode U+0E01..U+0E5B to CP874 / TIS-620 byte
                baos.write((byte) (0xA0 + (c - 0x0E00)));
            } else if (c <= 0x7F) {
                baos.write((byte) c);
            } else {
                try {
                    byte[] utfBytes = String.valueOf(c).getBytes(java.nio.charset.StandardCharsets.UTF_8);
                    baos.write(utfBytes);
                } catch (Exception ignored) {}
            }
        }
        return baos.toByteArray();
    }

    private native void onInputEnd(byte[] str);

    @Override
    public void OnInputEnd(String str) {
        if (str == null) return;
        byte[] toReturn = encodeForSamp(str);

        try {
            onInputEnd(toReturn);
        } catch (UnsatisfiedLinkError e5) {
            Log.e(TAG, e5.getMessage());
        }
    }

    public boolean isKeyboardShowing() {
        return mKeyboard != null && mKeyboard.IsShowing();
    }

    public void showKeyboard() {
        runOnUiThread(() -> {
            Log.d("AXL", "showKeyboard()");
            mKeyboard.ShowInputLayout();
        });
    }

    public void toggleKeyboard() {
        runOnUiThread(() -> {
            if (mKeyboard != null) {
                if (mKeyboard.IsShowing()) {
                    mKeyboard.HideInputLayout();
                } else {
                    mKeyboard.ShowInputLayout();
                }
            }
        });
    }

    public void hideKeyboard() {
        runOnUiThread(() -> mKeyboard.HideInputLayout());
    }

    private void showEditObject() {
        runOnUiThread(() -> mAttachEdit.show());
    }

    private void hideEditObject() {
        runOnUiThread(() -> mAttachEdit.hide());
    }


    // called from native (CJavaWrapper::AddChatMessage)
    public void addChatMessage(byte[] nick, byte[] text, int nickRgb, int textRgb) {
        if (mChatWeb != null) mChatWeb.addMessage(nick, text, nickRgb, textRgb);
    }

    private void copyAssetIfMissing(String assetPath, File destFile) {
        if (destFile.exists() && destFile.length() > 0) return;
        try {
            File parent = destFile.getParentFile();
            if (parent != null && !parent.exists()) parent.mkdirs();
            try (InputStream in = getAssets().open(assetPath);
                 OutputStream out = new FileOutputStream(destFile)) {
                byte[] buf = new byte[8192];
                int len;
                while ((len = in.read(buf)) > 0) {
                    out.write(buf, 0, len);
                }
            }
            Log.i(TAG, "Copied asset " + assetPath + " to " + destFile.getAbsolutePath());
        } catch (Throwable t) {
            Log.w(TAG, "Failed to copy asset " + assetPath + ": " + t.getMessage());
        }
    }

    @Override
    public void onCreate(Bundle savedInstanceState) {
        Log.i(TAG, "**** onCreate");
        super.onCreate(savedInstanceState);

        try {
            File sampFonts = new File(GameStorage.getSampDirectory(this), "fonts");
            copyAssetIfMissing("Fonts/NotoSansLao-Regular.ttf", new File(sampFonts, "NotoSansLao-Regular.ttf"));
            copyAssetIfMissing("Fonts/NotoSansLao-Regular.ttf", new File(getFilesDir(), "NotoSansLao-Regular.ttf"));
            copyAssetIfMissing("Fonts/Prompt-Regular.ttf", new File(sampFonts, "Prompt-Regular.ttf"));
            copyAssetIfMissing("Fonts/Prompt-Regular.ttf", new File(getFilesDir(), "Prompt-Regular.ttf"));
            copyAssetIfMissing("chat/fonts/Prompt-Regular.ttf", new File(sampFonts, "Prompt-Regular.ttf"));
            copyAssetIfMissing("chat/fonts/Prompt-Regular.ttf", new File(getFilesDir(), "Prompt-Regular.ttf"));
        } catch (Throwable t) {
            Log.w(TAG, "Error copying font assets", t);
        }

        try {
            mKeyboard   = new CustomKeyboard(this);
            mDialog     = new DialogManager(this);
            mAttachEdit = new AttachEdit(this);
            mLoadingScreen = new LoadingScreen(this);
            mHud = new Hud(this);
            mSpeedometer = new Speedometer(this);
            mTab = new Tab(this);
            mInventory = new InventoryManager(this);
            instance = this;
            mHeightProvider = new HeightProvider(this).init(getWindow().getDecorView()).setHeightListener(this);
        } catch (Throwable t) {
            Log.e(TAG, "Error initializing UI components in SAMP.onCreate", t);
        }

        try {
            ConfigValidator.setServerConfig(this, Config.SERVER_HOST, Config.SERVER_PORT);
            initializeSAMP(GameStorage.getGameBasePath(this));
            syncDisplayRefreshRateLimit(true);
        } catch (Throwable e5) {
            Log.e(TAG, "Error initializing native SAMP", e5);
        }
    }

    private native void initializeSAMP(String gameBaseDirectory);

    @Override
    public void onStart() {
        Log.i(TAG, "**** onStart");
        super.onStart();
    }

    @Override
    public void onRestart() {
        Log.i(TAG, "**** onRestart");
        super.onRestart();
    }

    @Override
    public void onResume() {
        Log.i(TAG, "**** onResume");
        super.onResume();
        syncDisplayRefreshRateLimit(false);
    }

    public native void onEventBackPressed();

    @Override
    public void onBackPressed() {
        if (mInventory != null && mInventory.isOpen()) {
            mInventory.hide();
            return;
        }
        super.onBackPressed();
        onEventBackPressed();
    }

    @Override
    public boolean onKeyDown(int keyCode, KeyEvent event) {
        if (keyCode == KeyEvent.KEYCODE_BACK) {
            if (mInventory != null && mInventory.isOpen()) {
                mInventory.hide();
                return true;
            }
            onEventBackPressed();
        }
        return super.onKeyDown(keyCode, event);
    }


    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) {
            syncDisplayRefreshRateLimit(false);
        }
    }

    @Override
    public void onPause() {
        Log.i(TAG, "**** onPause");
        super.onPause();
    }

    @Override
    public void onStop() {
        Log.i(TAG, "**** onStop");
        super.onStop();
    }

    @Override
    public void onDestroy() {
        Log.i(TAG, "**** onDestroy");
        if (mCryzenPauseMenu != null) mCryzenPauseMenu.dismiss();
        if (mHeightProvider != null) {
            try {
                mHeightProvider.dismiss();
            } catch (Throwable ignored) { }
        }
        super.onDestroy();
    }

    @Override
    public void onHeightChanged(int orientation, int height) {
        if (mKeyboard != null) {
            mKeyboard.onHeightChanged(height);
        }
    }
}
