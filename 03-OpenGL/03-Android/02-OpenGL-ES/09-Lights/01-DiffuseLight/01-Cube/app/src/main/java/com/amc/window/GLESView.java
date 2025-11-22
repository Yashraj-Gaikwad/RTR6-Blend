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
    public static final int AMC_ATTRIBUTE_NORMAL = 1; 

    private Context context;    // for real world
    private GestureDetector gestureDetector;
    
    // shader related variables
    // no enum and GLuint, unsigned int in java
    private int shaderProgramObject = 0;
    
    // in java as there are no pointers, no addreses, pass array name as base address called reference
    private int vao[] = new int[1];
    
    private int vbo_position[] = new int[1];
    private int vbo_normal[] = new int[1];
    
    private int modelViewMatrixUniform = 0;
    private int projectionMatrixUniform = 0;

    private float perspectiveProjectionMatrix[] = new float[16];

    private float angleCube = 0.0f;
    private boolean isAnimating = false;

    private int ldUniform = 0;
    private int kdUniform = 0;
    private int lightPositionUniform = 0;
    private int lightKeyPressedUniform = 0;

    private float lightDiffused[] = {1.0f, 1.0f, 1.0f, 1.0f}; // white light
    private float lightPosition[] = {0.0f, 0.0f, 2.0f, 1.0f};	// x, y, z, w
    private float materialDiffused[] = {1.0f, 1.0f, 1.0f, 1.0f};  // white material

    private boolean bLight = false;
    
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
        isAnimating = !isAnimating;  // Toggle animation on single tap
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
        bLight = !bLight;  // Toggle Light on long press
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
        "in vec3 aNormal; \n"+
        
        "uniform mat4 uMVMatrix; \n"+
        "uniform mat4 uPMatrix; \n"+
        
        "uniform vec3 uLD; \n"+
        "uniform vec3 uKD; \n"+
        "uniform vec4 uLightPosition; \n"+
        "uniform int uLightKeyPressed; \n"+
        
        "out vec3 out_diffusedLight; \n"+
        
        "void main(void)\n"+
        
        "{\n"+
        
            "gl_Position = uPMatrix * uMVMatrix * aPosition; \n"+
            
            "if (uLightKeyPressed == 1)\n"+
            "{"+
                "vec4 eyeCoordinates = uMVMatrix * aPosition; \n"+
                "mat3 normalMatrix = mat3(transpose(inverse(uMVMatrix))); \n"+
                "vec3 transformedNormal = normalize(normalMatrix * aNormal); \n"+
                "vec3 lightSource = normalize(vec3(uLightPosition - eyeCoordinates)); \n"+
                "out_diffusedLight = uLD * uKD * max(dot(lightSource, transformedNormal), 0.0); \n"+
            "}"+
            
            "else\n"+
            "{"+
                "out_diffusedLight = vec3(1.0, 1.0, 1.0); \n"+
            "}"+
            
        "}\n"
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
        "out vec4 Fragcolor; \n" +
        
        "in vec3 out_diffusedLight; \n" +
        "void main(void) \n" +
        "{ \n" + 
            "Fragcolor = vec4(out_diffusedLight, 1.0f); \n" +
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
        GLES32.glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_NORMAL, "aNormal");
        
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
        // 0th index of uniform position in gpu
        // attributes = data does not change on runtime
        modelViewMatrixUniform = GLES32.glGetUniformLocation(shaderProgramObject, "uMVMatrix");
        projectionMatrixUniform = GLES32.glGetUniformLocation(shaderProgramObject, "uPMatrix");
        lightPositionUniform = GLES32.glGetUniformLocation(shaderProgramObject, "uLightPosition");
        lightKeyPressedUniform = GLES32.glGetUniformLocation(shaderProgramObject, "uLightKeyPressed");
        ldUniform = GLES32.glGetUniformLocation(shaderProgramObject, "uLD");
        kdUniform = GLES32.glGetUniformLocation(shaderProgramObject, "uKD");
        
        
        // provide vertex position, color, normal, texcoord, ...etc
        // no glbegin, glend, glvertex3f, 
        final float cube_position[] = new float [] {
										
										// Front Face										
										1.0f, 1.0f, 1.0f,
										-1.0f, 1.0f, 1.0f,
										-1.0f, -1.0f, 1.0f,
										1.0f, -1.0f, 1.0f,
										
										// Right Face										
										1.0f, 1.0f, -1.0f,
										1.0f, 1.0f, 1.0f,
										1.0f, -1.0f, 1.0f,
										1.0f, -1.0f, -1.0f,
										
										// Back Face										
										-1.0f, 1.0f, -1.0f,
										1.0f, 1.0f, -1.0f,
										1.0f, -1.0f, -1.0f,
										-1.0f, -1.0f, -1.0f,
										
										// Left Face										
										-1.0f, 1.0f, 1.0f,
										-1.0f, 1.0f, -1.0f,
										-1.0f, -1.0f, -1.0f,
										-1.0f, -1.0f, 1.0f,
										
										// Top Face										
										1.0f, 1.0f, -1.0f,
										-1.0f, 1.0f, -1.0f,
										-1.0f, 1.0f, 1.0f,
										1.0f, 1.0f, 1.0f,
										
										// Bottom Face										
										1.0f, -1.0f, -1.0f,
										-1.0f, -1.0f, -1.0f,
										-1.0f, -1.0f, 1.0f,
										1.0f, -1.0f, 1.0f,

};
    
        float cube_normal[] =
        {
        // front surface
        0.0f,  0.0f,  1.0f, // top-right of front
        0.0f,  0.0f,  1.0f, // top-left of front
        0.0f,  0.0f,  1.0f, // bottom-left of front
        0.0f,  0.0f,  1.0f, // bottom-right of front

        // right surface
        1.0f,  0.0f,  0.0f, // top-right of right
        1.0f,  0.0f,  0.0f, // top-left of right
        1.0f,  0.0f,  0.0f, // bottom-left of right
        1.0f,  0.0f,  0.0f, // bottom-right of right

        // back surface
        0.0f,  0.0f, -1.0f, // top-right of back
        0.0f,  0.0f, -1.0f, // top-left of back
        0.0f,  0.0f, -1.0f, // bottom-left of back
        0.0f,  0.0f, -1.0f, // bottom-right of back

        // left surface
        -1.0f,  0.0f,  0.0f, // top-right of left
        -1.0f,  0.0f,  0.0f, // top-left of left
        -1.0f,  0.0f,  0.0f, // bottom-left of left
        -1.0f,  0.0f,  0.0f, // bottom-right of left

        // top surface
        0.0f,  1.0f,  0.0f, // top-right of top
        0.0f,  1.0f,  0.0f, // top-left of top
        0.0f,  1.0f,  0.0f, // bottom-left of top
        0.0f,  1.0f,  0.0f, // bottom-right of top

        // bottom surface
        0.0f, -1.0f,  0.0f, // top-right of bottom
        0.0f, -1.0f,  0.0f, // top-left of bottom
        0.0f, -1.0f,  0.0f, // bottom-left of bottom
        0.0f, -1.0f,  0.0f, // bottom-right of bottom
        };

        // gl begins
        // 1 step
        // whenever we have to pass addresses in java put array variable followed by 0
        GLES32.glGenVertexArrays(1, vao, 0);
        
        // 2 step
        GLES32.glBindVertexArray(vao[0]);
        
        // 3 step
        // position
        // create a buffer in gpu memory for my array
        GLES32.glGenBuffers(1, vbo_position, 0);
        
        // array specific buffer
        // data will go in buffer
        // Bind the buffer
        GLES32.glBindBuffer(GLES32.GL_ARRAY_BUFFER, vbo_position[0]);

        // 1. Create a native buffer for native IO for Java
        ByteBuffer byteBuffer = ByteBuffer.allocateDirect(cube_position.length * 4);
        
        // 2. set order
        byteBuffer.order(ByteOrder.nativeOrder());
        
        // 3. put data in buffer
        FloatBuffer cubePositionBuffer = byteBuffer.asFloatBuffer();
        
        cubePositionBuffer.put(cube_position);

        cubePositionBuffer.position(0);

        // Upload data to the bound buffer
        GLES32.glBufferData(GLES32.GL_ARRAY_BUFFER,                   // Target
                    cube_position.length * 4,         // Size of data array in bytes
                    cubePositionBuffer,                 // Pointer to the data array
                    GLES32.GL_STATIC_DRAW);                   // Usage hint

        // 4 step
        // how to use the buffer data
        GLES32.glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GLES32.GL_FLOAT, false, 0, 0);
        
        // 5 step
        // Enable binding point
        GLES32.glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
        
        // 6 step
        // unbind
        GLES32.glBindBuffer(GLES32.GL_ARRAY_BUFFER, 0);
        
        // NORMAL
        GLES32.glGenBuffers(1, vbo_normal, 0);
        
        // array specific buffer
        // data will go in buffer
        // Bind the buffer
        GLES32.glBindBuffer(GLES32.GL_ARRAY_BUFFER, vbo_normal[0]);

        // 1. Create a native buffer for native IO for Java
        byteBuffer = ByteBuffer.allocateDirect(cube_normal.length * 4);
        
        // 2. set order
        byteBuffer.order(ByteOrder.nativeOrder());
        
        // 3. put data in buffer
        FloatBuffer cubeNormalBuffer = byteBuffer.asFloatBuffer();
        
        cubeNormalBuffer.put(cube_normal);

        cubeNormalBuffer.position(0);

        // Upload data to the bound buffer
        GLES32.glBufferData(GLES32.GL_ARRAY_BUFFER,                   // Target
                    cube_normal.length * 4,         // Size of data array in bytes
                    cubeNormalBuffer,                 // Pointer to the data array
                    GLES32.GL_STATIC_DRAW);                   // Usage hint

        // 4 step
        // how to use the buffer data
        GLES32.glVertexAttribPointer(AMC_ATTRIBUTE_NORMAL, 3, GLES32.GL_FLOAT, false, 0, 0);
        
        // 5 step
        // Enable binding point
        GLES32.glEnableVertexAttribArray(AMC_ATTRIBUTE_NORMAL);
        
        // 6 step
        // unbind
        GLES32.glBindBuffer(GLES32.GL_ARRAY_BUFFER, 0);
        
        // vao related step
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

        Matrix.perspectiveM(perspectiveProjectionMatrix, 0, 45.0f, 	// FOV-Y = field of view
        (float)width / (float)height, 	// aspect ratio
        0.1f, 	// near
        100.0f); 	// far
        
        GLES32.glViewport(0, 0, width, height);
    }

    private void display()
    {
        // code
        GLES32.glClear(GLES32.GL_COLOR_BUFFER_BIT | GLES32.GL_DEPTH_BUFFER_BIT);

        float modelViewMatrix[] = new float[16];

        // Load
        // Use shaderProgramObject
        GLES32.glUseProgram(shaderProgramObject);
        
        // code
        // transformations
        
        // glloadidentity in display
        // 1. Create the Model-View Matrix and apply translation
        Matrix.setIdentityM(modelViewMatrix, 0);
        Matrix.translateM(modelViewMatrix, 0, 0.0f, 0.0f, -5.0f); // Translate on the Z-axis
        Matrix.rotateM(modelViewMatrix, 0, angleCube, 1.0f, 0.0f, 0.0f); // Rotate on the Y-axis
        Matrix.rotateM(modelViewMatrix, 0, angleCube, 0.0f, 1.0f, 0.0f); // Rotate on the Y-axis
        Matrix.rotateM(modelViewMatrix, 0, angleCube, 0.0f, 0.0f, 1.0f); // Rotate on the Y-axis

        // NOTE: For multiple transformations, the multiplication order matters:
        // modelViewMatrix = translate_matrix * rotate_matrix * scale_matrix;

        float modelViewProjectionMatrix[] = new float[16];
        
        // order is imp in matrix multiplication
        // 4. Combine the Projection and Model-View matrices
        Matrix.multiplyMM(modelViewProjectionMatrix, 0, perspectiveProjectionMatrix, 0, modelViewMatrix, 0);
        
        // send matrices to the vertex shader in uniform
        GLES32.glUniformMatrix4fv(modelViewMatrixUniform, 1, false, modelViewMatrix, 0);
        GLES32.glUniformMatrix4fv(projectionMatrixUniform, 1, false, perspectiveProjectionMatrix, 0);
        
        if(bLight == true)
        {
            // if 1 in shader then light
            FloatBuffer lightPositionBuffer = FloatBuffer.wrap(lightPosition);
            FloatBuffer ldBuffer = FloatBuffer.wrap(lightDiffused);
            FloatBuffer kdBuffer = FloatBuffer.wrap(materialDiffused);
            
            GLES32.glUniform4fv(lightPositionUniform, 1, lightPositionBuffer);
            GLES32.glUniform3fv(ldUniform, 1, ldBuffer);
            GLES32.glUniform3fv(kdUniform, 1, kdBuffer);
            GLES32.glUniform1i(lightKeyPressedUniform, 1);
        }
        else
        {
            // no light in shader
            GLES32.glUniform1i(lightKeyPressedUniform, 0);
        }

        // Bind the VAO before drawing
        GLES32.glBindVertexArray(vao[0]);
        
        // Draw the vertex arrays
        GLES32.glDrawArrays(GLES32.GL_TRIANGLE_FAN, 0, 4);
        GLES32.glDrawArrays(GLES32.GL_TRIANGLE_FAN, 4, 4);
        GLES32.glDrawArrays(GLES32.GL_TRIANGLE_FAN, 8, 4);
        GLES32.glDrawArrays(GLES32.GL_TRIANGLE_FAN, 12, 4);
        GLES32.glDrawArrays(GLES32.GL_TRIANGLE_FAN, 16, 4);
        GLES32.glDrawArrays(GLES32.GL_TRIANGLE_FAN, 20, 4);

        
        // Unbind VAO
        GLES32.glBindVertexArray(0);
        
        // Unload
        // Un-use shaderProgramObject
        GLES32.glUseProgram(0);

        // SwapBuffers
        requestRender();
    }

    private void update()
    {
        // code
        if(isAnimating)
        {
            angleCube += 1.0f;
            if(angleCube >= 360.0f)
            {
                angleCube = 0.0f;
            }
        }
    }

    private void uninitialize()
    {
    
        // code
        
        // free vbo_position
        if(vbo_position[0] > 0)
        {
            GLES32.glDeleteBuffers(1, vbo_position, 0);
            vbo_position[0] = 0;
        }
        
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

    }

}
