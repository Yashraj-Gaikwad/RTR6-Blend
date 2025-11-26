package com.amc.window;

import android.content.Context;
import android.content.res.AssetManager;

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
import android.opengl.GLES32;

// packages for native java io
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.FloatBuffer;
import java.nio.IntBuffer;
import java.io.BufferedReader;
import java.io.InputStreamReader;
import java.io.IOException;
import java.util.ArrayList;

// matrix operations
import android.opengl.Matrix;

public class GLESView extends GLSurfaceView implements GLSurfaceView.Renderer, OnGestureListener, OnDoubleTapListener
{
    private final static int AMC_ATTRIBUTE_POSITION = 0;
    private final static int AMC_ATTRIBUTE_NORMAL = 1;
    private final static int AMC_ATTRIBUTE_TEXCOORD = 2;
    
    private Context context;
    private GestureDetector gestureDetector;
    private AssetManager assetManager;
    
    // Shader program
    private int shaderProgramObject = 0;
    
    // VAO and VBOs
    private int vao[] = new int[1];
    private int vbo_position[] = new int[1];
    private int vbo_normal[] = new int[1];
    private int vbo_texcoord[] = new int[1];
    private int vbo_element[] = new int[1];
    
    // Uniforms
    private int mvpMatrixUniform = 0;
    private int modelMatrixUniform = 0;
    private int viewMatrixUniform = 0;
    private int normalMatrixUniform = 0;
    private int textureSamplerUniform = 0;
    
    // Light uniforms
    private int lightPos0Uniform = 0;
    private int lightColor0Uniform = 0;
    private int lightPos1Uniform = 0;
    private int lightColor1Uniform = 0;
    private int lightPos2Uniform = 0;
    private int lightColor2Uniform = 0;
    private int viewPosUniform = 0;
    private int lightingEnabledUniform = 0;
    
    // Material uniforms
    private int shininessUniform = 0;
    private int metallicUniform = 0;
    private int roughnessUniform = 0;
    private int materialColorUniform = 0;
    
    // Matrices
    private float perspectiveProjectionMatrix[] = new float[16];
    
    // Mesh data
    private ArrayList<Float> vertices = new ArrayList<>();
    private ArrayList<Float> normals = new ArrayList<>();
    private ArrayList<Float> texCoords = new ArrayList<>();
    private ArrayList<Integer> indices = new ArrayList<>();
    private int numElements = 0;
    
    // Light animation
    private float lightAngle0 = 0.0f;
    private float lightAngle1 = 120.0f;
    private float lightAngle2 = 240.0f;
    private float lightRadius = 15.0f;  // Increased from 6.0f to keep lights farther away
    private float lightHeight = 8.0f;   // Increased from 3.0f
    
    // Material properties
    private float materialShininess = 64.0f;
    private float materialMetallic = 0.5f;
    private float materialRoughness = 0.3f;
    private float materialR = 0.8f;
    private float materialG = 0.8f;
    private float materialB = 0.8f;
    
    // Lighting toggle
    private boolean bLight = false;  // Start with lighting OFF so user can see white cube initially
    
    // Starfield
    private int starVao[] = new int[1];
    private int starVbo[] = new int[1];
    private int starShaderProgram = 0;
    private int starMvpUniform = 0;
    private int numStars = 500;
    private float starfieldRotation = 0.0f;


    // Constructor
    public GLESView(Context _context)
    {
        super(_context);
        
        context = _context;
        assetManager = context.getAssets();

        // Initialization of OpenGL ES
        setEGLContextClientVersion(3);

        // set renderer
        setRenderer(this);
        setRenderMode(GLSurfaceView.RENDERMODE_WHEN_DIRTY);

        // create GestureDetector
        gestureDetector = new GestureDetector(context, this, null, false);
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
        // Toggle lighting
        bLight = !bLight;
        System.out.println("AMC: Lighting " + (bLight ? "ON" : "OFF"));
        System.out.println("AMC: numElements = " + numElements);
        System.out.println("AMC: Light radius = " + lightRadius + ", height = " + lightHeight);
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
        printGLESInfo(gl);

        int status[] = new int[1];
        int infoLogLength[] = new int[1];
        String szInfoLog = null;
        
        // Vertex Shader with lighting
        final String vertexShaderSourceCode = 
        "#version 320 es \n" +
        "precision highp float; \n" +
        "in vec4 aPosition; \n" +
        "in vec3 aNormal; \n" +
        "in vec2 aTexCoord; \n" +
        "uniform mat4 uMVPMatrix; \n" +
        "uniform mat4 uModelMatrix; \n" +
        "uniform mat4 uViewMatrix; \n" +
        "uniform mat3 uNormalMatrix; \n" +
        "out vec3 vFragPos; \n" +
        "out vec3 vNormal; \n" +
        "out vec2 vTexCoord; \n" +
        "void main(void) \n" +
        "{ \n" +
            "vFragPos = vec3(uModelMatrix * aPosition); \n" +
            "vNormal = normalize(vec3(uNormalMatrix * aNormal)); \n" +
            "vTexCoord = aTexCoord; \n" +
            "gl_Position = uMVPMatrix * aPosition; \n" +
        "} \n";
        
        int vertexShaderObject = GLES32.glCreateShader(GLES32.GL_VERTEX_SHADER);
        GLES32.glShaderSource(vertexShaderObject, vertexShaderSourceCode);
        GLES32.glCompileShader(vertexShaderObject);
        
        GLES32.glGetShaderiv(vertexShaderObject, GLES32.GL_COMPILE_STATUS, status, 0);
        if(status[0] == GLES32.GL_FALSE)
        {
            GLES32.glGetShaderiv(vertexShaderObject, GLES32.GL_INFO_LOG_LENGTH, infoLogLength, 0);
            if(infoLogLength[0] > 0)
            {
                szInfoLog = GLES32.glGetShaderInfoLog(vertexShaderObject);
                if(szInfoLog != null)
                {    
                    System.out.println("AMC: Vertex Shader Compilation Log = " + szInfoLog);
                }
            }
            uninitialize();
            System.exit(0);
        }
        
        // Fragment Shader with 3-light Phong lighting
        status[0] = 0;
        infoLogLength[0] = 0;
        szInfoLog = null;
        
        final String fragmentShaderSourceCode = 
        "#version 320 es \n" +
        "precision highp float; \n" +
        "in vec3 vNormal; \n" +
        "in vec3 vFragPos; \n" +
        "in vec2 vTexCoord; \n" +
        "uniform vec3 uLightPos0; \n" +
        "uniform vec3 uLightColor0; \n" +
        "uniform vec3 uLightPos1; \n" +
        "uniform vec3 uLightColor1; \n" +
        "uniform vec3 uLightPos2; \n" +
        "uniform vec3 uLightColor2; \n" +
        "uniform vec3 uViewPos; \n" +
        "uniform int uLightingEnabled; \n" +
        "uniform float uShininess; \n" +
        "uniform float uMetallic; \n" +
        "uniform float uRoughness; \n" +
        "uniform vec3 uMaterialColor; \n" +
        "uniform sampler2D uTextureSampler; \n" +
        "out vec4 Fragcolor; \n" +
        "vec3 calculateLight(vec3 lightPos, vec3 lightColor, vec3 norm, vec3 viewDir) \n" +
        "{ \n" +
            "vec3 lightDir = normalize(lightPos - vFragPos); \n" +
            "vec3 reflectDir = reflect(-lightDir, norm); \n" +
            "float diff = max(dot(norm, lightDir), 0.0f); \n" +
            "float spec = pow(max(dot(viewDir, reflectDir), 0.0f), uShininess); \n" +
            "vec3 diffuse = diff * lightColor * 0.8f; \n" +
            "vec3 specular = spec * lightColor * 0.5f; \n" +
            "return diffuse + specular; \n" +
        "} \n" +
        "void main(void) \n" +
        "{ \n" +
            "if(uLightingEnabled == 0) \n" +
            "{ \n" +
                "Fragcolor = vec4(1.0f, 1.0f, 1.0f, 1.0f); \n" +
                "return; \n" +
            "} \n" +
            "vec3 norm = normalize(vNormal); \n" +
            "vec3 viewDir = normalize(uViewPos - vFragPos); \n" +
            "vec3 ambient = 0.7f * uMaterialColor; \n" +
            "vec3 light0 = calculateLight(uLightPos0, uLightColor0, norm, viewDir); \n" +
            "vec3 light1 = calculateLight(uLightPos1, uLightColor1, norm, viewDir); \n" +
            "vec3 light2 = calculateLight(uLightPos2, uLightColor2, norm, viewDir); \n" +
            "vec3 result = ambient + 0.3f * (light0 + light1 + light2); \n" +
            "Fragcolor = vec4(clamp(result, 0.0f, 1.0f), 1.0f); \n" +
        "} \n";

        int fragmentShaderObject = GLES32.glCreateShader(GLES32.GL_FRAGMENT_SHADER);
        GLES32.glShaderSource(fragmentShaderObject, fragmentShaderSourceCode);
        GLES32.glCompileShader(fragmentShaderObject);
        
        GLES32.glGetShaderiv(fragmentShaderObject, GLES32.GL_COMPILE_STATUS, status, 0);
        if(status[0] == GLES32.GL_FALSE)
        {
            GLES32.glGetShaderiv(fragmentShaderObject, GLES32.GL_INFO_LOG_LENGTH, infoLogLength, 0);
            if(infoLogLength[0] > 0)
            {
                szInfoLog = GLES32.glGetShaderInfoLog(fragmentShaderObject);
                if(szInfoLog != null)
                {
                    System.out.println("AMC: Fragment Shader Compilation Log = " + szInfoLog);
                }
            }
            uninitialize();
            System.exit(0);
        }
        
        // Link shader program
        shaderProgramObject = GLES32.glCreateProgram();
        GLES32.glAttachShader(shaderProgramObject, vertexShaderObject);
        GLES32.glAttachShader(shaderProgramObject, fragmentShaderObject);
        
        GLES32.glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_POSITION, "aPosition");
        GLES32.glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_NORMAL, "aNormal");
        GLES32.glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_TEXCOORD, "aTexCoord");

        GLES32.glLinkProgram(shaderProgramObject);
        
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
                }
            }
            uninitialize();
        }
        
        // Get uniform locations
        mvpMatrixUniform = GLES32.glGetUniformLocation(shaderProgramObject, "uMVPMatrix");
        modelMatrixUniform = GLES32.glGetUniformLocation(shaderProgramObject, "uModelMatrix");
        viewMatrixUniform = GLES32.glGetUniformLocation(shaderProgramObject, "uViewMatrix");
        normalMatrixUniform = GLES32.glGetUniformLocation(shaderProgramObject, "uNormalMatrix");
        textureSamplerUniform = GLES32.glGetUniformLocation(shaderProgramObject, "uTextureSampler");
        
        lightPos0Uniform = GLES32.glGetUniformLocation(shaderProgramObject, "uLightPos0");
        lightColor0Uniform = GLES32.glGetUniformLocation(shaderProgramObject, "uLightColor0");
        lightPos1Uniform = GLES32.glGetUniformLocation(shaderProgramObject, "uLightPos1");
        lightColor1Uniform = GLES32.glGetUniformLocation(shaderProgramObject, "uLightColor1");
        lightPos2Uniform = GLES32.glGetUniformLocation(shaderProgramObject, "uLightPos2");
        lightColor2Uniform = GLES32.glGetUniformLocation(shaderProgramObject, "uLightColor2");
        viewPosUniform = GLES32.glGetUniformLocation(shaderProgramObject, "uViewPos");
        lightingEnabledUniform = GLES32.glGetUniformLocation(shaderProgramObject, "uLightingEnabled");
        
        shininessUniform = GLES32.glGetUniformLocation(shaderProgramObject, "uShininess");
        metallicUniform = GLES32.glGetUniformLocation(shaderProgramObject, "uMetallic");
        roughnessUniform = GLES32.glGetUniformLocation(shaderProgramObject, "uRoughness");
        materialColorUniform = GLES32.glGetUniformLocation(shaderProgramObject, "uMaterialColor");
        
        // Set default material properties
        GLES32.glUniform1f(shininessUniform, materialShininess);
        GLES32.glUniform1f(metallicUniform, materialMetallic);
        GLES32.glUniform1f(roughnessUniform, materialRoughness);
        GLES32.glUniform3f(materialColorUniform, materialR, materialG, materialB);
        
        // Initialize starfield
        initializeStarfield();
        
        // Load OBJ mesh or use default cube
        try {
            loadMeshFromAssets("Suzanne.obj");
        } catch (IOException e) {
            System.out.println("AMC: Failed to load Suzanne.obj, using default cube: " + e.getMessage());
            createDefaultCube();
        }
        
        // Create VAO and VBOs
        GLES32.glGenVertexArrays(1, vao, 0);
        GLES32.glBindVertexArray(vao[0]);
        
        // Position VBO
        GLES32.glGenBuffers(1, vbo_position, 0);
        GLES32.glBindBuffer(GLES32.GL_ARRAY_BUFFER, vbo_position[0]);
        
        float[] posArray = new float[vertices.size()];
        for(int i = 0; i < vertices.size(); i++) posArray[i] = vertices.get(i);
        
        ByteBuffer posByteBuffer = ByteBuffer.allocateDirect(posArray.length * 4);
        posByteBuffer.order(ByteOrder.nativeOrder());
        FloatBuffer posBuffer = posByteBuffer.asFloatBuffer();
        posBuffer.put(posArray);
        posBuffer.position(0);
        
        GLES32.glBufferData(GLES32.GL_ARRAY_BUFFER, posArray.length * 4, posBuffer, GLES32.GL_STATIC_DRAW);
        GLES32.glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GLES32.GL_FLOAT, false, 0, 0);
        GLES32.glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
        GLES32.glBindBuffer(GLES32.GL_ARRAY_BUFFER, 0);
        
        // Normal VBO
        GLES32.glGenBuffers(1, vbo_normal, 0);
        GLES32.glBindBuffer(GLES32.GL_ARRAY_BUFFER, vbo_normal[0]);
        
        float[] normArray = new float[normals.size()];
        for(int i = 0; i < normals.size(); i++) normArray[i] = normals.get(i);
        
        ByteBuffer normByteBuffer = ByteBuffer.allocateDirect(normArray.length * 4);
        normByteBuffer.order(ByteOrder.nativeOrder());
        FloatBuffer normBuffer = normByteBuffer.asFloatBuffer();
        normBuffer.put(normArray);
        normBuffer.position(0);
        
        GLES32.glBufferData(GLES32.GL_ARRAY_BUFFER, normArray.length * 4, normBuffer, GLES32.GL_STATIC_DRAW);
        GLES32.glVertexAttribPointer(AMC_ATTRIBUTE_NORMAL, 3, GLES32.GL_FLOAT, false, 0, 0);
        GLES32.glEnableVertexAttribArray(AMC_ATTRIBUTE_NORMAL);
        GLES32.glBindBuffer(GLES32.GL_ARRAY_BUFFER, 0);
        
        // TexCoord VBO
        GLES32.glGenBuffers(1, vbo_texcoord, 0);
        GLES32.glBindBuffer(GLES32.GL_ARRAY_BUFFER, vbo_texcoord[0]);
        
        float[] texArray = new float[texCoords.size()];
        for(int i = 0; i < texCoords.size(); i++) texArray[i] = texCoords.get(i);
        
        ByteBuffer texByteBuffer = ByteBuffer.allocateDirect(texArray.length * 4);
        texByteBuffer.order(ByteOrder.nativeOrder());
        FloatBuffer texBuffer = texByteBuffer.asFloatBuffer();
        texBuffer.put(texArray);
        texBuffer.position(0);
        
        GLES32.glBufferData(GLES32.GL_ARRAY_BUFFER, texArray.length * 4, texBuffer, GLES32.GL_STATIC_DRAW);
        GLES32.glVertexAttribPointer(AMC_ATTRIBUTE_TEXCOORD, 2, GLES32.GL_FLOAT, false, 0, 0);
        GLES32.glEnableVertexAttribArray(AMC_ATTRIBUTE_TEXCOORD);
        GLES32.glBindBuffer(GLES32.GL_ARRAY_BUFFER, 0);
        
        // Element buffer
        GLES32.glGenBuffers(1, vbo_element, 0);
        GLES32.glBindBuffer(GLES32.GL_ELEMENT_ARRAY_BUFFER, vbo_element[0]);
        
        int[] indArray = new int[indices.size()];
        for(int i = 0; i < indices.size(); i++) indArray[i] = indices.get(i);
        numElements = indices.size();
        
        IntBuffer indBuffer = IntBuffer.allocate(indArray.length);
        indBuffer.put(indArray);
        indBuffer.position(0);
        
        GLES32.glBufferData(GLES32.GL_ELEMENT_ARRAY_BUFFER, indArray.length * 4, indBuffer, GLES32.GL_STATIC_DRAW);
        
        GLES32.glBindVertexArray(0);
        
        // Depth setup
        GLES32.glClearDepthf(1.0f);
        GLES32.glEnable(GLES32.GL_DEPTH_TEST);
        GLES32.glDepthFunc(GLES32.GL_LEQUAL);
        GLES32.glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

        Matrix.setIdentityM(perspectiveProjectionMatrix, 0);
        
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
        GLES32.glClear(GLES32.GL_COLOR_BUFFER_BIT | GLES32.GL_DEPTH_BUFFER_BIT);

        // Draw starfield
        displayStarfield();
        
        // Setup matrices
        float modelMatrix[] = new float[16];
        float viewMatrix[] = new float[16];
        float modelViewMatrix[] = new float[16];
        float modelViewProjectionMatrix[] = new float[16];
        float normalMatrix[] = new float[9];
        
        Matrix.setIdentityM(modelMatrix, 0);
        Matrix.setIdentityM(viewMatrix, 0);
        
        // Translate model
        Matrix.translateM(modelMatrix, 0, 0.0f, 0.0f, -5.0f);
        
        // Calculate matrices
        Matrix.multiplyMM(modelViewMatrix, 0, viewMatrix, 0, modelMatrix, 0);
        Matrix.multiplyMM(modelViewProjectionMatrix, 0, perspectiveProjectionMatrix, 0, modelViewMatrix, 0);
        
        // Extract normal matrix (inverse transpose of model-view)
        for(int i = 0; i < 3; i++) {
            for(int j = 0; j < 3; j++) {
                normalMatrix[i * 3 + j] = modelViewMatrix[i * 4 + j];
            }
        }
        
        // Use shader
        GLES32.glUseProgram(shaderProgramObject);
        
        // Set matrices
        GLES32.glUniformMatrix4fv(mvpMatrixUniform, 1, false, modelViewProjectionMatrix, 0);
        GLES32.glUniformMatrix4fv(modelMatrixUniform, 1, false, modelMatrix, 0);
        GLES32.glUniformMatrix4fv(viewMatrixUniform, 1, false, viewMatrix, 0);
        GLES32.glUniformMatrix3fv(normalMatrixUniform, 1, false, normalMatrix, 0);
        
        // Calculate light positions
        double angle0Rad = lightAngle0 * Math.PI / 180.0;
        double angle1Rad = lightAngle1 * Math.PI / 180.0;
        double angle2Rad = lightAngle2 * Math.PI / 180.0;
        
        float light0X = lightRadius * (float)Math.cos(angle0Rad);
        float light0Y = lightHeight;
        float light0Z = lightRadius * (float)Math.sin(angle0Rad);
        
        float light1X = lightRadius * (float)Math.cos(angle1Rad);
        float light1Y = lightHeight;
        float light1Z = lightRadius * (float)Math.sin(angle1Rad);
        
        float light2X = lightRadius * (float)Math.cos(angle2Rad);
        float light2Y = lightHeight;
        float light2Z = lightRadius * (float)Math.sin(angle2Rad);
        
        // Set light uniforms
        GLES32.glUniform3f(lightPos0Uniform, light0X, light0Y, light0Z);
        GLES32.glUniform3f(lightColor0Uniform, 1.0f, 0.0f, 0.0f); // Red
        
        GLES32.glUniform3f(lightPos1Uniform, light1X, light1Y, light1Z);
        GLES32.glUniform3f(lightColor1Uniform, 0.0f, 1.0f, 0.0f); // Green
        
        GLES32.glUniform3f(lightPos2Uniform, light2X, light2Y, light2Z);
        GLES32.glUniform3f(lightColor2Uniform, 0.0f, 0.0f, 1.0f); // Blue
        
        // Set view position
        GLES32.glUniform3f(viewPosUniform, 0.0f, 0.0f, 5.0f);
        
        // Set lighting enabled
        GLES32.glUniform1i(lightingEnabledUniform, bLight ? 1 : 0);
        
        // Draw mesh
        GLES32.glBindVertexArray(vao[0]);
        if(numElements > 0) {
            GLES32.glDrawElements(GLES32.GL_TRIANGLES, numElements, GLES32.GL_UNSIGNED_INT, 0);
        } else {
            System.out.println("AMC: WARNING - numElements is 0!");
        }
        GLES32.glBindVertexArray(0);
        
        GLES32.glUseProgram(0);
        
        requestRender();
    }

    private void update()
    {
        // Update light angles
        lightAngle0 += 1.0f;
        if(lightAngle0 >= 360.0f) lightAngle0 -= 360.0f;
        
        lightAngle1 += 1.0f;
        if(lightAngle1 >= 360.0f) lightAngle1 -= 360.0f;
        
        lightAngle2 += 1.0f;
        if(lightAngle2 >= 360.0f) lightAngle2 -= 360.0f;
    }

    private void uninitialize()
    {
        // Clean up mesh buffers
        if(vbo_position[0] > 0) {
            GLES32.glDeleteBuffers(1, vbo_position, 0);
            vbo_position[0] = 0;
        }
        if(vbo_normal[0] > 0) {
            GLES32.glDeleteBuffers(1, vbo_normal, 0);
            vbo_normal[0] = 0;
        }
        if(vbo_texcoord[0] > 0) {
            GLES32.glDeleteBuffers(1, vbo_texcoord, 0);
            vbo_texcoord[0] = 0;
        }
        if(vbo_element[0] > 0) {
            GLES32.glDeleteBuffers(1, vbo_element, 0);
            vbo_element[0] = 0;
        }
        if(vao[0] > 0) {
            GLES32.glDeleteVertexArrays(1, vao, 0);
            vao[0] = 0;
        }
        
        // Clean up starfield
        if(starVbo[0] > 0) {
            GLES32.glDeleteBuffers(1, starVbo, 0);
            starVbo[0] = 0;
        }
        if(starVao[0] > 0) {
            GLES32.glDeleteVertexArrays(1, starVao, 0);
            starVao[0] = 0;
        }
        
        // Clean up shader programs
        if(shaderProgramObject > 0) {
            GLES32.glUseProgram(shaderProgramObject);
            int numShaders[] = new int[1];
            GLES32.glGetProgramiv(shaderProgramObject, GLES32.GL_ATTACHED_SHADERS, numShaders, 0);
            if(numShaders[0] > 0) {
                int[] pShaders = new int[numShaders[0]];
                int[] count = new int[1];
                GLES32.glGetAttachedShaders(shaderProgramObject, numShaders[0], count, 0, pShaders, 0);
                for(int i = 0; i < numShaders[0]; i++) {
                    GLES32.glDetachShader(shaderProgramObject, pShaders[i]);
                    GLES32.glDeleteShader(pShaders[i]);
                }
            }
            GLES32.glUseProgram(0);
            GLES32.glDeleteProgram(shaderProgramObject);
            shaderProgramObject = 0;
        }
        
        if(starShaderProgram > 0) {
            GLES32.glUseProgram(starShaderProgram);
            int numShaders[] = new int[1];
            GLES32.glGetProgramiv(starShaderProgram, GLES32.GL_ATTACHED_SHADERS, numShaders, 0);
            if(numShaders[0] > 0) {
                int[] pShaders = new int[numShaders[0]];
                int[] count = new int[1];
                GLES32.glGetAttachedShaders(starShaderProgram, numShaders[0], count, 0, pShaders, 0);
                for(int i = 0; i < numShaders[0]; i++) {
                    GLES32.glDetachShader(starShaderProgram, pShaders[i]);
                    GLES32.glDeleteShader(pShaders[i]);
                }
            }
            GLES32.glUseProgram(0);
            GLES32.glDeleteProgram(starShaderProgram);
            starShaderProgram = 0;
        }
    }
    
    private void initializeStarfield()
    {
        // Starfield vertex shader
        final String starVertexShader = 
        "#version 320 es \n" +
        "in vec3 aPosition; \n" +
        "uniform mat4 uMVPMatrix; \n" +
        "void main(void) \n" +
        "{ \n" +
            "gl_Position = uMVPMatrix * vec4(aPosition, 1.0f); \n" +
            "gl_PointSize = 3.0f; \n" +
        "} \n";
        
        // Starfield fragment shader
        final String starFragmentShader = 
        "#version 320 es \n" +
        "precision highp float; \n" +
        "out vec4 FragColor; \n" +
        "void main(void) \n" +
        "{ \n" +
            "FragColor = vec4(1.0f, 1.0f, 1.0f, 1.0f); \n" +
        "} \n";
        
        // Compile shaders
        int starVS = GLES32.glCreateShader(GLES32.GL_VERTEX_SHADER);
        GLES32.glShaderSource(starVS, starVertexShader);
        GLES32.glCompileShader(starVS);
        
        int starFS = GLES32.glCreateShader(GLES32.GL_FRAGMENT_SHADER);
        GLES32.glShaderSource(starFS, starFragmentShader);
        GLES32.glCompileShader(starFS);
        
        // Link program
        starShaderProgram = GLES32.glCreateProgram();
        GLES32.glAttachShader(starShaderProgram, starVS);
        GLES32.glAttachShader(starShaderProgram, starFS);
        GLES32.glBindAttribLocation(starShaderProgram, 0, "aPosition");
        GLES32.glLinkProgram(starShaderProgram);
        
        GLES32.glDeleteShader(starVS);
        GLES32.glDeleteShader(starFS);
        
        starMvpUniform = GLES32.glGetUniformLocation(starShaderProgram, "uMVPMatrix");
        
        // Generate star positions
        float[] starPositions = new float[numStars * 3];
        java.util.Random rand = new java.util.Random(12345);
        
        for(int i = 0; i < numStars; i++) {
            float theta = (rand.nextFloat() * 360.0f) * (float)Math.PI / 180.0f;
            float phi = (rand.nextFloat() * 180.0f) * (float)Math.PI / 180.0f;
            float radius = 50.0f;
            
            starPositions[i * 3 + 0] = radius * (float)Math.sin(phi) * (float)Math.cos(theta);
            starPositions[i * 3 + 1] = radius * (float)Math.cos(phi);
            starPositions[i * 3 + 2] = radius * (float)Math.sin(phi) * (float)Math.sin(theta);
        }
        
        // Create VAO and VBO
        GLES32.glGenVertexArrays(1, starVao, 0);
        GLES32.glBindVertexArray(starVao[0]);
        
        GLES32.glGenBuffers(1, starVbo, 0);
        GLES32.glBindBuffer(GLES32.GL_ARRAY_BUFFER, starVbo[0]);
        
        ByteBuffer starByteBuffer = ByteBuffer.allocateDirect(starPositions.length * 4);
        starByteBuffer.order(ByteOrder.nativeOrder());
        FloatBuffer starBuffer = starByteBuffer.asFloatBuffer();
        starBuffer.put(starPositions);
        starBuffer.position(0);
        
        GLES32.glBufferData(GLES32.GL_ARRAY_BUFFER, starPositions.length * 4, starBuffer, GLES32.GL_STATIC_DRAW);
        
        GLES32.glVertexAttribPointer(0, 3, GLES32.GL_FLOAT, false, 3 * 4, 0);
        GLES32.glEnableVertexAttribArray(0);
        
        GLES32.glBindBuffer(GLES32.GL_ARRAY_BUFFER, 0);
        GLES32.glBindVertexArray(0);
    }
    
    private void displayStarfield()
    {
        float starMatrix[] = new float[16];
        float starMVP[] = new float[16];
        
        Matrix.setIdentityM(starMatrix, 0);
        Matrix.rotateM(starMatrix, 0, starfieldRotation, 0.0f, 1.0f, 0.0f);
        Matrix.multiplyMM(starMVP, 0, perspectiveProjectionMatrix, 0, starMatrix, 0);
        
        // Disable depth test for starfield so it doesn't interfere with cube
        GLES32.glDisable(GLES32.GL_DEPTH_TEST);
        
        GLES32.glUseProgram(starShaderProgram);
        GLES32.glUniformMatrix4fv(starMvpUniform, 1, false, starMVP, 0);
        
        GLES32.glBindVertexArray(starVao[0]);
        // Note: glPointSize is not available in OpenGL ES, point size is set in vertex shader
        GLES32.glDrawArrays(GLES32.GL_POINTS, 0, numStars);
        GLES32.glBindVertexArray(0);
        
        GLES32.glUseProgram(0);
        
        // Re-enable depth test for cube
        GLES32.glEnable(GLES32.GL_DEPTH_TEST);
        
        starfieldRotation += 0.01f;
    }
    
    private void createDefaultCube()
    {
        // Simple cube geometry
        float[] cubeVertices = {
            // Front face
            -1.0f, -1.0f,  1.0f,
             1.0f, -1.0f,  1.0f,
             1.0f,  1.0f,  1.0f,
            -1.0f,  1.0f,  1.0f,
            // Back face
            -1.0f, -1.0f, -1.0f,
            -1.0f,  1.0f, -1.0f,
             1.0f,  1.0f, -1.0f,
             1.0f, -1.0f, -1.0f,
            // Top face
            -1.0f,  1.0f, -1.0f,
            -1.0f,  1.0f,  1.0f,
             1.0f,  1.0f,  1.0f,
             1.0f,  1.0f, -1.0f,
            // Bottom face
            -1.0f, -1.0f, -1.0f,
             1.0f, -1.0f, -1.0f,
             1.0f, -1.0f,  1.0f,
            -1.0f, -1.0f,  1.0f,
            // Right face
             1.0f, -1.0f, -1.0f,
             1.0f,  1.0f, -1.0f,
             1.0f,  1.0f,  1.0f,
             1.0f, -1.0f,  1.0f,
            // Left face
            -1.0f, -1.0f, -1.0f,
            -1.0f, -1.0f,  1.0f,
            -1.0f,  1.0f,  1.0f,
            -1.0f,  1.0f, -1.0f
        };
        
        float[] cubeNormals = {
            // Front
             0.0f,  0.0f,  1.0f,
             0.0f,  0.0f,  1.0f,
             0.0f,  0.0f,  1.0f,
             0.0f,  0.0f,  1.0f,
            // Back
             0.0f,  0.0f, -1.0f,
             0.0f,  0.0f, -1.0f,
             0.0f,  0.0f, -1.0f,
             0.0f,  0.0f, -1.0f,
            // Top
             0.0f,  1.0f,  0.0f,
             0.0f,  1.0f,  0.0f,
             0.0f,  1.0f,  0.0f,
             0.0f,  1.0f,  0.0f,
            // Bottom
             0.0f, -1.0f,  0.0f,
             0.0f, -1.0f,  0.0f,
             0.0f, -1.0f,  0.0f,
             0.0f, -1.0f,  0.0f,
            // Right
             1.0f,  0.0f,  0.0f,
             1.0f,  0.0f,  0.0f,
             1.0f,  0.0f,  0.0f,
             1.0f,  0.0f,  0.0f,
            // Left
            -1.0f,  0.0f,  0.0f,
            -1.0f,  0.0f,  0.0f,
            -1.0f,  0.0f,  0.0f,
            -1.0f,  0.0f,  0.0f
        };
        
        float[] cubeTexCoords = {
            0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f,
            0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f,
            0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f,
            0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f,
            0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f,
            0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f
        };
        
        int[] cubeIndices = {
            0, 1, 2, 2, 3, 0,
            4, 5, 6, 6, 7, 4,
            8, 9, 10, 10, 11, 8,
            12, 13, 14, 14, 15, 12,
            16, 17, 18, 18, 19, 16,
            20, 21, 22, 22, 23, 20
        };
        
        for(float v : cubeVertices) vertices.add(v);
        for(float n : cubeNormals) normals.add(n);
        for(float t : cubeTexCoords) texCoords.add(t);
        for(int i : cubeIndices) indices.add(i);
        
        System.out.println("AMC: Default cube created - Vertices: 24, Faces: 12");
    }
    
    private void loadMeshFromAssets(String filename) throws IOException
    {
        BufferedReader reader = new BufferedReader(new InputStreamReader(assetManager.open(filename)));
        String line;
        
        ArrayList<Float> tempVertices = new ArrayList<>();
        ArrayList<Float> tempTexCoords = new ArrayList<>();
        ArrayList<Float> tempNormals = new ArrayList<>();
        ArrayList<Integer> tempIndices = new ArrayList<>();
        
        while((line = reader.readLine()) != null) {
            line = line.trim();
            if(line.isEmpty() || line.startsWith("#")) continue;
            
            String[] parts = line.split("\\s+");
            
            if(parts[0].equals("v")) {
                tempVertices.add(Float.parseFloat(parts[1]));
                tempVertices.add(Float.parseFloat(parts[2]));
                tempVertices.add(Float.parseFloat(parts[3]));
            }
            else if(parts[0].equals("vt")) {
                tempTexCoords.add(Float.parseFloat(parts[1]));
                tempTexCoords.add(Float.parseFloat(parts[2]));
            }
            else if(parts[0].equals("vn")) {
                tempNormals.add(Float.parseFloat(parts[1]));
                tempNormals.add(Float.parseFloat(parts[2]));
                tempNormals.add(Float.parseFloat(parts[3]));
            }
            else if(parts[0].equals("f")) {
                for(int i = 1; i < parts.length; i++) {
                    String[] faceIndices = parts[i].split("/");
                    int vIdx = Integer.parseInt(faceIndices[0]) - 1;
                    int tIdx = (faceIndices.length > 1 && !faceIndices[1].isEmpty()) ? Integer.parseInt(faceIndices[1]) - 1 : 0;
                    int nIdx = (faceIndices.length > 2 && !faceIndices[2].isEmpty()) ? Integer.parseInt(faceIndices[2]) - 1 : 0;
                    
                    // Add vertex
                    vertices.add(tempVertices.get(vIdx * 3));
                    vertices.add(tempVertices.get(vIdx * 3 + 1));
                    vertices.add(tempVertices.get(vIdx * 3 + 2));
                    
                    // Add texcoord
                    if(tIdx < tempTexCoords.size() / 2) {
                        texCoords.add(tempTexCoords.get(tIdx * 2));
                        texCoords.add(tempTexCoords.get(tIdx * 2 + 1));
                    } else {
                        texCoords.add(0.0f);
                        texCoords.add(0.0f);
                    }
                    
                    // Add normal
                    if(nIdx < tempNormals.size() / 3) {
                        normals.add(tempNormals.get(nIdx * 3));
                        normals.add(tempNormals.get(nIdx * 3 + 1));
                        normals.add(tempNormals.get(nIdx * 3 + 2));
                    } else {
                        normals.add(0.0f);
                        normals.add(1.0f);
                        normals.add(0.0f);
                    }
                    
                    indices.add(vertices.size() / 3 - 1);
                }
            }
        }
        
        reader.close();
        System.out.println("AMC: Mesh loaded - Vertices: " + (vertices.size() / 3) + ", Faces: " + (indices.size() / 3));
    }

}
