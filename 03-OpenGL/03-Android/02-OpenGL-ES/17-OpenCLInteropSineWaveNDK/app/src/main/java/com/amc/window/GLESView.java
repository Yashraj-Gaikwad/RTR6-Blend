package com.amc.window;

import android.content.Context;
import android.opengl.GLSurfaceView;
import android.view.GestureDetector;
import android.view.MotionEvent;

import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;

/**
 * OpenGL ES View with NDK C++ backend
 * Java wrapper for native C++ OpenGL-OpenCL sine wave rendering
 * All gesture handling is done in NDK C++
 */
public class GLESView extends GLSurfaceView implements GLSurfaceView.Renderer, GestureDetector.OnGestureListener, GestureDetector.OnDoubleTapListener {

    // Load native library
    static {
        System.loadLibrary("native-lib");
    }

    // Gesture detector
    private GestureDetector gestureDetector;
    
    // Gesture type constants (must match NDK C++ values)
    private static final int GESTURE_SINGLE_TAP = 1;
    private static final int GESTURE_DOUBLE_TAP = 2;
    private static final int GESTURE_LONG_PRESS = 3;
    private static final int GESTURE_SCROLL = 4;

    // Native method declarations
    private native void nativeInit();
    private native void nativeResize(int width, int height);
    private native void nativeRender();
    private native void nativeCleanup();
    private native void nativeOnGesture(int gestureType);

    public GLESView(Context context) {
        super(context);

        // Initialize gesture detector
        gestureDetector = new GestureDetector(context, this);
        gestureDetector.setOnDoubleTapListener(this);

        // Initialize OpenGL ES 3.2
        setEGLContextClientVersion(3);

        // Set renderer
        setRenderer(this);
        setRenderMode(GLSurfaceView.RENDERMODE_CONTINUOUSLY);
    }

    // ==================== GLSurfaceView.Renderer Methods ====================

    @Override
    public void onSurfaceCreated(GL10 gl, EGLConfig config) {
        // Call native initialization
        nativeInit();
    }

    @Override
    public void onSurfaceChanged(GL10 gl, int width, int height) {
        // Call native resize
        nativeResize(width, height);
    }

    @Override
    public void onDrawFrame(GL10 gl) {
        // Call native render
        nativeRender();
    }

    // ==================== Touch Event Handling ====================

    @Override
    public boolean onTouchEvent(MotionEvent e) {
        return gestureDetector.onTouchEvent(e) || super.onTouchEvent(e);
    }

    // ==================== GestureDetector.OnGestureListener ====================

    @Override
    public boolean onDown(MotionEvent e) {
        return true;
    }

    @Override
    public void onShowPress(MotionEvent e) {
    }

    @Override
    public boolean onSingleTapUp(MotionEvent e) {
        return true;
    }

    @Override
    public boolean onScroll(MotionEvent e1, MotionEvent e2, float distanceX, float distanceY) {
        // Scroll gesture - exit app
        nativeOnGesture(GESTURE_SCROLL);
        return true;
    }

    @Override
    public void onLongPress(MotionEvent e) {
        // Long press - toggle CPU/GPU mode
        nativeOnGesture(GESTURE_LONG_PRESS);
    }

    @Override
    public boolean onFling(MotionEvent e1, MotionEvent e2, float velocityX, float velocityY) {
        return true;
    }

    // ==================== GestureDetector.OnDoubleTapListener ====================

    @Override
    public boolean onSingleTapConfirmed(MotionEvent e) {
        // Single tap - cycle colors
        nativeOnGesture(GESTURE_SINGLE_TAP);
        return true;
    }

    @Override
    public boolean onDoubleTap(MotionEvent e) {
        // Double tap - cycle mesh size
        nativeOnGesture(GESTURE_DOUBLE_TAP);
        return true;
    }

    @Override
    public boolean onDoubleTapEvent(MotionEvent e) {
        return true;
    }
}
