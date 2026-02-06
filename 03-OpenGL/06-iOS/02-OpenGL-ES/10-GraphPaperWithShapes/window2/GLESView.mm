//
//  OGL.mm
//  Ported from macOS OpenGL to iOS OpenGL ES
//
//  Created by Yashraj Gaikwad on 06/12/25.
//
// Graph Paper with Shapes - macOS to iOS port

// Header Files
#import <OpenGLES/ES3/gl.h>
#import <OpenGLES/ES3/glext.h>
#import <QuartzCore/CADisplayLink.h>    // CA - CoreAnimation

#import "GLESView.h"
#import "vmath.h"

// Namespaces
using namespace vmath;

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
        AMC_ATTRIBUTE_POSITION = 0
    };
    
    // VAOs and VBOs for different shapes
    GLuint vao_graph, vbo_graph;
    GLuint vao_axes, vbo_axes;
    GLuint vao_circle, vbo_circle;
    GLuint vao_square, vbo_square;
    GLuint vao_triangle, vbo_triangle;

    GLuint mvpMatrixUniform;
    GLuint colorUniform;

    mat4 perspectiveProjectionMatrix;
    
    // Vertex counts
    int graphVertexCount;
    int circleVertexCount;
    
    // Shape toggle flags
    BOOL gbCircleKeyPressed;
    BOOL gbSquareKeyPressed;
    BOOL gbTriangleKeyPressed;
    BOOL gbGraphKeyPressed;
    BOOL gbAllShapesKeyPressed;
    BOOL gbZeroKeyPressed;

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
    // Cycle through shapes: empty -> graph paper -> triangle -> square -> circle -> all shapes -> zero -> graph paper
    if (gbGraphKeyPressed == TRUE)
    {
        gbGraphKeyPressed = FALSE;
        gbTriangleKeyPressed = TRUE;
    }
    else if (gbTriangleKeyPressed == TRUE)
    {
        gbTriangleKeyPressed = FALSE;
        gbSquareKeyPressed = TRUE;
    }
    else if (gbSquareKeyPressed == TRUE)
    {
        gbSquareKeyPressed = FALSE;
        gbCircleKeyPressed = TRUE;
    }
    else if (gbCircleKeyPressed == TRUE)
    {
        gbCircleKeyPressed = FALSE;
        gbAllShapesKeyPressed = TRUE;
    }
    else if (gbAllShapesKeyPressed == TRUE)
    {
        gbAllShapesKeyPressed = FALSE;
        gbZeroKeyPressed = TRUE;
    }
    else if (gbZeroKeyPressed == TRUE)
    {
        gbZeroKeyPressed = FALSE;
        gbGraphKeyPressed = TRUE;
    }
    else
    {
        gbGraphKeyPressed = TRUE;
    }
}

-(void)onDoubleTap:(UITapGestureRecognizer *)gestureRecognizer
{
    // code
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
    
    // Vertex Shader
    // 1. Write shader source code
    const GLchar *vertexShaderSourceCode =
    "#version 300 es\n" \
    "in vec4 aPosition; \n"\
    
    "uniform mat4 uMVPMatrix; \n"\
    
    "void main(void)\n"\
    "{\n"\
    "gl_Position = uMVPMatrix * aPosition; \n"\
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
    "uniform vec3 uColor; \n"\
    "out vec4 FragColor; \n"\
    "void main(void) \n" \
    "{ \n" \
    "    FragColor = vec4(uColor, 1.0); \n" \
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
    colorUniform = glGetUniformLocation(shaderProgramObject, "uColor");
    
    // Initialize toggle flags
    gbCircleKeyPressed = FALSE;
    gbSquareKeyPressed = FALSE;
    gbTriangleKeyPressed = FALSE;
    gbGraphKeyPressed = FALSE;
    gbAllShapesKeyPressed = FALSE;
    gbZeroKeyPressed = FALSE;
    
    // ========== SETUP GRAPH PAPER GRID ==========
    GLfloat graphVertices[320 * 3];
    int idx = 0;
    int totalLines = 20;
    float spacing = 0.05f;
    
    // Horizontal lines
    for (int i = 1; i <= totalLines; i++)
    {
        float yPosUp = i * spacing;
        float yPosDown = -i * spacing;
        
        graphVertices[idx++] = -1.0f; graphVertices[idx++] = yPosUp; graphVertices[idx++] = 0.0f;
        graphVertices[idx++] = 1.0f;  graphVertices[idx++] = yPosUp; graphVertices[idx++] = 0.0f;
        
        graphVertices[idx++] = -1.0f; graphVertices[idx++] = yPosDown; graphVertices[idx++] = 0.0f;
        graphVertices[idx++] = 1.0f;  graphVertices[idx++] = yPosDown; graphVertices[idx++] = 0.0f;
    }
    
    // Vertical lines
    for (int i = 1; i <= totalLines; i++)
    {
        float xPosRight = i * spacing;
        float xPosLeft = -i * spacing;
        
        graphVertices[idx++] = xPosRight; graphVertices[idx++] = -1.0f; graphVertices[idx++] = 0.0f;
        graphVertices[idx++] = xPosRight; graphVertices[idx++] = 1.0f;  graphVertices[idx++] = 0.0f;
        
        graphVertices[idx++] = xPosLeft; graphVertices[idx++] = -1.0f; graphVertices[idx++] = 0.0f;
        graphVertices[idx++] = xPosLeft; graphVertices[idx++] = 1.0f;  graphVertices[idx++] = 0.0f;
    }
    
    graphVertexCount = idx / 3;
    
    glGenVertexArrays(1, &vao_graph);
    glBindVertexArray(vao_graph);
    glGenBuffers(1, &vbo_graph);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_graph);
    glBufferData(GL_ARRAY_BUFFER, sizeof(graphVertices), graphVertices, GL_STATIC_DRAW);
    glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    
    // ========== SETUP AXES ==========
    GLfloat axesVertices[] = {
        -1.0f, 0.0f, 0.0f,  1.0f, 0.0f, 0.0f,
         0.0f, -1.0f, 0.0f,  0.0f, 1.0f, 0.0f
    };
    
    glGenVertexArrays(1, &vao_axes);
    glBindVertexArray(vao_axes);
    glGenBuffers(1, &vbo_axes);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_axes);
    glBufferData(GL_ARRAY_BUFFER, sizeof(axesVertices), axesVertices, GL_STATIC_DRAW);
    glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    
    // ========== SETUP CIRCLE ==========
    int numSegments = 100;
    GLfloat circleVertices[100 * 3];
    float radius = 0.2f;
    for(int i = 0; i < numSegments; i++)
    {
        float theta = 2.0f * M_PI * ((float)i / (float)numSegments);
        circleVertices[i * 3 + 0] = radius * cosf(theta);
        circleVertices[i * 3 + 1] = radius * sinf(theta);
        circleVertices[i * 3 + 2] = 0.0f;
    }
    circleVertexCount = numSegments;
    
    glGenVertexArrays(1, &vao_circle);
    glBindVertexArray(vao_circle);
    glGenBuffers(1, &vbo_circle);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_circle);
    glBufferData(GL_ARRAY_BUFFER, sizeof(circleVertices), circleVertices, GL_STATIC_DRAW);
    glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    
    // ========== SETUP SQUARE ==========
    GLfloat squareVertices[] = {
        -0.2f,  0.2f, 0.0f,  -0.2f, -0.2f, 0.0f,
        -0.2f, -0.2f, 0.0f,   0.2f, -0.2f, 0.0f,
         0.2f, -0.2f, 0.0f,   0.2f,  0.2f, 0.0f,
        -0.2f,  0.2f, 0.0f,   0.2f,  0.2f, 0.0f
    };
    
    glGenVertexArrays(1, &vao_square);
    glBindVertexArray(vao_square);
    glGenBuffers(1, &vbo_square);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_square);
    glBufferData(GL_ARRAY_BUFFER, sizeof(squareVertices), squareVertices, GL_STATIC_DRAW);
    glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    
    // ========== SETUP TRIANGLE ==========
    GLfloat triangleVertices[] = {
         0.0f,  0.2f, 0.0f,  -0.2f, -0.2f, 0.0f,
         0.0f,  0.2f, 0.0f,   0.2f, -0.2f, 0.0f,
        -0.2f, -0.2f, 0.0f,   0.2f, -0.2f, 0.0f
    };
    
    glGenVertexArrays(1, &vao_triangle);
    glBindVertexArray(vao_triangle);
    glGenBuffers(1, &vbo_triangle);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_triangle);
    glBufferData(GL_ARRAY_BUFFER, sizeof(triangleVertices), triangleVertices, GL_STATIC_DRAW);
    glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
        
    
    // Depth Related Code
    glClearDepthf(1.0f);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    
    // OpenGL code starts
    // Tell opengl to choose the color to clear the screen
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    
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
    // Clear opengl buffers
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    // Use shaderProgramObject
    glUseProgram(shaderProgramObject);
    
    // Setup matrices
    mat4 modelMatrix = mat4::identity();
    mat4 viewMatrix = vmath::translate(0.0f, 0.0f, -3.0f);
    mat4 mvpMatrix = perspectiveProjectionMatrix * viewMatrix * modelMatrix;
    
    // Send MVP matrix to shader
    glUniformMatrix4fv(mvpMatrixUniform, 1, GL_FALSE, mvpMatrix);
    
    // ========== DRAW GRAPH PAPER ==========
    if(gbGraphKeyPressed || gbCircleKeyPressed || gbSquareKeyPressed || gbTriangleKeyPressed || gbAllShapesKeyPressed)
    {
        // Draw blue grid lines
        glUniform3f(colorUniform, 0.0f, 0.0f, 1.0f); // Blue
        glLineWidth(2.0f);
        glBindVertexArray(vao_graph);
        glDrawArrays(GL_LINES, 0, graphVertexCount);
        
        // Draw red X-axis
        glUniform3f(colorUniform, 1.0f, 0.0f, 0.0f); // Red
        glLineWidth(8.0f);
        glBindVertexArray(vao_axes);
        glDrawArrays(GL_LINES, 0, 2);
        
        // Draw green Y-axis
        glUniform3f(colorUniform, 0.0f, 1.0f, 0.0f); // Green
        glDrawArrays(GL_LINES, 2, 2);
    }
    
    // ========== DRAW CIRCLE ==========
    if(gbCircleKeyPressed || gbAllShapesKeyPressed)
    {
        glUniform3f(colorUniform, 1.0f, 1.0f, 0.0f); // Yellow
        glLineWidth(4.0f);
        glBindVertexArray(vao_circle);
        glDrawArrays(GL_LINE_LOOP, 0, circleVertexCount);
    }
    
    // ========== DRAW SQUARE ==========
    if(gbSquareKeyPressed || gbAllShapesKeyPressed)
    {
        glUniform3f(colorUniform, 1.0f, 1.0f, 0.0f); // Yellow
        glLineWidth(4.0f);
        glBindVertexArray(vao_square);
        glDrawArrays(GL_LINES, 0, 8);
    }
    
    // ========== DRAW TRIANGLE ==========
    if(gbTriangleKeyPressed || gbAllShapesKeyPressed)
    {
        glUniform3f(colorUniform, 1.0f, 1.0f, 0.0f); // Yellow
        glLineWidth(4.0f);
        glBindVertexArray(vao_triangle);
        glDrawArrays(GL_LINES, 0, 6);
    }
    
    // ========== CLEAR SCREEN ==========
    if(gbZeroKeyPressed)
    {
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    }
    
    // Unbind and cleanup
    glBindVertexArray(0);
    glUseProgram(0);
}

-(void) myUpdate
{
    // code
}

-(void)uninitialize
{
    // code
    
    // Free graph paper grid
    if(vbo_graph)
    {
        glDeleteBuffers(1, &vbo_graph);
        vbo_graph = 0;
    }
    if(vao_graph)
    {
        glDeleteVertexArrays(1, &vao_graph);
        vao_graph = 0;
    }
    
    // Free axes
    if(vbo_axes)
    {
        glDeleteBuffers(1, &vbo_axes);
        vbo_axes = 0;
    }
    if(vao_axes)
    {
        glDeleteVertexArrays(1, &vao_axes);
        vao_axes = 0;
    }
    
    // Free circle
    if(vbo_circle)
    {
        glDeleteBuffers(1, &vbo_circle);
        vbo_circle = 0;
    }
    if(vao_circle)
    {
        glDeleteVertexArrays(1, &vao_circle);
        vao_circle = 0;
    }
    
    // Free square
    if(vbo_square)
    {
        glDeleteBuffers(1, &vbo_square);
        vbo_square = 0;
    }
    if(vao_square)
    {
        glDeleteVertexArrays(1, &vao_square);
        vao_square = 0;
    }
    
    // Free triangle
    if(vbo_triangle)
    {
        glDeleteBuffers(1, &vbo_triangle);
        vbo_triangle = 0;
    }
    if(vao_triangle)
    {
        glDeleteVertexArrays(1, &vao_triangle);
        vao_triangle = 0;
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
