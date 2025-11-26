package com.amc.window; 

import android.os.Bundle;
import android.graphics.Color;
import android.graphics.Typeface;
import android.view.View;
import android.view.Gravity;
import android.widget.FrameLayout;
import android.widget.TextView;
import androidx.appcompat.app.AppCompatActivity;    // x = JetPack, extensions
import androidx.core.view.WindowCompat;
import androidx.core.view.WindowInsetsControllerCompat;
import androidx.core.view.WindowInsetsCompat;

// orientation related package
import android.content.pm.ActivityInfo;

// Landscape
public class MainActivity extends AppCompatActivity  // inheritance
{
    private WindowInsetsControllerCompat windowInsetsControllerCompat;
    
    @Override
    protected void onCreate(Bundle savedInstanceState) // WM_CREATE, bundle = global variables
    {
        super.onCreate(savedInstanceState); // call parent method

        // force landscape orientation
        setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_LANDSCAPE);

        // Hide action bar
        getSupportActionBar().hide();

        // do fullscreen 
        WindowCompat.setDecorFitsSystemWindows(getWindow(), false);  
        
        // getWindowInsetsController
        windowInsetsControllerCompat = WindowCompat.getInsetsController(getWindow(), getWindow().getDecorView());
        
        // Set immersive sticky mode behavior
        windowInsetsControllerCompat.setSystemBarsBehavior(
            WindowInsetsControllerCompat.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE
        );
        
        // tell the insets controller to hide remaining bars and insets
        windowInsetsControllerCompat.hide(WindowInsetsCompat.Type.systemBars() | WindowInsetsCompat.Type.ime());    // ime = input method editor

        getWindow().getDecorView().setBackgroundColor(Color.BLACK);

        // Create GLESView
        GLESView glesView = new GLESView(this);

        // Create FrameLayout to hold both GLESView and TextView
        FrameLayout frameLayout = new FrameLayout(this);
        frameLayout.addView(glesView);

        // Create TextView for stats overlay
        TextView statsTextView = new TextView(this);
        statsTextView.setTextColor(Color.GREEN);
        statsTextView.setTextSize(12);
        statsTextView.setTypeface(Typeface.MONOSPACE);
        statsTextView.setShadowLayer(4, 2, 2, Color.BLACK);
        statsTextView.setPadding(20, 20, 20, 20);
        
        FrameLayout.LayoutParams params = new FrameLayout.LayoutParams(
            FrameLayout.LayoutParams.WRAP_CONTENT,
            FrameLayout.LayoutParams.WRAP_CONTENT
        );
        params.gravity = Gravity.TOP | Gravity.LEFT;
        statsTextView.setLayoutParams(params);
        
        frameLayout.addView(statsTextView);

        // Pass TextView reference to GLESView
        glesView.setStatsTextView(statsTextView);

        // Set content view
        setContentView(frameLayout);
    }
    
    @Override
    public void onWindowFocusChanged(boolean hasFocus)
    {
        super.onWindowFocusChanged(hasFocus);
        if(hasFocus)
        {
            // Re-hide system bars when window regains focus
            windowInsetsControllerCompat.hide(WindowInsetsCompat.Type.systemBars() | WindowInsetsCompat.Type.ime());
        }
    }
}
