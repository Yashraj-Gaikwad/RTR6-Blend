package com.amc.window;

import android.content.Context;
import android.widget.TextView;
import android.os.Handler;
import android.os.Looper;

// gesture related imports
import android.view.MotionEvent;
import android.view.GestureDetector;
import android.view.GestureDetector.OnGestureListener;
import android.view.GestureDetector.OnDoubleTapListener;

// opengl packages
import android.opengl.GLSurfaceView;
import android.opengl.GLSurfaceView.Renderer;
import javax.microedition.khronos.opengles.GL10;
import javax.microedition.khronos.egl.EGLConfig;
import android.opengl.GLES32;       // it is a class not namespace

// packages for native java io
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.FloatBuffer;

// matrix operations
import android.opengl.Matrix;

public class GLESView extends GLSurfaceView implements GLSurfaceView.Renderer, OnGestureListener, OnDoubleTapListener
{
    private final static int AMC_ATTRIBUTE_POSITION = 0;
    
    private Context context;    // for real world
    private GestureDetector gestureDetector;
    private TextView statsTextView;
    private Handler uiHandler;
    
    // FPS tracking
    private long lastFrameTime = 0;
    private long frameCount = 0;
    private float fps = 0.0f;
    private long lastStatsUpdate = 0;
    
    // shader related variables
    // no enum and GLuint, unsigned int in java
    private int shaderProgramObject = 0;
    private int computeShaderProgram = 0;

    private int[] vao = new int[1];
    private int[] ssbo_position = new int[1]; // Shader Storage Buffer Object
    private int mvpMatrixUniform = 0;
    private int colorUniform = 0;

    private float perspectiveProjectionMatrix[] = new float[16];

    // Sine Wave variables
    private int gMeshWidth = 64;
    private int gMeshHeight = 64;
    private final int MESH_DEPTH = 4; // x, y, z, w
    private float animationTime = 0.0f;
    private boolean bUseComputeShader = true; // true = GPU, false = CPU
    private boolean bNeedsSSBOReallocation = false; // Flag for mesh size changes

    // Wave parameters
    private float waveFrequency = 4.0f;
    private float waveAmplitude = 0.5f;
    private int waveMode = 0; // 0=Sine/Cos, 1=Circular, 2=Radial, 3=Ripple

    // Color variables
    private float[] waveColor = {1.0f, 0.5f, 0.0f}; // Orange
    private int currentColorIndex = 0;
    private final float[][] colors = {
        {1.0f, 0.5f, 0.0f},  // Orange
        {1.0f, 0.0f, 0.0f},  // Red
        {0.0f, 1.0f, 0.0f},  // Green
        {0.0f, 0.0f, 1.0f},  // Blue
        {1.0f, 1.0f, 0.0f},  // Yellow
        {0.0f, 1.0f, 1.0f},  // Cyan
        {1.0f, 0.0f, 1.0f},  // Magenta
        {1.0f, 1.0f, 1.0f}   // White
    };


    // Constructor to initialize the TextView and GestureDetector
    public GLESView(Context _context)
    {
        super(_context);
        
        context = _context; // convention for openCV and OpenGLES

        // Initialization of OpenGL ES
        setEGLContextClientVersion(3);  // bridging api EGL = embedded graphics library 3.2

        // set renderer
        setRenderer(this);  // this class
        setRenderMode(GLSurfaceView.RENDERMODE_WHEN_DIRTY);    // render whenever surface changes, dirty page OS

        // create GestureDetector with this class as listener
        gestureDetector = new GestureDetector(context, this, null, false);

        // register double tap listener
        gestureDetector.setOnDoubleTapListener(this);
        
        // Initialize UI handler for updating TextView from GL thread
        uiHandler = new Handler(Looper.getMainLooper());
        lastFrameTime = System.currentTimeMillis();
        lastStatsUpdate = lastFrameTime;
    }
    
    // Method to set TextView reference from MainActivity
    public void setStatsTextView(TextView textView)
    {
        this.statsTextView = textView;
    }
    
    // 3 implementable methods of GLSurfaceView
    // WinMain
    @Override
    public void onSurfaceCreated(GL10 gl, EGLConfig config) // gl 1.0
    {
        // code
        int iresult = initialize(gl);
        if(iresult != 0)
        {
            System.out.println("AMC: Initialization Failed");
            System.exit(0);
        }

    }

    // WM_SIZE
    @Override
    public void onSurfaceChanged(GL10 gl, int width, int height) // gl 1.0
    {
        // code
        resize(width, height);
    }

    // Game Loop
    @Override
    public void onDrawFrame(GL10 gl) // gl 1.0
    {
        // code
        display();
        update();
    }

    // Override touch event to redirect to GestureDetector
    @Override
    public boolean onTouchEvent(MotionEvent e)
    {
        if(!gestureDetector.onTouchEvent(e))
        {
            // if GestureDetector doesn't handle event, pass to superclass
            return super.onTouchEvent(e);
        }
        return true; // gesture handled
    }

    // Double tap detected
    @Override
    public boolean onDoubleTap(MotionEvent e)
    {
        // Increase mesh size
        if(gMeshWidth < 1024 && gMeshHeight < 1024)
        {
            gMeshWidth += 64;
            gMeshHeight += 64;
            if(gMeshWidth > 1024) gMeshWidth = 1024;
            if(gMeshHeight > 1024) gMeshHeight = 1024;
            bNeedsSSBOReallocation = true; // Set flag for GL thread
            System.out.println("AMC: Mesh size increased to: " + gMeshWidth + " x " + gMeshHeight);
        }
        return true;
    }

    // Additional double tap event (down/move/up)
    @Override
    public boolean onDoubleTapEvent(MotionEvent e)
    {
        return true;
    }

    // Single tap confirmed (no double tap followed)
    @Override
    public boolean onSingleTapConfirmed(MotionEvent e)
    {
        // Cycle colors
        currentColorIndex = (currentColorIndex + 1) % colors.length;
        waveColor[0] = colors[currentColorIndex][0];
        waveColor[1] = colors[currentColorIndex][1];
        waveColor[2] = colors[currentColorIndex][2];
        System.out.println("AMC: Color changed");
        return true;
    }

    // Gesture callbacks

    @Override
    public boolean onDown(MotionEvent e)
    {
        return true; // must return true to detect further gestures
    }

    @Override
    public boolean onFling(MotionEvent e1, MotionEvent e2, float velocityX, float velocityY)
    {
        final int SWIPE_THRESHOLD = 500;
        
        if(Math.abs(velocityX) > Math.abs(velocityY))
        {
            if(velocityX > SWIPE_THRESHOLD)
            {
                // Right swipe - cycle wave patterns
                waveMode = (waveMode + 1) % 4;
                String[] modeNames = {"Sine/Cos", "Circular", "Radial", "Ripple"};
                System.out.println("AMC: Wave mode changed to: " + modeNames[waveMode]);
                return true;
            }
            else if(velocityX < -SWIPE_THRESHOLD)
            {
                // Left swipe - decrease frequency
                waveFrequency -= 0.5f;
                if(waveFrequency < 0.5f) waveFrequency = 0.5f;
                System.out.println("AMC: Frequency decreased to: " + waveFrequency);
                return true;
            }
        }
        else
        {
            if(velocityY > SWIPE_THRESHOLD)
            {
                // Down swipe - decrease amplitude
                waveAmplitude -= 0.1f;
                if(waveAmplitude < 0.1f) waveAmplitude = 0.1f;
                System.out.println("AMC: Amplitude decreased to: " + waveAmplitude);
                return true;
            }
            else if(velocityY < -SWIPE_THRESHOLD)
            {
                // Up swipe - increase amplitude
                waveAmplitude += 0.1f;
                if(waveAmplitude > 1.0f) waveAmplitude = 1.0f;
                System.out.println("AMC: Amplitude increased to: " + waveAmplitude);
                return true;
            }
        }
        return false;
    }

    @Override
    public void onLongPress(MotionEvent e)
    {
        // Toggle GPU/CPU mode
        bUseComputeShader = !bUseComputeShader;
        System.out.println("AMC: Mode switched to: " + (bUseComputeShader ? "GPU (Compute Shader)" : "CPU"));
    }

    @Override
    public boolean onScroll(MotionEvent e1, MotionEvent e2, float distanceX, float distanceY)
    {
        // code
        //uninitialize();
        //System.exit(0);

        return true;
    }

    @Override
    public void onShowPress(MotionEvent e)
    {
        // short touch visual feedback can be handled here
    }

    @Override
    public boolean onSingleTapUp(MotionEvent e)
    {
        return true; // finger lifted after tap
    }

    // Our custom opengl es methods
    private int initialize(GL10 gl)
    {
        printGLESInfo(gl);

        int status[] = new int[1];
        int infoLogLength[] = new int[1];
        String szInfoLog = null;
        
        // Vertex Shader
        final String vertexShaderSourceCode = String.format
        (
        "#version 320 es \n"+
        "in vec4 aPosition; \n"+ 
        "uniform mat4 uMVPMatrix; \n"+ 
        "void main(void) \n"+ 
        "{ \n"+ 
            "gl_Position = uMVPMatrix * aPosition; \n"+ 
        "} \n"
        );
        
        // 2. create shader object
        int vertexShaderObject = GLES32.glCreateShader(GLES32.GL_VERTEX_SHADER);
        
        // 3. give the shader source code to shader object
        GLES32.glShaderSource(vertexShaderObject, vertexShaderSourceCode);
        
        // 4. compile the shader
        GLES32.glCompileShader(vertexShaderObject);
        
        // 5. do shader compilation error checking
        GLES32.glGetShaderiv(vertexShaderObject, GLES32.GL_COMPILE_STATUS, status, 0);  // 0th index
        
        if(status[0] == GLES32.GL_FALSE)
	    {
            
            GLES32.glGetShaderiv(vertexShaderObject, GLES32.GL_INFO_LOG_LENGTH, infoLogLength, 0);

            if(infoLogLength[0] > 0)
            {
                szInfoLog = GLES32.glGetShaderInfoLog(vertexShaderObject);
                
                if(szInfoLog != null)
                {    
                    System.out.println("AMC: Vertex Shader Compilation Log = " + szInfoLog);
                    
                    szInfoLog = null;
                }
            }
            
            uninitialize();
            System.exit(0);
        }
        
        // Fragment Shader
        
        // re initialize
        status[0] = 0;
        infoLogLength[0] = 0;
        szInfoLog = null;
        
        // 1. write shader source code
        // lighting, textures, colors
        // highp = high precision, mediump, lowp, 
        final String fragmentShaderSourceCode = String.format
        (   
        "#version 320 es \n" +
        "precision highp float; \n" +
        "uniform vec3 uColor; \n" +
        "out vec4 Fragcolor; \n" +
        "void main(void) \n" +
        "{ \n" + 
            "Fragcolor = vec4(uColor, 1.0f); \n" +
        "} \n"
        );

        // 2. create shader object
        int fragmentShaderObject = GLES32.glCreateShader(GLES32.GL_FRAGMENT_SHADER);
        
        // 3. give shader source code to shader object
        GLES32.glShaderSource(fragmentShaderObject, fragmentShaderSourceCode);
        
        // 4. compile the shader
        GLES32.glCompileShader(fragmentShaderObject);
        
        // 5. do shader compilation error checking
        GLES32.glGetShaderiv(fragmentShaderObject, GLES32.GL_COMPILE_STATUS, status, 0);  // 0th index
        
        if(status[0] == GLES32.GL_FALSE)
        {
            GLES32.glGetShaderiv(fragmentShaderObject, GLES32.GL_INFO_LOG_LENGTH, infoLogLength, 0);
            
            if(infoLogLength[0] > 0)
            {
                szInfoLog = GLES32.glGetShaderInfoLog(fragmentShaderObject);
                
                if(szInfoLog != null)
                {
                    System.out.println("AMC: Fragment Shader Compilation Log = " + szInfoLog);
                    
                    szInfoLog = null;
                }
            }
            
            uninitialize();
            System.exit(0);
        }
        
        // Link
        
        // 1. create shaderProgramObject
        shaderProgramObject = GLES32.glCreateProgram();
        
        // 2. Attach shader objects to shaderProgramObject
        GLES32.glAttachShader(shaderProgramObject, vertexShaderObject);
        GLES32.glAttachShader(shaderProgramObject, fragmentShaderObject);
        
        // Bind shader attribute at a certain index in shader to same index in host program
        // memory mapped
        // cpu 0 = gpu 0
        GLES32.glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_POSITION, "aPosition");

        // 3. Link shader objects to shaderProgramObject
        GLES32.glLinkProgram(shaderProgramObject);
        
        // 4. check for link error log
        
        // re initialize
        status[0] = 0;
        infoLogLength[0] = 0;
        szInfoLog = null;
        
        GLES32.glGetProgramiv(shaderProgramObject, GLES32.GL_LINK_STATUS, status, 0);
        
        if(status[0] == GLES32.GL_FALSE)
        {
            GLES32.glGetProgramiv(shaderProgramObject, GLES32.GL_INFO_LOG_LENGTH, infoLogLength, 0);
            
            if(infoLogLength[0] > 0)
            {
                szInfoLog = GLES32.glGetProgramInfoLog(shaderProgramObject);
                
                if(szInfoLog != null)
                {   
                    System.out.println("AMC: Shader Program Link Log = " + szInfoLog);

                    szInfoLog = null;
                }
            }
            
            uninitialize();
        }
        
        // Get the required uniformed location from shader
        mvpMatrixUniform = GLES32.glGetUniformLocation(shaderProgramObject, "uMVPMatrix");
        colorUniform = GLES32.glGetUniformLocation(shaderProgramObject, "uColor");
        
        // ==================== COMPUTE SHADER ====================
        final String computeShaderSourceCode = String.format
        (
        "#version 320 es \n" +
        "layout(local_size_x = 8, local_size_y = 8) in; \n" +
        "layout(std430, binding = 0) buffer PositionBuffer { \n" +
        "    vec4 positions[]; \n" +
        "}; \n" +
        "uniform uint uMeshWidth; \n" +
        "uniform uint uMeshHeight; \n" +
        "uniform float uTime; \n" +
        "uniform float uFrequency; \n" +
        "uniform float uAmplitude; \n" +
        "uniform int uWaveMode; \n" +
        "void main(void) \n" +
        "{ \n" +
        "    uint i = gl_GlobalInvocationID.x; \n" +
        "    uint j = gl_GlobalInvocationID.y; \n" +
        "    \n" +
        "    if(i >= uMeshWidth || j >= uMeshHeight) return; \n" +
        "    \n" +
        "    float u = float(i) / float(uMeshWidth); \n" +
        "    float v = float(j) / float(uMeshHeight); \n" +
        "    \n" +
        "    u = u * 2.0 - 1.0; \n" +
        "    v = v * 2.0 - 1.0; \n" +
        "    \n" +
        "    float w = 0.0; \n" +
        "    \n" +
        "    if(uWaveMode == 0) \n" +
        "    { \n" +
        "        // Sine/Cos wave \n" +
        "        w = sin(u * uFrequency + uTime) * cos(v * uFrequency + uTime) * uAmplitude; \n" +
        "    } \n" +
        "    else if(uWaveMode == 1) \n" +
        "    { \n" +
        "        // Circular wave \n" +
        "        float dist = sqrt(u * u + v * v); \n" +
        "        w = sin(dist * uFrequency - uTime) * uAmplitude; \n" +
        "    } \n" +
        "    else if(uWaveMode == 2) \n" +
        "    { \n" +
        "        // Radial wave \n" +
        "        float angle = atan(v, u); \n" +
        "        w = sin(angle * uFrequency + uTime) * uAmplitude; \n" +
        "    } \n" +
        "    else if(uWaveMode == 3) \n" +
        "    { \n" +
        "        // Ripple effect \n" +
        "        float dist = sqrt(u * u + v * v); \n" +
        "        w = sin(dist * uFrequency * 2.0 - uTime * 2.0) * cos(uTime) * uAmplitude; \n" +
        "    } \n" +
        "    \n" +
        "    uint index = i * uMeshHeight + j; \n" +
        "    positions[index] = vec4(u, w, v, 1.0); \n" +
        "} \n"
        );
        
        int computeShaderObject = GLES32.glCreateShader(GLES32.GL_COMPUTE_SHADER);
        GLES32.glShaderSource(computeShaderObject, computeShaderSourceCode);
        GLES32.glCompileShader(computeShaderObject);
        
        status[0] = 0;
        GLES32.glGetShaderiv(computeShaderObject, GLES32.GL_COMPILE_STATUS, status, 0);
        if(status[0] == GLES32.GL_FALSE)
        {
            GLES32.glGetShaderiv(computeShaderObject, GLES32.GL_INFO_LOG_LENGTH, infoLogLength, 0);
            if(infoLogLength[0] > 0)
            {
                szInfoLog = GLES32.glGetShaderInfoLog(computeShaderObject);
                System.out.println("AMC: Compute Shader Compilation Log = " + szInfoLog);
            }
            uninitialize();
            System.exit(0);
        }
        
        computeShaderProgram = GLES32.glCreateProgram();
        GLES32.glAttachShader(computeShaderProgram, computeShaderObject);
        GLES32.glLinkProgram(computeShaderProgram);
        
        status[0] = 0;
        GLES32.glGetProgramiv(computeShaderProgram, GLES32.GL_LINK_STATUS, status, 0);
        if(status[0] == GLES32.GL_FALSE)
        {
            GLES32.glGetProgramiv(computeShaderProgram, GLES32.GL_INFO_LOG_LENGTH, infoLogLength, 0);
            if(infoLogLength[0] > 0)
            {
                szInfoLog = GLES32.glGetProgramInfoLog(computeShaderProgram);
                System.out.println("AMC: Compute Shader Program Link Log = " + szInfoLog);
            }
            uninitialize();
        }
        
        GLES32.glDeleteShader(computeShaderObject);
        
        // Create SSBO for mesh positions
        int meshArraySize = gMeshWidth * gMeshHeight * MESH_DEPTH;
        GLES32.glGenBuffers(1, ssbo_position, 0);
        GLES32.glBindBuffer(GLES32.GL_SHADER_STORAGE_BUFFER, ssbo_position[0]);
        GLES32.glBufferData(GLES32.GL_SHADER_STORAGE_BUFFER, meshArraySize * 4, null, GLES32.GL_DYNAMIC_COPY);
        GLES32.glBindBuffer(GLES32.GL_SHADER_STORAGE_BUFFER, 0);
        
        // Create VAO
        GLES32.glGenVertexArrays(1, vao, 0);
        
        // Bind VAO
        GLES32.glBindVertexArray(vao[0]);
        GLES32.glBindVertexArray(0);
        
        // Depth Initialization
        GLES32.glClearDepthf(1.0f);
        GLES32.glEnable(GLES32.GL_DEPTH_TEST);
        GLES32.glDepthFunc(GLES32.GL_LEQUAL);

        // Clear Color (black background for better visibility)
        GLES32.glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

        Matrix.setIdentityM(perspectiveProjectionMatrix, 0);

        // warmup resize
	    //resize(WIN_WIDTH, WIN_HEIGHT);
	    
        return 0;
    }

    private void printGLESInfo(GL10 gl)
    {
        // code
        String gles_vendor = gl.glGetString(GL10.GL_VENDOR);
        String gles_renderer = gl.glGetString(GL10.GL_RENDERER);
        String gles_version = gl.glGetString(GL10.GL_VERSION);
        String gles_extensions = gl.glGetString(GL10.GL_EXTENSIONS);

        System.out.println("AMC GLES Vendor: " + gles_vendor);
        System.out.println("AMC GLES Renderer: " + gles_renderer);
        System.out.println("AMC GLES Version: " + gles_version);
        System.out.println("AMC GLES Extensions: " + gles_extensions);

    }

    private void resize(int width, int height)
    {
        // code
        if(height <= 0)
        {
            height = 1;
        }

        Matrix.perspectiveM(perspectiveProjectionMatrix, 0,  45.0f, (float)width / (float)height, 0.1f, 100.0f);

        GLES32.glViewport(0, 0, width, height);
    }

    private void display()
    {
        // Check if SSBO needs reallocation (from gesture handler)
        if(bNeedsSSBOReallocation)
        {
            reallocateSSBO();
            bNeedsSSBOReallocation = false;
        }
        
        // Compute shader dispatch or CPU wave generation
        if(bUseComputeShader)
        {
            // GPU Mode: Dispatch compute shader
            GLES32.glUseProgram(computeShaderProgram);
            
            int meshWidthLoc = GLES32.glGetUniformLocation(computeShaderProgram, "uMeshWidth");
            int meshHeightLoc = GLES32.glGetUniformLocation(computeShaderProgram, "uMeshHeight");
            int timeLoc = GLES32.glGetUniformLocation(computeShaderProgram, "uTime");
            int frequencyLoc = GLES32.glGetUniformLocation(computeShaderProgram, "uFrequency");
            int amplitudeLoc = GLES32.glGetUniformLocation(computeShaderProgram, "uAmplitude");
            int waveModeLoc = GLES32.glGetUniformLocation(computeShaderProgram, "uWaveMode");
            
            GLES32.glUniform1ui(meshWidthLoc, gMeshWidth);
            GLES32.glUniform1ui(meshHeightLoc, gMeshHeight);
            GLES32.glUniform1f(timeLoc, animationTime);
            GLES32.glUniform1f(frequencyLoc, waveFrequency);
            GLES32.glUniform1f(amplitudeLoc, waveAmplitude);
            GLES32.glUniform1i(waveModeLoc, waveMode);
            
            GLES32.glBindBufferBase(GLES32.GL_SHADER_STORAGE_BUFFER, 0, ssbo_position[0]);
            
            int groupsX = (gMeshWidth + 7) / 8;
            int groupsY = (gMeshHeight + 7) / 8;
            GLES32.glDispatchCompute(groupsX, groupsY, 1);
            
            GLES32.glMemoryBarrier(GLES32.GL_SHADER_STORAGE_BARRIER_BIT | GLES32.GL_VERTEX_ATTRIB_ARRAY_BARRIER_BIT);
        }
        else
        {
            // CPU Mode: Generate wave on CPU
            generateWaveCPU();
        }
        
        // Rendering
        GLES32.glClear(GLES32.GL_COLOR_BUFFER_BIT | GLES32.GL_DEPTH_BUFFER_BIT);
        GLES32.glUseProgram(shaderProgramObject);
        
        float modelViewMatrix[] = new float[16];
        Matrix.setIdentityM(modelViewMatrix, 0);
        Matrix.translateM(modelViewMatrix, 0, 0.0f, 0.0f, -1.0f);
        
        float modelViewProjectionMatrix[] = new float[16];
        Matrix.multiplyMM(modelViewProjectionMatrix, 0, perspectiveProjectionMatrix, 0, modelViewMatrix, 0);
        
        GLES32.glUniformMatrix4fv(mvpMatrixUniform, 1, false, modelViewProjectionMatrix, 0);
        GLES32.glUniform3f(colorUniform, waveColor[0], waveColor[1], waveColor[2]);
        
        GLES32.glBindVertexArray(vao[0]);
        GLES32.glBindBuffer(GLES32.GL_ARRAY_BUFFER, ssbo_position[0]);
        GLES32.glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 4, GLES32.GL_FLOAT, false, 0, 0);
        GLES32.glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
        
        GLES32.glDrawArrays(GLES32.GL_POINTS, 0, gMeshWidth * gMeshHeight);
        
        GLES32.glBindBuffer(GLES32.GL_ARRAY_BUFFER, 0);
        GLES32.glBindVertexArray(0);
        GLES32.glUseProgram(0);
        
        // Update FPS
        updateFPS();
        
        requestRender();
    }

    private void update()
    {
        animationTime += 0.016f; // ~60 FPS
    }
    
    private void updateFPS()
    {
        long currentTime = System.currentTimeMillis();
        frameCount++;
        
        // Calculate FPS every second
        long elapsed = currentTime - lastFrameTime;
        if(elapsed >= 1000)
        {
            fps = (frameCount * 1000.0f) / elapsed;
            frameCount = 0;
            lastFrameTime = currentTime;
        }
        
        // Update stats UI every 100ms
        if(currentTime - lastStatsUpdate >= 100)
        {
            lastStatsUpdate = currentTime;
            updateStatsUI();
        }
    }
    
    private void updateStatsUI()
    {
        if(statsTextView != null)
        {
            String[] modeNames = {"Sine/Cos", "Circular", "Radial", "Ripple"};
            final String stats = String.format(
                "Mode: %s | Mesh: %dx%d | FPS: %.1f\n" +
                "Pattern: %s | Freq: %.1f | Amp: %.2f\n" +
                "Color: RGB(%.1f, %.1f, %.1f)",
                bUseComputeShader ? "GPU (Compute)" : "CPU",
                gMeshWidth, gMeshHeight,
                fps,
                modeNames[waveMode],
                waveFrequency, waveAmplitude,
                waveColor[0], waveColor[1], waveColor[2]
            );
            
            uiHandler.post(new Runnable() {
                @Override
                public void run() {
                    statsTextView.setText(stats);
                }
            });
        }
    }
    
    private void generateWaveCPU()
    {
        int meshArraySize = gMeshWidth * gMeshHeight * MESH_DEPTH;
        float[] position = new float[meshArraySize];
        
        for(int i = 0; i < gMeshWidth; i++)
        {
            for(int j = 0; j < gMeshHeight; j++)
            {
                float u = (float)i / (float)gMeshWidth;
                float v = (float)j / (float)gMeshHeight;
                
                u = u * 2.0f - 1.0f;
                v = v * 2.0f - 1.0f;
                
                float w = 0.0f;
                
                // Calculate wave based on mode
                if(waveMode == 0)
                {
                    // Sine/Cos wave
                    w = (float)(Math.sin(u * waveFrequency + animationTime) * 
                                Math.cos(v * waveFrequency + animationTime) * waveAmplitude);
                }
                else if(waveMode == 1)
                {
                    // Circular wave
                    float dist = (float)Math.sqrt(u * u + v * v);
                    w = (float)(Math.sin(dist * waveFrequency - animationTime) * waveAmplitude);
                }
                else if(waveMode == 2)
                {
                    // Radial wave
                    float angle = (float)Math.atan2(v, u);
                    w = (float)(Math.sin(angle * waveFrequency + animationTime) * waveAmplitude);
                }
                else if(waveMode == 3)
                {
                    // Ripple effect
                    float dist = (float)Math.sqrt(u * u + v * v);
                    w = (float)(Math.sin(dist * waveFrequency * 2.0 - animationTime * 2.0) * 
                                Math.cos(animationTime) * waveAmplitude);
                }
                
                int index = (i * gMeshHeight + j) * MESH_DEPTH;
                position[index + 0] = u;
                position[index + 1] = w;
                position[index + 2] = v;
                position[index + 3] = 1.0f;
            }
        }
        
        // Upload to SSBO
        ByteBuffer byteBuffer = ByteBuffer.allocateDirect(position.length * 4);
        byteBuffer.order(ByteOrder.nativeOrder());
        FloatBuffer floatBuffer = byteBuffer.asFloatBuffer();
        floatBuffer.put(position);
        floatBuffer.position(0);
        
        GLES32.glBindBuffer(GLES32.GL_SHADER_STORAGE_BUFFER, ssbo_position[0]);
        GLES32.glBufferSubData(GLES32.GL_SHADER_STORAGE_BUFFER, 0, position.length * 4, floatBuffer);
        GLES32.glBindBuffer(GLES32.GL_SHADER_STORAGE_BUFFER, 0);
    }

    private void reallocateSSBO()
    {
        if(ssbo_position[0] > 0)
        {
            GLES32.glDeleteBuffers(1, ssbo_position, 0);
            ssbo_position[0] = 0;
        }
        
        int meshArraySize = gMeshWidth * gMeshHeight * MESH_DEPTH;
        GLES32.glGenBuffers(1, ssbo_position, 0);
        GLES32.glBindBuffer(GLES32.GL_SHADER_STORAGE_BUFFER, ssbo_position[0]);
        GLES32.glBufferData(GLES32.GL_SHADER_STORAGE_BUFFER, meshArraySize * 4, null, GLES32.GL_DYNAMIC_COPY);
        GLES32.glBindBuffer(GLES32.GL_SHADER_STORAGE_BUFFER, 0);
        
        System.out.println("AMC: SSBO reallocated for mesh size: " + gMeshWidth + " x " + gMeshHeight);
    }

    private void uninitialize()
    {
        // Free SSBO
        if(ssbo_position[0] > 0)
        {
            GLES32.glDeleteBuffers(1, ssbo_position, 0);
            ssbo_position[0] = 0;
        }
        
        // code
        
        // free vao
        if(vao[0] > 0)
        {
            GLES32.glDeleteVertexArrays(1, vao, 0);
            vao[0] = 0;
        }
        
        // Detach and Delete shaderProgramObject and shaderobjects
        // Generic for all shaders any no. and type
        if(shaderProgramObject > 0)
        {
            GLES32.glUseProgram(shaderProgramObject);
            
            int numShaders[] = new int[1];
            
            // Get number of shaders
            GLES32.glGetProgramiv(shaderProgramObject, GLES32.GL_ATTACHED_SHADERS, numShaders, 0);
            
            if(numShaders[0] > 0)
            {
                // create an array to hold shader objects
                int[] pShaders = new int[numShaders[0]];
                
                if(pShaders != null)
                {
                    // get shader objects
                    int[] count = new int[1];
                    GLES32.glGetAttachedShaders(shaderProgramObject, numShaders[0], count, 0, pShaders, 0);
                    
                    // loop for shaders, detach, delete
                    for(int i = 0; i < numShaders[0]; i++)
                    {
                        GLES32.glDetachShader(shaderProgramObject, pShaders[i]);
                        GLES32.glDeleteShader(pShaders[i]);
                        pShaders[i] = 0;
                    }
                }
            }
            
            // delete
            GLES32.glUseProgram(0);
            GLES32.glDeleteProgram(shaderProgramObject);
            shaderProgramObject = 0;
        }
        
        // Delete compute shader program
        if(computeShaderProgram > 0)
        {
            GLES32.glUseProgram(computeShaderProgram);
            
            int numShaders[] = new int[1];
            GLES32.glGetProgramiv(computeShaderProgram, GLES32.GL_ATTACHED_SHADERS, numShaders, 0);
            
            if(numShaders[0] > 0)
            {
                int[] pShaders = new int[numShaders[0]];
                if(pShaders != null)
                {
                    int[] count = new int[1];
                    GLES32.glGetAttachedShaders(computeShaderProgram, numShaders[0], count, 0, pShaders, 0);
                    
                    for(int i = 0; i < numShaders[0]; i++)
                    {
                        GLES32.glDetachShader(computeShaderProgram, pShaders[i]);
                        GLES32.glDeleteShader(pShaders[i]);
                        pShaders[i] = 0;
                    }
                }
            }
            
            GLES32.glUseProgram(0);
            GLES32.glDeleteProgram(computeShaderProgram);
            computeShaderProgram = 0;
        }

    }

}
