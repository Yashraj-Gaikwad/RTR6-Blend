//
//  MyView.m
//  window2
//
//  Created by Yashraj Gaikwad on 22/12/25.
//

// Header Files
#import <OpenGLES/ES3/gl.h>
#import <OpenGLES/ES3/glext.h>
#import <QuartzCore/CADisplayLink.h>    // CA - CoreAnimation
#import <Accelerate/Accelerate.h>       // Accelerate framework for optimized math

#import "GLESView.h"
#import "vmath.h"

// Namespaces
using namespace vmath;

// Constants
#define BLOCK_WIDTH 8
#define BLOCK_HEIGHT 8

@implementation GLESView
{
    EAGLContext *eaglContext;
    
    GLuint framebuffer;
    GLuint colorRenderbuffer;
    GLuint depthRenderbuffer;
    
    CADisplayLink *displayLink;
    CAFrameRateRange frameRateRange;
    BOOL isDisplayLink;
    
    GLuint shaderProgramObject;

    enum
    {
        AMC_ATTRIBUTE_POSITION = 0,
        AMC_ATTRIBUTE_COLOR
    };
    
    GLuint vao;
    GLuint vbo_position;
    GLuint vbo_color;

    GLuint mvpMatrixUniform;
    GLuint colorUniform;

    mat4 perspectiveProjectionMatrix;
    
    // Sine Wave Related variables
    unsigned int gMeshWidth;
    unsigned int gMeshHeight;
    unsigned int gMeshDepth;
    unsigned int MIN_MESH_SIZE;
    unsigned int MAX_MESH_SIZE;
    unsigned int MESH_SIZE_STEP;
    
    float animationTime;
    BOOL bOnGPU;
    
    // Position array for mesh (dynamically allocated)
    float *position;
    float *colors;
    
    // Wave color and background color
    float waveColor[3];
    float bgColor[3];
    
    // Mesh size control
    unsigned int gMeshSizeIndex;
    
    // Color cycling
    unsigned int colorIndex;

}

// Nib = Next step interface builder
// Xib = Cross Platform Interface Builder
-(void)awakeFromNib
{
    // code
    [super awakeFromNib];
    
    // set black color
    [self setBackgroundColor:[UIColor blackColor]];
    
    // get drawable layer
    CAEAGLLayer *eaglLayer = (CAEAGLLayer *)[super layer];
    
    // set this layers properties
    [eaglLayer setOpaque:YES];
    NSDictionary *dictionary = [NSDictionary dictionaryWithObjectsAndKeys:kEAGLDrawablePropertyRetainedBacking, [NSNumber numberWithBool:NO],
                                 kEAGLDrawablePropertyColorFormat, kEAGLColorFormatRGBA8, nil];
    
    // set property
    [eaglLayer setDrawableProperties:dictionary];
    
    // create opengl es context
    eaglContext = [[EAGLContext alloc]initWithAPI:kEAGLRenderingAPIOpenGLES3];
    
    // error checking
    if(eaglContext == nil)
    {
        NSLog(@"Failed\n");
        printf("OpenGL ES Context Creation Failed \n");
        return;
    }
    
    // Set this context as current context
    [EAGLContext setCurrentContext:eaglContext];
    
    // create framebuffer
    glGenFramebuffers(1, &framebuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    
    // create color renderBuffer
    glGenRenderbuffers(1, &colorRenderbuffer);
    glBindRenderbuffer(GL_RENDERBUFFER, colorRenderbuffer);
    
    [eaglContext renderbufferStorage:GL_RENDERBUFFER fromDrawable:eaglLayer];
    
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, colorRenderbuffer);
    
    // Set Depth Render Buffer
    GLint width;
    GLint height;
    
    glGetRenderbufferParameteriv(GL_RENDERBUFFER, GL_RENDERBUFFER_WIDTH, &width);
    glGetRenderbufferParameteriv(GL_RENDERBUFFER, GL_RENDERBUFFER_HEIGHT, &height);
    
    // create framebuffer
    glGenRenderbuffers(1, &depthRenderbuffer);
    glBindRenderbuffer(GL_RENDERBUFFER, depthRenderbuffer);
    
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16, width, height);
    
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depthRenderbuffer);
    
    // Check if the framebuffer is complete or not
    if(glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
        printf("awakeFromNib() > Framebuffer is not complete \n");
        [self uninitialize];
        
        return;
    }
    
    // initialize other class variables
    displayLink = nil;
    frameRateRange.minimum = 30.0f;
    frameRateRange.maximum = 60.0f;
    frameRateRange.preferred = 60.0f;
    isDisplayLink = NO;
    
    // call our stub initiliaze
    int result = [self initialize];
    if(result != 0)
    {
        printf("Initialize() Failed! \n");
    }
    
    
    // event handling
    // single tap
    UITapGestureRecognizer *singleTapGestureRecognizer = [[UITapGestureRecognizer alloc]initWithTarget:self action:@selector(onSingleTap:)];
    [singleTapGestureRecognizer setNumberOfTapsRequired:1];
    [singleTapGestureRecognizer setNumberOfTouchesRequired:1];
    [singleTapGestureRecognizer setDelegate:self];
    [self addGestureRecognizer:singleTapGestureRecognizer];
    
    // double tap
    UITapGestureRecognizer *doubleTapGestureRecognizer = [[UITapGestureRecognizer alloc]initWithTarget:self action:@selector(onDoubleTap:)];
    [doubleTapGestureRecognizer setNumberOfTapsRequired:2];
    [doubleTapGestureRecognizer setNumberOfTouchesRequired:1];
    [doubleTapGestureRecognizer setDelegate:self];
    [self addGestureRecognizer:doubleTapGestureRecognizer];
    
    // tell single tap recognizer to fail when there is double tap
    [singleTapGestureRecognizer requireGestureRecognizerToFail:doubleTapGestureRecognizer];
    
    // swipe
    UISwipeGestureRecognizer *swipeGestureRecognizer = [[UISwipeGestureRecognizer alloc]initWithTarget:self action:@selector(onSwipe:)];
    [swipeGestureRecognizer setDelegate:self];
    [self addGestureRecognizer:swipeGestureRecognizer];
    
    // longPress
    UILongPressGestureRecognizer *longPressGestureRecognizer = [[UILongPressGestureRecognizer alloc]initWithTarget:self action:@selector(onLongPress:)];
    [longPressGestureRecognizer setDelegate:self];
    [self addGestureRecognizer:longPressGestureRecognizer];
    
    // Start the display link for continuous rendering
    [self startDisplayLink];
    
}

// + static method
// - instance method
+(Class)layerClass
{
    // code
    return([CAEAGLLayer class]);
}

/*
-(void)drawRect:(CGRect)rect
{
    
}
*/

// resize like code in iOS
-(void) layoutSubviews
{
    // code
    [super layoutSubviews];
    
    // create color renderBuffer
    glBindRenderbuffer(GL_RENDERBUFFER, colorRenderbuffer);
    
    [eaglContext renderbufferStorage:GL_RENDERBUFFER fromDrawable:(CAEAGLLayer *)[self layer]];
    
    // Set Depth Render Buffer
    GLint width;
    GLint height;
    
    glGetRenderbufferParameteriv(GL_RENDERBUFFER, GL_RENDERBUFFER_WIDTH, &width);
    glGetRenderbufferParameteriv(GL_RENDERBUFFER, GL_RENDERBUFFER_HEIGHT, &height);
    
    // debug
    // printf("%d x %d \n", width, height);
    
    // create framebuffer
    glGenRenderbuffers(1, &depthRenderbuffer);
    glBindRenderbuffer(GL_RENDERBUFFER, depthRenderbuffer);
    
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16, width, height);
    
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depthRenderbuffer);
    
    // Check if the framebuffer is complete or not
    if(glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
        printf("layoutSubviews() > Framebuffer is not complete \n");
        
        return;
    }
    
    // call our stub resize()
    [self resize:width :height];
    
    // call our drawing function here
    [self drawView:self];
    
}

-(void)drawView:(id)sender
{
    // code
    [EAGLContext setCurrentContext:eaglContext];
    
    // bind with framebuffer
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    
    [self myUpdate];
    
    [self display];
    
    glBindRenderbuffer(GL_RENDERBUFFER, colorRenderbuffer);
    [eaglContext presentRenderbuffer:colorRenderbuffer];
    
}

-(void)startDisplayLink
{
    // code
    
    if(isDisplayLink == NO)
    {
        // in macos getFrameForTime()
        displayLink = [CADisplayLink displayLinkWithTarget:self selector:@selector(drawView:)]; // : no params
        
        [displayLink setPreferredFrameRateRange:frameRateRange];
        
        [displayLink addToRunLoop:[NSRunLoop currentRunLoop] forMode:NSRunLoopCommonModes];
        
        isDisplayLink = YES;
    }
    
}

-(void)stopDisplayLink
{
    // code
    
    if(isDisplayLink == YES)
    {
        [displayLink invalidate];
        isDisplayLink = NO;
    }
    
}

-(bool)becomeFirstResponder
{
    // code
    return (YES);
}

-(void)touchesBegan:(UITouch *)touches withEvent:(UIEvent *)event
{
    // code
    
}

-(void)onSingleTap:(UITapGestureRecognizer *)gestureRecognizer
{
    // Cycle through colors
    switch(colorIndex)
    {
        case 0:  // Red
            waveColor[0] = 1.0f; waveColor[1] = 0.0f; waveColor[2] = 0.0f;
            break;
        case 1:  // Green
            waveColor[0] = 0.0f; waveColor[1] = 1.0f; waveColor[2] = 0.0f;
            break;
        case 2:  // Blue
            waveColor[0] = 0.0f; waveColor[1] = 0.0f; waveColor[2] = 1.0f;
            break;
        case 3:  // Yellow
            waveColor[0] = 1.0f; waveColor[1] = 1.0f; waveColor[2] = 0.0f;
            break;
        case 4:  // Cyan
            waveColor[0] = 0.0f; waveColor[1] = 1.0f; waveColor[2] = 1.0f;
            break;
        case 5:  // Magenta
            waveColor[0] = 1.0f; waveColor[1] = 0.0f; waveColor[2] = 1.0f;
            break;
        case 6:  // White
            waveColor[0] = 1.0f; waveColor[1] = 1.0f; waveColor[2] = 1.0f;
            break;
        case 7:  // Orange (default)
            waveColor[0] = 1.0f; waveColor[1] = 0.5f; waveColor[2] = 0.0f;
            break;
        default:
            colorIndex = 0;
            waveColor[0] = 1.0f; waveColor[1] = 0.0f; waveColor[2] = 0.0f;
            break;
    }
    colorIndex = (colorIndex + 1) % 8;
}

-(void)onDoubleTap:(UITapGestureRecognizer *)gestureRecognizer
{
    // Cycle mesh size
    const unsigned int MeshSizes[] = {64, 128, 256, 512, 1024};
    const unsigned int NUM_MESH_SIZES = 5;
    
    gMeshSizeIndex = (gMeshSizeIndex + 1) % NUM_MESH_SIZES;
    gMeshWidth = MeshSizes[gMeshSizeIndex];
    gMeshHeight = MeshSizes[gMeshSizeIndex];
    
    // Ensure rendering is complete before modifying buffers
    glFinish();
    
    // Delete old VBOs and VAO
    if(vbo_position)
    {
        glDeleteBuffers(1, &vbo_position);
        vbo_position = 0;
    }
    
    if(vbo_color)
    {
        glDeleteBuffers(1, &vbo_color);
        vbo_color = 0;
    }
    
    if(vao)
    {
        glDeleteVertexArrays(1, &vao);
        vao = 0;
    }
    
    // Reallocate position and color arrays
    if(position != NULL)
    {
        free(position);
        position = NULL;
    }
    
    if(colors != NULL)
    {
        free(colors);
        colors = NULL;
    }
    
    unsigned int totalSize = gMeshWidth * gMeshHeight * 4;
    position = (float *)malloc(totalSize * sizeof(float));
    colors = (float *)malloc(totalSize * sizeof(float));
    
    if (position == NULL || colors == NULL)
    {
        printf("Failed to reallocate position/color arrays\n");
        return;
    }
    
    // Initialize position array
    for(unsigned int i = 0; i < totalSize; i++)
    {
        position[i] = 0.0f;
        colors[i] = waveColor[i % 3];
    }
    
    // Recreate VAO and VBOs
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    
    // Position VBO
    glGenBuffers(1, &vbo_position);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_position);
    unsigned int meshArraySize = gMeshWidth * gMeshHeight * 4;
    glBufferData(GL_ARRAY_BUFFER, meshArraySize * sizeof(float), position, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 4, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    
    // Color VBO
    glGenBuffers(1, &vbo_color);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_color);
    glBufferData(GL_ARRAY_BUFFER, meshArraySize * sizeof(float), colors, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(AMC_ATTRIBUTE_COLOR, 4, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(AMC_ATTRIBUTE_COLOR);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    
    glBindVertexArray(0);
    
    printf("Mesh size changed to: %u x %u\n", gMeshWidth, gMeshHeight);
}

-(void)onSwipe:(UISwipeGestureRecognizer *)gestureRecognizer
{
    // code
    [self uninitialize];
    [self release];
    exit(0);
}

-(void)onLongPress:(UILongPressGestureRecognizer *)gestureRecognizer
{
    // code
}

-(int)initialize
{
    // code
    
    // variables
    GLint status = 0;
    GLint infoLogLength = 0;
    GLchar *szInfoLog = NULL;
    
    [self printGLESInfo];
    
    // Initialize sine wave variables
    gMeshWidth = 64;
    gMeshHeight = 64;
    gMeshDepth = 4;
    MIN_MESH_SIZE = 64;
    MAX_MESH_SIZE = 1024;
    MESH_SIZE_STEP = 64;
    gMeshSizeIndex = 0;
    animationTime = 0.0f;
    bOnGPU = FALSE;
    
    // Initialize colors
    waveColor[0] = 1.0f; waveColor[1] = 0.5f; waveColor[2] = 0.0f;  // Orange
    bgColor[0] = 0.0f; bgColor[1] = 0.0f; bgColor[2] = 0.0f;        // Black
    colorIndex = 0;
    
    // Allocate position and color arrays
    unsigned int totalSize = gMeshWidth * gMeshHeight * 4;
    position = (float *)malloc(totalSize * sizeof(float));
    colors = (float *)malloc(totalSize * sizeof(float));
    
    if (position == NULL || colors == NULL)
    {
        printf("Failed to allocate position/color arrays\n");
        return -1;
    }
    
    // Initialize position array
    for(unsigned int i = 0; i < totalSize; i++)
    {
        position[i] = 0.0f;
        colors[i] = waveColor[i % 3];
    }
    
    // Vertex Shader
    // 1. Write shader source code
    const GLchar *vertexShaderSourceCode =
    "#version 300 es\n" \
    "in vec4 aPosition; \n"\
    "in vec4 aColor; \n"\
    "out vec4 out_color; \n"\
    "uniform mat4 uMVPMatrix; \n"\
    "void main(void)\n"\
    "{\n"\
    "gl_Position = uMVPMatrix * aPosition; \n"\
    "gl_PointSize = 1.0; \n"\
    "out_color = aColor; \n"\
    "}\n";
            
    // 2. create shader object
    GLuint vertexShaderObject = glCreateShader(GL_VERTEX_SHADER);
    
    // 3. give the shader source code to shader object
    glShaderSource(vertexShaderObject, 1, (const GLchar **)&vertexShaderSourceCode, NULL);
    
    // 4. compile the shader
    glCompileShader(vertexShaderObject);
    
    // 5. do shader compilation error checking
    glGetShaderiv(vertexShaderObject, GL_COMPILE_STATUS, &status);
    
    if(status == GL_FALSE)
    {
        glGetShaderiv(vertexShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength);
        
        if(infoLogLength > 0)
        {
            szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar));
            
            if(szInfoLog != NULL)
            {
                glGetShaderInfoLog(vertexShaderObject, infoLogLength, NULL, szInfoLog);
                
                printf("Vertex Shader Compilation Log = %s \n", szInfoLog);
                
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        
        [self uninitialize];
        return -1;
    }
    
    // Fragment Shader
    
    // re initialize
    status = 0;
    infoLogLength = 0;
    szInfoLog = NULL;
    
    // 1. write shader source code
    const GLchar* fragmentShaderSourceCode =
    "#version 300 es\n" \
    "precision highp float;\n" \
    "in vec4 out_color; \n"\
    "out vec4 FragColor; \n"\
    "uniform vec3 uWaveColor; \n"\
    "void main(void) \n" \
    "{ \n" \
    "FragColor = vec4(uWaveColor, 1.0f); \n" \
    "} \n";

    // 2. create shader object
    GLuint fragmentShaderObject = glCreateShader(GL_FRAGMENT_SHADER);
    
    // 3. give shader source code to shader object
    glShaderSource(fragmentShaderObject, 1, (const GLchar**)&fragmentShaderSourceCode, NULL);
    
    // 4. compile the shader
    glCompileShader(fragmentShaderObject);
    
    // 5. do shader compilation error checking
    glGetShaderiv(fragmentShaderObject, GL_COMPILE_STATUS, &status);
    
    if(status == GL_FALSE)
    {
        glGetShaderiv(fragmentShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength);
        
        if(infoLogLength > 0)
        {
            szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar));
            
            if(szInfoLog != NULL)
            {
                glGetShaderInfoLog(fragmentShaderObject, infoLogLength, NULL, szInfoLog);
                
                printf("Fragment Shader Compilation Log = %s \n", szInfoLog);
                
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        
        [self uninitialize];
        return -1;
    }
    
    // Link
    
    // 1. create shaderProgramObject
    shaderProgramObject = glCreateProgram();
    
    // 2. Attach shader objects to shaderProgramObject
    glAttachShader(shaderProgramObject, vertexShaderObject);
    glAttachShader(shaderProgramObject, fragmentShaderObject);
    
    glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_POSITION, "aPosition");
    glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_COLOR, "aColor");
    
    // 3. Link shader objects to shaderProgramObject
    glLinkProgram(shaderProgramObject);
    
    // 4. check for link error log
    
    // re initialize
    status = 0;
    infoLogLength = 0;
    szInfoLog = NULL;
    
    glGetProgramiv(shaderProgramObject, GL_LINK_STATUS, &status);
    
    if(status == GL_FALSE)
    {
        glGetProgramiv(shaderProgramObject, GL_INFO_LOG_LENGTH, &infoLogLength);
        
        if(infoLogLength > 0)
        {
            szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar));
            
            if(szInfoLog != NULL)
            {
                glGetProgramInfoLog(shaderProgramObject, infoLogLength, NULL, szInfoLog);
                
                printf("Shader Program Link Log = %s \n", szInfoLog);
                
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        
        [self uninitialize];
        return -1;
    }
    
    // Get the required uniformed location from shader
    mvpMatrixUniform = glGetUniformLocation(shaderProgramObject, "uMVPMatrix");
    colorUniform = glGetUniformLocation(shaderProgramObject, "uWaveColor");
    
    // Create VAO and VBOs
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    
    // Position VBO
    glGenBuffers(1, &vbo_position);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_position);
    unsigned int meshArraySize = gMeshWidth * gMeshHeight * 4;
    glBufferData(GL_ARRAY_BUFFER, meshArraySize * sizeof(float), position, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 4, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    
    // Color VBO
    glGenBuffers(1, &vbo_color);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_color);
    glBufferData(GL_ARRAY_BUFFER, meshArraySize * sizeof(float), colors, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(AMC_ATTRIBUTE_COLOR, 4, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(AMC_ATTRIBUTE_COLOR);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    
    glBindVertexArray(0);
    
    // Depth Related Code
    glClearDepthf(1.0f);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    
    // OpenGL code starts
    // Tell opengl to choose the color to clear the screen
    glClearColor(bgColor[0], bgColor[1], bgColor[2], 1.0f);
    
    // glLoadIdentity in resize
    perspectiveProjectionMatrix = mat4::identity();
        
    CGRect viewRect = [self bounds];
    int width = (int)viewRect.size.width;
    int height = (int)viewRect.size.height;

    // warmup resize
    [self resize:width :height];
        
    return 0;
}

-(void)printGLESInfo {
    printf("OpenGL Information\n******************\n");
    
    const GLubyte *vendor = glGetString(GL_VENDOR);
    const GLubyte *renderer = glGetString(GL_RENDERER);
    const GLubyte *version = glGetString(GL_VERSION);
    const GLubyte *glsl = glGetString(GL_SHADING_LANGUAGE_VERSION);
    
    // Null checks
    printf("Vendor: %s\n", vendor ? (char*)vendor : "NULL");
    printf("Renderer: %s\n", renderer ? (char*)renderer : "NULL");
    printf("Version: %s\n", version ? (char*)version : "NULL");
    printf("GLSL: %s\n", glsl ? (char*)glsl : "NULL");
    
    printf("******************\n");
}

-(void)resize:(int)width :(int)height
{
    // code

    // Adjust height
    if (height <= 0)
    {
        height = 1;
    }
    
    // Projection transformation
        perspectiveProjectionMatrix = vmath::perspective(45.0f,     // FOV-Y = field of view
                                                        (GLfloat)width/ (GLfloat)height,     // aspect ration
                                                        0.1f,    // near
                                                        100.0f);    // far
    // Set the viewport
    // viewport transformation
    glViewport(0, 0, (GLsizei)width, (GLsizei)height);
}

-(void) display
{
    // code
    // Clear opengl buffers
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    glUseProgram(shaderProgramObject);
    
    // Create the Model-View Matrix
    mat4 modelViewMatrix = mat4::identity();
    mat4 translateMatrix = vmath::translate(0.0f, 0.0f, -1.5f);
    modelViewMatrix = modelViewMatrix * translateMatrix;
    
    mat4 modelViewProjectionMatrix = mat4::identity();
    modelViewProjectionMatrix = perspectiveProjectionMatrix * modelViewMatrix;
    
    // send this matrix to the vertex shader in uniform
    glUniformMatrix4fv(mvpMatrixUniform, 1, GL_FALSE, modelViewProjectionMatrix);
    
    // Set wave color uniform
    glUniform3fv(colorUniform, 1, waveColor);
    
    // Bind the VAO before drawing
    glBindVertexArray(vao);
    
    // Draw the vertex arrays as points for wave visualization
    glDrawArrays(GL_POINTS, 0, gMeshWidth * gMeshHeight);
    
    // Unload
    glUseProgram(0);
}

-(void) myUpdate
{
    // Update animation time
    animationTime += 0.01f;
    
    // Compute sine wave on CPU using Accelerate framework
    if (!bOnGPU)
    {
        float frequency = 4.0f;
        
        // Use Accelerate framework for optimized calculations
        for (unsigned int i = 0; i < gMeshWidth; i++)
        {
            float u = (float)i / (float)gMeshWidth;
            u = u * 2.0f - 1.0f;
            
            // Create arrays for vectorized operations
            float *v_array = (float *)malloc(gMeshHeight * sizeof(float));
            float *w_array = (float *)malloc(gMeshHeight * sizeof(float));
            float *sin_u = (float *)malloc(gMeshHeight * sizeof(float));
            float *cos_v = (float *)malloc(gMeshHeight * sizeof(float));
            
            // Generate v values
            for (unsigned int j = 0; j < gMeshHeight; j++)
            {
                v_array[j] = (float)j / (float)gMeshHeight;
                v_array[j] = v_array[j] * 2.0f - 1.0f;
            }
            
            // Vectorized sin calculation for u * frequency + animationTime
            float u_phase = u * frequency + animationTime;
            vDSP_vfill(&u_phase, sin_u, 1, gMeshHeight);
            
            // Vectorized cos calculation for v * frequency + animationTime
            vDSP_vmul(v_array, 1, &frequency, 0, cos_v, 1, gMeshHeight);
            vDSP_vsadd(cos_v, 1, &animationTime, cos_v, 1, gMeshHeight);
            
            // Calculate sin and cos
            vvsinf(sin_u, sin_u, (int *)&gMeshHeight);
            vvcosf(cos_v, cos_v, (int *)&gMeshHeight);
            
            // Multiply sin_u * cos_v * 0.5
            vDSP_vmul(sin_u, 1, cos_v, 1, w_array, 1, gMeshHeight);
            float scale = 0.5f;
            vDSP_vsmul(w_array, 1, &scale, w_array, 1, gMeshHeight);
            
            // Store results in position array
            for (unsigned int j = 0; j < gMeshHeight; j++)
            {
                unsigned int index = (i * gMeshHeight + j) * gMeshDepth;
                position[index + 0] = u;           // X
                position[index + 1] = w_array[j];  // Y (height)
                position[index + 2] = v_array[j];  // Z
                position[index + 3] = 1.0f;        // W (homogeneous coordinate)
            }
            
            // Free temporary arrays
            free(v_array);
            free(w_array);
            free(sin_u);
            free(cos_v);
        }
        
        // Update VBO with new position data
        glBindBuffer(GL_COPY_WRITE_BUFFER, vbo_position);
        glBufferSubData(GL_COPY_WRITE_BUFFER, 0, gMeshWidth * gMeshHeight * gMeshDepth * sizeof(float), position);
        glBindBuffer(GL_COPY_WRITE_BUFFER, 0);
    }
}

-(void)uninitialize
{
    // code
    
    // Free position and color arrays
    if(position)
    {
        free(position);
        position = NULL;
    }
    
    if(colors)
    {
        free(colors);
        colors = NULL;
    }
    
    // free vbo_position and vbo_color
    if(vbo_position)
    {
        glDeleteBuffers(1, &vbo_position);
        vbo_position = 0;
    }
    
    if(vbo_color)
    {
        glDeleteBuffers(1, &vbo_color);
        vbo_color = 0;
    }
    
    // free vao
    if(vao)
    {
        glDeleteVertexArrays(1, &vao);
        vao = 0;
    }

    // Detach and Delete shaderProgramObject and shaderobjects
    
    // Generic for all shaders any no. and type
    if(shaderProgramObject)
    {
        glUseProgram(shaderProgramObject);
        
        GLint numShaders = 0;
        
        // Get number of shaders
        glGetProgramiv(shaderProgramObject, GL_ATTACHED_SHADERS, &numShaders);
        
        if(numShaders > 0)
        {
            // create an array to hold shader objects
            GLuint *pShaders = (GLuint*)malloc(numShaders * sizeof(GLuint));
            
            if(pShaders != NULL)
            {
                // get shader objects
                glGetAttachedShaders(shaderProgramObject, numShaders, NULL, pShaders);
                
                // loop for shaders, detach, delete
                for(GLint i = 0; i < numShaders; i++)
                {
                    glDetachShader(shaderProgramObject, pShaders[i]);
                    glDeleteShader(pShaders[i]);
                    pShaders[i] = 0;
                }
            }
            
            // free
            free(pShaders);
            pShaders = 0;
        }
        
        // delete
        glUseProgram(0);
        glDeleteProgram(shaderProgramObject);
        shaderProgramObject = 0;
    }
    
    if(depthRenderbuffer)
    {
        glDeleteRenderbuffers(1, &depthRenderbuffer);
        depthRenderbuffer = 0;
    }
    
    if(colorRenderbuffer)
    {
        glDeleteRenderbuffers(1, &colorRenderbuffer);
        colorRenderbuffer = 0;
    }
    
    if(framebuffer)
    {
        glDeleteFramebuffers(1, &framebuffer);
        framebuffer = 0;
    }

    if([EAGLContext currentContext] == eaglContext)
    {
        [EAGLContext setCurrentContext:nil];
        eaglContext = nil;
    }
}

-(void)dealloc
{
    // code
    [self uninitialize];
    [self release];
    
    [super dealloc];
}

@end
