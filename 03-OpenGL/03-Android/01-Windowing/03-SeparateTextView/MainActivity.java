package com.amc.window; 

import android.os.Bundle;
import android.graphics.Color;
import androidx.appcompat.app.AppCompatActivity;    // x = JetPack, extensions

public class MainActivity extends AppCompatActivity  // inheritance
{
    @Override
    protected void onCreate(Bundle savedInstanceState) // WM_CREATE, bundle = global variables
    {
        super.onCreate(savedInstanceState); // call parent method

        // object chaining
        MyTextView myTextView = new MyTextView(this); // create text view

        setContentView(myTextView); // set content view
    }
}
