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

// Sphere imports
import java.nio.ShortBuffer;

public class GLESView extends GLSurfaceView implements GLSurfaceView.Renderer, OnGestureListener, OnDoubleTapListener
{
    private final static int AMC_ATTRIBUTE_POSITION = 0;
    private final static int AMC_ATTRIBUTE_NORMAL = 1;
    
    private Context context;    // for real world
    private GestureDetector gestureDetector;
    
    // shader related variables
    // no enum and GLuint, unsigned int in java
    private int shaderProgramObject = 0;
    
    private int modelMatrixUniform = 0;
    private int viewMatrixUniform = 0;

    private int projectionMatrixUniform = 0;

    private float perspectiveProjectionMatrix[] = new float[16];

    // Fields
    private int[] vao = new int[1];
    private int[] vbo_position = new int[1];
    private int[] vbo_normal = new int[1];
    
    // Lights (arrays for 2 lights)
    private int[] laUniform = new int[2];   // light ambient
    private int[] ldUniform = new int[2];   // light diffused
    private int[] lsUniform = new int[2];   // light specular
    private int[] lightPositionUniform = new int[2];

    // Materials
    private int kaUniform = 0;   // material ambient
    private int kdUniform = 0;   // material diffused
    private int ksUniform = 0;   // material specular
    private int materialShininessUniform = 0;
    private int lightKeyPressedUniform = 0;

    // Light structure
    private class Light {
        float[] ambient = new float[4];
        float[] diffuse = new float[4];
        float[] specular = new float[4];
        float[] position = new float[4];
    }
    
    // Two lights
    private Light[] light = new Light[2];

    // Materials
    private float materialAmbient[] = {0.0f, 0.0f, 0.0f, 1.0f};
    private float materialDiffuse[] = {1.0f, 1.0f, 1.0f, 1.0f};	// white color of object
    private float materialSpecular[] = {1.0f, 1.0f, 1.0f, 1.0f};	// white
    private float materialShininess = 50.0f;

    private boolean bLight = false;

    // Rotation angles
    private float anglePyramid = 0.0f;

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
        bLight = !bLight;  // Toggle Light on Tap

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
        // Long press not implemented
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
        
        // Vertex Shader with Two Lights
        final String vertexShaderSourceCode = String.format
        (
        "#version 320 es \n"+
        "precision highp float; \n"+
        "precision highp int; \n"+
        "in vec4 aPosition; \n"+ 
        "in vec3 aNormal; \n"+
        
        "uniform mat4 uMMatrix; \n"+
        "uniform mat4 uVMatrix; \n"+
        "uniform mat4 uPMatrix; \n"+
        
        "uniform vec3 uLA[2]; \n"+
    "uniform vec3 uLD[2]; \n"+
    "uniform vec3 uLS[2]; \n"+
    "uniform vec4 uLightPosition[2]; \n"+
    
    "uniform vec3 uKA; \n"+
    "uniform vec3 uKD; \n"+
    "uniform vec3 uKS; \n"+
    "uniform float uMaterialShininess; \n"+
    
    "uniform int uLightKeyPressed; \n"+
    
    "out vec3 out_phong_ads_light; \n"+
    
    "void main(void)\n"+
    "{\n"+
        "gl_Position = uPMatrix * uVMatrix * uMMatrix * aPosition; \n"+
        
        "if (uLightKeyPressed == 1)\n"+
        "{\n"+
            "vec4 eyeCoordinates = uVMatrix * uMMatrix * aPosition; \n"+
            "mat3 normalMatrix = mat3(uVMatrix * uMMatrix); \n"+
            "vec3 transformedNormal = normalize(normalMatrix * aNormal); \n"+
            "vec3 viewerVector = normalize(-eyeCoordinates.xyz); \n"+
            
            "vec3 lightDirection[2]; \n"+
            "vec3 ambientLight[2]; \n"+
            "vec3 diffuseLight[2]; \n"+
            "vec3 reflectionVector[2]; \n"+
            "vec3 specularLight[2]; \n"+
            
            "out_phong_ads_light = vec3(0.0, 0.0, 0.0); \n"+
            
            "for(int i = 0; i < 2; i++) \n"+
            "{\n"+
                "lightDirection[i] = normalize(vec3(uLightPosition[i] - eyeCoordinates)); \n"+
                "ambientLight[i] = uLA[i] * uKA; \n"+
                "diffuseLight[i] = uLD[i] * uKD * max(dot(lightDirection[i], transformedNormal), 0.0); \n"+
                "reflectionVector[i] = reflect(-lightDirection[i], transformedNormal); \n"+
                "specularLight[i] = uLS[i] * uKS * pow(max(dot(reflectionVector[i], viewerVector), 0.0), uMaterialShininess); \n"+
                
                "out_phong_ads_light = out_phong_ads_light + ambientLight[i] + diffuseLight[i] + specularLight[i]; \n"+
            "}\n"+
        "}\n"+
        
        "else\n"+
        "{\n"+
            "out_phong_ads_light = vec3(1.0, 1.0, 1.0); \n"+
        "}\n"+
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
        "precision highp int; \n" +
        "out vec4 Fragcolor; \n" +
        
        "in vec3 out_transformedNormal; \n"+
        "in vec3 out_lightDirection[2]; \n"+
        "in vec3 out_viewerVector; \n"+

        "uniform vec3 uLA[2]; \n"+
        "uniform vec3 uLD[2]; \n"+
        "uniform vec3 uLS[2]; \n"+

        "uniform vec3 uKA; \n"+
        "uniform vec3 uKD; \n"+
        "uniform vec3 uKS; \n"+

        "uniform float uMaterialShininess; \n"+
        "uniform highp int uLightKeyPressed; \n"+

        "void main(void) \n" +
        "{ \n" +
            "vec3 phong_ads_light; \n"+
            "vec3 ambientLight[2]; \n"+
            "vec3 diffuseLight[2]; \n"+
            "vec3 reflectionVector[2]; \n"+
            "vec3 specularLight[2]; \n"+
            "vec3 normalized_lightDirection[2]; \n"+
            
            "if (uLightKeyPressed == 1)\n"+
            "{"+
                "vec3 normalized_transformedNormal = normalize(out_transformedNormal); \n"+
                "vec3 normalized_viewerVector = normalize(out_viewerVector); \n"+
                
                "phong_ads_light = vec3(0.0, 0.0, 0.0); \n"+

                "for(int i = 0; i < 2; i++) \n"+
                "{"+
                    "normalized_lightDirection[i] = normalize(out_lightDirection[i]); \n"+
                    "ambientLight[i] = uLA[i] * uKA; \n"+
                    "diffuseLight[i] = uLD[i] * uKD * max(dot(normalized_lightDirection[i], normalized_transformedNormal), 0.0); \n"+
                    "reflectionVector[i] = reflect(-normalized_lightDirection[i], normalized_transformedNormal); \n"+
                    "specularLight[i] = uLS[i] * uKS * pow(max(dot(reflectionVector[i], normalized_viewerVector), 0.0), uMaterialShininess); \n"+
                    "phong_ads_light = phong_ads_light + ambientLight[i] + diffuseLight[i] + specularLight[i]; \n"+
                "}"+
                "Fragcolor = vec4(phong_ads_light, 1.0f); \n" +
            "}"+
            "else\n"+
            "{"+
                "Fragcolor = vec4(1.0f, 1.0f, 1.0f, 1.0f); \n" +
            "}"+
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
            return (-1);
        }
        
        // Get the required uniformed location from shader
        // 0th index of uniform position in gpu
        // attributes = data does not change on runtime
        modelMatrixUniform = GLES32.glGetUniformLocation(shaderProgramObject, "uMMatrix");
        viewMatrixUniform = GLES32.glGetUniformLocation(shaderProgramObject, "uVMatrix");
        projectionMatrixUniform = GLES32.glGetUniformLocation(shaderProgramObject, "uPMatrix");
        
        lightKeyPressedUniform = GLES32.glGetUniformLocation(shaderProgramObject, "uLightKeyPressed");
        
        // Get uniform locations for two lights
        for(int i = 0; i < 2; i++)
        {
            laUniform[i] = GLES32.glGetUniformLocation(shaderProgramObject, "uLA[" + i + "]");
            ldUniform[i] = GLES32.glGetUniformLocation(shaderProgramObject, "uLD[" + i + "]");
            lsUniform[i] = GLES32.glGetUniformLocation(shaderProgramObject, "uLS[" + i + "]");
            lightPositionUniform[i] = GLES32.glGetUniformLocation(shaderProgramObject, "uLightPosition[" + i + "]");
        }
        
        kdUniform = GLES32.glGetUniformLocation(shaderProgramObject, "uKD");
        kaUniform = GLES32.glGetUniformLocation(shaderProgramObject, "uKA");
        ksUniform = GLES32.glGetUniformLocation(shaderProgramObject, "uKS");

        materialShininessUniform = GLES32.glGetUniformLocation(shaderProgramObject, "uMaterialShininess");
        
        // Initialize lights
        light[0] = new Light();
        light[0].ambient[0] = 0.0f; light[0].ambient[1] = 0.0f; light[0].ambient[2] = 0.0f; light[0].ambient[3] = 1.0f;
        light[0].diffuse[0] = 1.0f; light[0].diffuse[1] = 0.0f; light[0].diffuse[2] = 0.0f; light[0].diffuse[3] = 1.0f;
        light[0].specular[0] = 1.0f; light[0].specular[1] = 0.0f; light[0].specular[2] = 0.0f; light[0].specular[3] = 1.0f;
        light[0].position[0] = -2.0f; light[0].position[1] = 0.0f; light[0].position[2] = 0.0f; light[0].position[3] = 1.0f;
        
        light[1] = new Light();
        light[1].ambient[0] = 0.0f; light[1].ambient[1] = 0.0f; light[1].ambient[2] = 0.0f; light[1].ambient[3] = 1.0f;
        light[1].diffuse[0] = 0.0f; light[1].diffuse[1] = 0.0f; light[1].diffuse[2] = 1.0f; light[1].diffuse[3] = 1.0f;
        light[1].specular[0] = 0.0f; light[1].specular[1] = 0.0f; light[1].specular[2] = 1.0f; light[1].specular[3] = 1.0f;
        light[1].position[0] = 2.0f; light[1].position[1] = 0.0f; light[1].position[2] = 0.0f; light[1].position[3] = 1.0f;
        
        // Pyramid geometry
        final float pyramid_position[] = {
            // Front Face
            0.0f, 1.0f, 0.0f,
            -1.0f, -1.0f, 1.0f,
            1.0f, -1.0f, 1.0f,
            
            // Right Face
            0.0f, 1.0f, 0.0f,
            1.0f, -1.0f, 1.0f,
            1.0f, -1.0f, -1.0f,
            
            // Back Face
            0.0f, 1.0f, 0.0f,
            1.0f, -1.0f, -1.0f,
            -1.0f, -1.0f, -1.0f,
            
            // Left Face
            0.0f, 1.0f, 0.0f,
            -1.0f, -1.0f, -1.0f,
            -1.0f, -1.0f, 1.0f
        };
        
        final float pyramid_normals[] = {
            // front
            0.000000f, 0.447214f, 0.894427f,
            0.000000f, 0.447214f, 0.894427f,
            0.000000f, 0.447214f, 0.894427f,
            
            // right
            0.894427f, 0.447214f, 0.000000f,
            0.894427f, 0.447214f, 0.000000f,
            0.894427f, 0.447214f, 0.000000f,
            
            // back
            0.000000f, 0.447214f, -0.894427f,
            0.000000f, 0.447214f, -0.894427f,
            0.000000f, 0.447214f, -0.894427f,
            
            // left
            -0.894427f, 0.447214f, 0.000000f,
            -0.894427f, 0.447214f, 0.000000f,
            -0.894427f, 0.447214f, 0.000000f
        };

        // vao
        GLES32.glGenVertexArrays(1,vao,0);
        GLES32.glBindVertexArray(vao[0]);
        
        // position vbo
        GLES32.glGenBuffers(1,vbo_position,0);
        GLES32.glBindBuffer(GLES32.GL_ARRAY_BUFFER,vbo_position[0]);
        
        ByteBuffer byteBuffer=ByteBuffer.allocateDirect(pyramid_position.length * 4);
        byteBuffer.order(ByteOrder.nativeOrder());
        FloatBuffer verticesBuffer=byteBuffer.asFloatBuffer();
        verticesBuffer.put(pyramid_position);
        verticesBuffer.position(0);
        
        GLES32.glBufferData(GLES32.GL_ARRAY_BUFFER,
                            pyramid_position.length * 4,
                            verticesBuffer,
                            GLES32.GL_STATIC_DRAW);
        
        GLES32.glVertexAttribPointer(AMC_ATTRIBUTE_POSITION,
                                     3,
                                     GLES32.GL_FLOAT,
                                     false,0,0);
        
        GLES32.glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
        
        GLES32.glBindBuffer(GLES32.GL_ARRAY_BUFFER,0);
        
        // normal vbo
        GLES32.glGenBuffers(1,vbo_normal,0);
        GLES32.glBindBuffer(GLES32.GL_ARRAY_BUFFER,vbo_normal[0]);
        
        byteBuffer=ByteBuffer.allocateDirect(pyramid_normals.length * 4);
        byteBuffer.order(ByteOrder.nativeOrder());
        FloatBuffer normalsBuffer=byteBuffer.asFloatBuffer();
        normalsBuffer.put(pyramid_normals);
        normalsBuffer.position(0);
        
        GLES32.glBufferData(GLES32.GL_ARRAY_BUFFER,
                            pyramid_normals.length * 4,
                            normalsBuffer,
                            GLES32.GL_STATIC_DRAW);
        
        GLES32.glVertexAttribPointer(AMC_ATTRIBUTE_NORMAL,
                                     3,
                                     GLES32.GL_FLOAT,
                                     false,0,0);
        
        GLES32.glEnableVertexAttribArray(AMC_ATTRIBUTE_NORMAL);
        
        GLES32.glBindBuffer(GLES32.GL_ARRAY_BUFFER,0);

        GLES32.glBindVertexArray(0);

        // Depth Initialization
        GLES32.glClearDepthf(1.0f);
        GLES32.glEnable(GLES32.GL_DEPTH_TEST);
        GLES32.glDepthFunc(GLES32.GL_LEQUAL);

        // Clear Color (black background for better visibility)
        GLES32.glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

        Matrix.setIdentityM(perspectiveProjectionMatrix, 0);

        // Note: resize() will be called from onSurfaceChanged()
	    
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
        // code
        GLES32.glClear(GLES32.GL_COLOR_BUFFER_BIT | GLES32.GL_DEPTH_BUFFER_BIT);

        float modelMatrix[] = new float[16];
        float viewMatrix[] = new float[16];

        // Load
        // Use shaderProgramObject
        GLES32.glUseProgram(shaderProgramObject);
        
        // code
        // transformations
        
        // glloadidentity in display
        // 1. Create the Model-View Matrix with rotation and translation
        Matrix.setIdentityM(modelMatrix, 0);
        Matrix.setIdentityM(viewMatrix, 0);
        
        // Create rotation matrix (rotate around Y-axis)
        float[] rotateMatrix = new float[16];
        Matrix.setIdentityM(rotateMatrix, 0);
        Matrix.rotateM(rotateMatrix, 0, anglePyramid, 0.0f, 1.0f, 0.0f);
        
        // Create translation matrix
        float[] translateMatrix = new float[16];
        Matrix.setIdentityM(translateMatrix, 0);
        Matrix.translateM(translateMatrix, 0, 0.0f, 0.0f, -4.0f);
        
        // Combine: modelMatrix = translate * rotate
        Matrix.multiplyMM(modelMatrix, 0, translateMatrix, 0, rotateMatrix, 0);
        
        // send this matrix to the vertex shader in uniform
        GLES32.glUniformMatrix4fv(modelMatrixUniform, 1, false, modelMatrix, 0);
        GLES32.glUniformMatrix4fv(viewMatrixUniform, 1, false, viewMatrix, 0);
        GLES32.glUniformMatrix4fv(projectionMatrixUniform, 1, false, perspectiveProjectionMatrix, 0);
        
        if(bLight == true)
        {
            // Set uniforms for two lights
            for(int i = 0; i < 2; i++)
            {
                // Light position
                ByteBuffer lpByteBuffer = ByteBuffer.allocateDirect(4 * 4);
                lpByteBuffer.order(ByteOrder.nativeOrder());
                FloatBuffer lightPositionBuffer = lpByteBuffer.asFloatBuffer();
                lightPositionBuffer.put(light[i].position);
                lightPositionBuffer.position(0);
                GLES32.glUniform4fv(lightPositionUniform[i], 1, lightPositionBuffer);
                
                // Light ambient
                float[] laVec3 = {light[i].ambient[0], light[i].ambient[1], light[i].ambient[2]};
                ByteBuffer laByteBuffer = ByteBuffer.allocateDirect(3 * 4);
                laByteBuffer.order(ByteOrder.nativeOrder());
                FloatBuffer laBuffer = laByteBuffer.asFloatBuffer();
                laBuffer.put(laVec3);
                laBuffer.position(0);
                GLES32.glUniform3fv(laUniform[i], 1, laBuffer);
                
                // Light diffuse
                float[] ldVec3 = {light[i].diffuse[0], light[i].diffuse[1], light[i].diffuse[2]};
                ByteBuffer ldByteBuffer = ByteBuffer.allocateDirect(3 * 4);
                ldByteBuffer.order(ByteOrder.nativeOrder());
                FloatBuffer ldBuffer = ldByteBuffer.asFloatBuffer();
                ldBuffer.put(ldVec3);
                ldBuffer.position(0);
                GLES32.glUniform3fv(ldUniform[i], 1, ldBuffer);
                
                // Light specular
                float[] lsVec3 = {light[i].specular[0], light[i].specular[1], light[i].specular[2]};
                ByteBuffer lsByteBuffer = ByteBuffer.allocateDirect(3 * 4);
                lsByteBuffer.order(ByteOrder.nativeOrder());
                FloatBuffer lsBuffer = lsByteBuffer.asFloatBuffer();
                lsBuffer.put(lsVec3);
                lsBuffer.position(0);
                GLES32.glUniform3fv(lsUniform[i], 1, lsBuffer);
            }
            
            // Material properties
            float[] kdVec3 = {materialDiffuse[0], materialDiffuse[1], materialDiffuse[2]};
            ByteBuffer kdByteBuffer = ByteBuffer.allocateDirect(3 * 4);
            kdByteBuffer.order(ByteOrder.nativeOrder());
            FloatBuffer kdBuffer = kdByteBuffer.asFloatBuffer();
            kdBuffer.put(kdVec3);
            kdBuffer.position(0);
            GLES32.glUniform3fv(kdUniform, 1, kdBuffer);
            
            float[] kaVec3 = {materialAmbient[0], materialAmbient[1], materialAmbient[2]};
            ByteBuffer kaByteBuffer = ByteBuffer.allocateDirect(3 * 4);
            kaByteBuffer.order(ByteOrder.nativeOrder());
            FloatBuffer kaBuffer = kaByteBuffer.asFloatBuffer();
            kaBuffer.put(kaVec3);
            kaBuffer.position(0);
            GLES32.glUniform3fv(kaUniform, 1, kaBuffer);
            
            float[] ksVec3 = {materialSpecular[0], materialSpecular[1], materialSpecular[2]};
            ByteBuffer ksByteBuffer = ByteBuffer.allocateDirect(3 * 4);
            ksByteBuffer.order(ByteOrder.nativeOrder());
            FloatBuffer ksBuffer = ksByteBuffer.asFloatBuffer();
            ksBuffer.put(ksVec3);
            ksBuffer.position(0);
            GLES32.glUniform3fv(ksUniform, 1, ksBuffer);
            
            GLES32.glUniform1f(materialShininessUniform, materialShininess);
        
            GLES32.glUniform1i(lightKeyPressedUniform, 1);
        }
        else
        {
            // no light in shader
            GLES32.glUniform1i(lightKeyPressedUniform, 0);
        }

        // bind vao
        GLES32.glBindVertexArray(vao[0]);
        
        // Draw pyramid (12 vertices: 4 faces * 3 vertices per face)
        GLES32.glDrawArrays(GLES32.GL_TRIANGLES, 0, 12);
        
        // unbind vao
        GLES32.glBindVertexArray(0);

        // Unload
        // Un-use shaderProgramObject
        GLES32.glUseProgram(0);

        requestRender();  // Force redraw
    }

    private void update()
    {
        // Update pyramid rotation
        anglePyramid = anglePyramid + 1.0f;
        if(anglePyramid >= 360.0f)
        {
            anglePyramid -= 360.0f;
        }
    }

    private void uninitialize()
    {
    
        // code
        
        // destroy vao
        if(vao[0] != 0)
        {
            GLES32.glDeleteVertexArrays(1, vao, 0);
            vao[0]=0;
        }
        
        // destroy position vbo
        if(vbo_position[0] != 0)
        {
            GLES32.glDeleteBuffers(1, vbo_position, 0);
            vbo_position[0]=0;
        }
        
        // destroy normal vbo
        if(vbo_normal[0] != 0)
        {
            GLES32.glDeleteBuffers(1, vbo_normal, 0);
            vbo_normal[0]=0;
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
