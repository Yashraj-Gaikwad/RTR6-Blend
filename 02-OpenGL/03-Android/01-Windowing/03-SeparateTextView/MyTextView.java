package com.amc.window; 

import android.content.Context;
import android.graphics.Color;
import android.view.Gravity;
import androidx.appcompat.widget.AppCompatTextView; // widget = precooked UI classes

public class MyTextView extends AppCompatTextView  // inheritance
{
    public MyTextView(Context context) // constructor
    {
        super(context); // call parent constructor

        // object chaining
        this.setText("Hello, World !!"); // set text
        this.setTextColor(Color.rgb(0, 255, 0)); // set text color , rgb is static method, Color is class
        this.setTextSize(20); // set text size
        this.setGravity(Gravity.CENTER); // set text gravity
    }
}
