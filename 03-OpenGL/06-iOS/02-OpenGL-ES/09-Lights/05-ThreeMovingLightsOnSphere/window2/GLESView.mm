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

    GLuint modelMatrixUniform;
    GLuint viewMatrixUniform;
    GLuint projectionMatrixUniform;
    
    // Lights 0
    GLuint laUniform0;
    GLuint ldUniform0;
    GLuint lsUniform0;
    GLuint lightPositionUniform0;
    
    // Lights 1
    GLuint laUniform1;
    GLuint ldUniform1;
    GLuint lsUniform1;
    GLuint lightPositionUniform1;
    
    // Lights 2
    GLuint laUniform2;
    GLuint ldUniform2;
    GLuint lsUniform2;
    GLuint lightPositionUniform2;
    
    GLuint kaUniform;
    GLuint kdUniform;
    GLuint ksUniform;
    GLuint materialShininessUniform;
    
    GLuint lightKeyPressedUniform;

    mat4 perspectiveProjectionMatrix;
    
    // Lights 0 - Red light
    GLfloat lightAmbient0[4];
    GLfloat lightDiffuse0[4];
    GLfloat lightSpecular0[4];
    GLfloat lightPosition0[4];
    
    // Lights 1 - Green light
    GLfloat lightAmbient1[4];
    GLfloat lightDiffuse1[4];
    GLfloat lightSpecular1[4];
    GLfloat lightPosition1[4];
    
    // Lights 2 - Blue light
    GLfloat lightAmbient2[4];
    GLfloat lightDiffuse2[4];
    GLfloat lightSpecular2[4];
    GLfloat lightPosition2[4];
    
    GLfloat materialAmbient[4];
    GLfloat materialDiffuse[4];
    GLfloat materialSpecular[4];
    GLfloat materialShininess;
    
    // Light angles for movement
    GLfloat lightAngle0;
    GLfloat lightAngle1;
    GLfloat lightAngle2;
    
    BOOL bLight;
    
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
    // Toggle light on/off
    if (bLight == FALSE)
    {
        bLight = TRUE;
    }
    else
    {
        bLight = FALSE;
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
    "in vec3 aNormal; \n"\
    
    "uniform mat4 uMMatrix; \n"\
    "uniform mat4 uVMatrix; \n"\
    "uniform mat4 uPMatrix; \n"\
    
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
    "    gl_Position = uPMatrix * uVMatrix * uMMatrix * aPosition; \n"\
    
    "    if (uLightKeyPressed == 1)\n"\
    "    {\n"\
    "        vec4 eyeCoordinates = uVMatrix * uMMatrix * aPosition; \n"\
    
    "        mat3 normalMatrix = mat3(uVMatrix * uMMatrix); \n"\
    
    "        out_transformedNormal = (normalMatrix * aNormal); \n"\
    
    "        out_lightDirection0 = vec3(uLightPosition0 - eyeCoordinates); \n"\
    "        out_lightDirection1 = vec3(uLightPosition1 - eyeCoordinates); \n"\
    "        out_lightDirection2 = vec3(uLightPosition2 - eyeCoordinates); \n"\
    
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
    
    "uniform vec3 uLA0; \n"\
    "uniform vec3 uLD0; \n"\
    "uniform vec3 uLS0; \n"\
    
    "uniform vec3 uLA1; \n"\
    "uniform vec3 uLD1; \n"\
    "uniform vec3 uLS1; \n"\
    
    "uniform vec3 uLA2; \n"\
    "uniform vec3 uLD2; \n"\
    "uniform vec3 uLS2; \n"\
    
    "uniform vec3 uKA; \n"\
    "uniform vec3 uKD; \n"\
    "uniform vec3 uKS; \n"\
    "uniform float uMaterialShininess; \n"\
    
    "uniform int uLightKeyPressed; \n"\
    
    "in vec3 out_transformedNormal; \n"\
    "in vec3 out_lightDirection0; \n"\
    "in vec3 out_lightDirection1; \n"\
    "in vec3 out_lightDirection2; \n"\
    "in vec3 out_viewerVector; \n"\
    
    "void main(void) \n" \
    "{ \n" \
    
    "    vec3 phong_ads_light; \n"\
    
    "    if (uLightKeyPressed == 1)\n"\
    "    {\n"\
    "        vec3 normalized_transformedNormal = normalize(out_transformedNormal); \n"\
    "        vec3 normalized_lightDirection0 = normalize(out_lightDirection0); \n"\
    "        vec3 normalized_lightDirection1 = normalize(out_lightDirection1); \n"\
    "        vec3 normalized_lightDirection2 = normalize(out_lightDirection2); \n"\
    "        vec3 normalized_viewerVector = normalize(out_viewerVector); \n"\
    
    "        vec3 ambientLight = (uLA0 * uKA) + (uLA1 * uKA) + (uLA2 * uKA); \n"\
    "        vec3 diffuseLight = (uLD0 * uKD * max(dot(normalized_lightDirection0, normalized_transformedNormal), 0.0)) + (uLD1 * uKD * max(dot(normalized_lightDirection1, normalized_transformedNormal), 0.0)) + (uLD2 * uKD * max(dot(normalized_lightDirection2, normalized_transformedNormal), 0.0)); \n"\
    "        vec3 reflectionVector0 = reflect(-normalized_lightDirection0, normalized_transformedNormal); \n"\
    "        vec3 reflectionVector1 = reflect(-normalized_lightDirection1, normalized_transformedNormal); \n"\
    "        vec3 reflectionVector2 = reflect(-normalized_lightDirection2, normalized_transformedNormal); \n"\
    
    "        vec3 specularLight = (uLS0 * uKS * pow(max(dot(reflectionVector0, normalized_viewerVector), 0.0), uMaterialShininess)) + (uLS1 * uKS * pow(max(dot(reflectionVector1, normalized_viewerVector), 0.0), uMaterialShininess)) + (uLS2 * uKS * pow(max(dot(reflectionVector2, normalized_viewerVector), 0.0), uMaterialShininess)); \n"\
    
    "        phong_ads_light = ambientLight + diffuseLight + specularLight; \n"\
    
    "        FragColor = vec4(phong_ads_light, 1.0f); \n"\
    "    }\n"\
    "    else\n"\
    "    {\n"\
    "        FragColor = vec4(1.0, 1.0, 1.0, 1.0); \n"\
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
    
    // Lights 0
    laUniform0 = glGetUniformLocation(shaderProgramObject, "uLA0");
    ldUniform0 = glGetUniformLocation(shaderProgramObject, "uLD0");
    lsUniform0 = glGetUniformLocation(shaderProgramObject, "uLS0");
    lightPositionUniform0 = glGetUniformLocation(shaderProgramObject, "uLightPosition0");
    
    // Lights 1
    laUniform1 = glGetUniformLocation(shaderProgramObject, "uLA1");
    ldUniform1 = glGetUniformLocation(shaderProgramObject, "uLD1");
    lsUniform1 = glGetUniformLocation(shaderProgramObject, "uLS1");
    lightPositionUniform1 = glGetUniformLocation(shaderProgramObject, "uLightPosition1");
    
    // Lights 2
    laUniform2 = glGetUniformLocation(shaderProgramObject, "uLA2");
    ldUniform2 = glGetUniformLocation(shaderProgramObject, "uLD2");
    lsUniform2 = glGetUniformLocation(shaderProgramObject, "uLS2");
    lightPositionUniform2 = glGetUniformLocation(shaderProgramObject, "uLightPosition2");
    
    kaUniform = glGetUniformLocation(shaderProgramObject, "uKA");
    kdUniform = glGetUniformLocation(shaderProgramObject, "uKD");
    ksUniform = glGetUniformLocation(shaderProgramObject, "uKS");
    materialShininessUniform = glGetUniformLocation(shaderProgramObject, "uMaterialShininess");
    
    lightKeyPressedUniform = glGetUniformLocation(shaderProgramObject, "uLightKeyPressed");
    
    // Initialize lighting data - Light 0 (Red light)
    lightAmbient0[0] = 0.0f; lightAmbient0[1] = 0.0f; lightAmbient0[2] = 0.0f; lightAmbient0[3] = 1.0f;
    lightDiffuse0[0] = 1.0f; lightDiffuse0[1] = 0.0f; lightDiffuse0[2] = 0.0f; lightDiffuse0[3] = 1.0f;
    lightSpecular0[0] = 1.0f; lightSpecular0[1] = 0.0f; lightSpecular0[2] = 0.0f; lightSpecular0[3] = 1.0f;
    lightPosition0[0] = 0.0f; lightPosition0[1] = 0.0f; lightPosition0[2] = 0.0f; lightPosition0[3] = 1.0f;
    
    // Initialize lighting data - Light 1 (Green light)
    lightAmbient1[0] = 0.0f; lightAmbient1[1] = 0.0f; lightAmbient1[2] = 0.0f; lightAmbient1[3] = 1.0f;
    lightDiffuse1[0] = 0.0f; lightDiffuse1[1] = 1.0f; lightDiffuse1[2] = 0.0f; lightDiffuse1[3] = 1.0f;
    lightSpecular1[0] = 0.0f; lightSpecular1[1] = 1.0f; lightSpecular1[2] = 0.0f; lightSpecular1[3] = 1.0f;
    lightPosition1[0] = 0.0f; lightPosition1[1] = 0.0f; lightPosition1[2] = 0.0f; lightPosition1[3] = 1.0f;
    
    // Initialize lighting data - Light 2 (Blue light)
    lightAmbient2[0] = 0.0f; lightAmbient2[1] = 0.0f; lightAmbient2[2] = 0.0f; lightAmbient2[3] = 1.0f;
    lightDiffuse2[0] = 0.0f; lightDiffuse2[1] = 0.0f; lightDiffuse2[2] = 1.0f; lightDiffuse2[3] = 1.0f;
    lightSpecular2[0] = 0.0f; lightSpecular2[1] = 0.0f; lightSpecular2[2] = 1.0f; lightSpecular2[3] = 1.0f;
    lightPosition2[0] = 0.0f; lightPosition2[1] = 0.0f; lightPosition2[2] = 0.0f; lightPosition2[3] = 1.0f;
    
    // Initialize material data
    materialAmbient[0] = 0.0f; materialAmbient[1] = 0.0f; materialAmbient[2] = 0.0f; materialAmbient[3] = 1.0f;
    materialDiffuse[0] = 1.0f; materialDiffuse[1] = 1.0f; materialDiffuse[2] = 1.0f; materialDiffuse[3] = 1.0f;
    materialSpecular[0] = 1.0f; materialSpecular[1] = 1.0f; materialSpecular[2] = 1.0f; materialSpecular[3] = 1.0f;
    materialShininess = 50.0f;
    
    // Initialize light angles for movement
    lightAngle0 = 0.0f;
    lightAngle1 = 0.0f;
    lightAngle2 = 0.0f;
    
    bLight = FALSE;
            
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
    glUseProgram(shaderProgramObject);

    // 1. Create the Model Matrix
    mat4 modelMatrix = mat4::identity();

    // 2. Create the View Matrix
    mat4 viewMatrix = vmath::translate(0.0f, 0.0f, -3.5f);

    // Send matrices to shader
    glUniformMatrix4fv(modelMatrixUniform, 1, GL_FALSE, modelMatrix);
    glUniformMatrix4fv(viewMatrixUniform, 1, GL_FALSE, viewMatrix);
    glUniformMatrix4fv(projectionMatrixUniform, 1, GL_FALSE, perspectiveProjectionMatrix);

    if(bLight == TRUE)
    {
        // Send Light 0 uniforms
        glUniform3fv(laUniform0, 1, lightAmbient0);
        glUniform3fv(ldUniform0, 1, lightDiffuse0);
        glUniform3fv(lsUniform0, 1, lightSpecular0);
        glUniform4fv(lightPositionUniform0, 1, lightPosition0);
        
        // Send Light 1 uniforms
        glUniform3fv(laUniform1, 1, lightAmbient1);
        glUniform3fv(ldUniform1, 1, lightDiffuse1);
        glUniform3fv(lsUniform1, 1, lightSpecular1);
        glUniform4fv(lightPositionUniform1, 1, lightPosition1);
        
        // Send Light 2 uniforms
        glUniform3fv(laUniform2, 1, lightAmbient2);
        glUniform3fv(ldUniform2, 1, lightDiffuse2);
        glUniform3fv(lsUniform2, 1, lightSpecular2);
        glUniform4fv(lightPositionUniform2, 1, lightPosition2);
        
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

    glBindVertexArray(gVao_sphere);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gVbo_sphere_element);
    glDrawElements(GL_TRIANGLES, gNumElements, GL_UNSIGNED_SHORT, 0);

    glUseProgram(0);
}

-(void) myUpdate
{
    // Update light angles for movement
    lightAngle0 = lightAngle0 + 1.0f;
    if(lightAngle0 >= 360.0f)
    {
        lightAngle0 -= 360.0f;
    }
    
    lightAngle1 = lightAngle1 + 1.5f;
    if(lightAngle1 >= 360.0f)
    {
        lightAngle1 -= 360.0f;
    }
    
    lightAngle2 = lightAngle2 + 2.0f;
    if(lightAngle2 >= 360.0f)
    {
        lightAngle2 -= 360.0f;
    }
    
    // Update light positions based on angles (circular motion)
    lightPosition0[0] = 2.0f * cosf(lightAngle0 * 3.14159f / 180.0f);
    lightPosition0[1] = 2.0f * sinf(lightAngle0 * 3.14159f / 180.0f);
    lightPosition0[2] = 2.0f;
    
    lightPosition1[0] = 2.0f * cosf(lightAngle1 * 3.14159f / 180.0f);
    lightPosition1[1] = 2.0f * sinf(lightAngle1 * 3.14159f / 180.0f);
    lightPosition1[2] = 2.0f;
    
    lightPosition2[0] = 2.0f * cosf(lightAngle2 * 3.14159f / 180.0f);
    lightPosition2[1] = 2.0f * sinf(lightAngle2 * 3.14159f / 180.0f);
    lightPosition2[2] = 2.0f;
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
