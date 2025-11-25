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
    private int shaderProgramObject_PV = 0;  // Per Vertex Lighting
    private int shaderProgramObject_PF = 0;  // Per Fragment Lighting
    
    private int modelMatrixUniform_PF = 0;
    private int viewMatrixUniform_PF = 0;
    private int projectionMatrixUniform_PF = 0;

    private int modelMatrixUniform_PV = 0;
    private int viewMatrixUniform_PV = 0;
    private int projectionMatrixUniform_PV = 0;

    private float perspectiveProjectionMatrix[] = new float[16];

    // Fields
    private int[] vao_sphere = new int[1];
    private int[] vbo_sphere_position = new int[1];
    private int[] vbo_sphere_normal = new int[1];
    private int[] vbo_sphere_element = new int[1];

    private int numElements;

    // PV (Per Vertex)
    // Lights
    private int PV_laUniform = 0;   // light ambient
    private int PV_ldUniform = 0;   // light diffused
    private int PV_lsUniform = 0;   // light specular
    private int PV_lightPositionUniform = 0;

    // Materials
    private int PV_kaUniform = 0;   // material ambient
    private int PV_kdUniform = 0;   // material diffused
    private int PV_ksUniform = 0;   // material specular
    private int PV_materialShininessUniform = 0;

    // Other
    private int PV_lightKeyPressedUniform = 0;

    // PF (Per Fragment)
    // Lights
    private int PF_laUniform = 0;   // light ambient
    private int PF_ldUniform = 0;   // light diffused
    private int PF_lsUniform = 0;   // light specular
    private int PF_lightPositionUniform = 0;

    // Materials
    private int PF_kaUniform = 0;   // material ambient
    private int PF_kdUniform = 0;   // material diffused
    private int PF_ksUniform = 0;   // material specular
    private int PF_materialShininessUniform = 0;

    // Other
    private int PF_lightKeyPressedUniform = 0;

    // Albedo PBR Superbible 7th edition
    // Lights
    private float lightAmbient[] = {0.0f, 0.0f, 0.0f, 1.0f};	// no light
    private float lightDiffuse[] = {1.0f, 1.0f, 1.0f, 1.0f};	// white light
    private float lightSpecular[] = {1.0f, 1.0f, 1.0f, 1.0f};	// white light
    private float lightPosition[] = {100.0f, 100.0f, 100.0f, 1.0f};	// x,y,z,w

    // Materials
    private float materialAmbient[] = {0.0f, 0.0f, 0.0f, 1.0f};
    private float materialDiffuse[] = {1.0f, 1.0f, 1.0f, 1.0f};	// white color of object
    private float materialSpecular[] = {1.0f, 1.0f, 1.0f, 1.0f};	// white
    private float materialShininess = 50.0f;

    // Light state: 0 = No Light, 1 = Per Vertex, 2 = Per Fragment
    private int lightingMode = 0;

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
    // Cycles through: No Light (0) -> Per Vertex (1) -> Per Fragment (2) -> No Light (0)
    @Override
    public boolean onSingleTapConfirmed(MotionEvent e)
    {
        lightingMode = (lightingMode + 1) % 3;  // Cycle through 0, 1, 2
        
        String modeString = "";
        switch(lightingMode)
        {
            case 0:
                modeString = "No Light";
                break;
            case 1:
                modeString = "Per Vertex Light";
                break;
            case 2:
                modeString = "Per Fragment Light";
                break;
        }
        System.out.println("AMC: Lighting Mode = " + modeString + " (" + lightingMode + ")");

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
        
        // Vertex Shader
        final String vertexShaderSourceCode = String.format
        (
        "#version 320 es \n"+
        "precision highp int; \n"+
        "in vec4 aPosition; \n"+ 
        "in vec3 aNormal; \n"+
        
        "uniform mat4 uMMatrix; \n"+
        "uniform mat4 uVMatrix; \n"+
        "uniform mat4 uPMatrix; \n"+
        
        "uniform vec4 uLightPosition; \n"+
        "uniform int uLightKeyPressed; \n"+

        "out vec3 out_transformedNormal; \n"+
        "out vec3 out_lightDirection; \n"+
        "out vec3 out_viewerVector; \n"+

        "void main(void)\n"+
        
        "{\n"+
        
            "gl_Position = uPMatrix * uVMatrix * uMMatrix * aPosition; \n"+
            
            "if (uLightKeyPressed == 2)\n"+
            "{"+
                "vec4 eyeCoordinates = uVMatrix * uMMatrix * aPosition; \n"+
                
                "mat3 normalMatrix = mat3(uVMatrix * uMMatrix); \n"+
                
                "out_transformedNormal = (normalMatrix * aNormal); \n"+
                
                "out_lightDirection = (vec3(uLightPosition - eyeCoordinates)); \n"+
                
                "out_viewerVector = (-eyeCoordinates.xyz); \n"+
                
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
        
        // Per Vertex Vertex Shader
        final String PV_vertexShaderSourceCode = String.format
        (
        "#version 320 es \n"+
        "precision highp int; \n"+
        "in vec4 aPosition; \n"+ 
        "in vec3 aNormal; \n"+
        
        "uniform mat4 uMMatrix; \n"+
        "uniform mat4 uVMatrix; \n"+
        "uniform mat4 uPMatrix; \n"+
        
        "uniform vec3 uLA; \n"+
        "uniform vec3 uLD; \n"+
        "uniform vec3 uLS; \n"+
        
        "uniform vec3 uKA; \n"+
        "uniform vec3 uKD; \n"+
        "uniform vec3 uKS; \n"+
        "uniform float uMaterialShininess; \n"+
        
        "uniform vec4 uLightPosition; \n"+
        "uniform int uLightKeyPressed; \n"+
        
        "out vec3 out_phong_ads_light; \n"+
        
        "void main(void)\n"+
        
        "{\n"+
        
            "gl_Position = uPMatrix * uVMatrix * uMMatrix * aPosition; \n"+
            
            "if (uLightKeyPressed == 1)\n"+
            "{"+
                "vec4 eyeCoordinates = uVMatrix * uMMatrix * aPosition; \n"+
                "mat3 normalMatrix = mat3(uVMatrix * uMMatrix); \n"+
                "vec3 transformedNormal = normalize(normalMatrix * aNormal); \n"+
                "vec3 lightDirection = normalize(vec3(uLightPosition - eyeCoordinates)); \n"+
                
                "vec3 ambientLight = uLA * uKA; \n"+
                "vec3 diffuseLight = uLD * uKD * max(dot(lightDirection, transformedNormal), 0.0); \n"+
                "vec3 reflectionVector = reflect(-lightDirection, transformedNormal); \n"+
                "vec3 viewerVector = normalize(-eyeCoordinates.xyz); \n"+
                "vec3 specularLight = uLS * uKS * pow(max(dot(reflectionVector, viewerVector), 0.0), uMaterialShininess); \n"+

                "out_phong_ads_light = ambientLight + diffuseLight + specularLight; \n"+
            "}"+
            
            "else\n"+
            "{"+
                "out_phong_ads_light = vec3(1.0, 1.0, 1.0); \n"+
            "}"+
            
        "}\n"
    );
        
        // 2. create shader object
        int PV_vertexShaderObject = GLES32.glCreateShader(GLES32.GL_VERTEX_SHADER);
        
        // 3. give the shader source code to shader object
        GLES32.glShaderSource(PV_vertexShaderObject, PV_vertexShaderSourceCode);
        
        // 4. compile the shader
        GLES32.glCompileShader(PV_vertexShaderObject);
        
        // 5. do shader compilation error checking
        GLES32.glGetShaderiv(PV_vertexShaderObject, GLES32.GL_COMPILE_STATUS, status, 0);
        
        if(status[0] == GLES32.GL_FALSE)
        {
            GLES32.glGetShaderiv(PV_vertexShaderObject, GLES32.GL_INFO_LOG_LENGTH, infoLogLength, 0);

            if(infoLogLength[0] > 0)
            {
                szInfoLog = GLES32.glGetShaderInfoLog(PV_vertexShaderObject);
                
                if(szInfoLog != null)
                {    
                    System.out.println("AMC: PV Vertex Shader Compilation Log = " + szInfoLog);
                    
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
        
        // Per Vertex Fragment Shader
        final String PV_fragmentShaderSourceCode = String.format
        (
        "#version 320 es \n" +
        "precision highp float; \n" +
        "out vec4 Fragcolor; \n" +
        "in vec3 out_phong_ads_light; \n"+
        
        "void main(void) \n" +
        "{ \n" +
            "Fragcolor = vec4(out_phong_ads_light, 1.0f); \n" +
        "} \n"
        );
        
        // 2. create shader object
        int PV_fragmentShaderObject = GLES32.glCreateShader(GLES32.GL_FRAGMENT_SHADER);
        
        // 3. give shader source code to shader object
        GLES32.glShaderSource(PV_fragmentShaderObject, PV_fragmentShaderSourceCode);
        
        // 4. compile the shader
        GLES32.glCompileShader(PV_fragmentShaderObject);
        
        // 5. do shader compilation error checking
        GLES32.glGetShaderiv(PV_fragmentShaderObject, GLES32.GL_COMPILE_STATUS, status, 0);
        
        if(status[0] == GLES32.GL_FALSE)
        {
            GLES32.glGetShaderiv(PV_fragmentShaderObject, GLES32.GL_INFO_LOG_LENGTH, infoLogLength, 0);
            
            if(infoLogLength[0] > 0)
            {
                szInfoLog = GLES32.glGetShaderInfoLog(PV_fragmentShaderObject);
                
                if(szInfoLog != null)
                {
                    System.out.println("AMC: PV Fragment Shader Compilation Log = " + szInfoLog);
                    
                    szInfoLog = null;
                }
            }
            
            uninitialize();
            System.exit(0);
        }
        
        // Link Per Vertex Shader
        
        // 1. create shaderProgramObject_PV
        shaderProgramObject_PV = GLES32.glCreateProgram();
        
        // 2. Attach shader objects to shaderProgramObject_PV
        GLES32.glAttachShader(shaderProgramObject_PV, PV_vertexShaderObject);
        GLES32.glAttachShader(shaderProgramObject_PV, PV_fragmentShaderObject);
        
        // Bind shader attribute at a certain index in shader to same index in host program
        GLES32.glBindAttribLocation(shaderProgramObject_PV, AMC_ATTRIBUTE_POSITION, "aPosition");
        GLES32.glBindAttribLocation(shaderProgramObject_PV, AMC_ATTRIBUTE_NORMAL, "aNormal");

        // 3. Link shader objects to shaderProgramObject_PV
        GLES32.glLinkProgram(shaderProgramObject_PV);
        
        // 4. check for link error log
        
        // re initialize
        status[0] = 0;
        infoLogLength[0] = 0;
        szInfoLog = null;
        
        GLES32.glGetProgramiv(shaderProgramObject_PV, GLES32.GL_LINK_STATUS, status, 0);
        
        if(status[0] == GLES32.GL_FALSE)
        {
            GLES32.glGetProgramiv(shaderProgramObject_PV, GLES32.GL_INFO_LOG_LENGTH, infoLogLength, 0);
            
            if(infoLogLength[0] > 0)
            {
                szInfoLog = GLES32.glGetProgramInfoLog(shaderProgramObject_PV);
                
                if(szInfoLog != null)
                {   
                    System.out.println("AMC: PV Shader Program Link Log = " + szInfoLog);

                    szInfoLog = null;
                }
            }
            
            uninitialize();
            return (-1);
        }
        
        // Get the required uniformed location from shader for PV
        modelMatrixUniform_PV = GLES32.glGetUniformLocation(shaderProgramObject_PV, "uMMatrix");
        viewMatrixUniform_PV = GLES32.glGetUniformLocation(shaderProgramObject_PV, "uVMatrix");
        projectionMatrixUniform_PV = GLES32.glGetUniformLocation(shaderProgramObject_PV, "uPMatrix");
        
        PV_lightPositionUniform = GLES32.glGetUniformLocation(shaderProgramObject_PV, "uLightPosition");
        PV_lightKeyPressedUniform = GLES32.glGetUniformLocation(shaderProgramObject_PV, "uLightKeyPressed");
        
        PV_laUniform = GLES32.glGetUniformLocation(shaderProgramObject_PV, "uLA");
        PV_ldUniform = GLES32.glGetUniformLocation(shaderProgramObject_PV, "uLD");
        PV_lsUniform = GLES32.glGetUniformLocation(shaderProgramObject_PV, "uLS");
        
        PV_kdUniform = GLES32.glGetUniformLocation(shaderProgramObject_PV, "uKD");
        PV_kaUniform = GLES32.glGetUniformLocation(shaderProgramObject_PV, "uKA");
        PV_ksUniform = GLES32.glGetUniformLocation(shaderProgramObject_PV, "uKS");

        PV_materialShininessUniform = GLES32.glGetUniformLocation(shaderProgramObject_PV, "uMaterialShininess");
        
        // re initialize for PF shader
        status[0] = 0;
        infoLogLength[0] = 0;
        szInfoLog = null;
        
        // 1. write shader source code for Per Fragment
        // lighting, textures, colors
        // highp = high precision, mediump, lowp, 
        final String fragmentShaderSourceCode = String.format
        (   
        "#version 320 es \n" +
        "precision highp float; \n" +
        "precision highp int; \n" +
        "out vec4 Fragcolor; \n" +
        
        "in vec3 out_transformedNormal; \n"+
        "in vec3 out_lightDirection; \n"+
        "in vec3 out_viewerVector; \n"+

        "uniform vec3 uLA; \n"+
        "uniform vec3 uLD; \n"+
        "uniform vec3 uLS; \n"+
        
        "uniform vec3 uKA; \n"+
        "uniform vec3 uKD; \n"+
        "uniform vec3 uKS; \n"+

        "uniform float uMaterialShininess; \n"+
        "uniform int uLightKeyPressed; \n"+

        "void main(void) \n" +

        "{ \n" +

            "vec3 phong_ads_light; \n"+
            
            "if (uLightKeyPressed == 2)\n"+
            "{"+
        
                "vec3 normalized_transformedNormal = normalize(out_transformedNormal); \n"+
                "vec3 normalized_lightDirection = normalize(out_lightDirection); \n"+
                "vec3 normalized_viewerVector = normalize(out_viewerVector); \n"+

                "vec3 ambientLight = uLA * uKA; \n"+
                
                "vec3 diffuseLight = uLD * uKD * max(dot(normalized_lightDirection, normalized_transformedNormal), 0.0); \n"+
                
                "vec3 reflectionVector = reflect(-normalized_lightDirection, normalized_transformedNormal); \n"+
                
                "vec3 viewerVector = normalize(-normalized_transformedNormal); \n"+
                
                "vec3 specularLight = uLS * uKS * pow(max(dot(reflectionVector, normalized_viewerVector), 0.0), uMaterialShininess); \n"+
                
                "phong_ads_light = ambientLight + diffuseLight + specularLight; \n"+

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
        
        // 1. create shaderProgramObject_PF
        shaderProgramObject_PF = GLES32.glCreateProgram();
        
        // 2. Attach shader objects to shaderProgramObject_PF
        GLES32.glAttachShader(shaderProgramObject_PF, vertexShaderObject);
        GLES32.glAttachShader(shaderProgramObject_PF, fragmentShaderObject);
        
        // Bind shader attribute at a certain index in shader to same index in host program
        // memory mapped
        // cpu 0 = gpu 0
        GLES32.glBindAttribLocation(shaderProgramObject_PF, AMC_ATTRIBUTE_POSITION, "aPosition");
        GLES32.glBindAttribLocation(shaderProgramObject_PF, AMC_ATTRIBUTE_NORMAL, "aNormal");

        // 3. Link shader objects to shaderProgramObject_PF
        GLES32.glLinkProgram(shaderProgramObject_PF);
        
        // 4. check for link error log
        
        // re initialize
        status[0] = 0;
        infoLogLength[0] = 0;
        szInfoLog = null;
        
        GLES32.glGetProgramiv(shaderProgramObject_PF, GLES32.GL_LINK_STATUS, status, 0);
        
        if(status[0] == GLES32.GL_FALSE)
        {
            GLES32.glGetProgramiv(shaderProgramObject_PF, GLES32.GL_INFO_LOG_LENGTH, infoLogLength, 0);
            
            if(infoLogLength[0] > 0)
            {
                szInfoLog = GLES32.glGetProgramInfoLog(shaderProgramObject_PF);
                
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
        modelMatrixUniform_PF = GLES32.glGetUniformLocation(shaderProgramObject_PF, "uMMatrix");
        viewMatrixUniform_PF = GLES32.glGetUniformLocation(shaderProgramObject_PF, "uVMatrix");
        projectionMatrixUniform_PF = GLES32.glGetUniformLocation(shaderProgramObject_PF, "uPMatrix");
        
        PF_lightPositionUniform = GLES32.glGetUniformLocation(shaderProgramObject_PF, "uLightPosition");
        PF_lightKeyPressedUniform = GLES32.glGetUniformLocation(shaderProgramObject_PF, "uLightKeyPressed");
        
        PF_laUniform = GLES32.glGetUniformLocation(shaderProgramObject_PF, "uLA");
        PF_ldUniform = GLES32.glGetUniformLocation(shaderProgramObject_PF, "uLD");
        PF_lsUniform = GLES32.glGetUniformLocation(shaderProgramObject_PF, "uLS");
        
        PF_kdUniform = GLES32.glGetUniformLocation(shaderProgramObject_PF, "uKD");
        PF_kaUniform = GLES32.glGetUniformLocation(shaderProgramObject_PF, "uKA");
        PF_ksUniform = GLES32.glGetUniformLocation(shaderProgramObject_PF, "uKS");

        PF_materialShininessUniform = GLES32.glGetUniformLocation(shaderProgramObject_PF, "uMaterialShininess");
        
        // provide vertex position, color, normal, texcoord, ...etc
        // no glbegin, glend, glvertex3f, 
        Sphere sphere=new Sphere();
        if(sphere == null)
        {
            System.out.println("AMC: Sphere creation failed");
            return (-1);
        }
        
        float sphere_vertices[]=new float[1146];
        float sphere_normals[]=new float[1146];
        float sphere_textures[]=new float[764];
        short sphere_elements[]=new short[2280];

        sphere.getSphereVertexData(sphere_vertices, sphere_normals, sphere_textures, sphere_elements);
        numElements = sphere.getNumberOfSphereElements();
        
        if(sphere_vertices == null || sphere_normals == null || sphere_elements == null)
        {
            System.out.println("AMC: Sphere data initialization failed");
            return (-1);
        }

        // vao
        GLES32.glGenVertexArrays(1,vao_sphere,0);
        GLES32.glBindVertexArray(vao_sphere[0]);
        
        // position vbo
        GLES32.glGenBuffers(1,vbo_sphere_position,0);
        GLES32.glBindBuffer(GLES32.GL_ARRAY_BUFFER,vbo_sphere_position[0]);
        
        ByteBuffer byteBuffer=ByteBuffer.allocateDirect(sphere_vertices.length * 4);
        byteBuffer.order(ByteOrder.nativeOrder());
        FloatBuffer verticesBuffer=byteBuffer.asFloatBuffer();
        verticesBuffer.put(sphere_vertices);
        verticesBuffer.position(0);
        
        GLES32.glBufferData(GLES32.GL_ARRAY_BUFFER,
                            sphere_vertices.length * 4,
                            verticesBuffer,
                            GLES32.GL_STATIC_DRAW);
        
        GLES32.glVertexAttribPointer(AMC_ATTRIBUTE_POSITION,
                                     3,
                                     GLES32.GL_FLOAT,
                                     false,0,0);
        
        GLES32.glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
        
        GLES32.glBindBuffer(GLES32.GL_ARRAY_BUFFER,0);
        
        // normal vbo
        GLES32.glGenBuffers(1,vbo_sphere_normal,0);
        GLES32.glBindBuffer(GLES32.GL_ARRAY_BUFFER,vbo_sphere_normal[0]);
        
        byteBuffer=ByteBuffer.allocateDirect(sphere_normals.length * 4);
        byteBuffer.order(ByteOrder.nativeOrder());
        FloatBuffer normalsBuffer=byteBuffer.asFloatBuffer();
        normalsBuffer.put(sphere_normals);
        normalsBuffer.position(0);
        
        GLES32.glBufferData(GLES32.GL_ARRAY_BUFFER,
                            sphere_normals.length * 4,
                            normalsBuffer,
                            GLES32.GL_STATIC_DRAW);
        
        GLES32.glVertexAttribPointer(AMC_ATTRIBUTE_NORMAL,
                                     3,
                                     GLES32.GL_FLOAT,
                                     false,0,0);
        
        GLES32.glEnableVertexAttribArray(AMC_ATTRIBUTE_NORMAL);
        
        GLES32.glBindBuffer(GLES32.GL_ARRAY_BUFFER,0);
        
        // element vbo
        GLES32.glGenBuffers(1,vbo_sphere_element,0);
        GLES32.glBindBuffer(GLES32.GL_ELEMENT_ARRAY_BUFFER,vbo_sphere_element[0]);
        
        byteBuffer=ByteBuffer.allocateDirect(sphere_elements.length * 2);
        byteBuffer.order(ByteOrder.nativeOrder());
        ShortBuffer elementsBuffer=byteBuffer.asShortBuffer();
        elementsBuffer.put(sphere_elements);
        elementsBuffer.position(0);
        
        GLES32.glBufferData(GLES32.GL_ELEMENT_ARRAY_BUFFER,
                            sphere_elements.length * 2,
                            elementsBuffer,
                            GLES32.GL_STATIC_DRAW);
        
        GLES32.glBindBuffer(GLES32.GL_ELEMENT_ARRAY_BUFFER,0);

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

        // Select shader program based on lighting mode
        int shaderProgramObject = 0;
        int modelMatrixUniform = 0;
        int viewMatrixUniform = 0;
        int projectionMatrixUniform = 0;
        
        switch(lightingMode)
        {
            case 0:
                // No Light - use Per Fragment shader but with no light
                shaderProgramObject = shaderProgramObject_PF;
                modelMatrixUniform = modelMatrixUniform_PF;
                viewMatrixUniform = viewMatrixUniform_PF;
                projectionMatrixUniform = projectionMatrixUniform_PF;
                break;
            case 1:
                // Per Vertex Light
                shaderProgramObject = shaderProgramObject_PV;
                modelMatrixUniform = modelMatrixUniform_PV;
                viewMatrixUniform = viewMatrixUniform_PV;
                projectionMatrixUniform = projectionMatrixUniform_PV;
                break;
            case 2:
                // Per Fragment Light
                shaderProgramObject = shaderProgramObject_PF;
                modelMatrixUniform = modelMatrixUniform_PF;
                viewMatrixUniform = viewMatrixUniform_PF;
                projectionMatrixUniform = projectionMatrixUniform_PF;
                break;
        }

        // Load
        // Use selected shader program
        GLES32.glUseProgram(shaderProgramObject);
        
        // code
        // transformations
        
        // glloadidentity in display
        // 1. Create the Model-View Matrix and apply translation
        Matrix.setIdentityM(modelMatrix, 0);
        Matrix.setIdentityM(viewMatrix, 0);
        Matrix.translateM(modelMatrix, 0, 0.0f, 0.0f, -1.7f); // Translate on the Z-axis

        // NOTE: For multiple transformations, the multiplication order matters:
        // modelViewMatrix = translate_matrix * rotate_matrix * scale_matrix;
        
        // order is imp in matrix multiplication
        // 4. Combine the Projection and Model-View matrices
        //Matrix.multiplyMM(modelViewProjectionMatrix, 0, perspectiveProjectionMatrix, 0, modelMatrix, 0);
        
        // send this matrix to the vertex shader in uniform
        GLES32.glUniformMatrix4fv(modelMatrixUniform, 1, false, modelMatrix, 0);
        GLES32.glUniformMatrix4fv(viewMatrixUniform, 1, false, viewMatrix, 0);
        GLES32.glUniformMatrix4fv(projectionMatrixUniform, 1, false, perspectiveProjectionMatrix, 0);
        
        if(lightingMode > 0)
        {
            // if 1 in shader then light
            // Create direct buffers for better GPU performance
            ByteBuffer lpByteBuffer = ByteBuffer.allocateDirect(lightPosition.length * 4);
            lpByteBuffer.order(ByteOrder.nativeOrder());
            FloatBuffer lightPositionBuffer = lpByteBuffer.asFloatBuffer();
            lightPositionBuffer.put(lightPosition);
            lightPositionBuffer.position(0);
            
            // Extract first 3 components for vec3 (ignore alpha)
            float[] laVec3 = {lightAmbient[0], lightAmbient[1], lightAmbient[2]};
            ByteBuffer laByteBuffer = ByteBuffer.allocateDirect(3 * 4);
            laByteBuffer.order(ByteOrder.nativeOrder());
            FloatBuffer laBuffer = laByteBuffer.asFloatBuffer();
            laBuffer.put(laVec3);
            laBuffer.position(0);
            
            // Extract first 3 components for vec3 (ignore alpha)
            float[] ldVec3 = {lightDiffuse[0], lightDiffuse[1], lightDiffuse[2]};
            ByteBuffer ldByteBuffer = ByteBuffer.allocateDirect(3 * 4);
            ldByteBuffer.order(ByteOrder.nativeOrder());
            FloatBuffer ldBuffer = ldByteBuffer.asFloatBuffer();
            ldBuffer.put(ldVec3);
            ldBuffer.position(0);
            
            float[] lsVec3 = {lightSpecular[0], lightSpecular[1], lightSpecular[2]};
            ByteBuffer lsByteBuffer = ByteBuffer.allocateDirect(3 * 4);
            lsByteBuffer.order(ByteOrder.nativeOrder());
            FloatBuffer lsBuffer = lsByteBuffer.asFloatBuffer();
            lsBuffer.put(lsVec3);
            lsBuffer.position(0);
            
            float[] kdVec3 = {materialDiffuse[0], materialDiffuse[1], materialDiffuse[2]};
            ByteBuffer kdByteBuffer = ByteBuffer.allocateDirect(3 * 4);
            kdByteBuffer.order(ByteOrder.nativeOrder());
            FloatBuffer kdBuffer = kdByteBuffer.asFloatBuffer();
            kdBuffer.put(kdVec3);
            kdBuffer.position(0);
            
            float[] kaVec3 = {materialAmbient[0], materialAmbient[1], materialAmbient[2]};
            ByteBuffer kaByteBuffer = ByteBuffer.allocateDirect(3 * 4);
            kaByteBuffer.order(ByteOrder.nativeOrder());
            FloatBuffer kaBuffer = kaByteBuffer.asFloatBuffer();
            kaBuffer.put(kaVec3);
            kaBuffer.position(0);
            
            float[] ksVec3 = {materialSpecular[0], materialSpecular[1], materialSpecular[2]};
            ByteBuffer ksByteBuffer = ByteBuffer.allocateDirect(3 * 4);
            ksByteBuffer.order(ByteOrder.nativeOrder());
            FloatBuffer ksBuffer = ksByteBuffer.asFloatBuffer();
            ksBuffer.put(ksVec3);
            ksBuffer.position(0);
            
            float[] msVec3 = {materialShininess};
            ByteBuffer msByteBuffer = ByteBuffer.allocateDirect(1 * 4);
            msByteBuffer.order(ByteOrder.nativeOrder());
            FloatBuffer msBuffer = msByteBuffer.asFloatBuffer();
            msBuffer.put(msVec3);
            msBuffer.position(0);
            
            // Set uniforms based on lighting mode
            int lightKeyValue = lightingMode;  // 1 for PV, 2 for PF
            
            if(lightingMode == 1)
            {
                // Per Vertex Lighting
                GLES32.glUniform4fv(PV_lightPositionUniform, 1, lightPositionBuffer);
                GLES32.glUniform3fv(PV_laUniform, 1, laBuffer);
                GLES32.glUniform3fv(PV_ldUniform, 1, ldBuffer);
                GLES32.glUniform3fv(PV_lsUniform, 1, lsBuffer);

                GLES32.glUniform3fv(PV_kdUniform, 1, kdBuffer);
                GLES32.glUniform3fv(PV_kaUniform, 1, kaBuffer);
                GLES32.glUniform3fv(PV_ksUniform, 1, ksBuffer);
                GLES32.glUniform1f(PV_materialShininessUniform, materialShininess);
            
                GLES32.glUniform1i(PV_lightKeyPressedUniform, 1);
            }
            else if(lightingMode == 2)
            {
                // Per Fragment Lighting
                GLES32.glUniform4fv(PF_lightPositionUniform, 1, lightPositionBuffer);
                GLES32.glUniform3fv(PF_laUniform, 1, laBuffer);
                GLES32.glUniform3fv(PF_ldUniform, 1, ldBuffer);
                GLES32.glUniform3fv(PF_lsUniform, 1, lsBuffer);

                GLES32.glUniform3fv(PF_kdUniform, 1, kdBuffer);
                GLES32.glUniform3fv(PF_kaUniform, 1, kaBuffer);
                GLES32.glUniform3fv(PF_ksUniform, 1, ksBuffer);
                GLES32.glUniform1f(PF_materialShininessUniform, materialShininess);
            
                GLES32.glUniform1i(PF_lightKeyPressedUniform, 2);
            }
        }
        else
        {
            // No light in shader (mode 0)
            GLES32.glUniform1i(PF_lightKeyPressedUniform, 0);
        }

        // bind vao
        GLES32.glBindVertexArray(vao_sphere[0]);
        
        // *** draw, either by glDrawTriangles() or glDrawArrays() or glDrawElements()
        GLES32.glBindBuffer(GLES32.GL_ELEMENT_ARRAY_BUFFER, vbo_sphere_element[0]);
        GLES32.glDrawElements(GLES32.GL_TRIANGLES, numElements, GLES32.GL_UNSIGNED_SHORT, 0);
        
        // unbind vao
        GLES32.glBindVertexArray(0);

        // Unload
        // Un-use shaderProgramObject_PF
        GLES32.glUseProgram(0);

        requestRender();  // Force redraw
    }

    private void update()
    {
        // code
        
    }

    private void uninitialize()
    {
    
        // code
        
        // destroy vao
        if(vao_sphere[0] != 0)
        {
            GLES32.glDeleteVertexArrays(1, vao_sphere, 0);
            vao_sphere[0]=0;
        }
        
        // destroy position vbo
        if(vbo_sphere_position[0] != 0)
        {
            GLES32.glDeleteBuffers(1, vbo_sphere_position, 0);
            vbo_sphere_position[0]=0;
        }
        
        // destroy normal vbo
        if(vbo_sphere_normal[0] != 0)
        {
            GLES32.glDeleteBuffers(1, vbo_sphere_normal, 0);
            vbo_sphere_normal[0]=0;
        }
        
        // destroy element vbo
        if(vbo_sphere_element[0] != 0)
        {
            GLES32.glDeleteBuffers(1, vbo_sphere_element, 0);
            vbo_sphere_element[0]=0;
        }

        // Detach and Delete shaderProgramObject_PV and shaderobjects
        if(shaderProgramObject_PV > 0)
        {
            GLES32.glUseProgram(shaderProgramObject_PV);
            
            int numShaders[] = new int[1];
            
            // Get number of shaders
            GLES32.glGetProgramiv(shaderProgramObject_PV, GLES32.GL_ATTACHED_SHADERS, numShaders, 0);
            
            if(numShaders[0] > 0)
            {
                // create an array to hold shader objects
                int[] pShaders = new int[numShaders[0]];
                
                if(pShaders != null)
                {
                    // get shader objects
                    int[] count = new int[1];
                    GLES32.glGetAttachedShaders(shaderProgramObject_PV, numShaders[0], count, 0, pShaders, 0);
                    
                    // loop for shaders, detach, delete
                    for(int i = 0; i < numShaders[0]; i++)
                    {
                        GLES32.glDetachShader(shaderProgramObject_PV, pShaders[i]);
                        GLES32.glDeleteShader(pShaders[i]);
                        pShaders[i] = 0;
                    }
                }
            }
            
            // delete
            GLES32.glUseProgram(0);
            GLES32.glDeleteProgram(shaderProgramObject_PV);
            shaderProgramObject_PV = 0;
        }

        // Detach and Delete shaderProgramObject_PF and shaderobjects
        // Generic for all shaders any no. and type
        if(shaderProgramObject_PF > 0)
        {
            GLES32.glUseProgram(shaderProgramObject_PF);
            
            int numShaders[] = new int[1];
            
            // Get number of shaders
            GLES32.glGetProgramiv(shaderProgramObject_PF, GLES32.GL_ATTACHED_SHADERS, numShaders, 0);
            
            if(numShaders[0] > 0)
            {
                // create an array to hold shader objects
                int[] pShaders = new int[numShaders[0]];
                
                if(pShaders != null)
                {
                    // get shader objects
                    int[] count = new int[1];
                    GLES32.glGetAttachedShaders(shaderProgramObject_PF, numShaders[0], count, 0, pShaders, 0);
                    
                    // loop for shaders, detach, delete
                    for(int i = 0; i < numShaders[0]; i++)
                    {
                        GLES32.glDetachShader(shaderProgramObject_PF, pShaders[i]);
                        GLES32.glDeleteShader(pShaders[i]);
                        pShaders[i] = 0;
                    }
                }
            }
            
            // delete
            GLES32.glUseProgram(0);
            GLES32.glDeleteProgram(shaderProgramObject_PF);
            shaderProgramObject_PF = 0;
        }

    }

}
