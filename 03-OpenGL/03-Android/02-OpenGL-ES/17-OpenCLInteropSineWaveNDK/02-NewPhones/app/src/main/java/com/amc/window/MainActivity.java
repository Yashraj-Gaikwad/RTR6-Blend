package com.amc.window;

import android.os.Bundle;
import android.graphics.Color;
import android.content.pm.ActivityInfo;
import android.view.View;
import android.widget.FrameLayout;
import android.widget.TextView;
import androidx.appcompat.app.AppCompatActivity;
import androidx.core.view.WindowCompat;
import androidx.core.view.WindowInsetsControllerCompat;
import androidx.core.view.WindowInsetsCompat;

/**
 * Main Activity for NDK OpenGL ES Triangle Demo
 * Java activity that hosts native C++ OpenGL rendering
 */
public class MainActivity extends AppCompatActivity {
    
    private GLESView glesView;
    private TextView statsOverlay;
    private Thread statsUpdateThread;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);

        // Force landscape orientation
        setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_LANDSCAPE);

        // Hide action bar
        if (getSupportActionBar() != null) {
            getSupportActionBar().hide();
        }

        // Do fullscreen
        WindowCompat.setDecorFitsSystemWindows(getWindow(), false);

        // Get window insets controller
        WindowInsetsControllerCompat windowInsetsControllerCompat = 
            WindowCompat.getInsetsController(getWindow(), getWindow().getDecorView());

        // Tell the insets controller to hide remaining bars and insets
        if (windowInsetsControllerCompat != null) {
            windowInsetsControllerCompat.hide(
                WindowInsetsCompat.Type.systemBars() | WindowInsetsCompat.Type.ime()
            );
            // Set behavior to BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE to hide bars again after touch
            windowInsetsControllerCompat.setSystemBarsBehavior(
                WindowInsetsControllerCompat.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE
            );
        }

        // Set black background
        getWindow().getDecorView().setBackgroundColor(Color.BLACK);

        // Create GLESView
        glesView = new GLESView(this);
        
        // Create frame layout to hold both GLESView and overlay
        FrameLayout frameLayout = new FrameLayout(this);
        frameLayout.addView(glesView);
        
        // Create stats overlay TextView
        statsOverlay = new TextView(this);
        statsOverlay.setTextColor(Color.GREEN);
        statsOverlay.setTextSize(12);
        statsOverlay.setPadding(20, 20, 20, 20);
        statsOverlay.setBackgroundColor(Color.TRANSPARENT); // No background
        
        FrameLayout.LayoutParams overlayParams = new FrameLayout.LayoutParams(
            FrameLayout.LayoutParams.WRAP_CONTENT,
            FrameLayout.LayoutParams.WRAP_CONTENT
        );
        overlayParams.gravity = android.view.Gravity.TOP | android.view.Gravity.LEFT;
        frameLayout.addView(statsOverlay, overlayParams);
        
        setContentView(frameLayout);
        
        // Start stats update thread
        startStatsUpdateThread();
        
        // Enable immersive sticky mode to keep system bars hidden on touch
        enableImmersiveMode();
    }

    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) {
            enableImmersiveMode();
        }
    }

    private void enableImmersiveMode() {
        View decorView = getWindow().getDecorView();
        decorView.setSystemUiVisibility(
            View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
            | View.SYSTEM_UI_FLAG_LAYOUT_STABLE
            | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
            | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
            | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
            | View.SYSTEM_UI_FLAG_FULLSCREEN
        );
    }
    
    private void startStatsUpdateThread() {
        statsUpdateThread = new Thread(() -> {
            while (!Thread.currentThread().isInterrupted()) {
                try {
                    // Update stats every 100ms
                    Thread.sleep(100);
                    
                    // Get stats from native code
                    String stats = glesView.nativeGetStats();
                    
                    // Update UI on main thread
                    runOnUiThread(() -> {
                        if (statsOverlay != null) {
                            statsOverlay.setText(stats);
                        }
                    });
                } catch (InterruptedException e) {
                    Thread.currentThread().interrupt();
                    break;
                }
            }
        });
        statsUpdateThread.start();
    }
    
    @Override
    protected void onDestroy() {
        super.onDestroy();
        if (statsUpdateThread != null) {
            statsUpdateThread.interrupt();
        }
    }
}
