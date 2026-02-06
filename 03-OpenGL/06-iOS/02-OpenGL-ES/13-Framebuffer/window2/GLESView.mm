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

// Light structure
struct Light
{
    vmath::vec4 ambient;
    vmath::vec4 diffused;
    vmath::vec4 specular;
    vmath::vec4 position;
};

// Sphere material properties
GLfloat materialAmbient_sphere[] = {0.0f, 0.0f, 0.0f, 1.0f};
GLfloat materialDiffuse_sphere[] = {1.0f, 1.0f, 1.0f, 1.0f};
GLfloat materialSpecular_sphere[] = {1.0f, 1.0f, 1.0f, 1.0f};
GLfloat materialShininess_sphere = 50.0f;

// Sphere vertex data arrays
float sphere_vertices[1146];
float sphere_normals[1146];
float sphere_textures[764];
unsigned short sphere_elements[2280];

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
    
    GLuint vao;
    GLuint vbo_position;

    GLuint mvpMatrixUniform;    // mvp = model view position

    mat4 perspectiveProjectionMatrix;
    
    // FBO variables
    GLuint FBO;
    GLuint RBO;
    GLuint fboTexture;
    int fboResult;
    
    // Sphere shader and uniforms
    GLuint shaderProgramObject_pf_sphere;
    GLuint modelMatrixUniform_pf_sphere;
    GLuint viewMatrixUniform_pf_sphere;
    GLuint projectionMatrixUniform_pf_sphere;
    GLuint textureSamplerUniform;
    
    // Sphere VAO and VBO
    GLuint gVao_sphere;
    GLuint gVbo_sphere_position;
    GLuint gVbo_sphere_normal;
    GLuint gVbo_sphere_element;
    
    unsigned int gNumVertices;
    unsigned int gNumElements;
    
    mat4 perspectiveProjectionMatrix_sphere;
    
    // Cube VAO and VBO
    GLuint vao_cube;
    GLuint vbo_position_cube;
    GLuint vbo_texture_cube;
    
    // Lighting uniforms
    GLuint modelMatrixUniform;
    GLuint viewMatrixUniform;
    GLuint projectionMatrixUniform;
    GLuint lightKeyPressedUniform;
    
    // Lights 0 - Red
    GLuint laUniform0;
    GLuint ldUniform0;
    GLuint lsUniform0;
    GLuint lightPositionUniform0;
    
    // Lights 1 - Green
    GLuint laUniform1;
    GLuint ldUniform1;
    GLuint lsUniform1;
    GLuint lightPositionUniform1;
    
    // Lights 2 - Blue
    GLuint laUniform2;
    GLuint ldUniform2;
    GLuint lsUniform2;
    GLuint lightPositionUniform2;
    
    // Material uniforms
    GLuint kaUniform;
    GLuint kdUniform;
    GLuint ksUniform;
    GLuint materialShininessUniform;
    
    // Light state
    BOOL bLight;
    
    // Light angles for animation
    GLfloat lightAngle0;
    GLfloat lightAngle1;
    GLfloat lightAngle2;
    
    // Cube rotation
    GLfloat angleCube;
    
    // Sphere shader for FBO rendering
    GLuint laUniform_pf_sphere[3];
    GLuint ldUniform_pf_sphere[3];
    GLuint lsUniform_pf_sphere[3];
    GLuint lightPositionUniform_sphere[3];
    GLuint kaUniform_pf_sphere;
    GLuint kdUniform_pf_sphere;
    GLuint ksUniform_pf_sphere;
    GLuint materialShininessUniform_pf_sphere;
    GLuint LKeyPressUniform_sphere;
    
    // Light array for sphere
    struct Light light_sphere[3];
    BOOL bLight_sphere;
    
    // Animation angle
    GLfloat Angle;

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
    
    // Create FBO and initialize
    if([self createAndPrepareFboForDrawing:512 :512] == YES)
    {
        printf("FBO creation successful\n");
        fboResult = 0;
    }
    else
    {
        printf("FBO creation failed\n");
        fboResult = -1;
    }
    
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
    
    // Draw to FBO if available
    if(FBO)
    {
        glBindFramebuffer(GL_FRAMEBUFFER, FBO);
    }
    else
    {
        // bind with default framebuffer
        glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    }
    
    [self myUpdate];
    
    [self display];
    
    // Present to screen framebuffer
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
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
    // Toggle lighting on/off
    if (bLight == NO)
    {
        bLight = YES;
    }
    else
    {
        bLight = NO;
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
    
    // Vertex Shader with Phong Lighting
    // 1. Write shader source code
    const GLchar *vertexShaderSourceCode =
    "#version 300 es\n" \
    "in vec4 aPosition; \n"\
    "in vec3 aNormal; \n"\
    
    "uniform mat4 uModelMatrix; \n"\
    "uniform mat4 uViewMatrix; \n"\
    "uniform mat4 uProjectionMatrix; \n"\
    
    "uniform vec4 uLightPosition0; \n"\
    "uniform vec4 uLightPosition1; \n"\
    "uniform vec4 uLightPosition2; \n"\
    "uniform int uLightKeyPressed; \n"\
    
    "out vec3 out_transformedNormal; \n"\
    "out vec3 out_lightDirection0; \n"\
    "out vec3 out_lightDirection1; \n"\
    "out vec3 out_lightDirection2; \n"\
    "out vec3 out_viewerVector; \n"\
    
    "void main(void)\n"\
    "{\n"\
    "    gl_Position = uProjectionMatrix * uViewMatrix * uModelMatrix * aPosition; \n"\
    
    "    if (uLightKeyPressed == 1)\n"\
    "    {\n"\
    "        vec4 eyeCoordinates = uViewMatrix * uModelMatrix * aPosition; \n"\
    
    "        mat3 normalMatrix = mat3(uViewMatrix * uModelMatrix); \n"\
    
    "        out_transformedNormal = normalize(normalMatrix * aNormal); \n"\
    
    "        out_lightDirection0 = normalize(vec3(uLightPosition0 - eyeCoordinates)); \n"\
    "        out_lightDirection1 = normalize(vec3(uLightPosition1 - eyeCoordinates)); \n"\
    "        out_lightDirection2 = normalize(vec3(uLightPosition2 - eyeCoordinates)); \n"\
    
    "        out_viewerVector = normalize(-eyeCoordinates.xyz); \n"\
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
    
    // Fragment Shader with Phong ADS Lighting
    
    // re initialize
    status = 0;
    infoLogLength = 0;
    szInfoLog = NULL;
    
    // 1. write shader source code
    const GLchar* fragmentShaderSourceCode =
    "#version 300 es\n" \
    "precision highp float;\n" \
    
    "out vec4 FragColor;\n" \
    
    "uniform vec3 uLA0, uLD0, uLS0; \n"\
    "uniform vec3 uLA1, uLD1, uLS1; \n"\
    "uniform vec3 uLA2, uLD2, uLS2; \n"\
    
    "uniform vec3 uKA, uKD, uKS; \n"\
    "uniform float uMaterialShininess; \n"\
    
    "uniform int uLightKeyPressed; \n"\
    
    "in vec3 out_transformedNormal; \n"\
    "in vec3 out_lightDirection0; \n"\
    "in vec3 out_lightDirection1; \n"\
    "in vec3 out_lightDirection2; \n"\
    "in vec3 out_viewerVector; \n"\
    
    "void main(void)\n" \
    "{\n" \
    
    "    vec3 phong_ads_light = vec3(0.0, 0.0, 0.0); \n"\
    
    "    if (uLightKeyPressed == 1)\n"\
    "    {\n"\
    "        vec3 normalized_transformedNormal = normalize(out_transformedNormal); \n"\
    "        vec3 normalized_lightDirection0 = normalize(out_lightDirection0); \n"\
    "        vec3 normalized_lightDirection1 = normalize(out_lightDirection1); \n"\
    "        vec3 normalized_lightDirection2 = normalize(out_lightDirection2); \n"\
    "        vec3 normalized_viewerVector = normalize(out_viewerVector); \n"\
    
    "        vec3 ambientLight = (uLA0 * uKA) + (uLA1 * uKA) + (uLA2 * uKA); \n"\
    
    "        vec3 diffuseLight = (uLD0 * uKD * max(dot(normalized_lightDirection0, normalized_transformedNormal), 0.0)) + \n"\
    "                             (uLD1 * uKD * max(dot(normalized_lightDirection1, normalized_transformedNormal), 0.0)) + \n"\
    "                             (uLD2 * uKD * max(dot(normalized_lightDirection2, normalized_transformedNormal), 0.0)); \n"\
    
    "        vec3 reflectionVector0 = reflect(-normalized_lightDirection0, normalized_transformedNormal); \n"\
    "        vec3 reflectionVector1 = reflect(-normalized_lightDirection1, normalized_transformedNormal); \n"\
    "        vec3 reflectionVector2 = reflect(-normalized_lightDirection2, normalized_transformedNormal); \n"\
    
    "        vec3 specularLight = (uLS0 * uKS * pow(max(dot(reflectionVector0, normalized_viewerVector), 0.0), uMaterialShininess)) + \n"\
    "                              (uLS1 * uKS * pow(max(dot(reflectionVector1, normalized_viewerVector), 0.0), uMaterialShininess)) + \n"\
    "                              (uLS2 * uKS * pow(max(dot(reflectionVector2, normalized_viewerVector), 0.0), uMaterialShininess)); \n"\
    
    "        phong_ads_light = ambientLight + diffuseLight + specularLight; \n"\
    
    "        FragColor = vec4(phong_ads_light, 1.0); \n"\
    "    }\n"\
    "    else\n"\
    "    {\n"\
    "        FragColor = vec4(1.0, 1.0, 1.0, 1.0); \n"\
    "    }\n"\
    "}\n";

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
    glBindAttribLocation(shaderProgramObject, 1, "aNormal");
    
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
    modelMatrixUniform = glGetUniformLocation(shaderProgramObject, "uModelMatrix");
    viewMatrixUniform = glGetUniformLocation(shaderProgramObject, "uViewMatrix");
    projectionMatrixUniform = glGetUniformLocation(shaderProgramObject, "uProjectionMatrix");
    
    lightKeyPressedUniform = glGetUniformLocation(shaderProgramObject, "uLightKeyPressed");
    
    // Lights 0 - Red
    laUniform0 = glGetUniformLocation(shaderProgramObject, "uLA0");
    ldUniform0 = glGetUniformLocation(shaderProgramObject, "uLD0");
    lsUniform0 = glGetUniformLocation(shaderProgramObject, "uLS0");
    lightPositionUniform0 = glGetUniformLocation(shaderProgramObject, "uLightPosition0");
    
    // Lights 1 - Green
    laUniform1 = glGetUniformLocation(shaderProgramObject, "uLA1");
    ldUniform1 = glGetUniformLocation(shaderProgramObject, "uLD1");
    lsUniform1 = glGetUniformLocation(shaderProgramObject, "uLS1");
    lightPositionUniform1 = glGetUniformLocation(shaderProgramObject, "uLightPosition1");
    
    // Lights 2 - Blue
    laUniform2 = glGetUniformLocation(shaderProgramObject, "uLA2");
    ldUniform2 = glGetUniformLocation(shaderProgramObject, "uLD2");
    lsUniform2 = glGetUniformLocation(shaderProgramObject, "uLS2");
    lightPositionUniform2 = glGetUniformLocation(shaderProgramObject, "uLightPosition2");
    
    // Material properties
    kaUniform = glGetUniformLocation(shaderProgramObject, "uKA");
    kdUniform = glGetUniformLocation(shaderProgramObject, "uKD");
    ksUniform = glGetUniformLocation(shaderProgramObject, "uKS");
    materialShininessUniform = glGetUniformLocation(shaderProgramObject, "uMaterialShininess");
    
    // Initialize light state
    bLight = NO;
    lightAngle0 = 0.0f;
    lightAngle1 = 0.0f;
    lightAngle2 = 0.0f;
    angleCube = 0.0f;
            
            // provide vertex position, color, normal, texcoord, ...etc
            // no glbegin, glend, glvertex3f,
    const GLfloat triangle_position[] = {0.0f, 1.0f, 0.0f,
                                            1.0f, -1.0f, 0.0f,
                                            -1.0f, -1.0f, 0.0f};
        
            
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
                         sizeof(triangle_position),         // Size of data array in bytes
                         triangle_position,                 // Pointer to the data array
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
    // code
    // Clear opengl buffers
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    glUseProgram(shaderProgramObject);
    
    // Set up matrices
    mat4 viewMatrix = mat4::identity();
    mat4 modelMatrix = mat4::identity();
    
    // Update light positions with animation
    lightAngle0 += 0.5f;
    lightAngle1 += 0.5f;
    lightAngle2 += 0.5f;
    
    // Set light uniforms
    glUniform1i(lightKeyPressedUniform, bLight ? 1 : 0);
    
    // Light 0 - Red light
    vec4 lightPosition0 = vec4(2.0f * sin(vmath::radians(lightAngle0)), 2.0f, 2.0f * cos(vmath::radians(lightAngle0)), 1.0f);
    glUniform4fv(lightPositionUniform0, 1, lightPosition0);
    glUniform3f(laUniform0, 0.0f, 0.0f, 0.0f);
    glUniform3f(ldUniform0, 1.0f, 0.0f, 0.0f);
    glUniform3f(lsUniform0, 1.0f, 0.0f, 0.0f);
    
    // Light 1 - Green light
    vec4 lightPosition1 = vec4(2.0f * sin(vmath::radians(lightAngle1 + 120.0f)), 2.0f, 2.0f * cos(vmath::radians(lightAngle1 + 120.0f)), 1.0f);
    glUniform4fv(lightPositionUniform1, 1, lightPosition1);
    glUniform3f(laUniform1, 0.0f, 0.0f, 0.0f);
    glUniform3f(ldUniform1, 0.0f, 1.0f, 0.0f);
    glUniform3f(lsUniform1, 0.0f, 1.0f, 0.0f);
    
    // Light 2 - Blue light
    vec4 lightPosition2 = vec4(2.0f * sin(vmath::radians(lightAngle2 + 240.0f)), 2.0f, 2.0f * cos(vmath::radians(lightAngle2 + 240.0f)), 1.0f);
    glUniform4fv(lightPositionUniform2, 1, lightPosition2);
    glUniform3f(laUniform2, 0.0f, 0.0f, 0.0f);
    glUniform3f(ldUniform2, 0.0f, 0.0f, 1.0f);
    glUniform3f(lsUniform2, 0.0f, 0.0f, 1.0f);
    
    // Material properties
    glUniform3f(kaUniform, 0.0f, 0.0f, 0.0f);
    glUniform3f(kdUniform, 1.0f, 1.0f, 1.0f);
    glUniform3f(ksUniform, 1.0f, 1.0f, 1.0f);
    glUniform1f(materialShininessUniform, 50.0f);
    
    // Set view and projection matrices
    glUniformMatrix4fv(viewMatrixUniform, 1, GL_FALSE, viewMatrix);
    glUniformMatrix4fv(projectionMatrixUniform, 1, GL_FALSE, perspectiveProjectionMatrix);
    
    // Draw cube with rotation
    angleCube += 0.5f;
    modelMatrix = vmath::rotate(angleCube, 1.0f, 1.0f, 1.0f);
    modelMatrix = modelMatrix * vmath::translate(-1.5f, 0.0f, -4.0f);
    glUniformMatrix4fv(modelMatrixUniform, 1, GL_FALSE, modelMatrix);
    
    // Bind cube VAO and draw
    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    
    // Draw sphere with different position
    modelMatrix = vmath::rotate(angleCube, 1.0f, 1.0f, 1.0f);
    modelMatrix = modelMatrix * vmath::translate(1.5f, 0.0f, -4.0f);
    glUniformMatrix4fv(modelMatrixUniform, 1, GL_FALSE, modelMatrix);
    
    // For now, draw the same triangle at different position
    // In full implementation, this would draw the sphere
    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    
    // Unload
    glUseProgram(0);
}

-(void) myUpdate
{
    // code
    angleCube += 1.05f;
    if (angleCube >= 360.0f) {
        angleCube -= 360.0f;
    }
    Angle += 0.5f;
    if (Angle >= 360.0f) {
        Angle -= 360.0f;
    }
}

-(int)initialize_sphere
{
    GLint status = 0;
    GLint infoLogLength = 0;
    GLchar *szInfoLog = NULL;
    
    const GLchar *vertexShaderSourceCode_pf =
        "#version 300 es\n"
        
        "in vec4 aPosition;\n"
        "in vec3 aNormal;\n"
        
        "uniform mat4 uModelMatrix;\n"
        "uniform mat4 uViewMatrix;\n"
        "uniform mat4 uProjectionMatrix;\n"
        "uniform vec4 uLightPosition[3];\n"
        "uniform int uLKeyIsPressed;\n"
        
        "out vec3 out_transformedNormals;\n"
        "out vec3 out_lightDirection[3];\n"
        "out vec3 out_viewerVector;\n"
        
        "void main(void)\n"
        "{\n"
            "gl_Position=uProjectionMatrix*uViewMatrix*uModelMatrix*aPosition;\n"
            "if(uLKeyIsPressed == 1)\n"
            "{\n"
                "vec4 eyeCoordinate = uViewMatrix * uModelMatrix * aPosition;\n"
                "mat3 normalMatrix = mat3(uViewMatrix * uModelMatrix);\n"
                "out_transformedNormals = normalMatrix * aNormal;\n"
                "for(int i = 0; i < 3; i++)\n"
                "{\n"
                    "out_lightDirection[i] = normalize(vec3(uLightPosition[i] - eyeCoordinate));\n"
                "}\n"
                    "out_viewerVector = -eyeCoordinate.xyz;\n"
            "}\n"
        "}\n";
    
    GLuint vertexShaderObject_pf = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShaderObject_pf, 1, (const GLchar **)&vertexShaderSourceCode_pf, NULL);
    glCompileShader(vertexShaderObject_pf);
    
    status = 0;
    infoLogLength = 0;
    szInfoLog = NULL;
    
    glGetShaderiv(vertexShaderObject_pf, GL_COMPILE_STATUS, &status);
    
    if (status == GL_FALSE)
    {
        glGetShaderiv(vertexShaderObject_pf, GL_INFO_LOG_LENGTH, &infoLogLength);
        if (infoLogLength > 0)
        {
            szInfoLog = (GLchar *)malloc(infoLogLength * sizeof(GLchar));
            if (szInfoLog != NULL)
            {
                glGetShaderInfoLog(vertexShaderObject_pf, infoLogLength, NULL, szInfoLog);
                printf("Vertex shader Compilation Log = %s\n", szInfoLog);
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        [self uninitialize];
        return -1;
    }
    
    const GLchar *fragmentShaderSourceCode_pf =
        "#version 300 es\n"
        
        "in vec3 out_transformedNormals;\n"
        "in vec3 out_lightDirection[3];\n"
        "in vec3 out_viewerVector;\n"
        
        "uniform vec3 uLa[3];\n"
        "uniform vec3 uLd[3];\n"
        "uniform vec3 uLs[3];\n"
        "uniform vec3 uKa;\n"
        "uniform vec3 uKd;\n"
        "uniform vec3 uKs;\n"
        "uniform float uMaterialShininess;\n"
        "uniform int uLKeyIsPressed;\n"
        
        "out vec4 FragColor;\n"
        
        "void main(void)\n"
        "{\n"
            "vec3 phong_ADS_Light = vec3(0.0f, 0.0f, 0.0f);\n"
            "if(uLKeyIsPressed == 1)\n"
            "{\n"
                "vec3 normalizedTransformedNormals = normalize(out_transformedNormals);\n"
                "vec3 normalizedLightDirection[3];\n"
                "for(int i = 0; i < 3; i++)\n"
                "{\n"
                "normalizedLightDirection[i] = normalize(out_lightDirection[i]);\n"
                "}\n"
            
                "vec3 normalizedViewerVector = normalize(out_viewerVector);\n"
                "vec3 ambientLight[3];\n"
                "vec3 lightDirection[3];\n"
                "vec3 diffuseLight[3];\n"
                "vec3 reflectionVector[3];\n"
                "vec3 specularLight[3];\n"
                
                "for(int i = 0;i<3;i++)\n"
                "{\n"
                    "ambientLight[i] = uLa[i] * uKa;\n"
                    "diffuseLight[i] = uLd[i] * uKd * max(dot(normalizedLightDirection[i], normalizedTransformedNormals), 0.0);\n"
                    "reflectionVector[i] = reflect(-normalizedLightDirection[i], normalizedTransformedNormals);\n"
                    "specularLight[i] = uLs[i] * uKs * pow(max(dot(reflectionVector[i], normalizedViewerVector), 0.0f), uMaterialShininess);\n"
                    "phong_ADS_Light =  phong_ADS_Light + ambientLight[i] + diffuseLight[i] + specularLight[i];\n"
                "}\n"
            "}\n"
            "else\n"
            "{\n"
                "phong_ADS_Light = vec3(1.0f, 1.0f, 1.0f);\n"
            "}\n"
            "FragColor=vec4(phong_ADS_Light, 1.0f);\n"
        "}\n";
    
    GLuint fragmentShaderObject_pf = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShaderObject_pf, 1, (const GLchar **)&fragmentShaderSourceCode_pf, NULL);
    glCompileShader(fragmentShaderObject_pf);
    
    status = 0;
    infoLogLength = 0;
    szInfoLog = NULL;
    
    glGetShaderiv(fragmentShaderObject_pf, GL_COMPILE_STATUS, &status);
    if (status == GL_FALSE)
    {
        glGetShaderiv(fragmentShaderObject_pf, GL_INFO_LOG_LENGTH, &infoLogLength);
        if (infoLogLength > 0)
        {
            szInfoLog = (GLchar *)malloc(infoLogLength * sizeof(GLchar));
            if (szInfoLog != NULL)
            {
                glGetShaderInfoLog(fragmentShaderObject_pf, infoLogLength, NULL, szInfoLog);
                printf("Fragment shader Compilation Log = %s\n", szInfoLog);
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        [self uninitialize];
        return -1;
    }
    
    shaderProgramObject_pf_sphere = glCreateProgram();
    glAttachShader(shaderProgramObject_pf_sphere, vertexShaderObject_pf);
    glAttachShader(shaderProgramObject_pf_sphere, fragmentShaderObject_pf);
    
    glBindAttribLocation(shaderProgramObject_pf_sphere, 0, "aPosition");
    glBindAttribLocation(shaderProgramObject_pf_sphere, 1, "aNormal");
    glLinkProgram(shaderProgramObject_pf_sphere);
    
    status = 0;
    infoLogLength = 0;
    szInfoLog = NULL;
    
    glGetProgramiv(shaderProgramObject_pf_sphere, GL_LINK_STATUS, &status);
    if (status == GL_FALSE)
    {
        glGetProgramiv(shaderProgramObject_pf_sphere, GL_INFO_LOG_LENGTH, &infoLogLength);
        if (infoLogLength > 0)
        {
            szInfoLog = (GLchar *)malloc(infoLogLength * sizeof(GLchar));
            if (szInfoLog != NULL)
            {
                glGetProgramInfoLog(shaderProgramObject_pf_sphere, infoLogLength, NULL, szInfoLog);
                printf("shader Program Link Log = %s\n", szInfoLog);
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        [self uninitialize];
        return -1;
    }
    
    modelMatrixUniform_pf_sphere = glGetUniformLocation(shaderProgramObject_pf_sphere, "uModelMatrix");
    viewMatrixUniform_pf_sphere = glGetUniformLocation(shaderProgramObject_pf_sphere, "uViewMatrix");
    projectionMatrixUniform_pf_sphere = glGetUniformLocation(shaderProgramObject_pf_sphere, "uProjectionMatrix");
    laUniform_pf_sphere[0] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLa[0]");
    ldUniform_pf_sphere[0] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLd[0]");
    lsUniform_pf_sphere[0] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLs[0]");
    lightPositionUniform_sphere[0] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLightPosition[0]");
    
    laUniform_pf_sphere[1] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLa[1]");
    ldUniform_pf_sphere[1] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLd[1]");
    lsUniform_pf_sphere[1] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLs[1]");
    lightPositionUniform_sphere[1] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLightPosition[1]");
    
    laUniform_pf_sphere[2] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLa[2]");
    ldUniform_pf_sphere[2] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLd[2]");
    lsUniform_pf_sphere[2] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLs[2]");
    lightPositionUniform_sphere[2] = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLightPosition[2]");
    
    kaUniform_pf_sphere = glGetUniformLocation(shaderProgramObject_pf_sphere, "uKa");
    kdUniform_pf_sphere = glGetUniformLocation(shaderProgramObject_pf_sphere, "uKd");
    ksUniform_pf_sphere = glGetUniformLocation(shaderProgramObject_pf_sphere, "uKs");
    materialShininessUniform_pf_sphere = glGetUniformLocation(shaderProgramObject_pf_sphere, "uMaterialShininess");
    
    LKeyPressUniform_sphere = glGetUniformLocation(shaderProgramObject_pf_sphere, "uLKeyIsPressed");
    
    // Generate sphere geometry - using simple sphere data
    // In full implementation, would use SphereGenerator class
    gNumVertices = 0;
    gNumElements = 0;
    
    glGenVertexArrays(1, &gVao_sphere);
    glBindVertexArray(gVao_sphere);
    
    glGenBuffers(1, &gVbo_sphere_position);
    glBindBuffer(GL_ARRAY_BUFFER, gVbo_sphere_position);
    glBufferData(GL_ARRAY_BUFFER, sizeof(sphere_vertices), sphere_vertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    
    glGenBuffers(1, &gVbo_sphere_normal);
    glBindBuffer(GL_ARRAY_BUFFER, gVbo_sphere_normal);
    glBufferData(GL_ARRAY_BUFFER, sizeof(sphere_normals), sphere_normals, GL_STATIC_DRAW);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(1);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    
    glGenBuffers(1, &gVbo_sphere_element);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gVbo_sphere_element);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(sphere_elements), sphere_elements, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    
    glBindVertexArray(0);
    
    // Initialize light properties
    light_sphere[0].ambient = vmath::vec4(0.0f, 0.0f, 0.0f, 1.0f);
    light_sphere[0].diffused = vmath::vec4(1.0f, 0.0f, 0.0f, 1.0f);
    light_sphere[0].specular = vmath::vec4(1.0f, 0.0f, 0.0f, 1.0f);
    
    light_sphere[1].ambient = vmath::vec4(0.0f, 0.0f, 0.0f, 1.0f);
    light_sphere[1].diffused = vmath::vec4(0.0f, 0.0f, 1.0f, 1.0f);
    light_sphere[1].specular = vmath::vec4(0.0f, 0.0f, 1.0f, 1.0f);
    
    light_sphere[2].ambient = vmath::vec4(0.0f, 0.0f, 0.0f, 1.0f);
    light_sphere[2].diffused = vmath::vec4(0.0f, 1.0f, 0.0f, 1.0f);
    light_sphere[2].specular = vmath::vec4(0.0f, 1.0f, 0.0f, 1.0f);
    
    bLight_sphere = NO;
    perspectiveProjectionMatrix_sphere = vmath::mat4::identity();
    
    [self resize_sphere:512 :512];
    return (0);
}

-(void)resize_sphere:(int)width :(int)height
{
    if (height <= 0)
    {
        height = 1;
    }
    
    glViewport(0, 0, (GLsizei)width, (GLsizei)height);
    perspectiveProjectionMatrix_sphere = vmath::perspective(45.0f, (GLfloat)width / (GLfloat)height, 0.1f, 100.0f);
}

-(void)display_sphere
{
    if(FBO)
    {
        glBindFramebuffer(GL_FRAMEBUFFER, FBO);
    }
    
    [self resize_sphere:512 :512];
    
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    glUseProgram(shaderProgramObject_pf_sphere);
    
    float theta = (Angle * (M_PI / 180.0f));
    float x = 5.0f + 5.0f * sin(theta);
    float z = 0.0f + 5.0f * cos(theta);
    light_sphere[0].position = vmath::vec4(x, 0.0f, z, 1.0f);
    
    float z1 = 5.0f + 5.0f * sin(theta);
    float y = 0.0f + 5.0f * cos(theta);
    light_sphere[1].position = vmath::vec4(0.0f, y, z1, 1.0f);
    
    float y1 = 5.0f + 5.0f * sin(theta);
    float x1 = 0.0f + 5.0f * cos(theta);
    light_sphere[2].position = vmath::vec4(x1, y1, 0.0f, 1.0f);
    
    vmath::mat4 modelMatrix = vmath::mat4::identity();
    vmath::mat4 ViewMatrix = vmath::mat4::identity();
    vmath::mat4 translationMatrix = vmath::mat4::identity();
    
    translationMatrix = vmath::translate(0.0f, 0.0f, -2.0f);
    modelMatrix = translationMatrix;
    
    glUniformMatrix4fv(modelMatrixUniform_pf_sphere, 1, GL_FALSE, modelMatrix);
    glUniformMatrix4fv(viewMatrixUniform_pf_sphere, 1, GL_FALSE, ViewMatrix);
    glUniformMatrix4fv(projectionMatrixUniform_pf_sphere, 1, GL_FALSE, perspectiveProjectionMatrix_sphere);
    
    if (bLight_sphere)
    {
        glUniform3fv(laUniform_pf_sphere[0], 1, light_sphere[0].ambient);
        glUniform3fv(ldUniform_pf_sphere[0], 1, light_sphere[0].diffused);
        glUniform3fv(lsUniform_pf_sphere[0], 1, light_sphere[0].specular);
        glUniform4fv(lightPositionUniform_sphere[0], 1, light_sphere[0].position);
        
        glUniform3fv(laUniform_pf_sphere[1], 1, light_sphere[1].ambient);
        glUniform3fv(ldUniform_pf_sphere[1], 1, light_sphere[1].diffused);
        glUniform3fv(lsUniform_pf_sphere[1], 1, light_sphere[1].specular);
        glUniform4fv(lightPositionUniform_sphere[1], 1, light_sphere[1].position);
        
        glUniform3fv(laUniform_pf_sphere[2], 1, light_sphere[2].ambient);
        glUniform3fv(ldUniform_pf_sphere[2], 1, light_sphere[2].diffused);
        glUniform3fv(lsUniform_pf_sphere[2], 1, light_sphere[2].specular);
        glUniform4fv(lightPositionUniform_sphere[2], 1, light_sphere[2].position);
        
        glUniform3fv(kaUniform_pf_sphere, 1, materialAmbient_sphere);
        glUniform3fv(kdUniform_pf_sphere, 1, materialDiffuse_sphere);
        glUniform3fv(ksUniform_pf_sphere, 1, materialSpecular_sphere);
        
        glUniform1f(materialShininessUniform_pf_sphere, materialShininess_sphere);
        glUniform1i(LKeyPressUniform_sphere, 1);
    }
    else
    {
        glUniform1i(LKeyPressUniform_sphere, 0);
    }
    
    glBindVertexArray(gVao_sphere);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gVbo_sphere_element);
    glDrawElements(GL_TRIANGLES, gNumElements, GL_UNSIGNED_SHORT, 0);
    
    glBindVertexArray(0);
    glUseProgram(0);
    
    if(FBO)
    {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }
}

-(void)uninitialize_sphere
{
    if (gVbo_sphere_position)
    {
        glDeleteBuffers(1, &gVbo_sphere_position);
        gVbo_sphere_position = 0;
    }
    
    if (gVbo_sphere_normal)
    {
        glDeleteBuffers(1, &gVbo_sphere_normal);
        gVbo_sphere_normal = 0;
    }
    
    if (gVbo_sphere_element)
    {
        glDeleteBuffers(1, &gVbo_sphere_element);
        gVbo_sphere_element = 0;
    }
    
    if (gVao_sphere)
    {
        glDeleteVertexArrays(1, &gVao_sphere);
        gVao_sphere = 0;
    }
    
    if (shaderProgramObject_pf_sphere)
    {
        glUseProgram(shaderProgramObject_pf_sphere);
        GLint numShaders = 0;
        glGetProgramiv(shaderProgramObject_pf_sphere, GL_ATTACHED_SHADERS, &numShaders);
        if (numShaders > 0)
        {
            GLuint *pShaders = (GLuint *)malloc(numShaders * sizeof(GLuint));
            if (pShaders != NULL)
            {
                glGetAttachedShaders(shaderProgramObject_pf_sphere, numShaders, NULL, pShaders);
                for (GLint i = 0; i < numShaders; i++)
                {
                    glDetachShader(shaderProgramObject_pf_sphere, pShaders[i]);
                    glDeleteShader(pShaders[i]);
                    pShaders[i] = 0;
                }
            }
            free(pShaders);
            pShaders = NULL;
        }
        glUseProgram(0);
        glDeleteProgram(shaderProgramObject_pf_sphere);
        shaderProgramObject_pf_sphere = 0;
    }
}

-(BOOL)createAndPrepareFboForDrawing:(unsigned int)textureWidth :(unsigned int)textureHeight
{
    GLint maxRenderBufferSize;
    
    glGetIntegerv(GL_MAX_RENDERBUFFER_SIZE, &maxRenderBufferSize);
    
    if(maxRenderBufferSize <= textureWidth || maxRenderBufferSize <= textureHeight)
    {
        printf("Max Render Buffer Size is less than texture size\n");
        return NO;
    }
    
    glGenFramebuffers(1, &FBO);
    glBindFramebuffer(GL_FRAMEBUFFER, FBO);
    
    glGenRenderbuffers(1, &RBO);
    glBindRenderbuffer(GL_RENDERBUFFER, RBO);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16, textureWidth, textureHeight);
    
    glGenTextures(1, &fboTexture);
    glBindTexture(GL_TEXTURE_2D, fboTexture);
    
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, textureWidth, textureHeight, 0, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, NULL);
    glGenerateMipmap(GL_TEXTURE_2D);
    
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fboTexture, 0);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, RBO);
    
    if(glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
        printf("Frame Buffer Object Incomplete\n");
        return NO;
    }
    
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    
    return YES;
}

-(void)uninitialize
{
    // code
    
    // Release FBO resources
    if(fboResult == 0)
    {
        [self uninitialize_sphere];
    }
    
    if(RBO)
    {
        glDeleteRenderbuffers(1, &RBO);
        RBO = 0;
    }
    
    if(FBO)
    {
        glDeleteFramebuffers(1, &FBO);
        FBO = 0;
    }
    
    if(fboTexture)
    {
        glDeleteTextures(1, &fboTexture);
        fboTexture = 0;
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
