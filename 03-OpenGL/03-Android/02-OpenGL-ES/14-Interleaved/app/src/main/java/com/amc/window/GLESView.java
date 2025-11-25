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

// packages for texture
import android.graphics.BitmapFactory;
import android.graphics.Bitmap;
import android.opengl.GLUtils;

// matrix operations
import android.opengl.Matrix;

public class GLESView extends GLSurfaceView implements GLSurfaceView.Renderer, OnGestureListener, OnDoubleTapListener
{
    private final static int AMC_ATTRIBUTE_POSITION = 0;
    private final static int AMC_ATTRIBUTE_COLOR = 1;
    private final static int AMC_ATTRIBUTE_TEXCOORD = 2;
    private final static int AMC_ATTRIBUTE_NORMAL = 3;

    private Context context;    // for real world
    private GestureDetector gestureDetector;
    
    // shader related variables
    // no enum and GLuint, unsigned int in java
    private int shaderProgramObject = 0;
    
    // in java as there are no pointers, no addreses, pass array name as base address called reference
    private int vao[] = new int[1];
    
    private int vbo[] = new int[1];  // Single interleaved VBO
    
    private int modelMatrixUniform = 0;
    private int viewMatrixUniform = 0;
    private int projectionMatrixUniform = 0;
    private int textureSamplerUniform = 0;

    private float perspectiveProjectionMatrix[] = new float[16];

    private int texture_marble[] = new int[1];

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

    private boolean bLight = false;

    // Lights
    private float lightAmbient[] = {0.0f, 0.0f, 0.0f, 1.0f};
    private float lightDiffuse[] = {1.0f, 1.0f, 1.0f, 1.0f};
    private float lightSpecular[] = {1.0f, 1.0f, 1.0f, 1.0f};
    private float lightPosition[] = {100.0f, 100.0f, 100.0f, 1.0f};

    // Materials
    private float materialAmbient[] = {0.25f, 0.25f, 0.25f, 1.0f};
    private float materialDiffuse[] = {1.0f, 1.0f, 1.0f, 1.0f};
    private float materialSpecular[] = {1.0f, 1.0f, 1.0f, 1.0f};
    private float materialShininess = 128.0f;

    // Rotation angles
    private float angleCube = 0.0f;


    // Constructor to initialize the TextView and GestureDetector
    public GLESView(Context _context)
    {
        super(_context);
        
        context = _context; // convention for openCV and OpenGLES

        // Initialization of OpenGL ES
        setEGLContextClientVersion(3);  // bridging api EGL = embedded graphics library 3.2

        // set renderer
        setRenderer(this);  // this class
        setRenderMode(GLSurfaceView.RENDERMODE_WHEN_DIRTY);    // render when dirtyges, dirty page OS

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
        bLight = !bLight;  // Toggle lighting on single tap
        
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
        "precision highp int; \n"+
        "precision highp float; \n"+
        "in vec4 aPosition; \n"+
        "in vec4 aColor; \n"+
        "in vec2 aTexCoord; \n"+
        "in vec3 aNormal; \n"+
        
        "uniform mat4 uMMatrix; \n"+
        "uniform mat4 uVMatrix; \n"+
        "uniform mat4 uPMatrix; \n"+
        
        "uniform vec4 uLightPosition; \n"+
        "uniform highp int uLightKeyPressed; \n"+
        
        "out vec3 out_transformedNormal; \n"+
        "out vec3 out_lightDirection; \n"+
        "out vec3 out_viewerVector; \n"+
        
        "out vec4 fs_in_color; \n"+
        "out vec2 TexCoord; \n"+
        
        "void main(void)\n"+
        
        "{\n"+
            
            "TexCoord = aTexCoord; \n"+

            "gl_Position = uPMatrix * uVMatrix * uMMatrix * aPosition; \n"+
            
            "fs_in_color = aColor; \n"+
            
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
        
        "in vec4 fs_in_color; \n" +
        "in vec2 TexCoord; \n" +

        "out vec4 FragColor; \n" +
        
        "in vec3 out_transformedNormal; \n"+
        "in vec3 out_lightDirection; \n"+
        "in vec3 out_viewerVector; \n"+
        
        "uniform vec4 uLA; \n"+
        "uniform vec4 uLD; \n"+
        "uniform vec4 uLS; \n"+
        
        "uniform vec4 uKA; \n"+
        "uniform vec4 uKD; \n"+
        "uniform vec4 uKS; \n"+
        
        "uniform float uMaterialShininess; \n"+
        "uniform highp int uLightKeyPressed; \n"+
        
        "uniform highp sampler2D uTextureSampler; \n" +

        "void main(void) \n" +

        "{ \n" +
            "vec4 phong_ads_light; \n"+
            
            "if (uLightKeyPressed == 1)\n"+
            "{"+
        
                "vec3 normalized_transformedNormal = normalize(out_transformedNormal); \n"+
                "vec3 normalized_lightDirection = normalize(out_lightDirection); \n"+
                "vec3 normalized_viewerVector = normalize(out_viewerVector); \n"+
                
                "vec4 ambientLight = uLA * uKA; \n"+
                
                "vec4 diffuseLight = uLD * uKD * max(dot(normalized_lightDirection, normalized_transformedNormal), 0.0); \n"+
                
                "vec3 reflectionVector = reflect(-normalized_lightDirection, normalized_transformedNormal); \n"+
                
                "vec3 viewerVector = normalize(-normalized_transformedNormal); \n"+
                
                "vec4 specularLight = uLS * uKS * pow(max(dot(reflectionVector, normalized_viewerVector), 0.0), uMaterialShininess); \n"+
                
                "phong_ads_light = ambientLight + diffuseLight + specularLight; \n"+
                
                "FragColor = fs_in_color * texture(uTextureSampler, TexCoord) * phong_ads_light; \n" +
            
            "}"+
            
            "else\n"+
            "{"+
                "FragColor = fs_in_color * texture(uTextureSampler, TexCoord); \n" +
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
        GLES32.glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_COLOR, "aColor");
        GLES32.glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_TEXCOORD, "aTexCoord");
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
        
        textureSamplerUniform = GLES32.glGetUniformLocation(shaderProgramObject, "uTextureSampler");

        // provide vertex position, color, normal, texcoord, ...etc
        // Interleaved array: Position(3) + Color(3) + Normal(3) + TexCoord(2) = 11 floats per vertex
        final float cube_PCNT[] = {
            // front
            // position              // color             // normals            // texcoords
            1.0f,  1.0f,  1.0f,    1.0f, 0.0f, 0.0f,    0.0f,  0.0f,  1.0f,    1.0f, 1.0f,
            -1.0f,  1.0f,  1.0f,    1.0f, 0.0f, 0.0f,    0.0f,  0.0f,  1.0f,    0.0f, 1.0f,
            -1.0f, -1.0f,  1.0f,    1.0f, 0.0f, 0.0f,    0.0f,  0.0f,  1.0f,    0.0f, 0.0f,
            1.0f, -1.0f,  1.0f,    1.0f, 0.0f, 0.0f,    0.0f,  0.0f,  1.0f,    1.0f, 0.0f,
                                
            // right             
            // position              // color             // normals            // texcoords
            1.0f,  1.0f, -1.0f,    0.0f, 0.0f, 1.0f,    1.0f,  0.0f,  0.0f,    1.0f, 1.0f,
            1.0f,  1.0f,  1.0f,    0.0f, 0.0f, 1.0f,    1.0f,  0.0f,  0.0f,    0.0f, 1.0f,
            1.0f, -1.0f,  1.0f,    0.0f, 0.0f, 1.0f,    1.0f,  0.0f,  0.0f,    0.0f, 0.0f,
            1.0f, -1.0f, -1.0f,    0.0f, 0.0f, 1.0f,    1.0f,  0.0f,  0.0f,    1.0f, 0.0f,
                                
            // back                 
            // position              // color             // normals            // texcoords
            1.0f,  1.0f, -1.0f,    1.0f, 1.0f, 0.0f,    0.0f,  0.0f, -1.0f,    1.0f, 1.0f,
            -1.0f,  1.0f, -1.0f,    1.0f, 1.0f, 0.0f,    0.0f,  0.0f, -1.0f,    0.0f, 1.0f,
            -1.0f, -1.0f, -1.0f,    1.0f, 1.0f, 0.0f,    0.0f,  0.0f, -1.0f,    0.0f, 0.0f,
            1.0f, -1.0f, -1.0f,    1.0f, 1.0f, 0.0f,    0.0f,  0.0f, -1.0f,    1.0f, 0.0f,
                                
            // left                 
            // position              // color             // normals            // texcoords
            -1.0f,  1.0f,  1.0f,    1.0f, 0.0f, 1.0f,    -1.0f,  0.0f,  0.0f,    1.0f, 1.0f,
            -1.0f,  1.0f, -1.0f,    1.0f, 0.0f, 1.0f,    -1.0f,  0.0f,  0.0f,    0.0f, 1.0f,
            -1.0f, -1.0f, -1.0f,    1.0f, 0.0f, 1.0f,    -1.0f,  0.0f,  0.0f,    0.0f, 0.0f,
            -1.0f, -1.0f,  1.0f,    1.0f, 0.0f, 1.0f,    -1.0f,  0.0f,  0.0f,    1.0f, 0.0f,
                                
            // top                 
            // position              // color             // normals            // texcoords
            1.0f,  1.0f, -1.0f,    0.0f, 1.0f, 0.0f,    0.0f,  1.0f,  0.0f,    1.0f, 1.0f,
            -1.0f,  1.0f, -1.0f,    0.0f, 1.0f, 0.0f,    0.0f,  1.0f,  0.0f,    0.0f, 1.0f,
            -1.0f,  1.0f,  1.0f,    0.0f, 1.0f, 0.0f,    0.0f,  1.0f,  0.0f,    0.0f, 0.0f,
            1.0f,  1.0f,  1.0f,    0.0f, 1.0f, 0.0f,    0.0f,  1.0f,  0.0f,    1.0f, 0.0f,
                                
            // bottom             
            // position              // color             // normals            // texcoords
            1.0f, -1.0f,  1.0f,    1.0f, 0.5f, 0.0f,    0.0f, -1.0f,  0.0f,    1.0f, 1.0f,
            -1.0f, -1.0f,  1.0f,    1.0f, 0.5f, 0.0f,    0.0f, -1.0f,  0.0f,    0.0f, 1.0f,
            -1.0f, -1.0f, -1.0f,    1.0f, 0.5f, 0.0f,    0.0f, -1.0f,  0.0f,    0.0f, 0.0f,
            1.0f, -1.0f, -1.0f,    1.0f, 0.5f, 0.0f,    0.0f, -1.0f,  0.0f,    1.0f, 0.0f,
        };


        // gl begins
        // 1 step
        // vertex array object for arrays of vertex attributes
        // vao can be created anywhere in gpu memory
        GLES32.glGenVertexArrays(1, vao, 0);
        
        // 2 step
        GLES32.glBindVertexArray(vao[0]);
        
        // create a common vbo for interleaved data
        GLES32.glGenBuffers(1, vbo, 0);
        
        // array specific buffer
        // data will go in buffer
        // Bind the buffer
        GLES32.glBindBuffer(GLES32.GL_ARRAY_BUFFER, vbo[0]);

        // Create a native buffer for native IO for Java
        ByteBuffer byteBuffer = ByteBuffer.allocateDirect(cube_PCNT.length * 4);
        byteBuffer.order(ByteOrder.nativeOrder());
        FloatBuffer cubeBuffer = byteBuffer.asFloatBuffer();
        cubeBuffer.put(cube_PCNT);
        cubeBuffer.position(0);

        // Upload data to the bound buffer
        GLES32.glBufferData(GLES32.GL_ARRAY_BUFFER,
                            cube_PCNT.length * 4,
                            cubeBuffer,
                            GLES32.GL_STATIC_DRAW);

        // Stride = 11 floats per vertex (3 pos + 3 color + 3 normal + 2 tex)
        int stride = 11 * 4;  // 11 floats * 4 bytes per float = 44 bytes

        // for position: stride=11, offset=0 (position is first)
        GLES32.glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GLES32.GL_FLOAT, false, stride, 0);

        // for color: stride=11, offset=3 (color starts after position)
        GLES32.glVertexAttribPointer(AMC_ATTRIBUTE_COLOR, 3, GLES32.GL_FLOAT, false, stride, 3 * 4);

        // for normal: stride=11, offset=6 (normal starts after position+color)
        GLES32.glVertexAttribPointer(AMC_ATTRIBUTE_NORMAL, 3, GLES32.GL_FLOAT, false, stride, 6 * 4);

        // for texcoord: stride=11, offset=9 (texcoord starts after position+color+normal)
        GLES32.glVertexAttribPointer(AMC_ATTRIBUTE_TEXCOORD, 2, GLES32.GL_FLOAT, false, stride, 9 * 4);

        // Enable binding points
        GLES32.glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
        GLES32.glEnableVertexAttribArray(AMC_ATTRIBUTE_COLOR);
        GLES32.glEnableVertexAttribArray(AMC_ATTRIBUTE_TEXCOORD);
        GLES32.glEnableVertexAttribArray(AMC_ATTRIBUTE_NORMAL);
        
        GLES32.glBindBuffer(GLES32.GL_ARRAY_BUFFER, 0);
        
        // vao related step
        GLES32.glBindVertexArray(0);
        
        // Depth Initialization
        GLES32.glClearDepthf(1.0f);
        GLES32.glEnable(GLES32.GL_DEPTH_TEST);
        GLES32.glDepthFunc(GLES32.GL_LEQUAL);

        // Clear Color (black background for better visibility)
        GLES32.glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

        // Load Marble Texture
        texture_marble[0] = LoadGLTexture(R.raw.marble);
        if(texture_marble[0] == 0)
        {
            System.out.println("AMC: LoadGLTexture Failed for Marble \n");
            return (-1);
        }
        
        Matrix.setIdentityM(perspectiveProjectionMatrix, 0);

        // warmup resize
	    //resize(WIN_WIDTH, WIN_HEIGHT);
	    
        return 0;
    }

    private int LoadGLTexture(int imageFileResourceID)
    {
        // decide whether android should scale texture image by default
        BitmapFactory.Options options = new BitmapFactory.Options();
        
        options.inScaled = false;

        // create bitmap of image
        Bitmap bitmap = BitmapFactory.decodeResource(context.getResources(), imageFileResourceID, options);

        // create texture object
        int[] texture = new int[1];

        GLES32.glGenTextures(1, texture, 0);

        GLES32.glBindTexture(GLES32.GL_TEXTURE_2D, texture[0]);

        GLES32.glPixelStorei(GLES32.GL_UNPACK_ALIGNMENT, 1);
        GLES32.glTexParameteri(GLES32.GL_TEXTURE_2D, GLES32.GL_TEXTURE_MAG_FILTER, GLES32.GL_LINEAR);
        GLES32.glTexParameteri(GLES32.GL_TEXTURE_2D, GLES32.GL_TEXTURE_MIN_FILTER, GLES32.GL_LINEAR_MIPMAP_LINEAR);

        // create texture
        android.opengl.GLUtils.texImage2D(GLES32.GL_TEXTURE_2D, 0, bitmap, 0);

        // generate mipmap
        GLES32.glGenerateMipmap(GLES32.GL_TEXTURE_2D);

        // Unbind Texture
        GLES32.glBindTexture(GLES32.GL_TEXTURE_2D, 0);

        return texture[0];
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

        // Use shaderProgramObject
        GLES32.glUseProgram(shaderProgramObject);
        
        // 1. Create the Model-View Matrix (start as identity)
        float modelMatrix[] = new float[16];
        float viewMatrix[] = new float[16];

        Matrix.setIdentityM(modelMatrix, 0);
        Matrix.setIdentityM(viewMatrix, 0);

        // 2. Apply Translation
        Matrix.translateM(modelMatrix, 0, 0.0f, 0.0f, -7.0f);

        // 3. Apply Rotations
        Matrix.rotateM(modelMatrix, 0, angleCube, 1.0f, 0.0f, 0.0f);
        Matrix.rotateM(modelMatrix, 0, angleCube, 0.0f, 1.0f, 0.0f);
        Matrix.rotateM(modelMatrix, 0, angleCube, 0.0f, 0.0f, 1.0f);

        // 4. Apply Scale
        Matrix.scaleM(modelMatrix, 0, 0.75f, 0.75f, 0.75f);

        GLES32.glUniformMatrix4fv(modelMatrixUniform, 1, false, modelMatrix, 0);
        GLES32.glUniformMatrix4fv(viewMatrixUniform, 1, false, viewMatrix, 0);
        GLES32.glUniformMatrix4fv(projectionMatrixUniform, 1, false, perspectiveProjectionMatrix, 0);

        if(bLight == true)
        {
            // if 1 in shader then light
            ByteBuffer lpByteBuffer = ByteBuffer.allocateDirect(lightPosition.length * 4);
            lpByteBuffer.order(ByteOrder.nativeOrder());
            FloatBuffer lightPositionBuffer = lpByteBuffer.asFloatBuffer();
            lightPositionBuffer.put(lightPosition);
            lightPositionBuffer.position(0);

            GLES32.glUniform4fv(lightPositionUniform, 1, lightPositionBuffer);
            GLES32.glUniform4fv(laUniform, 1, lightAmbient, 0);
            GLES32.glUniform4fv(ldUniform, 1, lightDiffuse, 0);
            GLES32.glUniform4fv(lsUniform, 1, lightSpecular, 0);
            
            GLES32.glUniform4fv(kdUniform, 1, materialDiffuse, 0);
            GLES32.glUniform4fv(kaUniform, 1, materialAmbient, 0);
            GLES32.glUniform4fv(ksUniform, 1, materialSpecular, 0);
            GLES32.glUniform1f(materialShininessUniform, materialShininess);
            
            GLES32.glUniform1i(lightKeyPressedUniform, 1);
        }
        else
        {
            // no light in shader
            GLES32.glUniform1i(lightKeyPressedUniform, 0);
        }

        // Activate texture unit 0
        GLES32.glActiveTexture(GLES32.GL_TEXTURE0);
        
        // Bind the texture (texture_marble) to texture unit 0
        GLES32.glBindTexture(GLES32.GL_TEXTURE_2D, texture_marble[0]);
        
        GLES32.glUniform1i(textureSamplerUniform, 0);

        GLES32.glBindVertexArray(vao[0]);
        
        // Now draw using indices
        GLES32.glDrawArrays(GLES32.GL_TRIANGLE_FAN, 0, 4);
        GLES32.glDrawArrays(GLES32.GL_TRIANGLE_FAN, 4, 4);
        GLES32.glDrawArrays(GLES32.GL_TRIANGLE_FAN, 8, 4);
        GLES32.glDrawArrays(GLES32.GL_TRIANGLE_FAN, 12, 4);
        GLES32.glDrawArrays(GLES32.GL_TRIANGLE_FAN, 16, 4);
        GLES32.glDrawArrays(GLES32.GL_TRIANGLE_FAN, 20, 4);

        // Unbind VAO
        GLES32.glBindVertexArray(0);
        
        // Unload
        GLES32.glUseProgram(0);

        // SwapBuffers
        requestRender();
    }

    private void update()
    {
        // code
        angleCube += 1.0f;
        if(angleCube >= 360.0f)
        {
            angleCube -= 360.0f;
        }
    }

    private void uninitialize()
    {
    
        // code
        
        // free vbo
        if(vbo[0] > 0)
        {
            GLES32.glDeleteBuffers(1, vbo, 0);
            vbo[0] = 0;
        }
        
        if(texture_marble[0] >= 0)
        {
            GLES32.glDeleteTextures(1, texture_marble, 0);
            texture_marble[0] = 0;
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
