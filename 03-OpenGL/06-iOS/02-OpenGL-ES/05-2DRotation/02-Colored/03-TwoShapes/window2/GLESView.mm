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
    };
    
    // For the Triangle
    GLuint vao_triangle;
    GLuint vbo_triangle_position;
    GLuint vbo_triangle_color;

    // For the Rectangle
    GLuint vao_rectangle;
    GLuint vbo_rectangle_position;
    GLuint vbo_rectangle_color;

    GLuint mvpMatrixUniform;    // mvp = model view position

    mat4 perspectiveProjectionMatrix;
    
    // Rotation angles
    float angleTriangle;
    float angleRectangle;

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
            "in vec4 aColor; \n"\
            
            "uniform mat4 uMVPMatrix; \n"\
            
            "out vec4 fs_in_color; \n"\
            
            "void main(void)\n"\
            
            "{\n"\
            
                "gl_Position = uMVPMatrix * aPosition; \n"\
                
                "fs_in_color = aColor; \n"\
            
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
    "in vec4 fs_in_color; \n"\
            
            "out vec4 Fragcolor; \n"\
            
            "void main(void) \n" \

            "{ \n" \

                "Fragcolor = fs_in_color; \n" \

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
    glBindAttribLocation(shaderProgramObject, AMC_ATTRIBUTE_COLOR, "aColor"); // New: Bind color attribute
    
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
            
    // provide vertex position, color, normal, texcoord, ...etc
            // no glbegin, glend, glvertex3f,
            const GLfloat triangle_positions[] = {0.0f, 1.0f, 0.0f,
                                                1.0f, -1.0f, 0.0f,
                                                -1.0f, -1.0f, 0.0f};
            
    const GLfloat triangle_colors[] = {
                1.0f, 0.0f, 0.0f,
                0.0f, 1.0f, 0.0f,
                0.0f, 0.0f, 1.0f,
            };
        
            // gl begins
            // 1 step
            // vertex array object for arrays of vertex attributes
            // vao can be created anywhere in gpu memory
            glGenVertexArrays(1, &vao_triangle);
            
            // 2 step
            glBindVertexArray(vao_triangle);
            
            // 3 step
            // position
            // create a buffer in gpu memory for my array
            glGenBuffers(1, &vbo_triangle_position);
            
            // array specific buffer
            // data will go in buffer
            // Bind the buffer
            glBindBuffer(GL_ARRAY_BUFFER, vbo_triangle_position);

            // Upload data to the bound buffer
            glBufferData(GL_ARRAY_BUFFER,                   // Target
                         sizeof(triangle_positions),         // Size of data array in bytes
                         triangle_positions,                 // Pointer to the data array
                         GL_STATIC_DRAW);                   // Usage hint

            // 4 step
            // how to use the buffer data
            glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL);
            
            // 5 step
            // Enable binding point
            glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
            
    glGenBuffers(1, &vbo_triangle_color); // Declare vbo_triangle_color globally/as member
            glBindBuffer(GL_ARRAY_BUFFER, vbo_triangle_color); // Bind the color VBO
            glBufferData(GL_ARRAY_BUFFER,
                         sizeof(triangle_colors),
                         triangle_colors,
                         GL_STATIC_DRAW);
            glVertexAttribPointer(AMC_ATTRIBUTE_COLOR, 3, GL_FLOAT, GL_FALSE, 0, NULL); // 3 components (RGB)
            glEnableVertexAttribArray(AMC_ATTRIBUTE_COLOR); // Enable the color attribute

            // 6 step
            // unbind
            glBindBuffer(GL_ARRAY_BUFFER, 0);
            
            // vao related step
            glBindVertexArray(0);
            
            // provide vertex position, color, normal, texcoord, ...etc
            // no glbegin, glend, glvertex3f,
        const GLfloat rectangle_positions[] = {-1.0f, 1.0f, 0.0f,
                                                1.0f, 1.0f, 0.0f,
                                                1.0f, -1.0f, 0.0f,
                                                -1.0f, -1.0f, 0.0f};
    const GLfloat rectangle_colors[] = {
                0.0f, 0.0f, 1.0f,
                0.0f, 0.0f, 1.0f,
                0.0f, 0.0f, 1.0f,
                0.0f, 0.0f, 1.0f,
            };
        
        // gl begins
            // 1 step
            glGenVertexArrays(1, &vao_rectangle);
            
            // 2 step
            glBindVertexArray(vao_rectangle);
            
            // 3 step
            glGenBuffers(1, &vbo_rectangle_position);
            
            // Bind the buffer
            glBindBuffer(GL_ARRAY_BUFFER, vbo_rectangle_position);

            // Upload data to the bound buffer
            glBufferData(GL_ARRAY_BUFFER,                   // Target
                         sizeof(rectangle_positions),         // Size of data array in bytes
                         rectangle_positions,                 // Pointer to the data array
                         GL_STATIC_DRAW);                   // Usage hint

            // 4 step
            glVertexAttribPointer(AMC_ATTRIBUTE_POSITION, 3, GL_FLOAT, GL_FALSE, 0, NULL);
            
            // 5 step
            glEnableVertexAttribArray(AMC_ATTRIBUTE_POSITION);
            
    glGenBuffers(1, &vbo_rectangle_color); // Declare vbo_rectangle_color globally/as member
            glBindBuffer(GL_ARRAY_BUFFER, vbo_rectangle_color); // Bind the color VBO
            glBufferData(GL_ARRAY_BUFFER,
                         sizeof(rectangle_colors),
                         rectangle_colors,
                         GL_STATIC_DRAW);
            glVertexAttribPointer(AMC_ATTRIBUTE_COLOR, 3, GL_FLOAT, GL_FALSE, 0, NULL); // 3 components (RGB)
            glEnableVertexAttribArray(AMC_ATTRIBUTE_COLOR); // Enable the color attribute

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
    // Clear opengl buffers
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    // Load
    // Use shaderProgramObject
    glUseProgram(shaderProgramObject);
    
    // code
    // matrices
    mat4 modelViewMatrix;
    mat4 modelViewProjectionMatrix;
    mat4 translateMatrix;
    mat4 rotateMatrix;
    //mat4 scaleMatrix;
    
    // transformations
    
    // Draw Triangle
    // 1. Create the Model-View Matrix
    modelViewMatrix = mat4::identity();
    
    // 2. Create the Translation Matrix
    rotateMatrix = vmath::rotate(angleTriangle, 0.0f, 1.0f, 0.0f); // Rotate
    
    // The vmath::translate function creates a translation matrix
    translateMatrix = vmath::translate(-1.5f, 0.0f, -5.0f); // Translate on the Z-axis
    
    // 3. Apply the translation to the model-view matrix
    // This updates the modelViewMatrix to include the translation
    modelViewMatrix = modelViewMatrix * translateMatrix * rotateMatrix;    // rotate about itself
    
    // NOTE: For multiple transformations, the multiplication order matters:
    // modelViewMatrix = translate_matrix * rotate_matrix * scale_matrix;
    modelViewProjectionMatrix = mat4::identity();
    
    // order is imp in matrix multiplication
    // 4. Combine the Projection and Model-View matrices
    modelViewProjectionMatrix = perspectiveProjectionMatrix * modelViewMatrix;
    
    // send this matrix to the vertex shader in uniform
    glUniformMatrix4fv(mvpMatrixUniform, 1, GL_FALSE, modelViewProjectionMatrix);
    
    // Bind the VAO before drawing
    glBindVertexArray(vao_triangle);
    
    // Draw the vertex arrays
    glDrawArrays(GL_TRIANGLES, 0, 3);
    
    // Draw Rectangle
    // glloadidentity in display
    // 1. Create the Model-View Matrix
    modelViewMatrix = mat4::identity();
    
    // 2. Create the Translation Matrix
    rotateMatrix = vmath::rotate(angleRectangle, 1.0f, 0.0f, 0.0f); // Rotate
    
    // The vmath::translate function creates a translation matrix
    translateMatrix = vmath::translate(1.5f, 0.0f, -5.0f); // Translate on the Z-axis
    
    // 3. Apply the translation to the model-view matrix
    // This updates the modelViewMatrix to include the translation
    modelViewMatrix = modelViewMatrix * translateMatrix * rotateMatrix;    // rotate about itself
    
    modelViewProjectionMatrix = mat4::identity();
    
    // order is imp in matrix multiplication
    // 4. Combine the Projection and Model-View matrices
    modelViewProjectionMatrix = perspectiveProjectionMatrix * modelViewMatrix;
    
    // send this matrix to the vertex shader in uniform
    glUniformMatrix4fv(mvpMatrixUniform, 1, GL_FALSE, modelViewProjectionMatrix);
    
    // Bind the VAO before drawing
    glBindVertexArray(vao_rectangle);
    
    // Draw the vertex arrays
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
    
    // Unload
    // Un-use shaderProgramObject
    glUseProgram(0);
    
}

-(void) myUpdate
{
    angleTriangle = angleTriangle + 1.2f;
    if(angleTriangle >= 360.0f)
    {
        angleTriangle -= 360.0f;
    }
    
    angleRectangle = angleRectangle - 1.2f;
    if(angleRectangle <= -360.0f)
    {
        angleRectangle += 360.0f;
    }
}

-(void)uninitialize
{
    // code
    
    // free vbo_triangle_position
            if(vbo_triangle_color)
            {
                glDeleteBuffers(1, &vbo_triangle_color);
                vbo_triangle_color = 0;
            }
            
        if(vbo_rectangle_color)
            {
                glDeleteBuffers(1, &vbo_rectangle_color);
                vbo_rectangle_color = 0;
            }

    // free vbo_triangle_position
            if(vbo_triangle_position)
            {
                glDeleteBuffers(1, &vbo_triangle_position);
                vbo_triangle_position = 0;
            }
            
            // free vao_triangle
            if(vao_triangle)
            {
                glDeleteVertexArrays(1, &vao_triangle);
                vao_triangle = 0;
            }
            
            // free vbo_rectangle_position
            if(vbo_rectangle_position)
            {
                glDeleteBuffers(1, &vbo_rectangle_position);
                vbo_rectangle_position = 0;
            }
            
            // free vao_triangle
            if(vao_rectangle)
            {
                glDeleteVertexArrays(1, &vao_rectangle);
                vao_rectangle = 0;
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
