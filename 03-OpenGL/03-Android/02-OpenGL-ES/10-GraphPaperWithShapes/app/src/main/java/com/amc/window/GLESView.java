package com.amc.window;

import android.content.Context;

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
    
    // shader related variables
    private int shaderProgramObject = 0;
    
    // VAOs and VBOs for different shapes
    private int vao_graph[] = new int[1];
    private int vbo_graph[] = new int[1];
    private int vao_axes[] = new int[1];
    private int vbo_axes[] = new int[1];
    private int vao_circle[] = new int[1];
    private int vbo_circle[] = new int[1];
    private int vao_square[] = new int[1];
    private int vbo_square[] = new int[1];
    private int vao_triangle[] = new int[1];
    private int vbo_triangle[] = new int[1];
    
    private int mvpMatrixUniform = 0;	// mvp = model view position
    private int colorUniform = 0;
    
    // Vertex counts
    private int graphVertexCount = 0;
    private int circleVertexCount = 0;
    
    // Toggle flags for shapes
    private boolean gbCircleKeyPressed = false;
    private boolean gbSquareKeyPressed = false;
    private boolean gbTriangleKeyPressed = false;
    private boolean gbGraphKeyPressed = false;
    private boolean gbZeroKeyPressed = false;
    private boolean gbAllShapesKeyPressed = false;

    private float perspectiveProjectionMatrix[] = new float[16];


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
        // Cycle: Zero -> Graph -> Circle -> Square -> Triangle -> All Shapes -> Zero
        if(gbZeroKeyPressed)
        {
            gbZeroKeyPressed = false;
            gbGraphKeyPressed = true;
            System.out.println("AMC: Tap 2 - Switched to Graph Paper");
        }
        else if(gbGraphKeyPressed)
        {
            gbGraphKeyPressed = false;
            gbCircleKeyPressed = true;
            System.out.println("AMC: Tap 3 - Switched to Circle");
        }
        else if(gbCircleKeyPressed)
        {
            gbCircleKeyPressed = false;
            gbSquareKeyPressed = true;
            System.out.println("AMC: Tap 4 - Switched to Square");
        }
        else if(gbSquareKeyPressed)
        {
            gbSquareKeyPressed = false;
            gbTriangleKeyPressed = true;
            System.out.println("AMC: Tap 5 - Switched to Triangle");
        }
        else if(gbTriangleKeyPressed)
        {
            gbTriangleKeyPressed = false;
            gbAllShapesKeyPressed = true;
            System.out.println("AMC: Tap 6 - Switched to All Shapes (Circle + Square + Triangle)");
        }
        else if(gbAllShapesKeyPressed)
        {
            gbAllShapesKeyPressed = false;
            gbZeroKeyPressed = true;
            System.out.println("AMC: Tap 7 - Switched to Zero (Black Screen)");
        }
        else
        {
            // Initial state - show black screen (zero)
            gbZeroKeyPressed = true;
            System.out.println("AMC: Tap 1 - Initial state - showing Black Screen");
        }
        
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
        return true; // fling (fast swipe) detected
    }

    @Override
    public void onLongPress(MotionEvent e)
    {

    }

    @Override
    public boolean onScroll(MotionEvent e1, MotionEvent e2, float distanceX, float distanceY)
    {
        // code
        uninitialize();
        System.exit(0);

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
        // code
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
            "Fragcolor = vec4(uColor, 1.0); \n" +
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
        
        // ========== SETUP GRAPH PAPER GRID ==========
        float[] graphVertices = new float[320 * 3]; // 40 lines * 2 vertices * 2 (h+v) * 3 coords = 480 floats
        int idx = 0;
        int totalLines = 20;
        float spacing = 0.05f;
        
        // Horizontal lines (above and below X-axis)
        for (int i = 1; i <= totalLines; i++)
        {
            float yPosUp = i * spacing;
            float yPosDown = -i * spacing;
            
            // Line above X-axis
            graphVertices[idx++] = -1.0f; graphVertices[idx++] = yPosUp; graphVertices[idx++] = 0.0f;
            graphVertices[idx++] = 1.0f;  graphVertices[idx++] = yPosUp; graphVertices[idx++] = 0.0f;
            
            // Line below X-axis
            graphVertices[idx++] = -1.0f; graphVertices[idx++] = yPosDown; graphVertices[idx++] = 0.0f;
            graphVertices[idx++] = 1.0f;  graphVertices[idx++] = yPosDown; graphVertices[idx++] = 0.0f;
        }
        
        // Vertical lines (left and right of Y-axis)
        for (int i = 1; i <= totalLines; i++)
        {
            float xPosRight = i * spacing;
            float xPosLeft = -i * spacing;
            
            // Line right of Y-axis
            graphVertices[idx++] = xPosRight; graphVertices[idx++] = -1.0f; graphVertices[idx++] = 0.0f;
            graphVertices[idx++] = xPosRight; graphVertices[idx++] = 1.0f;  graphVertices[idx++] = 0.0f;
            
            // Line left of Y-axis
            graphVertices[idx++] = xPosLeft; graphVertices[idx++] = -1.0f; graphVertices[idx++] = 0.0f;
            graphVertices[idx++] = xPosLeft; graphVertices[idx++] = 1.0f;  graphVertices[idx++] = 0.0f;
        }
        
        graphVertexCount = idx / 3;
        
        GLES32.glGenVertexArrays(1, vao_graph, 0);
        GLES32.glBindVertexArray(vao_graph[0]);
        GLES32.glGenBuffers(1, vbo_graph, 0);
        GLES32.glBindBuffer(GLES32.GL_ARRAY_BUFFER, vbo_graph[0]);
        
        ByteBuffer byteBuffer = ByteBuffer.allocateDirect(graphVertices.length * 4);
        byteBuffer.order(ByteOrder.nativeOrder());
        FloatBuffer graphBuffer = byteBuffer.asFloatBuffer();
        graphBuffer.put(graphVertices);
        graphBuffer.position(0);
        
        GLES32.glBufferData(GLES32.GL_ARRAY_BUFFER, graphVertices.length * 4, graphBuffer, GLES32.GL_STATIC_DRAW);
        GLES32.glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GLES32.GL_FLOAT, false, 0, 0);
        GLES32.glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
        GLES32.glBindBuffer(GLES32.GL_ARRAY_BUFFER, 0);
        GLES32.glBindVertexArray(0);
        
        // ========== SETUP AXES (X and Y) ==========
        float[] axesVertices = {
            -1.0f, 0.0f, 0.0f,  1.0f, 0.0f, 0.0f,  // X-axis (red)
             0.0f, -1.0f, 0.0f,  0.0f, 1.0f, 0.0f   // Y-axis (green)
        };
        
        GLES32.glGenVertexArrays(1, vao_axes, 0);
        GLES32.glBindVertexArray(vao_axes[0]);
        GLES32.glGenBuffers(1, vbo_axes, 0);
        GLES32.glBindBuffer(GLES32.GL_ARRAY_BUFFER, vbo_axes[0]);
        
        byteBuffer = ByteBuffer.allocateDirect(axesVertices.length * 4);
        byteBuffer.order(ByteOrder.nativeOrder());
        FloatBuffer axesBuffer = byteBuffer.asFloatBuffer();
        axesBuffer.put(axesVertices);
        axesBuffer.position(0);
        
        GLES32.glBufferData(GLES32.GL_ARRAY_BUFFER, axesVertices.length * 4, axesBuffer, GLES32.GL_STATIC_DRAW);
        GLES32.glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GLES32.GL_FLOAT, false, 0, 0);
        GLES32.glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
        GLES32.glBindBuffer(GLES32.GL_ARRAY_BUFFER, 0);
        GLES32.glBindVertexArray(0);
        
        // ========== SETUP CIRCLE ==========
        int numSegments = 100;
        float[] circleVertices = new float[numSegments * 3];
        float radius = 0.2f;
        for(int i = 0; i < numSegments; i++)
        {
            float theta = 2.0f * (float)Math.PI * ((float)i / (float)numSegments);
            circleVertices[i * 3 + 0] = radius * (float)Math.cos(theta);
            circleVertices[i * 3 + 1] = radius * (float)Math.sin(theta);
            circleVertices[i * 3 + 2] = 0.0f;
        }
        circleVertexCount = numSegments;
        
        GLES32.glGenVertexArrays(1, vao_circle, 0);
        GLES32.glBindVertexArray(vao_circle[0]);
        GLES32.glGenBuffers(1, vbo_circle, 0);
        GLES32.glBindBuffer(GLES32.GL_ARRAY_BUFFER, vbo_circle[0]);
        
        byteBuffer = ByteBuffer.allocateDirect(circleVertices.length * 4);
        byteBuffer.order(ByteOrder.nativeOrder());
        FloatBuffer circleBuffer = byteBuffer.asFloatBuffer();
        circleBuffer.put(circleVertices);
        circleBuffer.position(0);
        
        GLES32.glBufferData(GLES32.GL_ARRAY_BUFFER, circleVertices.length * 4, circleBuffer, GLES32.GL_STATIC_DRAW);
        GLES32.glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GLES32.GL_FLOAT, false, 0, 0);
        GLES32.glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
        GLES32.glBindBuffer(GLES32.GL_ARRAY_BUFFER, 0);
        GLES32.glBindVertexArray(0);
        
        // ========== SETUP SQUARE ==========
        float[] squareVertices = {
            -0.2f,  0.2f, 0.0f,  -0.2f, -0.2f, 0.0f,  // Left edge
            -0.2f, -0.2f, 0.0f,   0.2f, -0.2f, 0.0f,  // Bottom edge
             0.2f, -0.2f, 0.0f,   0.2f,  0.2f, 0.0f,  // Right edge
            -0.2f,  0.2f, 0.0f,   0.2f,  0.2f, 0.0f   // Top edge
        };
        
        GLES32.glGenVertexArrays(1, vao_square, 0);
        GLES32.glBindVertexArray(vao_square[0]);
        GLES32.glGenBuffers(1, vbo_square, 0);
        GLES32.glBindBuffer(GLES32.GL_ARRAY_BUFFER, vbo_square[0]);
        
        byteBuffer = ByteBuffer.allocateDirect(squareVertices.length * 4);
        byteBuffer.order(ByteOrder.nativeOrder());
        FloatBuffer squareBuffer = byteBuffer.asFloatBuffer();
        squareBuffer.put(squareVertices);
        squareBuffer.position(0);
        
        GLES32.glBufferData(GLES32.GL_ARRAY_BUFFER, squareVertices.length * 4, squareBuffer, GLES32.GL_STATIC_DRAW);
        GLES32.glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GLES32.GL_FLOAT, false, 0, 0);
        GLES32.glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
        GLES32.glBindBuffer(GLES32.GL_ARRAY_BUFFER, 0);
        GLES32.glBindVertexArray(0);
        
        // ========== SETUP TRIANGLE ==========
        float[] triangleVertices = {
             0.0f,  0.2f, 0.0f,  -0.2f, -0.2f, 0.0f,  // Left edge
             0.0f,  0.2f, 0.0f,   0.2f, -0.2f, 0.0f,  // Right edge
            -0.2f, -0.2f, 0.0f,   0.2f, -0.2f, 0.0f   // Bottom edge
        };
        
        GLES32.glGenVertexArrays(1, vao_triangle, 0);
        GLES32.glBindVertexArray(vao_triangle[0]);
        GLES32.glGenBuffers(1, vbo_triangle, 0);
        GLES32.glBindBuffer(GLES32.GL_ARRAY_BUFFER, vbo_triangle[0]);
        
        byteBuffer = ByteBuffer.allocateDirect(triangleVertices.length * 4);
        byteBuffer.order(ByteOrder.nativeOrder());
        FloatBuffer triangleBuffer = byteBuffer.asFloatBuffer();
        triangleBuffer.put(triangleVertices);
        triangleBuffer.position(0);
        
        GLES32.glBufferData(GLES32.GL_ARRAY_BUFFER, triangleVertices.length * 4, triangleBuffer, GLES32.GL_STATIC_DRAW);
        GLES32.glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GLES32.GL_FLOAT, false, 0, 0);
        GLES32.glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
        GLES32.glBindBuffer(GLES32.GL_ARRAY_BUFFER, 0);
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
        // Clear opengl buffers
        GLES32.glClear(GLES32.GL_COLOR_BUFFER_BIT | GLES32.GL_DEPTH_BUFFER_BIT);
        
        // Use shaderProgramObject
        GLES32.glUseProgram(shaderProgramObject);
        
        // Setup matrices
        float modelMatrix[] = new float[16];
        float viewMatrix[] = new float[16];
        
        Matrix.setIdentityM(modelMatrix, 0);
        Matrix.setIdentityM(viewMatrix, 0);
        Matrix.translateM(viewMatrix, 0, 0.0f, 0.0f, -2.5f);
        
        float mvpMatrix[] = new float[16];
        float tempMatrix[] = new float[16];
        Matrix.multiplyMM(tempMatrix, 0, perspectiveProjectionMatrix, 0, viewMatrix, 0);
        Matrix.multiplyMM(mvpMatrix, 0, tempMatrix, 0, modelMatrix, 0);
        
        // Send MVP matrix to shader
        GLES32.glUniformMatrix4fv(mvpMatrixUniform, 1, false, mvpMatrix, 0);
        
        // ========== ALWAYS DRAW GRAPH PAPER BACKGROUND ==========
        System.out.println("AMC: Drawing Graph Paper - vertexCount=" + graphVertexCount);
        // Draw blue grid lines
        GLES32.glUniform3f(colorUniform, 0.0f, 0.0f, 1.0f); // Blue
        GLES32.glLineWidth(2.0f);
        GLES32.glBindVertexArray(vao_graph[0]);
        GLES32.glDrawArrays(GLES32.GL_LINES, 0, graphVertexCount);
        
        // Draw red X-axis
        GLES32.glUniform3f(colorUniform, 1.0f, 0.0f, 0.0f); // Red
        GLES32.glLineWidth(8.0f);
        GLES32.glBindVertexArray(vao_axes[0]);
        GLES32.glDrawArrays(GLES32.GL_LINES, 0, 2);
        
        // Draw green Y-axis
        GLES32.glUniform3f(colorUniform, 0.0f, 1.0f, 0.0f); // Green
        GLES32.glDrawArrays(GLES32.GL_LINES, 2, 2);
        
        // ========== DRAW CIRCLE ON TOP ==========
        if(gbCircleKeyPressed || gbAllShapesKeyPressed)
        {
            System.out.println("AMC: Drawing Circle - vertexCount=" + circleVertexCount);
            GLES32.glUniform3f(colorUniform, 1.0f, 1.0f, 0.0f); // Yellow
            GLES32.glLineWidth(4.0f);
            GLES32.glBindVertexArray(vao_circle[0]);
            GLES32.glDrawArrays(GLES32.GL_LINE_LOOP, 0, circleVertexCount);
        }
        
        // ========== DRAW SQUARE ON TOP ==========
        if(gbSquareKeyPressed || gbAllShapesKeyPressed)
        {
            System.out.println("AMC: Drawing Square");
            GLES32.glUniform3f(colorUniform, 1.0f, 1.0f, 0.0f); // Yellow
            GLES32.glLineWidth(4.0f);
            GLES32.glBindVertexArray(vao_square[0]);
            GLES32.glDrawArrays(GLES32.GL_LINES, 0, 8);
        }
        
        // ========== DRAW TRIANGLE ON TOP ==========
        if(gbTriangleKeyPressed || gbAllShapesKeyPressed)
        {
            System.out.println("AMC: Drawing Triangle");
            GLES32.glUniform3f(colorUniform, 1.0f, 1.0f, 0.0f); // Yellow
            GLES32.glLineWidth(4.0f);
            GLES32.glBindVertexArray(vao_triangle[0]);
            GLES32.glDrawArrays(GLES32.GL_LINES, 0, 6);
        }
        
        // ========== CLEAR SCREEN ==========
        if(gbZeroKeyPressed)
        {
            System.out.println("AMC: Clearing Screen");
            GLES32.glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
            GLES32.glClear(GLES32.GL_COLOR_BUFFER_BIT | GLES32.GL_DEPTH_BUFFER_BIT);
        }
        
        // Unbind and cleanup
        GLES32.glBindVertexArray(0);
        GLES32.glUseProgram(0);

        requestRender();  // Force redraw
    }

    private void update()
    {
        // code
        
    }

    private void uninitialize()
    {
        // Free all VBOs
        if(vbo_graph[0] > 0)
        {
            GLES32.glDeleteBuffers(1, vbo_graph, 0);
            vbo_graph[0] = 0;
        }
        if(vbo_axes[0] > 0)
        {
            GLES32.glDeleteBuffers(1, vbo_axes, 0);
            vbo_axes[0] = 0;
        }
        if(vbo_circle[0] > 0)
        {
            GLES32.glDeleteBuffers(1, vbo_circle, 0);
            vbo_circle[0] = 0;
        }
        if(vbo_square[0] > 0)
        {
            GLES32.glDeleteBuffers(1, vbo_square, 0);
            vbo_square[0] = 0;
        }
        if(vbo_triangle[0] > 0)
        {
            GLES32.glDeleteBuffers(1, vbo_triangle, 0);
            vbo_triangle[0] = 0;
        }
        
        // Free all VAOs
        if(vao_graph[0] > 0)
        {
            GLES32.glDeleteVertexArrays(1, vao_graph, 0);
            vao_graph[0] = 0;
        }
        if(vao_axes[0] > 0)
        {
            GLES32.glDeleteVertexArrays(1, vao_axes, 0);
            vao_axes[0] = 0;
        }
        if(vao_circle[0] > 0)
        {
            GLES32.glDeleteVertexArrays(1, vao_circle, 0);
            vao_circle[0] = 0;
        }
        if(vao_square[0] > 0)
        {
            GLES32.glDeleteVertexArrays(1, vao_square, 0);
            vao_square[0] = 0;
        }
        if(vao_triangle[0] > 0)
        {
            GLES32.glDeleteVertexArrays(1, vao_triangle, 0);
            vao_triangle[0] = 0;
        }
        
        // Detach and Delete shaderProgramObject and shaderobjects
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
    }

}
