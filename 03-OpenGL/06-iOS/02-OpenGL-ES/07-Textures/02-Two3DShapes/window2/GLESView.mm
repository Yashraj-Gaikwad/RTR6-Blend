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
        AMC_ATTRIBUTE_POSITION = 0,
        AMC_ATTRIBUTE_COLOR = 1,
    AMC_ATTRIBUTE_TEXCOORD,
    };
    
    // For the Triangle
    GLuint vao_pyramid;
    GLuint vbo_pyramid_position;

    // For the Rectangle
    GLuint vao_cube;
    GLuint vbo_cube_position;

    // texture variables
    GLuint vbo_cube_texture;
    GLuint vbo_pyramid_texture;

    GLuint mvpMatrixUniform;    // mvp = model view position

    mat4 perspectiveProjectionMatrix;
    
    GLuint textureSamplerUniform;
    GLuint texture_kundali;
    GLuint texture_stone;
    
    GLfloat CubeAngle;
    GLfloat anglePyramid;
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
    // code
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
            "in vec2 aTexCoord; \n"\
            
            "uniform mat4 uMVPMatrix; \n"\

            "out vec2 TexCoord; \n"\
            
            "void main(void)\n"\
            
            "{\n"\
                
                "TexCoord = aTexCoord; \n"\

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
    "in vec2 TexCoord; \n"\

        "out vec4 FragColor; \n"\
        
        "uniform sampler2D uTextureSampler; \n"\

        "void main(void) \n" \

        "{ \n" \

            "FragColor = texture(uTextureSampler, TexCoord); // Sample the texture \n" \

        "} \n" ;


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
    glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_TEXCOORD, "aTexCoord");
    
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
            // 0th index of uniform position in gpu
            // attributes = data does not change on runtime
            mvpMatrixUniform = glGetUniformLocation(shaderProgramObject, "uMVPMatrix");
    textureSamplerUniform = glGetUniformLocation(shaderProgramObject, "uTextureSampler");
            
            // provide vertex position, color, normal, texcoord, ...etc
            // no glbegin, glend, glvertex3f,
    const GLfloat cube_position[] = {
                // Front Face
                -1.0f, 1.0f, 1.0f,   // top-left
                -1.0f, -1.0f, 1.0f,  // bottom-left
                1.0f, -1.0f, 1.0f,   // bottom-right
                1.0f, -1.0f, 1.0f,   // bottom-right
                1.0f, 1.0f, 1.0f,    // top-right
                -1.0f, 1.0f, 1.0f,   // top-left

                // Right Face
                1.0f, 1.0f, 1.0f,    // top-left
                1.0f, -1.0f, 1.0f,   // bottom-left
                1.0f, -1.0f, -1.0f,  // bottom-right
                1.0f, -1.0f, -1.0f,  // bottom-right
                1.0f, 1.0f, -1.0f,   // top-right
                1.0f, 1.0f, 1.0f,    // top-left

                // Back Face
                1.0f, 1.0f, -1.0f,   // top-left
                1.0f, -1.0f, -1.0f,  // bottom-left
                -1.0f, -1.0f, -1.0f, // bottom-right
                -1.0f, -1.0f, -1.0f, // bottom-right
                -1.0f, 1.0f, -1.0f,  // top-right
                1.0f, 1.0f, -1.0f,   // top-left

                // Left Face
                -1.0f, 1.0f, -1.0f,  // top-left
                -1.0f, -1.0f, -1.0f, // bottom-left
                -1.0f, -1.0f, 1.0f,  // bottom-right
                -1.0f, -1.0f, 1.0f,  // bottom-right
                -1.0f, 1.0f, 1.0f,   // top-right
                -1.0f, 1.0f, -1.0f,  // top-left

                // Top Face
                -1.0f, 1.0f, -1.0f,  // top-left
                -1.0f, 1.0f, 1.0f,   // bottom-left
                1.0f, 1.0f, 1.0f,    // bottom-right
                1.0f, 1.0f, 1.0f,    // bottom-right
                1.0f, 1.0f, -1.0f,   // top-right
                -1.0f, 1.0f, -1.0f,  // top-left

                // Bottom Face
                -1.0f, -1.0f, 1.0f,  // top-left
                -1.0f, -1.0f, -1.0f, // bottom-left
                1.0f, -1.0f, -1.0f,  // bottom-right
                1.0f, -1.0f, -1.0f,  // bottom-right
                1.0f, -1.0f, 1.0f,   // top-right
                -1.0f, -1.0f, 1.0f   // top-left
            };

            const GLfloat cube_texture_coordinates[] = {
                // Front Face
                0.0f, 1.0f,
                0.0f, 0.0f,
                1.0f, 0.0f,
                1.0f, 0.0f,
                1.0f, 1.0f,
                0.0f, 1.0f,

                // Right Face
                0.0f, 1.0f,
                0.0f, 0.0f,
                1.0f, 0.0f,
                1.0f, 0.0f,
                1.0f, 1.0f,
                0.0f, 1.0f,

                // Back Face
                0.0f, 1.0f,
                0.0f, 0.0f,
                1.0f, 0.0f,
                1.0f, 0.0f,
                1.0f, 1.0f,
                0.0f, 1.0f,

                // Left Face
                0.0f, 1.0f,
                0.0f, 0.0f,
                1.0f, 0.0f,
                1.0f, 0.0f,
                1.0f, 1.0f,
                0.0f, 1.0f,

                // Top Face
                0.0f, 1.0f,
                0.0f, 0.0f,
                1.0f, 0.0f,
                1.0f, 0.0f,
                1.0f, 1.0f,
                0.0f, 1.0f,

                // Bottom Face
                0.0f, 1.0f,
                0.0f, 0.0f,
                1.0f, 0.0f,
                1.0f, 0.0f,
                1.0f, 1.0f,
                0.0f, 1.0f
            };
    // gl begins
            // 1 step
            // vertex array object for arrays of vertex attributes
            // vao can be created anywhere in gpu memory
            glGenVertexArrays(1, &vao_cube);
            
            // 2 step
            glBindVertexArray(vao_cube);
            
            // 3 step
            // position
            // create a buffer in gpu memory for my array
            glGenBuffers(1, &vbo_cube_position);
            
            // array specific buffer
            // data will go in buffer
            // Bind the buffer
            glBindBuffer(GL_ARRAY_BUFFER, vbo_cube_position);

            // Upload data to the bound buffer
            glBufferData(GL_ARRAY_BUFFER,                   // Target
                         sizeof(cube_position),         // Size of data array in bytes
                         cube_position,                 // Pointer to the data array
                         GL_STATIC_DRAW);                   // Usage hint

            // 4 step
            // how to use the buffer data
            glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL);
            
            // 5 step
            // Enable binding point
            glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
            
            // 6 step
            // unbind
            glBindBuffer(GL_ARRAY_BUFFER, 0);
            
            // Texture Coordinate VBO
            glGenBuffers(1, &vbo_cube_texture);
            glBindBuffer(GL_ARRAY_BUFFER, vbo_cube_texture);
            glBufferData(GL_ARRAY_BUFFER, sizeof(cube_texture_coordinates), cube_texture_coordinates, GL_STATIC_DRAW);
            glVertexAttribPointer(AMC_ATTRIBUTE_TEXCOORD, 2, GL_FLOAT, GL_FALSE, 0, NULL);
            glEnableVertexAttribArray(AMC_ATTRIBUTE_TEXCOORD);
            glBindBuffer(GL_ARRAY_BUFFER, 0);
            
            // vao related step
            glBindVertexArray(0);
            
        GLfloat pyramid_position[] =
    {
         // front
         0.0f,  1.0f,  0.0f, // front-top
        -1.0f, -1.0f,  1.0f, // front-left
         1.0f, -1.0f,  1.0f, // front-right
         
         // right
         0.0f,  1.0f,  0.0f, // right-top
         1.0f, -1.0f,  1.0f, // right-left
         1.0f, -1.0f, -1.0f, // right-right

         // back
         0.0f,  1.0f,  0.0f, // back-top
         1.0f, -1.0f, -1.0f, // back-left
        -1.0f, -1.0f, -1.0f, // back-right

         // left
         0.0f,  1.0f,  0.0f, // left-top
        -1.0f, -1.0f, -1.0f, // left-left
        -1.0f, -1.0f,  1.0f, // left-right
    };

        const GLfloat pyramid_texture_coordinates[] = {
            // Front Face (mapped to full texture)
            0.5f, 1.0f, // Top vertex (center-top of texture)
            0.0f, 0.0f, // Bottom-left (bottom-left of texture)
            1.0f, 0.0f, // Bottom-right (bottom-right of texture)

            // Right Face
            0.5f, 1.0f, // Top
            0.0f, 0.0f, // Bottom-left
            1.0f, 0.0f, // Bottom-right

            // Back Face
            0.5f, 1.0f, // Top
            0.0f, 0.0f, // Bottom-left
            1.0f, 0.0f, // Bottom-right

            // Left Face
            0.5f, 1.0f, // Top
            0.0f, 0.0f, // Bottom-left
            1.0f, 0.0f, // Bottom-right

            // Base Face (two triangles, mapped to full texture)
            0.0f, 1.0f, // Top-left of base (corresponds to B)
            1.0f, 1.0f, // Top-right of base (corresponds to C)
            0.0f, 0.0f, // Bottom-left of base (corresponds to E)

            1.0f, 1.0f, // Top-right of base (corresponds to C)
            1.0f, 0.0f, // Bottom-right of base (corresponds to D)
            0.0f, 0.0f  // Bottom-left of base (corresponds to E)
        };

        // gl begins
        // 1 step
        // vertex array object for arrays of vertex attributes
        // vao can be created anywhere in gpu memory
        glGenVertexArrays(1, &vao_pyramid);
        
        // 2 step
        glBindVertexArray(vao_pyramid);
        
        // 3 step
        // position
        // create a buffer in gpu memory for my array
        glGenBuffers(1, &vbo_pyramid_position);
        
        // array specific buffer
        // data will go in buffer
        // Bind the buffer
        glBindBuffer(GL_ARRAY_BUFFER, vbo_pyramid_position);

        // Upload data to the bound buffer
        glBufferData(GL_ARRAY_BUFFER,                   // Target
                     sizeof(pyramid_position),         // Size of data array in bytes
                     pyramid_position,                 // Pointer to the data array
                     GL_STATIC_DRAW);                   // Usage hint

        // 4 step
        // how to use the buffer data
        glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL);
        
        // 5 step
        // Enable binding point
        glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
        
        // 6 step
        // unbind
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        
        // Texture Coordinate VBO
        glGenBuffers(1, &vbo_pyramid_texture);
        glBindBuffer(GL_ARRAY_BUFFER, vbo_pyramid_texture);
        glBufferData(GL_ARRAY_BUFFER, sizeof(pyramid_texture_coordinates), pyramid_texture_coordinates, GL_STATIC_DRAW); // Use pyramid_texture_coordinates
        glVertexAttribPointer(AMC_ATTRIBUTE_TEXCOORD, 2, GL_FLOAT, GL_FALSE, 0, NULL);
        glEnableVertexAttribArray(AMC_ATTRIBUTE_TEXCOORD);
        glBindBuffer(GL_ARRAY_BUFFER, 0);

        // vao related step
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
    
    texture_kundali = [self loadGLTexture:"kundali.png"];
    texture_stone = [self loadGLTexture:"stone.png"];
    
    if(texture_kundali == 0)
    {
        printf("Failed to load texture: kundali.png\n");
        [self uninitialize];
        return -1;
    }
        
    CGRect viewRect = [self bounds];
        int width = (int)viewRect.size.width;
        int height = (int)viewRect.size.height;

        // warmup resize
        [self resize:width :height];
        
    return 0;
}

-(GLuint) loadGLTexture:(const char*)textureFileName
{
    // code
    // 1) Bundle Object
    // 2) Bundle Path
    // 3) App Dir Path
    // 4) Parent Dir Path
    // 5) Get Full Texture File Path

    NSBundle *appBundle = [NSBundle mainBundle];
    NSString *textureFileNameStr = [NSString stringWithUTF8String:textureFileName];
    NSString *textureFileNameWithPath = [appBundle pathForResource:[textureFileNameStr stringByDeletingPathExtension] ofType:[textureFileNameStr pathExtension]];

    // get UIImage object
    UIImage *uiImage = [[UIImage alloc] initWithContentsOfFile:textureFileNameWithPath];

    // Error checking & return 0 if error
    if(uiImage == nil)
    {
        printf("UIImage Failed!\n");
        return 0;
    }

    // convert UIImage to CGImage
    CGImageRef cgImage = [uiImage CGImage];

    // get width and height
    int imageWidth = (int)CGImageGetWidth(cgImage);
    int imageHeight = (int)CGImageGetHeight(cgImage);
    
    // get image data step 1: get CGDataProvider
    CGDataProviderRef cgDataProvider = CGImageGetDataProvider(cgImage);

    // get image data step 2: get CFData representation of CGData
    CFDataRef cfData = CGDataProviderCopyData(cgDataProvider);

    // step3: get CFData in form of bytes
    void* imageData = (void*)CFDataGetBytePtr(cfData);

    // Usual Texture code
    GLuint texture;

    // Generate opengl texture object
        glGenTextures(1, &texture);

        // Bind to the new structure
        glBindTexture(GL_TEXTURE_2D, texture);

        // Unpack the image into memory for faster loading
        // This ensures proper byte alignment for your image data
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

        // Mipmapping parameters
        // MAG_FILTER: how to sample when object is magnified (close up)
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        // MIN_FILTER: how to sample when object is minified (far away)
        // GL_LINEAR_MIPMAP_LINEAR for smoother transitions between mipmap levels
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);

        // Specify the texture image data to OpenGL
        // Parameters:
        // target: GL_TEXTURE_2D
        // level: 0 (base mipmap level)
        // internalformat: GL_RGB (OpenGL will store it as 3 components)
        // width, height: dimensions of the image
        // border: Must be 0
        // format: GL_RGBA(format of the pixel data you are providing)
        // type: GL_UNSIGNED_BYTE (data type of each color component)
        // data: pointer to the image data
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, imageWidth, imageHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, imageData);

        // Generate mipmaps AFTER sending the base image
        glGenerateMipmap(GL_TEXTURE_2D);

        // Unbind texture
        glBindTexture(GL_TEXTURE_2D, 0);

        // release CFData
        CFRelease(cfData);

        return texture;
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
    
    // Load
    // Use shaderProgramObject
    glUseProgram(shaderProgramObject);
    
    // code
    // transformations
    
    // glloadidentity in display
    // 1. Create the Model-View Matrix
    mat4 modelViewMatrix = mat4::identity();
    
    // 2. Create the Translation Matrix
    mat4 rotateMatrix = vmath::rotate(anglePyramid, 0.0f, 1.0f, 0.0f); // Rotate
    
    // The vmath::translate function creates a translation matrix
    mat4 translateMatrix = vmath::translate(-1.5f, 0.0f, -6.0f); // Translate on the Z-axis
    
    // 3. Apply the translation to the model-view matrix
    // This updates the modelViewMatrix to include the translation
    modelViewMatrix = modelViewMatrix * translateMatrix * rotateMatrix;    // rotate about itself
    
    // NOTE: For multiple transformations, the multiplication order matters:
    // modelViewMatrix = translate_matrix * rotate_matrix * scale_matrix;
    
    mat4 modelViewProjectionMatrix = mat4::identity();
    
    // order is imp in matrix multiplication
    // 4. Combine the Projection and Model-View matrices
    modelViewProjectionMatrix = perspectiveProjectionMatrix * modelViewMatrix;
    
    // send this matrix to the vertex shader in uniform
    glUniformMatrix4fv(mvpMatrixUniform, 1, GL_FALSE, modelViewProjectionMatrix);
    
    // Activate texture unit 0
    glActiveTexture(GL_TEXTURE0);
    
    // Bind the texture (texture_stone) to texture unit 0
    glBindTexture(GL_TEXTURE_2D, texture_stone);
    
    glUniform1i(textureSamplerUniform, 0);

    // Bind the VAO before drawing
    glBindVertexArray(vao_pyramid);
    
    // Draw the vertex arrays
    glDrawArrays(GL_TRIANGLES, 0, 18);
    
    // Unbind texture
    glBindTexture(GL_TEXTURE_2D, texture_stone);

    // 1. Create the Model-View Matrix (start as identity)
    modelViewMatrix = mat4::identity();

    // 2. Create the Translation Matrix
    translateMatrix = vmath::translate(1.5f, 0.0f, -6.0f);

    // 3. Apply Translation FIRST (to move the object to its position)
    // This ensures subsequent rotations are around the object's own center
    modelViewMatrix = modelViewMatrix * translateMatrix;

    // 4. Create and Apply Individual Rotation Matrices
    mat4 rotateMatrixX = vmath::rotate(CubeAngle, 1.0f, 0.0f, 0.0f);
    mat4 rotateMatrixY = vmath::rotate(CubeAngle, 0.0f, 1.0f, 0.0f);
    mat4 rotateMatrixZ = vmath::rotate(CubeAngle, 0.0f, 0.0f, 1.0f);
    
    mat4 cube_rotationMatrix = rotateMatrixX * rotateMatrixY * rotateMatrixZ;

    mat4 scaleMatrix = mat4::identity();

    scaleMatrix = vmath::scale(0.75f, 0.75f, 0.75f);

    // 3. Apply the translation to the model-view matrix
    // This updates the modelViewMatrix to include the translation
    modelViewMatrix = modelViewMatrix * scaleMatrix * cube_rotationMatrix;    // rotate about itself
    
    modelViewProjectionMatrix = perspectiveProjectionMatrix * modelViewMatrix;

    glUniformMatrix4fv(mvpMatrixUniform, 1, GL_FALSE, modelViewProjectionMatrix);

    // Activate texture unit 0
    glActiveTexture(GL_TEXTURE0);
    
    // Bind the texture (texture_kundali) to texture unit 0
    glBindTexture(GL_TEXTURE_2D, texture_kundali);

    glUniform1i(textureSamplerUniform, 0);

    glBindVertexArray(vao_cube);

    glDrawArrays(GL_TRIANGLES, 0, 36); // 36 vertices for the entire cube (6 faces * 2 triangles/face * 3 vertices/triangle)

    // Unbind texture
    glBindTexture(GL_TEXTURE_2D, texture_kundali);

    // Unload
    // Un-use shaderProgramObject
    glUseProgram(0);
    
}

-(void) myUpdate
{
    anglePyramid = anglePyramid + 1.1f;
    if(anglePyramid >= 360.0f)
    {
        anglePyramid -= 360.0f;
    }

    CubeAngle += 1.1f; // Speed for X rotation
    if (CubeAngle >= 360.0f) {
        CubeAngle -= 360.0f;
    }
}

-(void)uninitialize
{
    // code
    if(texture_kundali)
            {
                glDeleteTextures(1, &texture_kundali);
                texture_kundali = 0;
            }
        
    if(texture_stone)
            {
                glDeleteTextures(1, &texture_stone);
                texture_stone = 0;
            }
            
            if(vbo_pyramid_texture)
            {
                glDeleteBuffers(1, &vbo_pyramid_texture);
                vbo_pyramid_texture = 0;
            }

            if(vbo_cube_texture)
            {
                glDeleteBuffers(1, &vbo_cube_texture);
                vbo_cube_texture = 0;
            }

            // free vbo_position
            if(vbo_pyramid_position)
            {
                glDeleteBuffers(1, &vbo_pyramid_position);
                vbo_pyramid_position = 0;
            }
            
        if(vbo_cube_position)
            {
                glDeleteBuffers(1, &vbo_cube_position);
                vbo_cube_position = 0;
            }
            
        // free vao
            if(vao_pyramid)
            {
                glDeleteVertexArrays(1, &vao_pyramid);
                vao_pyramid = 0;
            }
            
        // free vao
            if(vao_cube)
            {
                glDeleteVertexArrays(1, &vao_cube);
                vao_cube = 0;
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
