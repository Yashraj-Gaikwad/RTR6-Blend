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
#import "Sphere.h"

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
    
    GLuint gVao_sphere;
    GLuint gVbo_sphere_position;
    GLuint gVbo_sphere_normal;
    GLuint gVbo_sphere_element;

    // Shader Programs
    GLuint shaderProgramObject_PV;
    GLuint shaderProgramObject_PF;

    // Matrices - PV
    GLuint PV_modelMatrixUniform;
    GLuint PV_viewMatrixUniform;
    GLuint PV_projectionMatrixUniform;

    // Matrices - PF
    GLuint PF_modelMatrixUniform;
    GLuint PF_viewMatrixUniform;
    GLuint PF_projectionMatrixUniform;

    // PV - Lights
    GLuint PV_laUniform;
    GLuint PV_ldUniform;
    GLuint PV_lsUniform;
    GLuint PV_lightPositionUniform;

    // PV - Materials
    GLuint PV_kaUniform;
    GLuint PV_kdUniform;
    GLuint PV_ksUniform;
    GLuint PV_materialShininessUniform;

    // PV - Other
    GLuint PV_lightKeyPressedUniform;

    // PF - Lights
    GLuint PF_laUniform;
    GLuint PF_ldUniform;
    GLuint PF_lsUniform;
    GLuint PF_lightPositionUniform;

    // PF - Materials
    GLuint PF_kaUniform;
    GLuint PF_kdUniform;
    GLuint PF_ksUniform;
    GLuint PF_materialShininessUniform;

    // PF - Other
    GLuint PF_lightKeyPressedUniform;

    mat4 perspectiveProjectionMatrix;
    
    GLfloat lightAmbient[4];
    GLfloat lightDiffuse[4];
    GLfloat lightSpecular[4];
    GLfloat lightPosition[4];
    
    GLfloat materialAmbient[4];
    GLfloat materialDiffuse[4];
    GLfloat materialSpecular[4];
    GLfloat materialShininess;
    
    BOOL bPerVertexLight;
    BOOL bPerFragmentLight;
    
    float sphere_vertices[1146];
    float sphere_normals[1146];
    float sphere_textures[764];
    unsigned short sphere_elements[2280];
    
    unsigned int gNumVertices;
    unsigned int gNumElements;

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
    // Toggle between per-vertex and per-fragment lighting
    if (bPerVertexLight == FALSE && bPerFragmentLight == FALSE)
    {
        bPerVertexLight = TRUE;
    }
    else if (bPerVertexLight == TRUE)
    {
        bPerVertexLight = FALSE;
        bPerFragmentLight = TRUE;
    }
    else
    {
        bPerFragmentLight = FALSE;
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
    
    // PV Vertex Shader
    const GLchar *PV_vertexShaderSourceCode =
    "#version 300 es\n" \
    "in vec4 aPosition; \n"\
    "in vec3 aNormal; \n"\
    
    "uniform mat4 uMMatrix; \n"\
    "uniform mat4 uVMatrix; \n"\
    "uniform mat4 uPMatrix; \n"\
    
    "uniform vec3 uLA; \n"\
    "uniform vec3 uLD; \n"\
    "uniform vec3 uLS; \n"\
    
    "uniform vec3 uKA; \n"\
    "uniform vec3 uKD; \n"\
    "uniform vec3 uKS; \n"\
    "uniform float uMaterialShininess; \n"\
    
    "uniform vec4 uLightPosition; \n"\
    "uniform int uLightKeyPressed; \n"\
    
    "out vec3 out_phong_ads_light; \n"\
    
    "void main(void)\n"\
    "{\n"\
    "    gl_Position = uPMatrix * uVMatrix * uMMatrix * aPosition; \n"\
    
    "    if (uLightKeyPressed == 1)\n"\
    "    {\n"\
    "        vec4 eyeCoordinates = uVMatrix * uMMatrix * aPosition; \n"\
    "        mat3 normalMatrix = mat3(uVMatrix * uMMatrix); \n"\
    "        vec3 transformedNormal = normalize(normalMatrix * aNormal); \n"\
    "        vec3 lightDirection = normalize(vec3(uLightPosition - eyeCoordinates)); \n"\
    
    "        vec3 ambientLight = uLA * uKA; \n"\
    "        vec3 diffuseLight = uLD * uKD * max(dot(lightDirection, transformedNormal), 0.0); \n"\
    "        vec3 reflectionVector = reflect(-lightDirection, transformedNormal); \n"\
    "        vec3 viewerVector = normalize(-eyeCoordinates.xyz); \n"\
    "        vec3 specularLight = uLS * uKS * pow(max(dot(reflectionVector, viewerVector), 0.0), uMaterialShininess); \n"\
    
    "        out_phong_ads_light = ambientLight + diffuseLight + specularLight; \n"\
    "    }\n"\
    "    else\n"\
    "    {\n"\
    "        out_phong_ads_light = vec3(1.0, 1.0, 1.0); \n"\
    "    }\n"\
    "}\n";
    
    // PF Vertex Shader
    const GLchar *PF_vertexShaderSourceCode =
    "#version 300 es\n" \
    "in vec4 aPosition; \n"\
    "in vec3 aNormal; \n"\
    
    "uniform mat4 uMMatrix; \n"\
    "uniform mat4 uVMatrix; \n"\
    "uniform mat4 uPMatrix; \n"\
    
    "uniform vec4 uLightPosition; \n"\
    "uniform int uLightKeyPressed; \n"\
    
    "out vec3 out_transformedNormal; \n"\
    "out vec3 out_lightDirection; \n"\
    "out vec3 out_viewerVector; \n"\
    
    "void main(void)\n"\
    "{\n"\
    "    gl_Position = uPMatrix * uVMatrix * uMMatrix * aPosition; \n"\
    
    "    if (uLightKeyPressed == 2)\n"\
    "    {\n"\
    "        vec4 eyeCoordinates = uVMatrix * uMMatrix * aPosition; \n"\
    
    "        mat3 normalMatrix = mat3(uVMatrix * uMMatrix); \n"\
    
    "        out_transformedNormal = (normalMatrix * aNormal); \n"\
    
    "        out_lightDirection = (vec3(uLightPosition - eyeCoordinates)); \n"\
    
    "        out_viewerVector = (-eyeCoordinates.xyz); \n"\
    "    }\n"\
    "}\n";
            
    // 2. create PV vertex shader object
    GLuint PV_vertexShaderObject = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(PV_vertexShaderObject, 1, (const GLchar **)&PV_vertexShaderSourceCode, NULL);
    glCompileShader(PV_vertexShaderObject);
    glGetShaderiv(PV_vertexShaderObject, GL_COMPILE_STATUS, &status);
    
    if(status == GL_FALSE)
    {
        glGetShaderiv(PV_vertexShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength);
        if(infoLogLength > 0)
        {
            szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar));
            if(szInfoLog != NULL)
            {
                glGetShaderInfoLog(PV_vertexShaderObject, infoLogLength, NULL, szInfoLog);
                printf("PV Vertex Shader Compilation Log = %s \n", szInfoLog);
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        [self uninitialize];
        return -1;
    }
    
    // 2b. create PF vertex shader object
    GLuint PF_vertexShaderObject = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(PF_vertexShaderObject, 1, (const GLchar **)&PF_vertexShaderSourceCode, NULL);
    glCompileShader(PF_vertexShaderObject);
    glGetShaderiv(PF_vertexShaderObject, GL_COMPILE_STATUS, &status);
    
    if(status == GL_FALSE)
    {
        glGetShaderiv(PF_vertexShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength);
        if(infoLogLength > 0)
        {
            szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar));
            if(szInfoLog != NULL)
            {
                glGetShaderInfoLog(PF_vertexShaderObject, infoLogLength, NULL, szInfoLog);
                printf("PF Vertex Shader Compilation Log = %s \n", szInfoLog);
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        [self uninitialize];
        return -1;
    }
    
    // PV Fragment Shader
    status = 0;
    infoLogLength = 0;
    szInfoLog = NULL;
    
    const GLchar* PV_fragmentShaderSourceCode =
    "#version 300 es\n" \
    "precision highp float;\n" \
    "precision highp int;\n" \
    "out vec4 FragColor; \n"\
    "in vec3 out_phong_ads_light; \n"\
    
    "void main(void) \n" \
    "{ \n" \
    "    FragColor = vec4(out_phong_ads_light, 1.0f); \n" \
    "} \n";
    
    // PF Fragment Shader
    const GLchar* PF_fragmentShaderSourceCode =
    "#version 300 es\n" \
    "precision highp float;\n" \
    "precision highp int;\n" \
    "out vec4 FragColor; \n"\
    
    "in vec3 out_transformedNormal; \n"\
    "in vec3 out_lightDirection; \n"\
    "in vec3 out_viewerVector; \n"\
    
    "uniform vec3 uLA; \n"\
    "uniform vec3 uLD; \n"\
    "uniform vec3 uLS; \n"\
    
    "uniform vec3 uKA; \n"\
    "uniform vec3 uKD; \n"\
    "uniform vec3 uKS; \n"\
    
    "uniform float uMaterialShininess; \n"\
    "uniform int uLightKeyPressed; \n"\
    
    "void main(void) \n" \
    "{ \n" \
    
    "    vec3 phong_ads_light; \n"\
    
    "    if (uLightKeyPressed == 2)\n"\
    "    {\n"\
    
    "        vec3 normalized_transformedNormal = normalize(out_transformedNormal); \n"\
    "        vec3 normalized_lightDirection = normalize(out_lightDirection); \n"\
    "        vec3 normalized_viewerVector = normalize(out_viewerVector); \n"\
    
    "        vec3 ambientLight = uLA * uKA; \n"\
    
    "        vec3 diffuseLight = uLD * uKD * max(dot(normalized_lightDirection, normalized_transformedNormal), 0.0); \n"\
    
    "        vec3 reflectionVector = reflect(-normalized_lightDirection, normalized_transformedNormal); \n"\
    
    "        vec3 specularLight = uLS * uKS * pow(max(dot(reflectionVector, normalized_viewerVector), 0.0), uMaterialShininess); \n"\
    
    "        phong_ads_light = ambientLight + diffuseLight + specularLight; \n"\
    
    "        FragColor = vec4(phong_ads_light, 1.0f); \n"\
    "    }\n"\
    "    else\n"\
    "    {\n"\
    "        FragColor = vec4(1.0f, 1.0f, 1.0f, 1.0f); \n"\
    "    }\n"\
    
    "} \n";

    // 2. create PV fragment shader object
    GLuint PV_fragmentShaderObject = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(PV_fragmentShaderObject, 1, (const GLchar**)&PV_fragmentShaderSourceCode, NULL);
    glCompileShader(PV_fragmentShaderObject);
    glGetShaderiv(PV_fragmentShaderObject, GL_COMPILE_STATUS, &status);
    
    if(status == GL_FALSE)
    {
        glGetShaderiv(PV_fragmentShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength);
        if(infoLogLength > 0)
        {
            szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar));
            if(szInfoLog != NULL)
            {
                glGetShaderInfoLog(PV_fragmentShaderObject, infoLogLength, NULL, szInfoLog);
                printf("PV Fragment Shader Compilation Log = %s \n", szInfoLog);
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        [self uninitialize];
        return -1;
    }
    
    // 2b. create PF fragment shader object
    GLuint PF_fragmentShaderObject = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(PF_fragmentShaderObject, 1, (const GLchar**)&PF_fragmentShaderSourceCode, NULL);
    glCompileShader(PF_fragmentShaderObject);
    glGetShaderiv(PF_fragmentShaderObject, GL_COMPILE_STATUS, &status);
    
    if(status == GL_FALSE)
    {
        glGetShaderiv(PF_fragmentShaderObject, GL_INFO_LOG_LENGTH, &infoLogLength);
        if(infoLogLength > 0)
        {
            szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar));
            if(szInfoLog != NULL)
            {
                glGetShaderInfoLog(PF_fragmentShaderObject, infoLogLength, NULL, szInfoLog);
                printf("PF Fragment Shader Compilation Log = %s \n", szInfoLog);
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        [self uninitialize];
        return -1;
    }
    
    // Link PV Program
    shaderProgramObject_PV = glCreateProgram();
    glAttachShader(shaderProgramObject_PV, PV_vertexShaderObject);
    glAttachShader(shaderProgramObject_PV, PV_fragmentShaderObject);
    glBindAttribLocation(shaderProgramObject_PV, AMC_ATTRIBUTE_POSITION, "aPosition");
    glBindAttribLocation(shaderProgramObject_PV, AMC_ATTRIBUTE_NORMAL, "aNormal");
    glLinkProgram(shaderProgramObject_PV);
    
    status = 0;
    infoLogLength = 0;
    szInfoLog = NULL;
    glGetProgramiv(shaderProgramObject_PV, GL_LINK_STATUS, &status);
    
    if(status == GL_FALSE)
    {
        glGetProgramiv(shaderProgramObject_PV, GL_INFO_LOG_LENGTH, &infoLogLength);
        if(infoLogLength > 0)
        {
            szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar));
            if(szInfoLog != NULL)
            {
                glGetProgramInfoLog(shaderProgramObject_PV, infoLogLength, NULL, szInfoLog);
                printf("PV Shader Program Link Log = %s \n", szInfoLog);
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        [self uninitialize];
        return -1;
    }
    
    // Link PF Program
    shaderProgramObject_PF = glCreateProgram();
    glAttachShader(shaderProgramObject_PF, PF_vertexShaderObject);
    glAttachShader(shaderProgramObject_PF, PF_fragmentShaderObject);
    glBindAttribLocation(shaderProgramObject_PF, AMC_ATTRIBUTE_POSITION, "aPosition");
    glBindAttribLocation(shaderProgramObject_PF, AMC_ATTRIBUTE_NORMAL, "aNormal");
    glLinkProgram(shaderProgramObject_PF);
    
    status = 0;
    infoLogLength = 0;
    szInfoLog = NULL;
    glGetProgramiv(shaderProgramObject_PF, GL_LINK_STATUS, &status);
    
    if(status == GL_FALSE)
    {
        glGetProgramiv(shaderProgramObject_PF, GL_INFO_LOG_LENGTH, &infoLogLength);
        if(infoLogLength > 0)
        {
            szInfoLog = (GLchar*)malloc(infoLogLength * sizeof(GLchar));
            if(szInfoLog != NULL)
            {
                glGetProgramInfoLog(shaderProgramObject_PF, infoLogLength, NULL, szInfoLog);
                printf("PF Shader Program Link Log = %s \n", szInfoLog);
                free(szInfoLog);
                szInfoLog = NULL;
            }
        }
        [self uninitialize];
        return -1;
    }
    
    // Get PV uniform locations
    PV_modelMatrixUniform = glGetUniformLocation(shaderProgramObject_PV, "uMMatrix");
    PV_viewMatrixUniform = glGetUniformLocation(shaderProgramObject_PV, "uVMatrix");
    PV_projectionMatrixUniform = glGetUniformLocation(shaderProgramObject_PV, "uPMatrix");
    
    PV_laUniform = glGetUniformLocation(shaderProgramObject_PV, "uLA");
    PV_ldUniform = glGetUniformLocation(shaderProgramObject_PV, "uLD");
    PV_lsUniform = glGetUniformLocation(shaderProgramObject_PV, "uLS");
    PV_lightPositionUniform = glGetUniformLocation(shaderProgramObject_PV, "uLightPosition");
    
    PV_kaUniform = glGetUniformLocation(shaderProgramObject_PV, "uKA");
    PV_kdUniform = glGetUniformLocation(shaderProgramObject_PV, "uKD");
    PV_ksUniform = glGetUniformLocation(shaderProgramObject_PV, "uKS");
    PV_materialShininessUniform = glGetUniformLocation(shaderProgramObject_PV, "uMaterialShininess");
    
    PV_lightKeyPressedUniform = glGetUniformLocation(shaderProgramObject_PV, "uLightKeyPressed");
    
    // Get PF uniform locations
    PF_modelMatrixUniform = glGetUniformLocation(shaderProgramObject_PF, "uMMatrix");
    PF_viewMatrixUniform = glGetUniformLocation(shaderProgramObject_PF, "uVMatrix");
    PF_projectionMatrixUniform = glGetUniformLocation(shaderProgramObject_PF, "uPMatrix");
    
    PF_laUniform = glGetUniformLocation(shaderProgramObject_PF, "uLA");
    PF_ldUniform = glGetUniformLocation(shaderProgramObject_PF, "uLD");
    PF_lsUniform = glGetUniformLocation(shaderProgramObject_PF, "uLS");
    PF_lightPositionUniform = glGetUniformLocation(shaderProgramObject_PF, "uLightPosition");
    
    PF_kaUniform = glGetUniformLocation(shaderProgramObject_PF, "uKA");
    PF_kdUniform = glGetUniformLocation(shaderProgramObject_PF, "uKD");
    PF_ksUniform = glGetUniformLocation(shaderProgramObject_PF, "uKS");
    PF_materialShininessUniform = glGetUniformLocation(shaderProgramObject_PF, "uMaterialShininess");
    
    PF_lightKeyPressedUniform = glGetUniformLocation(shaderProgramObject_PF, "uLightKeyPressed");
    
    // Initialize lighting data
    lightAmbient[0] = 0.0f; lightAmbient[1] = 0.0f; lightAmbient[2] = 0.0f; lightAmbient[3] = 1.0f;
    lightDiffuse[0] = 1.0f; lightDiffuse[1] = 1.0f; lightDiffuse[2] = 1.0f; lightDiffuse[3] = 1.0f;
    lightSpecular[0] = 1.0f; lightSpecular[1] = 1.0f; lightSpecular[2] = 1.0f; lightSpecular[3] = 1.0f;
    lightPosition[0] = 100.0f; lightPosition[1] = 100.0f; lightPosition[2] = 100.0f; lightPosition[3] = 1.0f;
    
    materialAmbient[0] = 0.0f; materialAmbient[1] = 0.0f; materialAmbient[2] = 0.0f; materialAmbient[3] = 1.0f;
    materialDiffuse[0] = 1.0f; materialDiffuse[1] = 1.0f; materialDiffuse[2] = 1.0f; materialDiffuse[3] = 1.0f;
    materialSpecular[0] = 1.0f; materialSpecular[1] = 1.0f; materialSpecular[2] = 1.0f; materialSpecular[3] = 1.0f;
    materialShininess = 50.0f;
    
    bPerVertexLight = FALSE;
    bPerFragmentLight = FALSE;
            
            // provide vertex position, color, normal, texcoord, ...etc
            // no glbegin, glend, glvertex3f,
    SphereGenerator *sphereGen = [[SphereGenerator alloc] init];
    [sphereGen makeSphere:1.0f slices:25 stacks:25];
    gNumVertices = [sphereGen getNumberOfSphereVertices];
    gNumElements = [sphereGen getNumberOfSphereElements];
    printf("Sphere generated: vertices=%u, elements=%u\n", gNumVertices, gNumElements);
    [sphereGen getSphereVertexData:sphere_vertices normals:sphere_normals textures:sphere_textures elements:sphere_elements];
    [sphereGen release];

    // gl begins
    // 1 step
    // vertex array object for arrays of vertex attributes
    // gVao_sphere can be created anywhere in gpu memory
    glGenVertexArrays(1, &gVao_sphere);
    
    // 2 step
    glBindVertexArray(gVao_sphere);
    
    // 3 step
    // position
    // create a buffer in gpu memory for my array
    glGenBuffers(1, &gVbo_sphere_position);
    
    // array specific buffer
    // data will go in buffer
    // Bind the buffer
    glBindBuffer(GL_ARRAY_BUFFER, gVbo_sphere_position);

    // Upload data to the bound buffer
    glBufferData(GL_ARRAY_BUFFER,                   // Target
                 sizeof(sphere_vertices),         // Size of data array in bytes
                 sphere_vertices,                 // Pointer to the data array
                 GL_STATIC_DRAW);                   // Usage hint

    // 4 step
    // how to use the buffer data
    glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL);
    
    // 5 step
    // Enable binding point
    glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
    
    // normal vbo
    glGenBuffers(1, &gVbo_sphere_normal);
    glBindBuffer(GL_ARRAY_BUFFER, gVbo_sphere_normal);
    glBufferData(GL_ARRAY_BUFFER, sizeof(sphere_normals), sphere_normals, GL_STATIC_DRAW);
    glVertexAttribPointer(AMC_ATTRIBUTE_NORMAL, 3, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(AMC_ATTRIBUTE_NORMAL);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // element vbo
    glGenBuffers(1, &gVbo_sphere_element);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gVbo_sphere_element);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(sphere_elements), sphere_elements, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

    // Unbind gVao_sphere related step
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

    // 1. Create the Model Matrix
    mat4 modelMatrix = mat4::identity();

    // 2. Create the View Matrix
    mat4 viewMatrix = vmath::translate(0.0f, 0.0f, -4.5f);

    glBindVertexArray(gVao_sphere);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gVbo_sphere_element);

    if(bPerVertexLight == TRUE)
    {
        glUseProgram(shaderProgramObject_PV);

        glUniformMatrix4fv(PV_modelMatrixUniform, 1, GL_FALSE, modelMatrix);
        glUniformMatrix4fv(PV_viewMatrixUniform, 1, GL_FALSE, viewMatrix);
        glUniformMatrix4fv(PV_projectionMatrixUniform, 1, GL_FALSE, perspectiveProjectionMatrix);

        glUniform4fv(PV_lightPositionUniform, 1, lightPosition);
        
        glUniform3fv(PV_laUniform, 1, lightAmbient);
        glUniform3fv(PV_ldUniform, 1, lightDiffuse);
        glUniform3fv(PV_lsUniform, 1, lightSpecular);
        
        glUniform3fv(PV_kaUniform, 1, materialAmbient);
        glUniform3fv(PV_kdUniform, 1, materialDiffuse);
        glUniform3fv(PV_ksUniform, 1, materialSpecular);
        glUniform1f(PV_materialShininessUniform, materialShininess);
        
        glUniform1i(PV_lightKeyPressedUniform, 1);
    }
    else if(bPerFragmentLight == TRUE)
    {
        glUseProgram(shaderProgramObject_PF);

        glUniformMatrix4fv(PF_modelMatrixUniform, 1, GL_FALSE, modelMatrix);
        glUniformMatrix4fv(PF_viewMatrixUniform, 1, GL_FALSE, viewMatrix);
        glUniformMatrix4fv(PF_projectionMatrixUniform, 1, GL_FALSE, perspectiveProjectionMatrix);

        glUniform4fv(PF_lightPositionUniform, 1, lightPosition);
        
        glUniform3fv(PF_laUniform, 1, lightAmbient);
        glUniform3fv(PF_ldUniform, 1, lightDiffuse);
        glUniform3fv(PF_lsUniform, 1, lightSpecular);
        
        glUniform3fv(PF_kaUniform, 1, materialAmbient);
        glUniform3fv(PF_kdUniform, 1, materialDiffuse);
        glUniform3fv(PF_ksUniform, 1, materialSpecular);
        glUniform1f(PF_materialShininessUniform, materialShininess);
        
        glUniform1i(PF_lightKeyPressedUniform, 2);
    }
    else
    {
        glUseProgram(shaderProgramObject_PV);

        glUniformMatrix4fv(PV_modelMatrixUniform, 1, GL_FALSE, modelMatrix);
        glUniformMatrix4fv(PV_viewMatrixUniform, 1, GL_FALSE, viewMatrix);
        glUniformMatrix4fv(PV_projectionMatrixUniform, 1, GL_FALSE, perspectiveProjectionMatrix);

        glUniform4fv(PV_lightPositionUniform, 1, lightPosition);
        glUniform1i(PV_lightKeyPressedUniform, 0);
    }

    glDrawElements(GL_TRIANGLES, gNumElements, GL_UNSIGNED_SHORT, 0);

    glUseProgram(0);
}

-(void) myUpdate
{
    // code
}

-(void)uninitialize
{
    // code
    
    // free gVbo_sphere_position
    if(gVbo_sphere_position)
    {
        glDeleteBuffers(1, &gVbo_sphere_position);
        gVbo_sphere_position = 0;
    }
    
    if(gVbo_sphere_normal)
    {
        glDeleteBuffers(1, &gVbo_sphere_normal);
        gVbo_sphere_normal = 0;
    }
    
    if(gVbo_sphere_element)
    {
        glDeleteBuffers(1, &gVbo_sphere_element);
        gVbo_sphere_element = 0;
    }
    
    // free gVao_sphere
    if(gVao_sphere)
    {
        glDeleteVertexArrays(1, &gVao_sphere);
        gVao_sphere = 0;
    }
        
    // Detach and Delete PV shader program
    if(shaderProgramObject_PV)
    {
        glUseProgram(shaderProgramObject_PV);
        
        GLint numShaders = 0;
        glGetProgramiv(shaderProgramObject_PV, GL_ATTACHED_SHADERS, &numShaders);
        
        if(numShaders > 0)
        {
            GLuint *pShaders = (GLuint*)malloc(numShaders * sizeof(GLuint));
            
            if(pShaders != NULL)
            {
                glGetAttachedShaders(shaderProgramObject_PV, numShaders, NULL, pShaders);
                
                for(GLint i = 0; i < numShaders; i++)
                {
                    glDetachShader(shaderProgramObject_PV, pShaders[i]);
                    glDeleteShader(pShaders[i]);
                    pShaders[i] = 0;
                }
            }
            
            free(pShaders);
            pShaders = 0;
        }
        
        glUseProgram(0);
        glDeleteProgram(shaderProgramObject_PV);
        shaderProgramObject_PV = 0;
    }
    
    // Detach and Delete PF shader program
    if(shaderProgramObject_PF)
    {
        glUseProgram(shaderProgramObject_PF);
        
        GLint numShaders = 0;
        glGetProgramiv(shaderProgramObject_PF, GL_ATTACHED_SHADERS, &numShaders);
        
        if(numShaders > 0)
        {
            GLuint *pShaders = (GLuint*)malloc(numShaders * sizeof(GLuint));
            
            if(pShaders != NULL)
            {
                glGetAttachedShaders(shaderProgramObject_PF, numShaders, NULL, pShaders);
                
                for(GLint i = 0; i < numShaders; i++)
                {
                    glDetachShader(shaderProgramObject_PF, pShaders[i]);
                    glDeleteShader(pShaders[i]);
                    pShaders[i] = 0;
                }
            }
            
            free(pShaders);
            pShaders = 0;
        }
        
        glUseProgram(0);
        glDeleteProgram(shaderProgramObject_PF);
        shaderProgramObject_PF = 0;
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
