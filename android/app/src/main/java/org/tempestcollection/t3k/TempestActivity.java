package org.tempestcollection.t3k;

import android.content.pm.ActivityInfo;
import android.content.Intent;
import android.os.Build;
import android.os.Bundle;
import android.view.Display;
import android.view.View;
import android.view.Window;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.view.Surface;
import android.view.WindowManager;
import android.view.KeyEvent;
import org.libsdl.app.SDLActivity;

/** Android owns import permissions and display policy; game/UI remain native. */
public final class TempestActivity extends SDLActivity {
    private volatile String importResult = "";
    private volatile long downloadBytes = 0, downloadTotal = -1;
    private volatile boolean downloadCancelled = false;
    private Thread downloadThread;

    public void requestImport() {
        importResult = ""; downloadBytes = 0; downloadTotal = -1;
        runOnUiThread(() -> new android.app.AlertDialog.Builder(this)
            .setTitle("Import game")
            .setItems(new String[]{"Choose disc image", "Download from URL"}, (dialog, which) -> {
                if (which == 0) importResult = "@local";
                else showDownloadUrl();
            }).setOnCancelListener(dialog -> importResult = "@cancel").show());
    }
    private void showDownloadUrl() {
        android.widget.EditText input = new android.widget.EditText(this);
        input.setSingleLine(true);
        input.setInputType(android.text.InputType.TYPE_CLASS_TEXT | android.text.InputType.TYPE_TEXT_VARIATION_URI);
        input.setHint("https://");
        android.app.AlertDialog dialog = new android.app.AlertDialog.Builder(this)
            .setTitle("Download disc image")
            .setMessage("Enter a direct HTTPS URL for your disc image. ZIP archives must be extracted first.")
            .setView(input).setPositiveButton("Download", null)
            .setNegativeButton("Cancel", (d,w) -> importResult = "@cancel")
            .setOnCancelListener(d -> importResult = "@cancel").create();
        dialog.setOnShowListener(d -> dialog.getButton(android.app.AlertDialog.BUTTON_POSITIVE).setOnClickListener(v -> {
            String source = input.getText().toString().trim();
            try { DiscDownload.url(source); }
            catch (java.io.IOException error) { input.setError("Enter a valid HTTPS URL"); return; }
            dialog.dismiss(); downloadCancelled = false;
            importResult = "@downloading";
            downloadThread = new Thread(() -> {
                java.io.File file = new java.io.File(getCacheDir(), "disc-download.mdf");
                try {
                    DiscDownload.fetch(source,file,() -> downloadCancelled,(bytes,total) -> {
                        downloadBytes = bytes; downloadTotal = total;
                    });
                    synchronized (this) {
                        if (downloadCancelled) { file.delete(); importResult = "@cancel"; }
                        else importResult = file.getAbsolutePath();
                    }
                } catch (java.io.IOException error) {
                    importResult = downloadCancelled ? "@cancel" : "@error:" + error.getMessage();
                }
            }, "disc-download");
            downloadThread.start();
        }));
        dialog.show();
    }
    public String pollImport() { return importResult; }
    public long downloadedBytes() { return downloadBytes; }
    public long downloadSize() { return downloadTotal; }
    public synchronized void cancelDownload() {
        downloadCancelled = true;
        if (downloadThread == null || !downloadThread.isAlive() || !"@downloading".equals(importResult)) {
            new java.io.File(getCacheDir(), "disc-download.mdf").delete(); importResult = "@cancel";
        }
    }
    public void finishDownload(boolean imported) {
        // Cache is disposable; failed imports do not leave an unusable large image.
        new java.io.File(getCacheDir(), "disc-download.mdf").delete();
        importResult = "";
    }

    private boolean fullscreenReady = false;
    private final Runnable restoreFullscreen = this::applyFullscreen;

    private void scheduleFullscreen() {
        if (!fullscreenReady) return;
        View decor = getWindow().getDecorView();
        decor.removeCallbacks(restoreFullscreen);
        decor.post(restoreFullscreen);
    }

    private void applyFullscreen() {
        if (!fullscreenReady || isFinishing() || isDestroyed()) return;
        Window window = getWindow();
        window.clearFlags(WindowManager.LayoutParams.FLAG_FORCE_NOT_FULLSCREEN);
        window.addFlags(WindowManager.LayoutParams.FLAG_FULLSCREEN);
        WindowManager.LayoutParams params = window.getAttributes();
        int cutoutMode = Build.VERSION.SDK_INT >= 30
                ? WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_ALWAYS
                : WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES;
        if (params.layoutInDisplayCutoutMode != cutoutMode) {
            params.layoutInDisplayCutoutMode = cutoutMode;
            window.setAttributes(params);
        }
        if (Build.VERSION.SDK_INT >= 29) {
            window.setStatusBarContrastEnforced(false);
            window.setNavigationBarContrastEnforced(false);
        }
        if (Build.VERSION.SDK_INT >= 30) {
            // Legacy systemUiVisibility flags are insufficient on some handheld
            // Android builds. Do not reserve status/navigation-bar strips.
            window.setDecorFitsSystemWindows(false);
            WindowInsetsController controller = window.getInsetsController();
            if (controller != null) {
                controller.setSystemBarsBehavior(
                        WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
                controller.hide(WindowInsets.Type.systemBars());
            }
        } else {
            window.getDecorView().setSystemUiVisibility(
                    View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                    | View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
                    | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_LAYOUT_STABLE);
        }
    }

    @Override protected void onResume() {
        super.onResume();
        scheduleFullscreen();
    }

    @Override public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) scheduleFullscreen();
    }

    @Override public void onWindowAttributesChanged(WindowManager.LayoutParams params) {
        super.onWindowAttributesChanged(params);
        // SDL's initial window-style request may run after Activity creation.
        if (fullscreenReady && hasWindowFocus()
                && (params.flags & WindowManager.LayoutParams.FLAG_FORCE_NOT_FULLSCREEN) != 0)
            scheduleFullscreen();
    }

    @Override protected String[] getLibraries() { return new String[] {"SDL3", "main"}; }
    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_LANDSCAPE);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        fullscreenReady = true;
        scheduleFullscreen();
    }
    @Override public void setOrientationBis(int w, int h, boolean resizable, String hint) {
        // SDL window creation/resizing must never restore sensor orientation.
        setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_LANDSCAPE);
    }
    @Override public void startActivityForResult(Intent intent, int requestCode) {
        // SDL's Android save dialog does not forward its suggested filename.
        if (Intent.ACTION_CREATE_DOCUMENT.equals(intent.getAction())
                && !intent.hasExtra(Intent.EXTRA_TITLE)) {
            intent.putExtra(Intent.EXTRA_TITLE, "Tempest-performance.csv");
            intent.setType("text/csv");
        }
        super.startActivityForResult(intent, requestCode);
    }
    @Override public void onBackPressed() {
        // Gesture Back has no physical key event; route it to the same overlay.
        SDLActivity.onNativeKeyDown(KeyEvent.KEYCODE_BACK);
        SDLActivity.onNativeKeyUp(KeyEvent.KEYCODE_BACK);
    }
    // Called on SDL's game thread. Android applies the preference on its UI thread.
    public int requestGameRefresh() {
        Display display = getWindowManager().getDefaultDisplay();
        Display.Mode current = display.getMode();
        Display.Mode selected = null;
        for (Display.Mode mode : display.getSupportedModes()) {
            if (mode.getPhysicalWidth() == current.getPhysicalWidth()
                    && mode.getPhysicalHeight() == current.getPhysicalHeight()
                    && mode.getRefreshRate() >= 119.0f
                    && (selected == null || mode.getRefreshRate() < selected.getRefreshRate())) selected = mode;
        }
        final int target = selected != null ? 120 : 60;
        final int modeId = selected != null ? selected.getModeId() : 0;
        runOnUiThread(() -> {
            WindowManager.LayoutParams params = getWindow().getAttributes();
            params.preferredDisplayModeId = modeId;
            params.preferredRefreshRate = target;
            getWindow().setAttributes(params);
            if (Build.VERSION.SDK_INT >= 30 && mSurface != null)
                mSurface.getHolder().getSurface().setFrameRate(target, Surface.FRAME_RATE_COMPATIBILITY_DEFAULT);
        });
        return target;
    }
}
