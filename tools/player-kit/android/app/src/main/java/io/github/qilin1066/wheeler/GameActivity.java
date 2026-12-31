package io.github.qilin1066.wheeler;

import android.app.GameManager;
import android.graphics.Rect;
import android.hardware.display.DisplayManager;
import android.os.PowerManager;
import android.view.Display;
import android.view.InputDevice;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.Surface;
import android.view.SurfaceHolder;
import org.libsdl.app.SDLActivity;

public final class GameActivity extends SDLActivity {
    // Opened again from the recent apps after the game was removed, or after an update that needs a new build: there is
    // nothing to start, and the app's own screen says what to do.
    private boolean stale;

    @Override public void loadLibraries() {
        stale = !DeviceBuild.ready(this);
        if (stale) throw new UnsatisfiedLinkError("The game has to be built first.");  // (SDL starts nothing then)
        System.load(getMainSharedObject());
        nativeSetenv("XDG_DATA_HOME", getFilesDir().getAbsolutePath());
    }

    @Override protected void onCreate(android.os.Bundle state) {
        super.onCreate(state);
        if (!stale) {
            followPictureRate();
            return;
        }
        if (isTaskRoot()) startActivity(new android.content.Intent(this, LauncherActivity.class));
        finish();
    }

    @Override protected String getMainSharedObject() {
        return DeviceBuild.library(this).getAbsolutePath();
    }

    @Override protected String[] getArguments() {
        return new String[] { LauncherActivity.discFile(this).getAbsolutePath() };
    }

    // The game's word (video.cpp): the pictures a second it shows, 0 for as many as the screen does. The screen's own rate
    // then follows where it can do so unseen: 60 pictures a second on a screen at 90 come unevenly, and one at 120 only
    // empties the battery.
    private static final int PICTURE_RATE = 0x8001;
    private int pictureRate;

    private void askPictureRate() {
        Surface surface = mSurface.getHolder().getSurface();
        if (surface.isValid()) surface.setFrameRate(pictureRate, Surface.FRAME_RATE_COMPATIBILITY_DEFAULT);
    }

    @Override protected boolean onUnhandledMessage(int command, Object value) {
        if (command != PICTURE_RATE || !(value instanceof Integer)) return false;
        pictureRate = (Integer)value;
        if (mSurface != null) askPictureRate();
        return true;
    }

    // Asked by the game every few seconds (host/src/heat.cpp): the phone's battery saver is on, or the player chose
    // Android's battery mode for this game.
    public boolean savesPower() {
        PowerManager power = getSystemService(PowerManager.class);
        GameManager games = getSystemService(GameManager.class);
        return power != null && power.isPowerSaveMode() || games != null && games.getGameMode() == GameManager.GAME_MODE_BATTERY;
    }

    private final Focus focus = new Focus();

    @Override public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        focus.system(hasFocus);
    }

    // Played while another window has the focus (Focus): the game is told as if the system gave it back.
    private void playedHere() {
        if (!stale && mSurface != null && mIsResumedCalled && focus.input()) nativeFocusChanged(true);
    }

    @Override public boolean dispatchTouchEvent(MotionEvent event) {
        int action = event.getActionMasked();
        if (action == MotionEvent.ACTION_DOWN || action == MotionEvent.ACTION_POINTER_DOWN) playedHere();
        return super.dispatchTouchEvent(event);
    }

    // A controller's left stick or cross pad pushed well over. (A resting stick's drift isn't play.)
    @Override public boolean dispatchGenericMotionEvent(MotionEvent event) {
        if (event.getActionMasked() == MotionEvent.ACTION_MOVE && event.isFromSource(InputDevice.SOURCE_JOYSTICK)
            && (pushed(event, MotionEvent.AXIS_X) || pushed(event, MotionEvent.AXIS_Y)
                || pushed(event, MotionEvent.AXIS_HAT_X) || pushed(event, MotionEvent.AXIS_HAT_Y))) playedHere();
        return super.dispatchGenericMotionEvent(event);
    }

    private static boolean pushed(MotionEvent event, int axis) { return Math.abs(event.getAxisValue(axis)) > 0.5f; }

    @Override public boolean dispatchKeyEvent(KeyEvent event) {
        if (event.getAction() == KeyEvent.ACTION_DOWN) playedHere();
        return super.dispatchKeyEvent(event);
    }

    // SDL reads the screen's rate only when the surface changes, and the game times its frames by it.
    private float screenRate;
    private final DisplayManager.DisplayListener screens = new DisplayManager.DisplayListener() {
        @Override public void onDisplayAdded(int display) {}
        @Override public void onDisplayRemoved(int display) {}
        @Override public void onDisplayChanged(int display) {
            Display screen = getDisplay();
            if (screen == null || screen.getDisplayId() != display || mSurface == null) return;
            float rate = screen.getRefreshRate();
            Rect picture = mSurface.getHolder().getSurfaceFrame(), whole = getWindowManager().getMaximumWindowMetrics().getBounds();
            if (Math.abs(rate - screenRate) < 0.5f || picture.isEmpty() || !mSurface.getHolder().getSurface().isValid()) return;
            screenRate = rate;
            nativeSetScreenResolution(picture.width(), picture.height(), whole.width(), whole.height(),
                getResources().getConfiguration().densityDpi / 160f, rate);
            onNativeResize();
        }
    };

    private void followPictureRate() {
        if (mSurface == null) return;
        mSurface.getHolder().addCallback(new SurfaceHolder.Callback() {
            @Override public void surfaceCreated(SurfaceHolder holder) { askPictureRate(); }  // (a new one after each time away)
            @Override public void surfaceChanged(SurfaceHolder holder, int format, int width, int height) {}
            @Override public void surfaceDestroyed(SurfaceHolder holder) {}
        });
        getSystemService(DisplayManager.class).registerDisplayListener(screens, null);
    }

    @Override protected void onDestroy() {
        // SDL gives the game a second to end, and then its process is ended below: a save being written can take
        // longer. (The game ends the process itself once everything is written.)
        Thread game = mSDLThread;
        if (game != null && game.isAlive()) {
            nativeSendQuit();
            try {
                game.join(5000);
            } catch (InterruptedException e) {
                Thread.currentThread().interrupt();
            }
        }
        getSystemService(DisplayManager.class).unregisterDisplayListener(screens);
        super.onDestroy();
        if (isFinishing()) android.os.Process.killProcess(android.os.Process.myPid());
    }
}
