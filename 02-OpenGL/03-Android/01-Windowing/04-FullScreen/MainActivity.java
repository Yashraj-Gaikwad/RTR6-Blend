package com.amc.window; 

import android.os.Bundle;
import android.graphics.Color;
import android.view.WindowManager;
import androidx.appcompat.app.AppCompatActivity;    // x = JetPack, extensions
import androidx.core.view.WindowCompat;
import androidx.core.view.WindowInsetsControllerCompat;
import androidx.core.view.WindowInsetsCompat;

// Fullscreen
public class MainActivity extends AppCompatActivity  // inheritance
{
    @Override
    protected void onCreate(Bundle savedInstanceState) // WM_CREATE, bundle = global variables
    {
        super.onCreate(savedInstanceState); // call parent method

        // object chaining
        MyTextView myTextView = new MyTextView(this); // create text view

        // Hide action bar
        getSupportActionBar().hide();

        // do fullscreen 
        WindowCompat.setDecorFitsSystemWindows(getWindow(), false);  
        
        // getWindowInsetsController
        WindowInsetsControllerCompat windowInsetsControllerCompat = WindowCompat.getInsetsController(getWindow(), getWindow().getDecorView());
        
        // tell the insets controller to hide remaining bars and insets
        windowInsetsControllerCompat.hide(WindowInsetsCompat.Type.systemBars() | WindowInsetsCompat.Type.ime());    // ime = input method editor

        getWindow().getDecorView().setBackgroundColor(Color.BLACK);
        
        // Set content view
        setContentView(myTextView); // set content view
    }
}
