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

    private boolean bLight = false;

    // Matrix stack for hierarchical transformations
    private static final int MATRIX_STACK_SIZE = 32;
    private float[][] matrixStack = new float[MATRIX_STACK_SIZE][16];
    private int matrixStackTop = -1;

    // Robotic Arm variables
    private int shoulder = 0;
    private int elbow = 0;
    private int palm = 0;
    private int scrollCount = 0;  // For alternating elbow/palm control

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
        // Long press 
        uninitialize();
        System.exit(0);

    }

    @Override
    public boolean onScroll(MotionEvent e1, MotionEvent e2, float distanceX, float distanceY)
    {
        // Control robotic arm with swipe gestures
        // Horizontal swipe (left/right) controls shoulder
        // Vertical swipe (up/down) controls elbow and palm alternately
        
        if(Math.abs(distanceX) > Math.abs(distanceY))
        {
            // Horizontal swipe - control shoulder
            if(distanceX > 0)
            {
                // Swipe left - rotate shoulder clockwise
                shoulder = (shoulder + 3) % 360;
            }
            else
            {
                // Swipe right - rotate shoulder counter-clockwise
                shoulder = (shoulder - 3 + 360) % 360;
            }
        }
        else
        {
            // Vertical swipe - alternate between elbow and palm
            scrollCount++;
            
            if(scrollCount % 2 == 0)
            {
                // Control elbow
                if(distanceY > 0)
                {
                    // Swipe up - rotate elbow clockwise
                    elbow = (elbow + 3) % 360;
                }
                else
                {
                    // Swipe down - rotate elbow counter-clockwise
                    elbow = (elbow - 3 + 360) % 360;
                }
            }
            else
            {
                // Control palm
                if(distanceY > 0)
                {
                    // Swipe up - rotate palm clockwise
                    palm = (palm + 3) % 360;
                }
                else
                {
                    // Swipe down - rotate palm counter-clockwise
                    palm = (palm - 3 + 360) % 360;
                }
            }
        }
        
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
        "precision highp float; \n"+
        "in vec4 aPosition; \n"+ 
        "in vec3 aNormal; \n"+
        
        "uniform mat4 uMMatrix; \n"+
        "uniform mat4 uVMatrix; \n"+
        "uniform mat4 uPMatrix; \n"+
        
        "uniform vec4 uLightPosition; \n"+
        "uniform highp int uLightKeyPressed; \n"+
        
        "uniform vec3 uLA; \n"+
        "uniform vec3 uLD; \n"+
        "uniform vec3 uLS; \n"+
        "uniform vec3 uKA; \n"+
        "uniform vec3 uKD; \n"+
        "uniform vec3 uKS; \n"+
        "uniform float uMaterialShininess; \n"+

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
        "uniform highp int uLightKeyPressed; \n"+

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
        // Clear buffers
        GLES32.glClear(GLES32.GL_COLOR_BUFFER_BIT | GLES32.GL_DEPTH_BUFFER_BIT);

        float modelMatrix[] = new float[16];
        float viewMatrix[] = new float[16];

        // Use shaderProgramObject
        GLES32.glUseProgram(shaderProgramObject);
        
        // Create the Model-View Matrix
        Matrix.setIdentityM(modelMatrix, 0);
        Matrix.setIdentityM(viewMatrix, 0);
        
        // Create the View Matrix (equivalent to gluLookAt)
        // eye position (-2, 0, -7), look at (0, 0, 0), up vector (0, 1, 0)
        Matrix.setLookAtM(viewMatrix, 0, 0.0f, -3.0f, -5.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f);
        
        // Set brown material for robotic arm
        float[] brownMaterialDiffuse = {0.5f, 0.35f, 0.05f, 1.0f};
        
        // Set lighting uniforms (always set, but flag controls whether they're used)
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
        
        // Use brown material for robotic arm (vec3 only - first 3 components)
        float[] kdVec3 = {brownMaterialDiffuse[0], brownMaterialDiffuse[1], brownMaterialDiffuse[2]};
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
        
        GLES32.glUniform4fv(lightPositionUniform, 1, lightPositionBuffer);
        GLES32.glUniform3fv(laUniform, 1, laBuffer);
        GLES32.glUniform3fv(ldUniform, 1, ldBuffer);
        GLES32.glUniform3fv(lsUniform, 1, lsBuffer);
        GLES32.glUniform3fv(kdUniform, 1, kdBuffer);
        GLES32.glUniform3fv(kaUniform, 1, kaBuffer);
        GLES32.glUniform3fv(ksUniform, 1, ksBuffer);
        GLES32.glUniform1f(materialShininessUniform, materialShininess);
        
        // Set light key flag
        if(bLight == true)
        {
            GLES32.glUniform1i(lightKeyPressedUniform, 1);
        }
        else
        {
            GLES32.glUniform1i(lightKeyPressedUniform, 0);
        }

        // Bind the VAO
        GLES32.glBindVertexArray(vao_sphere[0]);
        GLES32.glBindBuffer(GLES32.GL_ELEMENT_ARRAY_BUFFER, vbo_sphere_element[0]);
        
        // Note: Translation is already in view matrix (setLookAtM above)
        // No need to translate model matrix here
        
        // Push base matrix onto stack
        pushMatrix(modelMatrix);
        
        // *** ARM (Upper Arm) ***
        // Z axis rotation for shoulder
        Matrix.rotateM(modelMatrix, 0, (float)shoulder, 0.0f, 0.0f, 1.0f);
        
        // Translate to x
        Matrix.translateM(modelMatrix, 0, 1.0f, 0.0f, 0.0f);
        
        // Push matrix for forearm (save arm state)
        pushMatrix(modelMatrix);
        
        // Scale along x, y, z for arm (1.05 x 0.3 y 0.5 z)
        float[] armFinalMatrix = new float[16];
        Matrix.setIdentityM(armFinalMatrix, 0);
        Matrix.scaleM(armFinalMatrix, 0, 1.05f, 0.3f, 0.5f);
        float[] armTransformed = new float[16];
        Matrix.multiplyMM(armTransformed, 0, modelMatrix, 0, armFinalMatrix, 0);
        GLES32.glUniformMatrix4fv(modelMatrixUniform, 1, false, armTransformed, 0);
        GLES32.glUniformMatrix4fv(viewMatrixUniform, 1, false, viewMatrix, 0);
        GLES32.glUniformMatrix4fv(projectionMatrixUniform, 1, false, perspectiveProjectionMatrix, 0);
        GLES32.glDrawElements(GLES32.GL_TRIANGLES, numElements, GLES32.GL_UNSIGNED_SHORT, 0);
        
        // Pop matrix to restore arm state
        modelMatrix = popMatrix();
        
        // *** FOREARM ***
        // Go ahead on x axis
        Matrix.translateM(modelMatrix, 0, 0.5f, 0.0f, 0.0f);
        
        // Z axis rotation for elbow
        Matrix.rotateM(modelMatrix, 0, (float)elbow, 0.0f, 0.0f, 1.0f);
        
        // Go ahead on x axis
        Matrix.translateM(modelMatrix, 0, 0.5f, 0.0f, 0.0f);
        
        // Push matrix for palm (save forearm state)
        pushMatrix(modelMatrix);
        
        // Scale along x, y, z for forearm (1.05 x 0.3 y 0.5 z)
        float[] forearmFinalMatrix = new float[16];
        Matrix.setIdentityM(forearmFinalMatrix, 0);
        Matrix.scaleM(forearmFinalMatrix, 0, 1.05f, 0.3f, 0.5f);
        float[] forearmTransformed = new float[16];
        Matrix.multiplyMM(forearmTransformed, 0, modelMatrix, 0, forearmFinalMatrix, 0);
        
        GLES32.glUniformMatrix4fv(modelMatrixUniform, 1, false, forearmTransformed, 0);
        GLES32.glUniformMatrix4fv(viewMatrixUniform, 1, false, viewMatrix, 0);
        GLES32.glUniformMatrix4fv(projectionMatrixUniform, 1, false, perspectiveProjectionMatrix, 0);
        GLES32.glDrawElements(GLES32.GL_TRIANGLES, numElements, GLES32.GL_UNSIGNED_SHORT, 0);
        
        // Pop matrix to restore forearm state
        modelMatrix = popMatrix();
        
        // *** PALM (Wrist) ***
        // Translate
        Matrix.translateM(modelMatrix, 0, 0.5f, 0.0f, 0.0f);
        
        // Z axis rotation for palm
        Matrix.rotateM(modelMatrix, 0, (float)palm, 0.0f, 0.0f, 1.0f);
        
        // Go ahead on x axis
        Matrix.translateM(modelMatrix, 0, 0.1f, 0.0f, 0.0f);
        
        // Push matrix for fingers (save palm state)
        pushMatrix(modelMatrix);
        
        // Draw palm sphere (0.3 radius)
        float[] palmFinalMatrix = new float[16];
        Matrix.setIdentityM(palmFinalMatrix, 0);
        Matrix.scaleM(palmFinalMatrix, 0, 0.3f, 0.3f, 0.3f);
        float[] palmTransformed = new float[16];
        Matrix.multiplyMM(palmTransformed, 0, modelMatrix, 0, palmFinalMatrix, 0);
        
        GLES32.glUniformMatrix4fv(modelMatrixUniform, 1, false, palmTransformed, 0);
        GLES32.glUniformMatrix4fv(viewMatrixUniform, 1, false, viewMatrix, 0);
        GLES32.glUniformMatrix4fv(projectionMatrixUniform, 1, false, perspectiveProjectionMatrix, 0);
        GLES32.glDrawElements(GLES32.GL_TRIANGLES, numElements, GLES32.GL_UNSIGNED_SHORT, 0);
        
        // Pop matrix to restore palm state
        modelMatrix = popMatrix();
        
        // *** FINGERS ***
        
        // Thumb
        pushMatrix(modelMatrix);
        Matrix.translateM(modelMatrix, 0, 0.0f, 0.25f, 0.0f);
        Matrix.rotateM(modelMatrix, 0, 80.0f, 0.0f, 0.0f, 1.0f);
        float[] thumbFinalMatrix = new float[16];
        Matrix.setIdentityM(thumbFinalMatrix, 0);
        Matrix.scaleM(thumbFinalMatrix, 0, 0.165f, 0.09f, 0.15f);
        float[] thumbTransformed = new float[16];
        Matrix.multiplyMM(thumbTransformed, 0, modelMatrix, 0, thumbFinalMatrix, 0);
        GLES32.glUniformMatrix4fv(modelMatrixUniform, 1, false, thumbTransformed, 0);
        GLES32.glUniformMatrix4fv(viewMatrixUniform, 1, false, viewMatrix, 0);
        GLES32.glUniformMatrix4fv(projectionMatrixUniform, 1, false, perspectiveProjectionMatrix, 0);
        GLES32.glDrawElements(GLES32.GL_TRIANGLES, numElements, GLES32.GL_UNSIGNED_SHORT, 0);
        modelMatrix = popMatrix();
        
        // Index finger (2nd)
        pushMatrix(modelMatrix);
        Matrix.translateM(modelMatrix, 0, 0.2f, 0.15f, 0.0f);
        float[] indexFinalMatrix = new float[16];
        Matrix.setIdentityM(indexFinalMatrix, 0);
        Matrix.scaleM(indexFinalMatrix, 0, 0.2f, 0.08f, 0.2f);
        float[] indexTransformed = new float[16];
        Matrix.multiplyMM(indexTransformed, 0, modelMatrix, 0, indexFinalMatrix, 0);
        GLES32.glUniformMatrix4fv(modelMatrixUniform, 1, false, indexTransformed, 0);
        GLES32.glUniformMatrix4fv(viewMatrixUniform, 1, false, viewMatrix, 0);
        GLES32.glUniformMatrix4fv(projectionMatrixUniform, 1, false, perspectiveProjectionMatrix, 0);
        GLES32.glDrawElements(GLES32.GL_TRIANGLES, numElements, GLES32.GL_UNSIGNED_SHORT, 0);
        modelMatrix = popMatrix();
        
        // Middle finger (3rd)
        pushMatrix(modelMatrix);
        Matrix.translateM(modelMatrix, 0, 0.3f, 0.05f, 0.0f);
        float[] middleFinalMatrix = new float[16];
        Matrix.setIdentityM(middleFinalMatrix, 0);
        Matrix.scaleM(middleFinalMatrix, 0, 0.32f, 0.08f, 0.2f);
        float[] middleTransformed = new float[16];
        Matrix.multiplyMM(middleTransformed, 0, modelMatrix, 0, middleFinalMatrix, 0);
        GLES32.glUniformMatrix4fv(modelMatrixUniform, 1, false, middleTransformed, 0);
        GLES32.glUniformMatrix4fv(viewMatrixUniform, 1, false, viewMatrix, 0);
        GLES32.glUniformMatrix4fv(projectionMatrixUniform, 1, false, perspectiveProjectionMatrix, 0);
        GLES32.glDrawElements(GLES32.GL_TRIANGLES, numElements, GLES32.GL_UNSIGNED_SHORT, 0);
        modelMatrix = popMatrix();
        
        // Ring finger (4th)
        pushMatrix(modelMatrix);
        Matrix.translateM(modelMatrix, 0, 0.25f, -0.05f, 0.0f);
        float[] ringFinalMatrix = new float[16];
        Matrix.setIdentityM(ringFinalMatrix, 0);
        Matrix.scaleM(ringFinalMatrix, 0, 0.26f, 0.08f, 0.2f);
        float[] ringTransformed = new float[16];
        Matrix.multiplyMM(ringTransformed, 0, modelMatrix, 0, ringFinalMatrix, 0);
        GLES32.glUniformMatrix4fv(modelMatrixUniform, 1, false, ringTransformed, 0);
        GLES32.glUniformMatrix4fv(viewMatrixUniform, 1, false, viewMatrix, 0);
        GLES32.glUniformMatrix4fv(projectionMatrixUniform, 1, false, perspectiveProjectionMatrix, 0);
        GLES32.glDrawElements(GLES32.GL_TRIANGLES, numElements, GLES32.GL_UNSIGNED_SHORT, 0);
        modelMatrix = popMatrix();
        
        // Pinky finger (5th)
        pushMatrix(modelMatrix);
        Matrix.translateM(modelMatrix, 0, 0.15f, -0.15f, 0.0f);
        float[] pinkyFinalMatrix = new float[16];
        Matrix.setIdentityM(pinkyFinalMatrix, 0);
        Matrix.scaleM(pinkyFinalMatrix, 0, 0.2f, 0.06f, 0.2f);
        float[] pinkyTransformed = new float[16];
        Matrix.multiplyMM(pinkyTransformed, 0, modelMatrix, 0, pinkyFinalMatrix, 0);
        GLES32.glUniformMatrix4fv(modelMatrixUniform, 1, false, pinkyTransformed, 0);
        GLES32.glUniformMatrix4fv(viewMatrixUniform, 1, false, viewMatrix, 0);
        GLES32.glUniformMatrix4fv(projectionMatrixUniform, 1, false, perspectiveProjectionMatrix, 0);
        GLES32.glDrawElements(GLES32.GL_TRIANGLES, numElements, GLES32.GL_UNSIGNED_SHORT, 0);
        modelMatrix = popMatrix();
        
        // Pop base matrix from stack
        modelMatrix = popMatrix();

        GLES32.glBindVertexArray(0);
        GLES32.glUseProgram(0);

        requestRender();  // Force redraw
    }

    // Matrix Stack Operations
    private void pushMatrix(float[] matrix)
    {
        if(matrixStackTop < MATRIX_STACK_SIZE - 1)
        {
            matrixStackTop++;
            System.arraycopy(matrix, 0, matrixStack[matrixStackTop], 0, 16);
        }
        else
        {
            System.out.println("AMC: Matrix stack overflow! Stack size: " + MATRIX_STACK_SIZE);
        }
    }

    private float[] popMatrix()
    {
        float[] matrix = new float[16];
        Matrix.setIdentityM(matrix, 0);
        if(matrixStackTop >= 0)
        {
            System.arraycopy(matrixStack[matrixStackTop], 0, matrix, 0, 16);
            matrixStackTop--;
        }
        else
        {
            System.out.println("AMC: Matrix stack underflow! Returning identity matrix.");
        }
        return matrix;
    }

    private void update()
    {
        // Robotic arm is controlled by touch gestures, no automatic animation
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
