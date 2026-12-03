package com.kurdish.roleplay.game.ui;

import android.app.Dialog;
import android.os.Build;
import android.view.View;
import android.view.ViewGroup;
import android.view.Window;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.view.WindowManager;
import android.widget.LinearLayout;
import android.widget.SeekBar;
import android.widget.TextView;

import com.kurdish.roleplay.R;
import com.kurdish.roleplay.game.SAMP;
import com.kurdish.roleplay.launcher.util.ConfigValidator;

public final class CryzenPauseMenu {
    // Action IDs are shared with MobileMenu.cpp.
    private static final int RESUME = 1;
    private static final int MAP = 2;
    private static final int EDIT_TOUCH_LAYOUT = 3;
    private static final int CONTROLS = 4;
    private static final int AUDIO = 5;
    private static final int DISPLAY = 6;
    private static final int GAMEPLAY = 7;
    private static final int NATIVE_MENU = 8;
    private static final int SAVE_VOLUME = 9;

    private final SAMP game;
    private Dialog dialog;
    private TextView heading;
    private LinearLayout actions;
    private int session;
    private int effectsPercent;
    private int musicPercent;

    public CryzenPauseMenu(SAMP game) {
        this.game = game;
    }

    public void show(int session, int effectsPercent, int musicPercent) {
        dismiss();
        this.session = session;
        this.effectsPercent = effectsPercent;
        this.musicPercent = musicPercent;
        dialog = new Dialog(game, android.R.style.Theme_Material_NoActionBar);
        dialog.setContentView(R.layout.cryzen_pause_menu);
        dialog.setCanceledOnTouchOutside(false);
        dialog.setOnCancelListener(ignored -> choose(RESUME));
        heading = dialog.findViewById(R.id.pause_heading);
        actions = dialog.findViewById(R.id.pause_actions);

        Window window = dialog.getWindow();
        if (window != null) {
            window.addFlags(WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE);
            window.setBackgroundDrawableResource(android.R.color.transparent);
            hideSystemBars(window);
        }
        showMainPage();
        dialog.show();
        if (window != null) {
            window.setLayout(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT);
            window.clearFlags(WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE);
            hideSystemBars(window);
        }
    }

    private void showMainPage() {
        showPage(R.string.pause_title);
        addAction(R.string.pause_resume, () -> choose(RESUME));
        addAction(R.string.pause_map, () -> choose(MAP));
        addAction(R.string.pause_settings, this::showSettingsPage);
        addAction(R.string.pause_touch_layout, () -> choose(EDIT_TOUCH_LAYOUT));
        addAction(R.string.pause_original_menu, () -> choose(NATIVE_MENU));
    }

    private void showSettingsPage() {
        showPage(R.string.pause_settings);
        addAction(R.string.pause_controls, () -> choose(CONTROLS));
        addAction(R.string.pause_audio, this::showAudioPage);
        addAction(R.string.pause_display, () -> choose(DISPLAY));
        addAction(R.string.pause_gameplay, () -> choose(GAMEPLAY));
        addAction(R.string.pause_interface, this::showInterfacePage);
        addAction(R.string.pause_back, this::showMainPage);
    }

    private void showAudioPage() {
        showPage(R.string.pause_audio);
        if (effectsPercent >= 0 && musicPercent >= 0) {
            SeekBar effects = addVolumeSlider(R.string.pause_effects_volume, effectsPercent);
            SeekBar music = addVolumeSlider(R.string.pause_music_volume, musicPercent);
            addAction(R.string.pause_save_audio, () -> {
                if (game.selectCryzenPauseAction(session, SAVE_VOLUME, effects.getProgress(), music.getProgress())) {
                    effectsPercent = effects.getProgress();
                    musicPercent = music.getProgress();
                    showSettingsPage();
                }
            });
        }
        addAction(R.string.pause_original_audio, () -> choose(AUDIO));
        addAction(R.string.pause_back_to_settings, this::showSettingsPage);
    }

    private void showInterfacePage() {
        showPage(R.string.pause_interface);
        TextView hint = new TextView(game);
        hint.setText(R.string.pause_ui_mode_reconnect);
        hint.setPadding(0, 8, 0, 8);
        actions.addView(hint);
        int currentMode = ConfigValidator.getUiVersion(game);
        TextView mode = (TextView) game.getLayoutInflater()
                .inflate(R.layout.cryzen_pause_action, actions, false);
        mode.setText(currentMode == 2 ? R.string.ui_mode_20 : R.string.ui_mode_10);
        mode.setOnClickListener(view -> {
            ConfigValidator.setUiVersion(game, currentMode == 2 ? 1 : 2);
            showInterfacePage();
        });
        actions.addView(mode);
        addAction(R.string.pause_back_to_settings, this::showSettingsPage);
    }

    private SeekBar addVolumeSlider(int label, int value) {
        TextView title = new TextView(game);
        title.setText(label);
        actions.addView(title);
        SeekBar slider = new SeekBar(game);
        slider.setMax(100);
        slider.setProgress(value);
        slider.setContentDescription(game.getString(label));
        actions.addView(slider, new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.WRAP_CONTENT));
        return slider;
    }

    private void showPage(int title) {
        heading.setText(title);
        actions.removeAllViews();
    }

    private void addAction(int label, Runnable action) {
        TextView button = (TextView) game.getLayoutInflater()
                .inflate(R.layout.cryzen_pause_action, actions, false);
        button.setText(label);
        button.setOnClickListener(view -> action.run());
        actions.addView(button);
    }

    private void choose(int action) {
        game.selectCryzenPauseAction(session, action, 0, 0);
        dismiss();
    }

    public void dismiss() {
        if (dialog != null) {
            dialog.dismiss();
            dialog = null;
            heading = null;
            actions = null;
            session = 0;
        }
    }

    private static void hideSystemBars(Window window) {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R && window.getInsetsController() != null) {
            WindowInsetsController controller = window.getInsetsController();
            controller.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
            controller.hide(WindowInsets.Type.systemBars());
        } else {
            window.getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
                    | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_FULLSCREEN);
        }
    }
}
