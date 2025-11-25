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
    private final static int AMC_ATTRIBUTE_TEXCOORD = 2;
    
    private Context context;    // for real world
    private GestureDetector gestureDetector;
    
    // shader related variables
    // no enum and GLuint, unsigned int in java
    private int shaderProgramObject_sphere = 0;
    private int shaderProgramObject_cube = 0;
    
    // Sphere uniforms
    private int modelMatrixUniform_sphere = 0;
    private int viewMatrixUniform_sphere = 0;
    private int projectionMatrixUniform_sphere = 0;
    
    // Cube uniforms
    private int mvpMatrixUniform_cube = 0;
    private int textureSamplerUniform_cube = 0;

    private float perspectiveProjectionMatrix[] = new float[16];
    private float perspectiveProjectionMatrix_sphere[] = new float[16];

    // Fields
    private int[] vao_sphere = new int[1];
    private int[] vbo_sphere_position = new int[1];
    private int[] vbo_sphere_normal = new int[1];
    private int[] vbo_sphere_element = new int[1];

    int numElements;
    
    // Cube Fields
    private int[] vao_cube = new int[1];
    private int[] vbo_cube_position = new int[1];
    private int[] vbo_cube_texture = new int[1];
    
    // FBO Fields
    private static final int FBO_WIDTH = 512;
    private static final int FBO_HEIGHT = 512;
    private int[] FBO = new int[1];
    private int[] RBO = new int[1];
    private int[] fboTexture = new int[1];
    private boolean fboCreated = false;
    
    // Window dimensions
    private int windowWidth = 0;
    private int windowHeight = 0;
    
    // Rotation angles
    private float angleCube = 0.0f;
    private float angleLight = 0.0f;

    // Lights - Three Lights for Per-Fragment Lighting
    // Light 0 (Red)
    private int laUniform0 = 0;
    private int ldUniform0 = 0;
    private int lsUniform0 = 0;
    private int lightPositionUniform0 = 0;
    
    // Light 1 (Green)
    private int laUniform1 = 0;
    private int ldUniform1 = 0;
    private int lsUniform1 = 0;
    private int lightPositionUniform1 = 0;
    
    // Light 2 (Blue)
    private int laUniform2 = 0;
    private int ldUniform2 = 0;
    private int lsUniform2 = 0;
    private int lightPositionUniform2 = 0;

    // Materials
    private int kaUniform = 0;   // material ambient
    private int kdUniform = 0;   // material diffused
    private int ksUniform = 0;   // material specular
    private int materialShininessUniform = 0;
    private int lightKeyPressedUniform = 0;

    // Light 0 (Red) - rotates around X-axis
    private float lightAmbient0[] = {0.0f, 0.0f, 0.0f, 1.0f};
    private float lightDiffuse0[] = {1.0f, 0.0f, 0.0f, 1.0f};	// red light
    private float lightSpecular0[] = {1.0f, 0.0f, 0.0f, 1.0f};	// red light
    private float lightPosition0[] = {0.0f, 100.0f, 0.0f, 1.0f};	// x,y,z,w

    // Light 1 (Green) - rotates around Y-axis
    private float lightAmbient1[] = {0.0f, 0.0f, 0.0f, 1.0f};
    private float lightDiffuse1[] = {0.0f, 1.0f, 0.0f, 1.0f};	// green light
    private float lightSpecular1[] = {0.0f, 1.0f, 0.0f, 1.0f};	// green light
    private float lightPosition1[] = {100.0f, 0.0f, 0.0f, 1.0f};	// x,y,z,w

    // Light 2 (Blue) - rotates around Z-axis
    private float lightAmbient2[] = {0.0f, 0.0f, 0.0f, 1.0f};
    private float lightDiffuse2[] = {0.0f, 0.0f, 1.0f, 1.0f};	// blue light
    private float lightSpecular2[] = {0.0f, 0.0f, 1.0f, 1.0f};	// blue light
    private float lightPosition2[] = {0.0f, 0.0f, 100.0f, 1.0f};	// x,y,z,w

    // Materials
    private float materialAmbient[] = {0.0f, 0.0f, 0.0f, 1.0f};
    private float materialDiffuse[] = {1.0f, 1.0f, 1.0f, 1.0f};	// white color of object
    private float materialSpecular[] = {1.0f, 1.0f, 1.0f, 1.0f};	// white
    private float materialShininess = 50.0f;

    // Light angles for rotation
    private float lightAngle0 = 0.0f;
    private float lightAngle1 = 0.0f;
    private float lightAngle2 = 0.0f;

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
        
        // Vertex Shader - Per Fragment Lighting with Three Lights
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
        
        "uniform vec4 uLightPosition0; \n"+
        "uniform vec4 uLightPosition1; \n"+
        "uniform vec4 uLightPosition2; \n"+
        "uniform int uLightKeyPressed; \n"+

        "out vec3 out_transformedNormal; \n"+
        "out vec3 out_lightDirection0; \n"+
        "out vec3 out_lightDirection1; \n"+
        "out vec3 out_lightDirection2; \n"+
        "out vec3 out_viewerVector; \n"+

        "void main(void)\n"+
        
        "{\n"+
        
            "gl_Position = uPMatrix * uVMatrix * uMMatrix * aPosition; \n"+
            
            "if (uLightKeyPressed == 1)\n"+
            "{"+
                "vec4 eyeCoordinates = uVMatrix * uMMatrix * aPosition; \n"+
                
                "mat3 normalMatrix = mat3(uVMatrix * uMMatrix); \n"+
                
                "out_transformedNormal = (normalMatrix * aNormal); \n"+
                
                "out_lightDirection0 = (vec3(uLightPosition0 - eyeCoordinates)); \n"+
                "out_lightDirection1 = (vec3(uLightPosition1 - eyeCoordinates)); \n"+
                "out_lightDirection2 = (vec3(uLightPosition2 - eyeCoordinates)); \n"+
                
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
        
        // Fragment Shader - Per Fragment Lighting with Three Lights
        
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
        "in vec3 out_lightDirection0; \n"+
        "in vec3 out_lightDirection1; \n"+
        "in vec3 out_lightDirection2; \n"+
        "in vec3 out_viewerVector; \n"+

        "uniform vec3 uLA0; \n"+
        "uniform vec3 uLD0; \n"+
        "uniform vec3 uLS0; \n"+
        
        "uniform vec3 uLA1; \n"+
        "uniform vec3 uLD1; \n"+
        "uniform vec3 uLS1; \n"+
        
        "uniform vec3 uLA2; \n"+
        "uniform vec3 uLD2; \n"+
        "uniform vec3 uLS2; \n"+
        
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
                "vec3 normalized_lightDirection0 = normalize(out_lightDirection0); \n"+
                "vec3 normalized_lightDirection1 = normalize(out_lightDirection1); \n"+
                "vec3 normalized_lightDirection2 = normalize(out_lightDirection2); \n"+
                "vec3 normalized_viewerVector = normalize(out_viewerVector); \n"+

                "vec3 ambientLight = (uLA0 * uKA) + (uLA1 * uKA) + (uLA2 * uKA); \n"+
                "vec3 diffuseLight = (uLD0 * uKD * max(dot(normalized_lightDirection0, normalized_transformedNormal), 0.0)) + (uLD1 * uKD * max(dot(normalized_lightDirection1, normalized_transformedNormal), 0.0)) + (uLD2 * uKD * max(dot(normalized_lightDirection2, normalized_transformedNormal), 0.0)); \n"+
                "vec3 reflectionVector0 = reflect(-normalized_lightDirection0, normalized_transformedNormal); \n"+
                "vec3 reflectionVector1 = reflect(-normalized_lightDirection1, normalized_transformedNormal); \n"+
                "vec3 reflectionVector2 = reflect(-normalized_lightDirection2, normalized_transformedNormal); \n"+

                "vec3 specularLight = (uLS0 * uKS * pow(max(dot(reflectionVector0, normalized_viewerVector), 0.0), uMaterialShininess)) + (uLS1 * uKS * pow(max(dot(reflectionVector1, normalized_viewerVector), 0.0), uMaterialShininess)) + (uLS2 * uKS * pow(max(dot(reflectionVector2, normalized_viewerVector), 0.0), uMaterialShininess)); \n"+
                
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
        shaderProgramObject_sphere = GLES32.glCreateProgram();
        
        // 2. Attach shader objects to shaderProgramObject
        GLES32.glAttachShader(shaderProgramObject_sphere, vertexShaderObject);
        GLES32.glAttachShader(shaderProgramObject_sphere, fragmentShaderObject);
        
        // Bind shader attribute at a certain index in shader to same index in host program
        // memory mapped
        // cpu 0 = gpu 0
        GLES32.glBindAttribLocation(shaderProgramObject_sphere, AMC_ATTRIBUTE_POSITION, "aPosition");
        GLES32.glBindAttribLocation(shaderProgramObject_sphere, AMC_ATTRIBUTE_NORMAL, "aNormal");

        // 3. Link shader objects to shaderProgramObject
        GLES32.glLinkProgram(shaderProgramObject_sphere);
        
        // 4. check for link error log
        
        // re initialize
        status[0] = 0;
        infoLogLength[0] = 0;
        szInfoLog = null;
        
        GLES32.glGetProgramiv(shaderProgramObject_sphere, GLES32.GL_LINK_STATUS, status, 0);
        
        if(status[0] == GLES32.GL_FALSE)
        {
            GLES32.glGetProgramiv(shaderProgramObject_sphere, GLES32.GL_INFO_LOG_LENGTH, infoLogLength, 0);
            
            if(infoLogLength[0] > 0)
            {
                szInfoLog = GLES32.glGetProgramInfoLog(shaderProgramObject_sphere);
                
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
        modelMatrixUniform_sphere = GLES32.glGetUniformLocation(shaderProgramObject_sphere, "uMMatrix");
        viewMatrixUniform_sphere = GLES32.glGetUniformLocation(shaderProgramObject_sphere, "uVMatrix");
        projectionMatrixUniform_sphere = GLES32.glGetUniformLocation(shaderProgramObject_sphere, "uPMatrix");
        
        lightKeyPressedUniform = GLES32.glGetUniformLocation(shaderProgramObject_sphere, "uLightKeyPressed");
        
        // Light 0 (Red)
        laUniform0 = GLES32.glGetUniformLocation(shaderProgramObject_sphere, "uLA0");
        ldUniform0 = GLES32.glGetUniformLocation(shaderProgramObject_sphere, "uLD0");
        lsUniform0 = GLES32.glGetUniformLocation(shaderProgramObject_sphere, "uLS0");
        lightPositionUniform0 = GLES32.glGetUniformLocation(shaderProgramObject_sphere, "uLightPosition0");

        // Light 1 (Green)
        laUniform1 = GLES32.glGetUniformLocation(shaderProgramObject_sphere, "uLA1");
        ldUniform1 = GLES32.glGetUniformLocation(shaderProgramObject_sphere, "uLD1");
        lsUniform1 = GLES32.glGetUniformLocation(shaderProgramObject_sphere, "uLS1");
        lightPositionUniform1 = GLES32.glGetUniformLocation(shaderProgramObject_sphere, "uLightPosition1");

        // Light 2 (Blue)
        laUniform2 = GLES32.glGetUniformLocation(shaderProgramObject_sphere, "uLA2");
        ldUniform2 = GLES32.glGetUniformLocation(shaderProgramObject_sphere, "uLD2");
        lsUniform2 = GLES32.glGetUniformLocation(shaderProgramObject_sphere, "uLS2");
        lightPositionUniform2 = GLES32.glGetUniformLocation(shaderProgramObject_sphere, "uLightPosition2");
        
        kdUniform = GLES32.glGetUniformLocation(shaderProgramObject_sphere, "uKD");
        kaUniform = GLES32.glGetUniformLocation(shaderProgramObject_sphere, "uKA");
        ksUniform = GLES32.glGetUniformLocation(shaderProgramObject_sphere, "uKS");

        materialShininessUniform = GLES32.glGetUniformLocation(shaderProgramObject_sphere, "uMaterialShininess");
        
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
        Matrix.setIdentityM(perspectiveProjectionMatrix_sphere, 0);

        // Initialize cube shader and geometry
        int cubeResult = initialize_cube();
        if(cubeResult != 0)
        {
            System.out.println("AMC: Cube initialization failed");
            return (-1);
        }
        
        // Create FBO
        if(!createFBO(FBO_WIDTH, FBO_HEIGHT))
        {
            System.out.println("AMC: FBO creation failed");
            return (-1);
        }

        // Note: resize() will be called from onSurfaceChanged()
	    
        return 0;
    }
    
    private int initialize_cube()
    {
        // Cube Vertex Shader
        final String vertexShaderSourceCode_cube = String.format
        (
        "#version 320 es \n"+
        "precision highp float; \n"+
        "in vec4 aPosition; \n"+
        "in vec2 aTexCoord; \n"+
        
        "uniform mat4 uMVPMatrix; \n"+
        
        "out vec2 TexCoord; \n"+
        
        "void main(void)\n"+
        "{\n"+
            "TexCoord = aTexCoord; \n"+
            "gl_Position = uMVPMatrix * aPosition; \n"+
        "}\n"
        );
        
        int[] status = new int[1];
        int[] infoLogLength = new int[1];
        String szInfoLog = null;
        
        int vertexShaderObject_cube = GLES32.glCreateShader(GLES32.GL_VERTEX_SHADER);
        GLES32.glShaderSource(vertexShaderObject_cube, vertexShaderSourceCode_cube);
        GLES32.glCompileShader(vertexShaderObject_cube);
        
        GLES32.glGetShaderiv(vertexShaderObject_cube, GLES32.GL_COMPILE_STATUS, status, 0);
        if(status[0] == GLES32.GL_FALSE)
        {
            GLES32.glGetShaderiv(vertexShaderObject_cube, GLES32.GL_INFO_LOG_LENGTH, infoLogLength, 0);
            if(infoLogLength[0] > 0)
            {
                szInfoLog = GLES32.glGetShaderInfoLog(vertexShaderObject_cube);
                if(szInfoLog != null)
                {
                    System.out.println("AMC: Cube Vertex Shader Compilation Log = " + szInfoLog);
                }
            }
            return (-1);
        }
        
        // Cube Fragment Shader
        final String fragmentShaderSourceCode_cube = String.format
        (
        "#version 320 es \n"+
        "precision highp float; \n"+
        "in vec2 TexCoord; \n"+
        "out vec4 FragColor; \n"+
        "uniform sampler2D uTextureSampler; \n"+
        "void main(void)\n"+
        "{\n"+
            "FragColor = texture(uTextureSampler, TexCoord); \n"+
        "}\n"
        );
        
        int fragmentShaderObject_cube = GLES32.glCreateShader(GLES32.GL_FRAGMENT_SHADER);
        GLES32.glShaderSource(fragmentShaderObject_cube, fragmentShaderSourceCode_cube);
        GLES32.glCompileShader(fragmentShaderObject_cube);
        
        status[0] = 0;
        GLES32.glGetShaderiv(fragmentShaderObject_cube, GLES32.GL_COMPILE_STATUS, status, 0);
        if(status[0] == GLES32.GL_FALSE)
        {
            GLES32.glGetShaderiv(fragmentShaderObject_cube, GLES32.GL_INFO_LOG_LENGTH, infoLogLength, 0);
            if(infoLogLength[0] > 0)
            {
                szInfoLog = GLES32.glGetShaderInfoLog(fragmentShaderObject_cube);
                if(szInfoLog != null)
                {
                    System.out.println("AMC: Cube Fragment Shader Compilation Log = " + szInfoLog);
                }
            }
            return (-1);
        }
        
        // Link cube shader program
        shaderProgramObject_cube = GLES32.glCreateProgram();
        GLES32.glAttachShader(shaderProgramObject_cube, vertexShaderObject_cube);
        GLES32.glAttachShader(shaderProgramObject_cube, fragmentShaderObject_cube);
        
        GLES32.glBindAttribLocation(shaderProgramObject_cube, AMC_ATTRIBUTE_POSITION, "aPosition");
        GLES32.glBindAttribLocation(shaderProgramObject_cube, AMC_ATTRIBUTE_TEXCOORD, "aTexCoord");
        
        GLES32.glLinkProgram(shaderProgramObject_cube);
        
        status[0] = 0;
        GLES32.glGetProgramiv(shaderProgramObject_cube, GLES32.GL_LINK_STATUS, status, 0);
        if(status[0] == GLES32.GL_FALSE)
        {
            GLES32.glGetProgramiv(shaderProgramObject_cube, GLES32.GL_INFO_LOG_LENGTH, infoLogLength, 0);
            if(infoLogLength[0] > 0)
            {
                szInfoLog = GLES32.glGetProgramInfoLog(shaderProgramObject_cube);
                if(szInfoLog != null)
                {
                    System.out.println("AMC: Cube Shader Program Link Log = " + szInfoLog);
                }
            }
            return (-1);
        }
        
        // Get cube uniforms
        mvpMatrixUniform_cube = GLES32.glGetUniformLocation(shaderProgramObject_cube, "uMVPMatrix");
        textureSamplerUniform_cube = GLES32.glGetUniformLocation(shaderProgramObject_cube, "uTextureSampler");
        
        // Cube geometry (using GL_TRIANGLES)
        final float cube_position[] = {
            // Front Face
            -1.0f, 1.0f, 1.0f,   -1.0f, -1.0f, 1.0f,  1.0f, -1.0f, 1.0f,
            1.0f, -1.0f, 1.0f,   1.0f, 1.0f, 1.0f,    -1.0f, 1.0f, 1.0f,
            // Right Face
            1.0f, 1.0f, 1.0f,    1.0f, -1.0f, 1.0f,   1.0f, -1.0f, -1.0f,
            1.0f, -1.0f, -1.0f,  1.0f, 1.0f, -1.0f,   1.0f, 1.0f, 1.0f,
            // Back Face
            1.0f, 1.0f, -1.0f,   1.0f, -1.0f, -1.0f,  -1.0f, -1.0f, -1.0f,
            -1.0f, -1.0f, -1.0f, -1.0f, 1.0f, -1.0f,  1.0f, 1.0f, -1.0f,
            // Left Face
            -1.0f, 1.0f, -1.0f,  -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, 1.0f,
            -1.0f, -1.0f, 1.0f,  -1.0f, 1.0f, 1.0f,   -1.0f, 1.0f, -1.0f,
            // Top Face
            -1.0f, 1.0f, -1.0f,  -1.0f, 1.0f, 1.0f,   1.0f, 1.0f, 1.0f,
            1.0f, 1.0f, 1.0f,    1.0f, 1.0f, -1.0f,   -1.0f, 1.0f, -1.0f,
            // Bottom Face
            1.0f, -1.0f, 1.0f,   -1.0f, -1.0f, 1.0f,  -1.0f, -1.0f, -1.0f,
            -1.0f, -1.0f, -1.0f, 1.0f, -1.0f, -1.0f,  1.0f, -1.0f, 1.0f
        };
        
        final float cube_texture[] = {
            // Front
            0.0f, 0.0f,  0.0f, 1.0f,  1.0f, 1.0f,
            1.0f, 1.0f,  1.0f, 0.0f,  0.0f, 0.0f,
            // Right
            0.0f, 0.0f,  0.0f, 1.0f,  1.0f, 1.0f,
            1.0f, 1.0f,  1.0f, 0.0f,  0.0f, 0.0f,
            // Back
            0.0f, 0.0f,  0.0f, 1.0f,  1.0f, 1.0f,
            1.0f, 1.0f,  1.0f, 0.0f,  0.0f, 0.0f,
            // Left
            0.0f, 0.0f,  0.0f, 1.0f,  1.0f, 1.0f,
            1.0f, 1.0f,  1.0f, 0.0f,  0.0f, 0.0f,
            // Top
            0.0f, 0.0f,  0.0f, 1.0f,  1.0f, 1.0f,
            1.0f, 1.0f,  1.0f, 0.0f,  0.0f, 0.0f,
            // Bottom
            0.0f, 0.0f,  0.0f, 1.0f,  1.0f, 1.0f,
            1.0f, 1.0f,  1.0f, 0.0f,  0.0f, 0.0f
        };
        
        // Create VAO and VBOs for cube
        GLES32.glGenVertexArrays(1, vao_cube, 0);
        GLES32.glBindVertexArray(vao_cube[0]);
        
        // Position VBO
        GLES32.glGenBuffers(1, vbo_cube_position, 0);
        GLES32.glBindBuffer(GLES32.GL_ARRAY_BUFFER, vbo_cube_position[0]);
        
        ByteBuffer byteBuffer = ByteBuffer.allocateDirect(cube_position.length * 4);
        byteBuffer.order(ByteOrder.nativeOrder());
        FloatBuffer positionBuffer = byteBuffer.asFloatBuffer();
        positionBuffer.put(cube_position);
        positionBuffer.position(0);
        
        GLES32.glBufferData(GLES32.GL_ARRAY_BUFFER, cube_position.length * 4, positionBuffer, GLES32.GL_STATIC_DRAW);
        GLES32.glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GLES32.GL_FLOAT, false, 0, 0);
        GLES32.glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
        GLES32.glBindBuffer(GLES32.GL_ARRAY_BUFFER, 0);
        
        // Texture VBO
        GLES32.glGenBuffers(1, vbo_cube_texture, 0);
        GLES32.glBindBuffer(GLES32.GL_ARRAY_BUFFER, vbo_cube_texture[0]);
        
        byteBuffer = ByteBuffer.allocateDirect(cube_texture.length * 4);
        byteBuffer.order(ByteOrder.nativeOrder());
        FloatBuffer textureBuffer = byteBuffer.asFloatBuffer();
        textureBuffer.put(cube_texture);
        textureBuffer.position(0);
        
        GLES32.glBufferData(GLES32.GL_ARRAY_BUFFER, cube_texture.length * 4, textureBuffer, GLES32.GL_STATIC_DRAW);
        GLES32.glVertexAttribPointer(AMC_ATTRIBUTE_TEXCOORD, 2, GLES32.GL_FLOAT, false, 0, 0);
        GLES32.glEnableVertexAttribArray(AMC_ATTRIBUTE_TEXCOORD);
        GLES32.glBindBuffer(GLES32.GL_ARRAY_BUFFER, 0);
        
        GLES32.glBindVertexArray(0);
        
        return 0;
    }
    
    private boolean createFBO(int textureWidth, int textureHeight)
    {
        // Check max renderbuffer size
        int[] maxRenderBufferSize = new int[1];
        GLES32.glGetIntegerv(GLES32.GL_MAX_RENDERBUFFER_SIZE, maxRenderBufferSize, 0);
        
        if(maxRenderBufferSize[0] <= textureWidth || maxRenderBufferSize[0] <= textureHeight)
        {
            System.out.println("AMC: Max Render Buffer Size is less than texture size");
            return false;
        }
        
        // Create Framebuffer
        GLES32.glGenFramebuffers(1, FBO, 0);
        GLES32.glBindFramebuffer(GLES32.GL_FRAMEBUFFER, FBO[0]);
        
        // Create Renderbuffer for depth
        GLES32.glGenRenderbuffers(1, RBO, 0);
        GLES32.glBindRenderbuffer(GLES32.GL_RENDERBUFFER, RBO[0]);
        GLES32.glRenderbufferStorage(GLES32.GL_RENDERBUFFER, GLES32.GL_DEPTH_COMPONENT16, textureWidth, textureHeight);
        
        // Create texture for FBO
        GLES32.glGenTextures(1, fboTexture, 0);
        GLES32.glBindTexture(GLES32.GL_TEXTURE_2D, fboTexture[0]);
        
        GLES32.glTexParameteri(GLES32.GL_TEXTURE_2D, GLES32.GL_TEXTURE_MIN_FILTER, GLES32.GL_LINEAR);
        GLES32.glTexParameteri(GLES32.GL_TEXTURE_2D, GLES32.GL_TEXTURE_MAG_FILTER, GLES32.GL_LINEAR);
        GLES32.glTexParameteri(GLES32.GL_TEXTURE_2D, GLES32.GL_TEXTURE_WRAP_S, GLES32.GL_CLAMP_TO_EDGE);
        GLES32.glTexParameteri(GLES32.GL_TEXTURE_2D, GLES32.GL_TEXTURE_WRAP_T, GLES32.GL_CLAMP_TO_EDGE);
        
        GLES32.glTexImage2D(GLES32.GL_TEXTURE_2D, 0, GLES32.GL_RGB, textureWidth, textureHeight, 0, GLES32.GL_RGB, GLES32.GL_UNSIGNED_SHORT_5_6_5, null);
        GLES32.glGenerateMipmap(GLES32.GL_TEXTURE_2D);
        
        // Attach texture to framebuffer
        GLES32.glFramebufferTexture2D(GLES32.GL_FRAMEBUFFER, GLES32.GL_COLOR_ATTACHMENT0, GLES32.GL_TEXTURE_2D, fboTexture[0], 0);
        GLES32.glFramebufferRenderbuffer(GLES32.GL_FRAMEBUFFER, GLES32.GL_DEPTH_ATTACHMENT, GLES32.GL_RENDERBUFFER, RBO[0]);
        
        // Check FBO status
        int status = GLES32.glCheckFramebufferStatus(GLES32.GL_FRAMEBUFFER);
        if(status != GLES32.GL_FRAMEBUFFER_COMPLETE)
        {
            System.out.println("AMC: Frame Buffer Object Incomplete");
            GLES32.glBindFramebuffer(GLES32.GL_FRAMEBUFFER, 0);
            return false;
        }
        
        GLES32.glBindFramebuffer(GLES32.GL_FRAMEBUFFER, 0);
        fboCreated = true;
        
        System.out.println("AMC: FBO creation successful");
        return true;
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
        
        // Store window dimensions
        windowWidth = width;
        windowHeight = height;

        Matrix.perspectiveM(perspectiveProjectionMatrix, 0,  45.0f, (float)width / (float)height, 0.1f, 100.0f);

        GLES32.glViewport(0, 0, width, height);
    }
    
    private void resize_sphere(int width, int height)
    {
        if(height <= 0)
        {
            height = 1;
        }
        
        Matrix.perspectiveM(perspectiveProjectionMatrix_sphere, 0, 45.0f, (float)width / (float)height, 0.1f, 100.0f);
        GLES32.glViewport(0, 0, width, height);
    }

    private void display()
    {
        // First render sphere to FBO
        if(fboCreated)
        {
            display_sphere();
        }
        
        // Then render cube with FBO texture to screen
        display_cube();
    }
    
    private void display_sphere()
    {
        // Bind FBO
        GLES32.glBindFramebuffer(GLES32.GL_FRAMEBUFFER, FBO[0]);
        
        // Resize for FBO
        resize_sphere(FBO_WIDTH, FBO_HEIGHT);
        
        // Clear with black background
        GLES32.glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        GLES32.glClear(GLES32.GL_COLOR_BUFFER_BIT | GLES32.GL_DEPTH_BUFFER_BIT);

        float modelMatrix[] = new float[16];
        float viewMatrix[] = new float[16];

        // Use sphere shader
        GLES32.glUseProgram(shaderProgramObject_sphere);
        
        // code
        // transformations
        
        // glloadidentity in display
        // 1. Create the Model-View Matrix and apply translation
        Matrix.setIdentityM(modelMatrix, 0);
        Matrix.setIdentityM(viewMatrix, 0);
        Matrix.translateM(modelMatrix, 0, 0.0f, 0.0f, -1.7f); // Translate on the Z-axis

        // Update light positions for circular motion
        double angleRad = angleLight * Math.PI / 180.0;
        float radius = 5.0f;
        
        // Light 0 rotates in XZ plane
        lightPosition0[0] = radius * (float)Math.sin(angleRad);
        lightPosition0[1] = 0.0f;
        lightPosition0[2] = radius * (float)Math.cos(angleRad);
        
        // Light 1 rotates in YZ plane
        lightPosition1[0] = 0.0f;
        lightPosition1[1] = radius * (float)Math.cos(angleRad);
        lightPosition1[2] = radius * (float)Math.sin(angleRad);
        
        // Light 2 rotates in XY plane
        lightPosition2[0] = radius * (float)Math.cos(angleRad);
        lightPosition2[1] = radius * (float)Math.sin(angleRad);
        lightPosition2[2] = 0.0f;
        
        // send matrices to shader
        GLES32.glUniformMatrix4fv(modelMatrixUniform_sphere, 1, false, modelMatrix, 0);
        GLES32.glUniformMatrix4fv(viewMatrixUniform_sphere, 1, false, viewMatrix, 0);
        GLES32.glUniformMatrix4fv(projectionMatrixUniform_sphere, 1, false, perspectiveProjectionMatrix_sphere, 0);
        
        if(bLight == true)
        {
            // if 1 in shader then light
            // Light 0 (Red)
            ByteBuffer lp0ByteBuffer = ByteBuffer.allocateDirect(lightPosition0.length * 4);
            lp0ByteBuffer.order(ByteOrder.nativeOrder());
            FloatBuffer lightPosition0Buffer = lp0ByteBuffer.asFloatBuffer();
            lightPosition0Buffer.put(lightPosition0);
            lightPosition0Buffer.position(0);
            
            float[] la0Vec3 = {lightAmbient0[0], lightAmbient0[1], lightAmbient0[2]};
            ByteBuffer la0ByteBuffer = ByteBuffer.allocateDirect(3 * 4);
            la0ByteBuffer.order(ByteOrder.nativeOrder());
            FloatBuffer la0Buffer = la0ByteBuffer.asFloatBuffer();
            la0Buffer.put(la0Vec3);
            la0Buffer.position(0);
            
            float[] ld0Vec3 = {lightDiffuse0[0], lightDiffuse0[1], lightDiffuse0[2]};
            ByteBuffer ld0ByteBuffer = ByteBuffer.allocateDirect(3 * 4);
            ld0ByteBuffer.order(ByteOrder.nativeOrder());
            FloatBuffer ld0Buffer = ld0ByteBuffer.asFloatBuffer();
            ld0Buffer.put(ld0Vec3);
            ld0Buffer.position(0);
            
            float[] ls0Vec3 = {lightSpecular0[0], lightSpecular0[1], lightSpecular0[2]};
            ByteBuffer ls0ByteBuffer = ByteBuffer.allocateDirect(3 * 4);
            ls0ByteBuffer.order(ByteOrder.nativeOrder());
            FloatBuffer ls0Buffer = ls0ByteBuffer.asFloatBuffer();
            ls0Buffer.put(ls0Vec3);
            ls0Buffer.position(0);
            
            // Light 1 (Green)
            ByteBuffer lp1ByteBuffer = ByteBuffer.allocateDirect(lightPosition1.length * 4);
            lp1ByteBuffer.order(ByteOrder.nativeOrder());
            FloatBuffer lightPosition1Buffer = lp1ByteBuffer.asFloatBuffer();
            lightPosition1Buffer.put(lightPosition1);
            lightPosition1Buffer.position(0);
            
            float[] la1Vec3 = {lightAmbient1[0], lightAmbient1[1], lightAmbient1[2]};
            ByteBuffer la1ByteBuffer = ByteBuffer.allocateDirect(3 * 4);
            la1ByteBuffer.order(ByteOrder.nativeOrder());
            FloatBuffer la1Buffer = la1ByteBuffer.asFloatBuffer();
            la1Buffer.put(la1Vec3);
            la1Buffer.position(0);
            
            float[] ld1Vec3 = {lightDiffuse1[0], lightDiffuse1[1], lightDiffuse1[2]};
            ByteBuffer ld1ByteBuffer = ByteBuffer.allocateDirect(3 * 4);
            ld1ByteBuffer.order(ByteOrder.nativeOrder());
            FloatBuffer ld1Buffer = ld1ByteBuffer.asFloatBuffer();
            ld1Buffer.put(ld1Vec3);
            ld1Buffer.position(0);
            
            float[] ls1Vec3 = {lightSpecular1[0], lightSpecular1[1], lightSpecular1[2]};
            ByteBuffer ls1ByteBuffer = ByteBuffer.allocateDirect(3 * 4);
            ls1ByteBuffer.order(ByteOrder.nativeOrder());
            FloatBuffer ls1Buffer = ls1ByteBuffer.asFloatBuffer();
            ls1Buffer.put(ls1Vec3);
            ls1Buffer.position(0);
            
            // Light 2 (Blue)
            ByteBuffer lp2ByteBuffer = ByteBuffer.allocateDirect(lightPosition2.length * 4);
            lp2ByteBuffer.order(ByteOrder.nativeOrder());
            FloatBuffer lightPosition2Buffer = lp2ByteBuffer.asFloatBuffer();
            lightPosition2Buffer.put(lightPosition2);
            lightPosition2Buffer.position(0);
            
            float[] la2Vec3 = {lightAmbient2[0], lightAmbient2[1], lightAmbient2[2]};
            ByteBuffer la2ByteBuffer = ByteBuffer.allocateDirect(3 * 4);
            la2ByteBuffer.order(ByteOrder.nativeOrder());
            FloatBuffer la2Buffer = la2ByteBuffer.asFloatBuffer();
            la2Buffer.put(la2Vec3);
            la2Buffer.position(0);
            
            float[] ld2Vec3 = {lightDiffuse2[0], lightDiffuse2[1], lightDiffuse2[2]};
            ByteBuffer ld2ByteBuffer = ByteBuffer.allocateDirect(3 * 4);
            ld2ByteBuffer.order(ByteOrder.nativeOrder());
            FloatBuffer ld2Buffer = ld2ByteBuffer.asFloatBuffer();
            ld2Buffer.put(ld2Vec3);
            ld2Buffer.position(0);
            
            float[] ls2Vec3 = {lightSpecular2[0], lightSpecular2[1], lightSpecular2[2]};
            ByteBuffer ls2ByteBuffer = ByteBuffer.allocateDirect(3 * 4);
            ls2ByteBuffer.order(ByteOrder.nativeOrder());
            FloatBuffer ls2Buffer = ls2ByteBuffer.asFloatBuffer();
            ls2Buffer.put(ls2Vec3);
            ls2Buffer.position(0);
            
            // Materials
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
            
            // Set Light 0 uniforms
            GLES32.glUniform4fv(lightPositionUniform0, 1, lightPosition0Buffer);
            GLES32.glUniform3fv(laUniform0, 1, la0Buffer);
            GLES32.glUniform3fv(ldUniform0, 1, ld0Buffer);
            GLES32.glUniform3fv(lsUniform0, 1, ls0Buffer);
            
            // Set Light 1 uniforms
            GLES32.glUniform4fv(lightPositionUniform1, 1, lightPosition1Buffer);
            GLES32.glUniform3fv(laUniform1, 1, la1Buffer);
            GLES32.glUniform3fv(ldUniform1, 1, ld1Buffer);
            GLES32.glUniform3fv(lsUniform1, 1, ls1Buffer);
            
            // Set Light 2 uniforms
            GLES32.glUniform4fv(lightPositionUniform2, 1, lightPosition2Buffer);
            GLES32.glUniform3fv(laUniform2, 1, la2Buffer);
            GLES32.glUniform3fv(ldUniform2, 1, ld2Buffer);
            GLES32.glUniform3fv(lsUniform2, 1, ls2Buffer);

            // Set Material uniforms
            GLES32.glUniform3fv(kdUniform, 1, kdBuffer);
            GLES32.glUniform3fv(kaUniform, 1, kaBuffer);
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
        GLES32.glBindVertexArray(vao_sphere[0]);
        
        // *** draw, either by glDrawTriangles() or glDrawArrays() or glDrawElements()
        GLES32.glBindBuffer(GLES32.GL_ELEMENT_ARRAY_BUFFER, vbo_sphere_element[0]);
        GLES32.glDrawElements(GLES32.GL_TRIANGLES, numElements, GLES32.GL_UNSIGNED_SHORT, 0);
        
        // unbind vao
        GLES32.glBindVertexArray(0);

        // Unload
        // Un-use shaderProgramObject
        GLES32.glUseProgram(0);
        
        // Unbind FBO
        GLES32.glBindFramebuffer(GLES32.GL_FRAMEBUFFER, 0);
    }
    
    private void display_cube()
    {
        // Restore window resize
        resize(windowWidth, windowHeight);
        
        // Clear with white background
        GLES32.glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
        GLES32.glClear(GLES32.GL_COLOR_BUFFER_BIT | GLES32.GL_DEPTH_BUFFER_BIT);
        
        // Use cube shader
        GLES32.glUseProgram(shaderProgramObject_cube);
        
        // Create matrices
        float[] modelMatrix = new float[16];
        float[] viewMatrix = new float[16];
        float[] modelViewProjectionMatrix = new float[16];
        float[] modelViewMatrix = new float[16];
        
        Matrix.setIdentityM(modelMatrix, 0);
        Matrix.setIdentityM(viewMatrix, 0);
        
        // Apply transformations
        Matrix.translateM(modelMatrix, 0, 0.0f, 0.0f, -6.0f);
        Matrix.rotateM(modelMatrix, 0, angleCube, 1.0f, 0.0f, 0.0f);
        Matrix.rotateM(modelMatrix, 0, angleCube, 0.0f, 1.0f, 0.0f);
        Matrix.rotateM(modelMatrix, 0, angleCube, 0.0f, 0.0f, 1.0f);
        Matrix.scaleM(modelMatrix, 0, 0.75f, 0.75f, 0.75f);
        
        // Combine matrices
        Matrix.multiplyMM(modelViewMatrix, 0, viewMatrix, 0, modelMatrix, 0);
        Matrix.multiplyMM(modelViewProjectionMatrix, 0, perspectiveProjectionMatrix, 0, modelViewMatrix, 0);
        
        // Send MVP matrix to shader
        GLES32.glUniformMatrix4fv(mvpMatrixUniform_cube, 1, false, modelViewProjectionMatrix, 0);
        
        // Bind FBO texture
        GLES32.glActiveTexture(GLES32.GL_TEXTURE0);
        GLES32.glBindTexture(GLES32.GL_TEXTURE_2D, fboTexture[0]);
        GLES32.glUniform1i(textureSamplerUniform_cube, 0);
        
        // Bind cube VAO and draw
        GLES32.glBindVertexArray(vao_cube[0]);
        GLES32.glDrawArrays(GLES32.GL_TRIANGLES, 0, 6);   // Front
        GLES32.glDrawArrays(GLES32.GL_TRIANGLES, 6, 6);   // Right
        GLES32.glDrawArrays(GLES32.GL_TRIANGLES, 12, 6);  // Back
        GLES32.glDrawArrays(GLES32.GL_TRIANGLES, 18, 6);  // Left
        GLES32.glDrawArrays(GLES32.GL_TRIANGLES, 24, 6);  // Top
        GLES32.glDrawArrays(GLES32.GL_TRIANGLES, 30, 6);  // Bottom
        
        GLES32.glBindTexture(GLES32.GL_TEXTURE_2D, 0);
        GLES32.glBindVertexArray(0);
        GLES32.glUseProgram(0);
        
        requestRender();
    }

    private void update()
    {
        // Update cube rotation
        angleCube += 1.0f;
        if(angleCube >= 360.0f)
        {
            angleCube -= 360.0f;
        }
        
        // Update light angle for circular motion
        angleLight += 1.0f;
        if(angleLight >= 360.0f)
        {
            angleLight -= 360.0f;
        }
    }

    private void uninitialize()
    {
        // Cleanup FBO resources
        if(fboTexture[0] != 0)
        {
            GLES32.glDeleteTextures(1, fboTexture, 0);
            fboTexture[0] = 0;
        }
        
        if(RBO[0] != 0)
        {
            GLES32.glDeleteRenderbuffers(1, RBO, 0);
            RBO[0] = 0;
        }
        
        if(FBO[0] != 0)
        {
            GLES32.glDeleteFramebuffers(1, FBO, 0);
            FBO[0] = 0;
        }
        
        // Cleanup cube resources
        if(vao_cube[0] != 0)
        {
            GLES32.glDeleteVertexArrays(1, vao_cube, 0);
            vao_cube[0] = 0;
        }
        
        if(vbo_cube_position[0] != 0)
        {
            GLES32.glDeleteBuffers(1, vbo_cube_position, 0);
            vbo_cube_position[0] = 0;
        }
        
        if(vbo_cube_texture[0] != 0)
        {
            GLES32.glDeleteBuffers(1, vbo_cube_texture, 0);
            vbo_cube_texture[0] = 0;
        }
        
        // destroy sphere vao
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

        // Detach and Delete sphere shader program
        if(shaderProgramObject_sphere > 0)
        {
            GLES32.glUseProgram(shaderProgramObject_sphere);
            
            int numShaders[] = new int[1];
            GLES32.glGetProgramiv(shaderProgramObject_sphere, GLES32.GL_ATTACHED_SHADERS, numShaders, 0);
            
            if(numShaders[0] > 0)
            {
                int[] pShaders = new int[numShaders[0]];
                if(pShaders != null)
                {
                    int[] count = new int[1];
                    GLES32.glGetAttachedShaders(shaderProgramObject_sphere, numShaders[0], count, 0, pShaders, 0);
                    
                    for(int i = 0; i < numShaders[0]; i++)
                    {
                        GLES32.glDetachShader(shaderProgramObject_sphere, pShaders[i]);
                        GLES32.glDeleteShader(pShaders[i]);
                        pShaders[i] = 0;
                    }
                }
            }
            
            GLES32.glUseProgram(0);
            GLES32.glDeleteProgram(shaderProgramObject_sphere);
            shaderProgramObject_sphere = 0;
        }
        
        // Detach and Delete cube shader program
        if(shaderProgramObject_cube > 0)
        {
            GLES32.glUseProgram(shaderProgramObject_cube);
            
            int numShaders[] = new int[1];
            GLES32.glGetProgramiv(shaderProgramObject_cube, GLES32.GL_ATTACHED_SHADERS, numShaders, 0);
            
            if(numShaders[0] > 0)
            {
                int[] pShaders = new int[numShaders[0]];
                if(pShaders != null)
                {
                    int[] count = new int[1];
                    GLES32.glGetAttachedShaders(shaderProgramObject_cube, numShaders[0], count, 0, pShaders, 0);
                    
                    for(int i = 0; i < numShaders[0]; i++)
                    {
                        GLES32.glDetachShader(shaderProgramObject_cube, pShaders[i]);
                        GLES32.glDeleteShader(pShaders[i]);
                        pShaders[i] = 0;
                    }
                }
            }
            
            GLES32.glUseProgram(0);
            GLES32.glDeleteProgram(shaderProgramObject_cube);
            shaderProgramObject_cube = 0;
        }

    }

}
