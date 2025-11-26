package com.amc.window;

import android.os.Bundle;
import android.graphics.Color;
import android.content.pm.ActivityInfo;
import androidx.appcompat.app.AppCompatActivity;
import androidx.core.view.WindowCompat;
import androidx.core.view.WindowInsetsControllerCompat;
import androidx.core.view.WindowInsetsCompat;

/**
 * Main Activity for NDK OpenGL ES Triangle Demo
 * Java activity that hosts native C++ OpenGL rendering
 */
public class MainActivity extends AppCompatActivity {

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
        }

        // Set black background
        getWindow().getDecorView().setBackgroundColor(Color.BLACK);

        // Create GLESView and set as content view
        GLESView glesView = new GLESView(this);
        setContentView(glesView);
    }
}
