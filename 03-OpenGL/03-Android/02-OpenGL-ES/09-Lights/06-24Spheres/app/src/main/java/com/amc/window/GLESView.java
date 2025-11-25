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
    private int[] vao_sphere = new int[1];
    private int[] vbo_sphere_position = new int[1];
    private int[] vbo_sphere_normal = new int[1];
    private int[] vbo_sphere_element = new int[1];

    int numElements;

    // Lights
    private int laUniform = 0;   // light ambient
    private int ldUniform = 0;   // light diffused
    private int lsUniform = 0;   // light specular
    private int lightPositionUniform = 0;

    // Materials
    private int kaUniform = 0;   // material ambient
    private int kdUniform = 0;   // material diffused
    private int ksUniform = 0;   // material specular
    private int materialShininessUniform = 0;
    private int lightKeyPressedUniform = 0;

    // Lights
    private float lightAmbient[] = {0.0f, 0.0f, 0.0f, 1.0f};	// no light
    private float lightDiffuse[] = {1.0f, 1.0f, 1.0f, 1.0f};	// white light
    private float lightSpecular[] = {1.0f, 1.0f, 1.0f, 1.0f};	// white light
    private float lightPosition[] = {0.0f, 0.0f, 100.0f, 1.0f};	// x,y,z,w

    // Light rotation angles
    private float angleForXRotation = 0.0f;
    private float angleForYRotation = 0.0f;
    private float angleForZRotation = 0.0f;
    private int rotationAxis = 0;  // 0 = default (no rotation), 1 = X, 2 = Y, 3 = Z

    // Material structure
    private static class Material {
        float[] Ka;  // ambient
        float[] Kd;  // diffuse
        float[] Ks;  // specular
        float shininess;

        Material(float[] ka, float[] kd, float[] ks, float sh) {
            Ka = ka;
            Kd = kd;
            Ks = ks;
            shininess = sh;
        }
    }

    // 24 materials array
    private Material[] materials = new Material[24];

    // Screen dimensions
    private float screenWidth = 800.0f;
    private float screenHeight = 600.0f;

    // Constructor to initialize the TextView and GestureDetector
    public GLESView(Context _context)
    {
        super(_context);
        
        context = _context; // convention for openCV and OpenGLES

        // Initialize 24 materials
        initializeMaterials();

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

    private void initializeMaterials() {
        // Column 1: Emerald, Jade, Obsidian, Pearl, Ruby, Turquoise
        materials[0] = new Material(new float[]{0.0215f, 0.1745f, 0.0215f}, new float[]{0.07568f, 0.61424f, 0.07568f}, new float[]{0.633f, 0.727811f, 0.633f}, 0.6f * 128);
        materials[1] = new Material(new float[]{0.135f, 0.2225f, 0.1575f}, new float[]{0.54f, 0.89f, 0.63f}, new float[]{0.316228f, 0.316228f, 0.316228f}, 0.1f * 128);
        materials[2] = new Material(new float[]{0.05375f, 0.05f, 0.06625f}, new float[]{0.18275f, 0.17f, 0.22525f}, new float[]{0.332741f, 0.328634f, 0.346435f}, 0.3f * 128);
        materials[3] = new Material(new float[]{0.25f, 0.20725f, 0.20725f}, new float[]{1.0f, 0.829f, 0.829f}, new float[]{0.296648f, 0.296648f, 0.296648f}, 0.088f * 128);
        materials[4] = new Material(new float[]{0.1745f, 0.01175f, 0.01175f}, new float[]{0.61424f, 0.04136f, 0.04136f}, new float[]{0.727811f, 0.626959f, 0.626959f}, 0.6f * 128);
        materials[5] = new Material(new float[]{0.1f, 0.18725f, 0.1745f}, new float[]{0.396f, 0.74151f, 0.69102f}, new float[]{0.297254f, 0.30829f, 0.306678f}, 0.1f * 128);

        // Column 2: Brass, Bronze, Chrome, Copper, Gold, Silver
        materials[6] = new Material(new float[]{0.329412f, 0.223529f, 0.027451f}, new float[]{0.780392f, 0.568627f, 0.113725f}, new float[]{0.992157f, 0.941176f, 0.807843f}, 0.21794872f * 128);
        materials[7] = new Material(new float[]{0.2125f, 0.1275f, 0.054f}, new float[]{0.714f, 0.4284f, 0.18144f}, new float[]{0.393548f, 0.271906f, 0.166721f}, 0.2f * 128);
        materials[8] = new Material(new float[]{0.25f, 0.25f, 0.25f}, new float[]{0.4f, 0.4f, 0.4f}, new float[]{0.774597f, 0.774597f, 0.774597f}, 0.6f * 128);
        materials[9] = new Material(new float[]{0.19125f, 0.0735f, 0.0225f}, new float[]{0.7038f, 0.27048f, 0.0828f}, new float[]{0.256777f, 0.137622f, 0.086014f}, 0.1f * 128);
        materials[10] = new Material(new float[]{0.24725f, 0.1995f, 0.0745f}, new float[]{0.75164f, 0.60648f, 0.22648f}, new float[]{0.628281f, 0.555802f, 0.366065f}, 0.4f * 128);
        materials[11] = new Material(new float[]{0.19225f, 0.19225f, 0.19225f}, new float[]{0.50754f, 0.50754f, 0.50754f}, new float[]{0.508273f, 0.508273f, 0.508273f}, 0.4f * 128);

        // Column 3: Black plastic, Cyan plastic, Green plastic, Red plastic, White plastic, Yellow plastic
        materials[12] = new Material(new float[]{0.0f, 0.0f, 0.0f}, new float[]{0.01f, 0.01f, 0.01f}, new float[]{0.50f, 0.50f, 0.50f}, 0.25f * 128);
        materials[13] = new Material(new float[]{0.0f, 0.1f, 0.06f}, new float[]{0.0f, 0.50980392f, 0.50980392f}, new float[]{0.50196078f, 0.50196078f, 0.50196078f}, 0.25f * 128);
        materials[14] = new Material(new float[]{0.0f, 0.0f, 0.0f}, new float[]{0.1f, 0.35f, 0.1f}, new float[]{0.45f, 0.55f, 0.45f}, 0.25f * 128);
        materials[15] = new Material(new float[]{0.0f, 0.0f, 0.0f}, new float[]{0.5f, 0.0f, 0.0f}, new float[]{0.7f, 0.6f, 0.6f}, 0.25f * 128);
        materials[16] = new Material(new float[]{0.0f, 0.0f, 0.0f}, new float[]{0.55f, 0.55f, 0.55f}, new float[]{0.70f, 0.70f, 0.70f}, 0.25f * 128);
        materials[17] = new Material(new float[]{0.0f, 0.0f, 0.0f}, new float[]{0.5f, 0.5f, 0.0f}, new float[]{0.60f, 0.60f, 0.50f}, 0.25f * 128);

        // Column 4: Black rubber, Cyan rubber, Green rubber, Red rubber, White rubber, Yellow rubber
        materials[18] = new Material(new float[]{0.02f, 0.02f, 0.02f}, new float[]{0.01f, 0.01f, 0.01f}, new float[]{0.4f, 0.4f, 0.4f}, 0.078125f * 128);
        materials[19] = new Material(new float[]{0.0f, 0.05f, 0.05f}, new float[]{0.4f, 0.5f, 0.5f}, new float[]{0.04f, 0.7f, 0.7f}, 0.078125f * 128);
        materials[20] = new Material(new float[]{0.0f, 0.05f, 0.0f}, new float[]{0.4f, 0.5f, 0.4f}, new float[]{0.04f, 0.7f, 0.04f}, 0.078125f * 128);
        materials[21] = new Material(new float[]{0.05f, 0.0f, 0.0f}, new float[]{0.5f, 0.4f, 0.4f}, new float[]{0.7f, 0.04f, 0.04f}, 0.078125f * 128);
        materials[22] = new Material(new float[]{0.05f, 0.05f, 0.05f}, new float[]{0.5f, 0.5f, 0.5f}, new float[]{0.7f, 0.7f, 0.7f}, 0.078125f * 128);
        materials[23] = new Material(new float[]{0.05f, 0.05f, 0.0f}, new float[]{0.5f, 0.5f, 0.4f}, new float[]{0.7f, 0.7f, 0.04f}, 0.078125f * 128);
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
        // Cycle through rotation axes: default -> X -> Y -> Z -> default
        rotationAxis = (rotationAxis + 1) % 4;
        
        // Reset all angles when switching axis
        angleForXRotation = 0.0f;
        angleForYRotation = 0.0f;
        angleForZRotation = 0.0f;
        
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
            
            "if (uLightKeyPressed == 1)\n"+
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
            
            "if (uLightKeyPressed == 1)\n"+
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
        
        lightPositionUniform = GLES32.glGetUniformLocation(shaderProgramObject, "uLightPosition");
        lightKeyPressedUniform = GLES32.glGetUniformLocation(shaderProgramObject, "uLightKeyPressed");
        
        laUniform = GLES32.glGetUniformLocation(shaderProgramObject, "uLA");
        ldUniform = GLES32.glGetUniformLocation(shaderProgramObject, "uLD");
        lsUniform = GLES32.glGetUniformLocation(shaderProgramObject, "uLS");
        
        kdUniform = GLES32.glGetUniformLocation(shaderProgramObject, "uKD");
        kaUniform = GLES32.glGetUniformLocation(shaderProgramObject, "uKA");
        ksUniform = GLES32.glGetUniformLocation(shaderProgramObject, "uKS");

        materialShininessUniform = GLES32.glGetUniformLocation(shaderProgramObject, "uMaterialShininess");
        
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
        GLES32.glClearColor(0.25f, 0.25f, 0.25f, 1.0f);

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

        // Store screen dimensions for viewport calculations
        screenWidth = (float)width;
        screenHeight = (float)height;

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
        
        // Create view matrix - simple translation for viewport approach
        Matrix.setIdentityM(viewMatrix, 0);
        Matrix.translateM(viewMatrix, 0, 0.0f, 0.0f, -2.0f);

        // Update light position based on rotation axis
        float radius = 100.0f;
        float angleRad;
        
        if(rotationAxis == 1) // Rotate around X axis
        {
            angleRad = angleForXRotation * (float)Math.PI / 180.0f;
            lightPosition[0] = 0.0f;
            lightPosition[1] = radius * (float)Math.cos(angleRad); // Y
            lightPosition[2] = radius * (float)Math.sin(angleRad); // Z
            lightPosition[3] = 1.0f;
        }
        else if(rotationAxis == 2) // Rotate around Y axis
        {
            angleRad = angleForYRotation * (float)Math.PI / 180.0f;
            lightPosition[0] = radius * (float)Math.sin(angleRad); // X
            lightPosition[1] = 0.0f;
            lightPosition[2] = radius * (float)Math.cos(angleRad); // Z
            lightPosition[3] = 1.0f;
        }
        else if(rotationAxis == 3) // Rotate around Z axis
        {
            angleRad = angleForZRotation * (float)Math.PI / 180.0f;
            lightPosition[0] = radius * (float)Math.cos(angleRad); // X
            lightPosition[1] = radius * (float)Math.sin(angleRad); // Y
            lightPosition[2] = 0.0f;
            lightPosition[3] = 1.0f;
        }
        else // rotationAxis == 0: default position (no rotation)
        {
            lightPosition[0] = 0.0f;
            lightPosition[1] = 0.0f;
            lightPosition[2] = 100.0f;
            lightPosition[3] = 1.0f;
        }

        // Set light uniforms (same for all spheres) - Light always on
        ByteBuffer lpByteBuffer = ByteBuffer.allocateDirect(lightPosition.length * 4);
        lpByteBuffer.order(ByteOrder.nativeOrder());
        FloatBuffer lightPositionBuffer = lpByteBuffer.asFloatBuffer();
        lightPositionBuffer.put(lightPosition);
        lightPositionBuffer.position(0);
        
        float[] laVec3 = {lightAmbient[0], lightAmbient[1], lightAmbient[2]};
        ByteBuffer laByteBuffer = ByteBuffer.allocateDirect(3 * 4);
        laByteBuffer.order(ByteOrder.nativeOrder());
        FloatBuffer laBuffer = laByteBuffer.asFloatBuffer();
        laBuffer.put(laVec3);
        laBuffer.position(0);
        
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
        
        GLES32.glUniform4fv(lightPositionUniform, 1, lightPositionBuffer);
        GLES32.glUniform3fv(laUniform, 1, laBuffer);
        GLES32.glUniform3fv(ldUniform, 1, ldBuffer);
        GLES32.glUniform3fv(lsUniform, 1, lsBuffer);
        GLES32.glUniform1i(lightKeyPressedUniform, 1);  // Light always on

        // Bind VAO once for all spheres
        GLES32.glBindVertexArray(vao_sphere[0]);
        GLES32.glBindBuffer(GLES32.GL_ELEMENT_ARRAY_BUFFER, vbo_sphere_element[0]);

        // Draw 24 spheres using viewports (6 rows x 4 columns)
        for(int i = 0; i < 24; i++)
        {
            // Calculate position based on column and row
            int col = i / 6;  // 0, 1, 2, 3 (columns)
            int row = i % 6;  // 0, 1, 2, 3, 4, 5 (rows)
            
            // Calculate viewport position
            // 4 columns: width/4 spacing
            // 6 rows: height/6 spacing
            int vpX = (int)(col * screenWidth / 4.0f);
            int vpY = (int)(screenHeight - ((row + 1) * screenHeight / 6.0f));
            int vpWidth = (int)(screenWidth / 6.0f);
            int vpHeight = (int)(screenHeight / 6.0f);
            
            // Set viewport for this sphere
            GLES32.glViewport(vpX, vpY, vpWidth, vpHeight);
            
            // Simple model matrix - just at origin since viewport handles positioning
            Matrix.setIdentityM(modelMatrix, 0);
            
            // Set matrix uniforms
            GLES32.glUniformMatrix4fv(modelMatrixUniform, 1, false, modelMatrix, 0);
            GLES32.glUniformMatrix4fv(viewMatrixUniform, 1, false, viewMatrix, 0);
            GLES32.glUniformMatrix4fv(projectionMatrixUniform, 1, false, perspectiveProjectionMatrix, 0);
            
            // Set material uniforms for this sphere
            ByteBuffer kaByteBuffer = ByteBuffer.allocateDirect(3 * 4);
            kaByteBuffer.order(ByteOrder.nativeOrder());
            FloatBuffer kaBuffer = kaByteBuffer.asFloatBuffer();
            kaBuffer.put(materials[i].Ka);
            kaBuffer.position(0);
            
            ByteBuffer kdByteBuffer = ByteBuffer.allocateDirect(3 * 4);
            kdByteBuffer.order(ByteOrder.nativeOrder());
            FloatBuffer kdBuffer = kdByteBuffer.asFloatBuffer();
            kdBuffer.put(materials[i].Kd);
            kdBuffer.position(0);
            
            ByteBuffer ksByteBuffer = ByteBuffer.allocateDirect(3 * 4);
            ksByteBuffer.order(ByteOrder.nativeOrder());
            FloatBuffer ksBuffer = ksByteBuffer.asFloatBuffer();
            ksBuffer.put(materials[i].Ks);
            ksBuffer.position(0);
            
            GLES32.glUniform3fv(kaUniform, 1, kaBuffer);
            GLES32.glUniform3fv(kdUniform, 1, kdBuffer);
            GLES32.glUniform3fv(ksUniform, 1, ksBuffer);
            GLES32.glUniform1f(materialShininessUniform, materials[i].shininess);
            
            // Draw this sphere
            GLES32.glDrawElements(GLES32.GL_TRIANGLES, numElements, GLES32.GL_UNSIGNED_SHORT, 0);
        }

        // Unbind VAO
        GLES32.glBindVertexArray(0);

        // Unload
        // Un-use shaderProgramObject
        GLES32.glUseProgram(0);

        requestRender();  // Force redraw
    }

    private void update()
    {
        // Update only the active rotation based on rotationAxis
        if(rotationAxis == 1) // X rotation
        {
            angleForXRotation += 1.0f;
            if(angleForXRotation >= 360.0f)
            {
                angleForXRotation -= 360.0f;
            }
        }
        else if(rotationAxis == 2) // Y rotation
        {
            angleForYRotation += 1.0f;
            if(angleForYRotation >= 360.0f)
            {
                angleForYRotation -= 360.0f;
            }
        }
        else if(rotationAxis == 3) // Z rotation
        {
            angleForZRotation += 1.0f;
            if(angleForZRotation >= 360.0f)
            {
                angleForZRotation -= 360.0f;
            }
        }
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
