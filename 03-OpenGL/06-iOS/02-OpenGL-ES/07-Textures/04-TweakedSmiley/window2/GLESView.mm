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
    
    GLuint vao;
    GLuint vbo_position;
    GLuint vbo_smiley_texture;

    GLuint mvpMatrixUniform;    // mvp = model view position

    mat4 perspectiveProjectionMatrix;
    
    GLuint textureSamplerUniform;
    GLuint textureKeyPressUniform;
    GLuint texture_smiley;
    
    float anglePyramid;
    int smileyKeyPressed;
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
    // Cycle through texture states: -1 -> 1 -> 2 -> 3 -> 4 -> -1
    smileyKeyPressed++;
    if(smileyKeyPressed > 4)
    {
        smileyKeyPressed = -1;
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
        "uniform int uKeyPress; \n"\

        "void main(void) \n" \

        "{ \n" \

            "if(uKeyPress != 1 && uKeyPress != 2 && uKeyPress != 3 && uKeyPress != 4) \n" \
            "{ \n" \
                "FragColor = vec4(1.0, 1.0, 1.0, 1.0); \n" \
            "} \n" \
            "else \n" \
            "{ \n" \
                "FragColor = texture(uTextureSampler, TexCoord); \n" \
            "} \n" \
        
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
    textureKeyPressUniform = glGetUniformLocation(shaderProgramObject, "uKeyPress");
    
    smileyKeyPressed = -1;
            
            // provide vertex position, color, normal, texcoord, ...etc
            // no glbegin, glend, glvertex3f,
    const GLfloat rectangle_position[] = {-1.0f, 1.0f, 0.0f,
                                                1.0f, 1.0f, 0.0f,
                                                1.0f, -1.0f, 0.0f,
                                                -1.0f, -1.0f, 0.0f};
            
            const GLfloat rectangle_texture_coordinates[] = {
                1.0f, 1.0f,
                0.0f, 1.0f,
                0.0f, 0.0f,
                1.0f, 0.0f,
            };
                
            // gl begins
            // 1 step
            // vertex array object for arrays of vertex attributes
            // vao can be created anywhere in gpu memory
            glGenVertexArrays(1, &vao);
            
            // 2 step
            glBindVertexArray(vao);
            
            // 3 step
            // position
            // create a buffer in gpu memory for my array
            glGenBuffers(1, &vbo_position);
            
            // array specific buffer
            // data will go in buffer
            // Bind the buffer
            glBindBuffer(GL_ARRAY_BUFFER, vbo_position);

            // Upload data to the bound buffer
            glBufferData(GL_ARRAY_BUFFER,                   // Target
                         sizeof(rectangle_position),         // Size of data array in bytes
                         rectangle_position,                 // Pointer to the data array
                         GL_STATIC_DRAW);                   // Usage hint

            // 4 step
            // how to use the buffer data
            glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL);
            
            // 5 step
            // Enable binding point
            glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
            
    // Texture Coordinate VBO
            glGenBuffers(1, &vbo_smiley_texture);
            glBindBuffer(GL_ARRAY_BUFFER, vbo_smiley_texture);
            glBufferData(GL_ARRAY_BUFFER, sizeof(rectangle_texture_coordinates), rectangle_texture_coordinates, GL_STATIC_DRAW); // Use pyramid_texture_coordinates
            glVertexAttribPointer(AMC_ATTRIBUTE_TEXCOORD, 2, GL_FLOAT, GL_FALSE, 0, NULL);
            glEnableVertexAttribArray(AMC_ATTRIBUTE_TEXCOORD);

            // 6 step
            // unbind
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
    
    texture_smiley = [self loadGLTexture:"smiley.png"];
    
    if(texture_smiley == 0)
    {
        printf("Failed to load texture: stone.png\n");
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
    // The vmath::translate function creates a translation matrix
    mat4 translateMatrix = vmath::translate(0.0f, 0.0f, -4.0f); // Translate on the Z-axis
    
    // 3. Apply the translation to the model-view matrix
    // This updates the modelViewMatrix to include the translation
    modelViewMatrix = modelViewMatrix * translateMatrix;
    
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
    glBindTexture(GL_TEXTURE_2D, texture_smiley);
    
    glUniform1i(textureSamplerUniform, 0);

    // Bind the VAO before drawing
    glBindVertexArray(vao);
    
    GLfloat rectangle_texture_coordinates[8];

    // White Rectangle (default)
    if(smileyKeyPressed == -1)
    {
        glUniform1i(textureKeyPressUniform, -1);
    }
    
    // Only Smile half
    if(smileyKeyPressed == 1)
    {
        glUniform1i(textureKeyPressUniform, 1);
        rectangle_texture_coordinates[0] = 0.5f;
        rectangle_texture_coordinates[1] = 0.5f;
        rectangle_texture_coordinates[2] = 0.0f;
        rectangle_texture_coordinates[3] = 0.5f;
        rectangle_texture_coordinates[4] = 0.0f;
        rectangle_texture_coordinates[5] = 0.0f;
        rectangle_texture_coordinates[6] = 0.5f;
        rectangle_texture_coordinates[7] = 0.0f;

        glBindBuffer(GL_ARRAY_BUFFER, vbo_smiley_texture);
        glBufferData(GL_ARRAY_BUFFER, sizeof(rectangle_texture_coordinates), rectangle_texture_coordinates, GL_DYNAMIC_DRAW);
        glVertexAttribPointer(AMC_ATTRIBUTE_TEXCOORD, 2, GL_FLOAT, GL_FALSE, 0, NULL);
        glEnableVertexAttribArray(AMC_ATTRIBUTE_TEXCOORD);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }

    // Normal Smiley
    if(smileyKeyPressed == 2)
    {
        glUniform1i(textureKeyPressUniform, 2);
        rectangle_texture_coordinates[0] = 1.0f;
        rectangle_texture_coordinates[1] = 1.0f;
        rectangle_texture_coordinates[2] = 0.0f;
        rectangle_texture_coordinates[3] = 1.0f;
        rectangle_texture_coordinates[4] = 0.0f;
        rectangle_texture_coordinates[5] = 0.0f;
        rectangle_texture_coordinates[6] = 1.0f;
        rectangle_texture_coordinates[7] = 0.0f;
        
        glBindBuffer(GL_ARRAY_BUFFER, vbo_smiley_texture);
        glBufferData(GL_ARRAY_BUFFER, sizeof(rectangle_texture_coordinates), rectangle_texture_coordinates, GL_DYNAMIC_DRAW);
        glVertexAttribPointer(AMC_ATTRIBUTE_TEXCOORD, 2, GL_FLOAT, GL_FALSE, 0, NULL);
        glEnableVertexAttribArray(AMC_ATTRIBUTE_TEXCOORD);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }
    
    // 4 smiley
    if(smileyKeyPressed == 3)
    {
        glUniform1i(textureKeyPressUniform, 3);
        rectangle_texture_coordinates[0] = 2.0f;
        rectangle_texture_coordinates[1] = 2.0f;
        rectangle_texture_coordinates[2] = 0.0f;
        rectangle_texture_coordinates[3] = 2.0f;
        rectangle_texture_coordinates[4] = 0.0f;
        rectangle_texture_coordinates[5] = 0.0f;
        rectangle_texture_coordinates[6] = 2.0f;
        rectangle_texture_coordinates[7] = 0.0f;
        
        glBindBuffer(GL_ARRAY_BUFFER, vbo_smiley_texture);
        glBufferData(GL_ARRAY_BUFFER, sizeof(rectangle_texture_coordinates), rectangle_texture_coordinates, GL_DYNAMIC_DRAW);
        glVertexAttribPointer(AMC_ATTRIBUTE_TEXCOORD, 2, GL_FLOAT, GL_FALSE, 0, NULL);
        glEnableVertexAttribArray(AMC_ATTRIBUTE_TEXCOORD);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }
        
    // yellow color of smiley
    if(smileyKeyPressed == 4)
    {
        glUniform1i(textureKeyPressUniform, 4);
        rectangle_texture_coordinates[0] = 0.5f;
        rectangle_texture_coordinates[1] = 0.5f;
        rectangle_texture_coordinates[2] = 0.5f;
        rectangle_texture_coordinates[3] = 0.5f;
        rectangle_texture_coordinates[4] = 0.5f;
        rectangle_texture_coordinates[5] = 0.5f;
        rectangle_texture_coordinates[6] = 0.5f;
        rectangle_texture_coordinates[7] = 0.5f;

        glBindBuffer(GL_ARRAY_BUFFER, vbo_smiley_texture);
        glBufferData(GL_ARRAY_BUFFER, sizeof(rectangle_texture_coordinates), rectangle_texture_coordinates, GL_DYNAMIC_DRAW);
        glVertexAttribPointer(AMC_ATTRIBUTE_TEXCOORD, 2, GL_FLOAT, GL_FALSE, 0, NULL);
        glEnableVertexAttribArray(AMC_ATTRIBUTE_TEXCOORD);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }
    
    // Draw the vertex arrays
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);    // 4 vertices

    // Unbind texture
    glBindTexture(GL_TEXTURE_2D, 0);
    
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
}

-(void)uninitialize
{
    // code
    if(texture_smiley)
            {
                glDeleteTextures(1, &texture_smiley);
                texture_smiley = 0;
            }

        if(vbo_smiley_texture)
            {
                glDeleteBuffers(1, &vbo_smiley_texture);
                vbo_smiley_texture = 0;
            }

    // free vbo_position
            if(vbo_position)
            {
                glDeleteBuffers(1, &vbo_position);
                vbo_position = 0;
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
