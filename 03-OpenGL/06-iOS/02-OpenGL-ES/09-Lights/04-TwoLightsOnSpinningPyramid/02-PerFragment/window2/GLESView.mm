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
        AMC_ATTRIBUTE_NORMAL,
    };
    
    GLuint vao;
    GLuint vbo_position;
    GLuint vbo_normal;

    GLuint modelMatrixUniform;
    GLuint viewMatrixUniform;
    GLuint projectionMatrixUniform;
    
    GLuint laUniform[2];
    GLuint ldUniform[2];
    GLuint lsUniform[2];
    GLuint lightPositionUniform[2];
    
    GLuint kaUniform;
    GLuint kdUniform;
    GLuint ksUniform;
    GLuint materialShininessUniform;
    
    GLuint lightKeyPressedUniform;

    mat4 perspectiveProjectionMatrix;
    
    struct Light {
        GLfloat ambient[4];
        GLfloat diffuse[4];
        GLfloat specular[4];
        GLfloat position[4];
    } light[2];
    
    GLfloat materialAmbient[4];
    GLfloat materialDiffuse[4];
    GLfloat materialSpecular[4];
    GLfloat materialShininess;
    
    BOOL bAnimation;
    BOOL bLight;
    float anglePyramid;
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
    // Toggle light on/off
    if (bLight == FALSE)
    {
        bLight = TRUE;
        printf("Light ON\n");
    }
    else
    {
        bLight = FALSE;
        printf("Light OFF\n");
    }
}

-(void)onDoubleTap:(UITapGestureRecognizer *)gestureRecognizer
{
    // Toggle animation on/off
    if (bAnimation == FALSE)
    {
        bAnimation = TRUE;
        printf("Animation ON\n");
    }
    else
    {
        bAnimation = FALSE;
        printf("Animation OFF\n");
    }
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
    "in vec3 aNormal; \n"\
    
    "uniform mat4 uMMatrix; \n"\
    "uniform mat4 uVMatrix; \n"\
    "uniform mat4 uPMatrix; \n"\
    
    "uniform vec4 uLightPosition[2]; \n"\
    "uniform int uLightKeyPressed; \n"\
    
    "out vec3 out_transformedNormal; \n"\
    "out vec3 out_lightDirection[2]; \n"\
    "out vec3 out_viewerVector; \n"\
    
    "void main(void)\n"\
    "{\n"\
    "    gl_Position = uPMatrix * uVMatrix * uMMatrix * aPosition; \n"\
    
    "    if (uLightKeyPressed == 1)\n"\
    "    {\n"\
    "        vec4 eyeCoordinates = uVMatrix * uMMatrix * aPosition; \n"\
    "        mat3 normalMatrix = mat3(uVMatrix * uMMatrix); \n"\
    "        out_transformedNormal = (normalMatrix * aNormal); \n"\
    "        out_lightDirection[0] = (vec3(uLightPosition[0] - eyeCoordinates)); \n"\
    "        out_lightDirection[1] = (vec3(uLightPosition[1] - eyeCoordinates)); \n"\
    "        out_viewerVector = (-eyeCoordinates.xyz); \n"\
    "    }\n"\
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
    "precision highp int;\n" \
    "out vec4 FragColor; \n"\
    
    "in vec3 out_transformedNormal; \n"\
    "in vec3 out_lightDirection[2]; \n"\
    "in vec3 out_viewerVector; \n"\
    
    "uniform vec3 uLA[2]; \n"\
    "uniform vec3 uLD[2]; \n"\
    "uniform vec3 uLS[2]; \n"\
    
    "uniform vec3 uKA; \n"\
    "uniform vec3 uKD; \n"\
    "uniform vec3 uKS; \n"\
    
    "uniform float uMaterialShininess; \n"\
    "uniform int uLightKeyPressed; \n"\
    
    "void main(void) \n" \
    "{ \n" \
    
    "    vec3 phong_ads_light; \n"\
    
    "    if (uLightKeyPressed == 1)\n"\
    "    {\n"\
    "        vec3 normalized_transformedNormal = normalize(out_transformedNormal); \n"\
    "        vec3 normalized_viewerVector = normalize(out_viewerVector); \n"\
    
    "        phong_ads_light = vec3(0.0, 0.0, 0.0); \n"\
    
    "        for(int i = 0; i < 2; i++) \n"\
    "        {\n"\
    "            vec3 normalized_lightDirection = normalize(out_lightDirection[i]); \n"\
    "            vec3 ambientLight = uLA[i] * uKA; \n"\
    "            vec3 diffuseLight = uLD[i] * uKD * max(dot(normalized_lightDirection, normalized_transformedNormal), 0.0); \n"\
    "            vec3 reflectionVector = reflect(-normalized_lightDirection, normalized_transformedNormal); \n"\
    "            vec3 specularLight = uLS[i] * uKS * pow(max(dot(reflectionVector, normalized_viewerVector), 0.0), uMaterialShininess); \n"\
    
    "            phong_ads_light = phong_ads_light + ambientLight + diffuseLight + specularLight; \n"\
    "        }\n"\
    
    "        FragColor = vec4(phong_ads_light, 1.0f); \n"\
    "    }\n"\
    "    else\n"\
    "    {\n"\
    "        FragColor = vec4(1.0f, 1.0f, 1.0f, 1.0f); \n"\
    "    }\n"\
    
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
    glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_NORMAL, "aNormal");
    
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
    modelMatrixUniform = glGetUniformLocation(shaderProgramObject, "uMMatrix");
    viewMatrixUniform = glGetUniformLocation(shaderProgramObject, "uVMatrix");
    projectionMatrixUniform = glGetUniformLocation(shaderProgramObject, "uPMatrix");
    
    laUniform[0] = glGetUniformLocation(shaderProgramObject, "uLA[0]");
    ldUniform[0] = glGetUniformLocation(shaderProgramObject, "uLD[0]");
    lsUniform[0] = glGetUniformLocation(shaderProgramObject, "uLS[0]");
    lightPositionUniform[0] = glGetUniformLocation(shaderProgramObject, "uLightPosition[0]");
    
    laUniform[1] = glGetUniformLocation(shaderProgramObject, "uLA[1]");
    ldUniform[1] = glGetUniformLocation(shaderProgramObject, "uLD[1]");
    lsUniform[1] = glGetUniformLocation(shaderProgramObject, "uLS[1]");
    lightPositionUniform[1] = glGetUniformLocation(shaderProgramObject, "uLightPosition[1]");
    
    kaUniform = glGetUniformLocation(shaderProgramObject, "uKA");
    kdUniform = glGetUniformLocation(shaderProgramObject, "uKD");
    ksUniform = glGetUniformLocation(shaderProgramObject, "uKS");
    materialShininessUniform = glGetUniformLocation(shaderProgramObject, "uMaterialShininess");
    
    lightKeyPressedUniform = glGetUniformLocation(shaderProgramObject, "uLightKeyPressed");
    
    // Initialize lighting data - Light 0 (Red light on left)
    light[0].ambient[0] = 0.0f; light[0].ambient[1] = 0.0f; light[0].ambient[2] = 0.0f; light[0].ambient[3] = 1.0f;
    light[0].diffuse[0] = 1.0f; light[0].diffuse[1] = 0.0f; light[0].diffuse[2] = 0.0f; light[0].diffuse[3] = 1.0f;
    light[0].specular[0] = 1.0f; light[0].specular[1] = 0.0f; light[0].specular[2] = 0.0f; light[0].specular[3] = 1.0f;
    light[0].position[0] = -2.0f; light[0].position[1] = 0.0f; light[0].position[2] = 0.0f; light[0].position[3] = 1.0f;
    
    // Initialize lighting data - Light 1 (Blue light on right)
    light[1].ambient[0] = 0.0f; light[1].ambient[1] = 0.0f; light[1].ambient[2] = 0.0f; light[1].ambient[3] = 1.0f;
    light[1].diffuse[0] = 0.0f; light[1].diffuse[1] = 0.0f; light[1].diffuse[2] = 1.0f; light[1].diffuse[3] = 1.0f;
    light[1].specular[0] = 0.0f; light[1].specular[1] = 0.0f; light[1].specular[2] = 1.0f; light[1].specular[3] = 1.0f;
    light[1].position[0] = 2.0f; light[1].position[1] = 0.0f; light[1].position[2] = 0.0f; light[1].position[3] = 1.0f;
    
    // Initialize material data
    materialAmbient[0] = 0.0f; materialAmbient[1] = 0.0f; materialAmbient[2] = 0.0f; materialAmbient[3] = 1.0f;
    materialDiffuse[0] = 1.0f; materialDiffuse[1] = 1.0f; materialDiffuse[2] = 1.0f; materialDiffuse[3] = 1.0f;
    materialSpecular[0] = 1.0f; materialSpecular[1] = 1.0f; materialSpecular[2] = 1.0f; materialSpecular[3] = 1.0f;
    materialShininess = 50.0f;
    
    bAnimation = FALSE;
    bLight = FALSE;
    
    // provide vertex position, color, normal, texcoord, ...etc
    // no glbegin, glend, glvertex3f,
    const GLfloat pyramid_position[] = {
                                                
                                                // Front Face
                                                0.0f, 1.0f, 0.0f,
                                                -1.0f, -1.0f, 1.0f,
                                                1.0f, -1.0f, 1.0f,
                                                
                                                // Right Face
                                                0.0f, 1.0f, 0.0f,
                                                1.0f, -1.0f, 1.0f,
                                                1.0f, -1.0f, -1.0f,
                                                
                                                // Back Face
                                                0.0f, 1.0f, 0.0f,
                                                1.0f, -1.0f, -1.0f,
                                                -1.0f, -1.0f, -1.0f,
                                                
                                                // Left Face
                                                0.0f, 1.0f, 0.0f,
                                                -1.0f, -1.0f, -1.0f,
                                                -1.0f, -1.0f, 1.0f

        };

    const GLfloat pyramid_normals[] = {
        // front
        0.000000f, 0.447214f,  0.894427f,
        0.000000f, 0.447214f,  0.894427f,
        0.000000f, 0.447214f,  0.894427f,
        
        // right
        0.894427f, 0.447214f,  0.000000f,
        0.894427f, 0.447214f,  0.000000f,
        0.894427f, 0.447214f,  0.000000f,
        
        // back
        0.000000f, 0.447214f, -0.894427f,
        0.000000f, 0.447214f, -0.894427f,
        0.000000f, 0.447214f, -0.894427f,
        
        // left
        -0.894427f, 0.447214f,  0.000000f,
        -0.894427f, 0.447214f,  0.000000f,
        -0.894427f, 0.447214f,  0.000000f,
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

    // normal vbo
    glGenBuffers(1, &vbo_normal);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_normal);
    glBufferData(GL_ARRAY_BUFFER,                   // Target
                 sizeof(pyramid_normals),         // Size of data array in bytes
                 pyramid_normals,                 // Pointer to the data array
                 GL_STATIC_DRAW);                   // Usage hint

    glVertexAttribPointer(AMC_ATTRIBUTE_NORMAL, 3, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(AMC_ATTRIBUTE_NORMAL);
    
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
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glUseProgram(shaderProgramObject);

    // 1. Create the Model Matrix with rotation
    mat4 modelMatrix = mat4::identity();
    modelMatrix = vmath::rotate(anglePyramid, 0.0f, 1.0f, 0.0f) * modelMatrix;

    // 2. Create the View Matrix
    mat4 viewMatrix = vmath::translate(0.0f, 0.0f, -4.0f);

    // Send matrices to shader
    glUniformMatrix4fv(modelMatrixUniform, 1, GL_FALSE, modelMatrix);
    glUniformMatrix4fv(viewMatrixUniform, 1, GL_FALSE, viewMatrix);
    glUniformMatrix4fv(projectionMatrixUniform, 1, GL_FALSE, perspectiveProjectionMatrix);

    if(bLight == TRUE)
    {
        // Send Light 0 uniforms
        glUniform3fv(laUniform[0], 1, light[0].ambient);
        glUniform3fv(ldUniform[0], 1, light[0].diffuse);
        glUniform3fv(lsUniform[0], 1, light[0].specular);
        glUniform4fv(lightPositionUniform[0], 1, light[0].position);
        
        // Send Light 1 uniforms
        glUniform3fv(laUniform[1], 1, light[1].ambient);
        glUniform3fv(ldUniform[1], 1, light[1].diffuse);
        glUniform3fv(lsUniform[1], 1, light[1].specular);
        glUniform4fv(lightPositionUniform[1], 1, light[1].position);
        
        // Send Material uniforms
        glUniform3fv(kaUniform, 1, materialAmbient);
        glUniform3fv(kdUniform, 1, materialDiffuse);
        glUniform3fv(ksUniform, 1, materialSpecular);
        glUniform1f(materialShininessUniform, materialShininess);
        
        glUniform1i(lightKeyPressedUniform, 1);
    }
    else
    {
        glUniform1i(lightKeyPressedUniform, 0);
    }

    glBindVertexArray(vao);
    
    glDrawArrays(GL_TRIANGLES, 0, 12);

    glUseProgram(0);
}

-(void) myUpdate
{
    if(bAnimation == TRUE)
    {
        anglePyramid = anglePyramid + 1.1f;
        if(anglePyramid >= 360.0f)
        {
            anglePyramid -= 360.0f;
        }
    }
}

-(void)uninitialize
{
    // code
    
    // free vbo_position
    if(vbo_position)
    {
        glDeleteBuffers(1, &vbo_position);
        vbo_position = 0;
    }
    
    if(vbo_normal)
    {
        glDeleteBuffers(1, &vbo_normal);
        vbo_normal = 0;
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
