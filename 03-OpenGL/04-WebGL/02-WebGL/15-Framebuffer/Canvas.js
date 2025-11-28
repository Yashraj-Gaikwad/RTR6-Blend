var canvas = null;
var gl = null;
var bFullscreen = false;
var canvas_origin_width;
var canvas_origin_height;

// browser agnostic code
var requestAnimationFrame = window.requestAnimationFrame || window.mozRequestAnimationFrame || window.webkitRequestAnimationFrame || window.msRequestAnimationFrame || window.oRequestAnimationFrame;

// webgl related variables
// kbc = key value coding
const MyAttributes =
{
    AMC_ATTRIBUTE_POSITION:0, 
    AMC_ATTRIBUTE_NORMAL:1,
    AMC_ATTRIBUTE_TEXTURE:2
};

// var = automatic type inference
var shaderProgramObject = null;

var modelMatrixUniform = 0;
var viewMatrixUniform = 0;

var projectionMatrixUniform = 0;


var vao = null;
var vbo = null;
var vbo_normal = null;

var sphere = null;

// Lights 0 (Red)
var laUniform0 = 0;   // light ambient
var ldUniform0 = 0;
var lsUniform0 = 0;   // light specular
var lightPositionUniform0 = 0;

// Lights 1 (Green)
var laUniform1 = 0;   // light ambient
var ldUniform1 = 0;
var lsUniform1 = 0;   // light specular
var lightPositionUniform1 = 0;

// Lights 2 (Blue)
var laUniform2 = 0;   // light ambient
var ldUniform2 = 0;
var lsUniform2 = 0;   // light specular
var lightPositionUniform2 = 0;

// Materials
var kaUniform = 0;   // material ambient
var kdUniform = 0;   // material diffused
var ksUniform = 0;   // material specular
var materialShininessUniform = 0;
var lightKeyPressedUniform = 0;

// Lights 0 (Red - rotates around X-axis)
var lightAmbient0 = [0.0, 0.0, 0.0];	// no ambient
var lightDiffuse0 = [1.0, 0.0, 0.0];	// red light
var lightSpecular0 = [1.0, 0.0, 0.0];	// red light
var lightPosition0 = [0.0, 0.0, 0.0, 1.0];	// x,y,z,w

// Lights 1 (Green - rotates around Y-axis)
var lightAmbient1 = [0.0, 0.0, 0.0];	// no ambient
var lightDiffuse1 = [0.0, 1.0, 0.0];	// green light
var lightSpecular1 = [0.0, 1.0, 0.0];	// green light
var lightPosition1 = [0.0, 0.0, 0.0, 1.0];	// x,y,z,w

// Lights 2 (Blue - rotates around Z-axis)
var lightAmbient2 = [0.0, 0.0, 0.0];	// no ambient
var lightDiffuse2 = [0.0, 0.0, 1.0];	// blue light
var lightSpecular2 = [0.0, 0.0, 1.0];	// blue light
var lightPosition2 = [0.0, 0.0, 0.0, 1.0];	// x,y,z,w

// Materials
var materialAmbient = [0.0, 0.0, 0.0];	// black
var materialDiffuse = [1.0, 1.0, 1.0];	// white color of object
var materialSpecular = [1.0, 1.0, 1.0];	// white
var materialShininess = 50.0;

// Light angles for rotation
var lightAngle0 = 0.0;
var lightAngle1 = 0.0;
var lightAngle2 = 0.0;

var bLight = false;

// Framebuffer related variables
var FBO = null;
var RBO = null;
var fboTexture = null;
var fboResult = -1;

// Cube related variables
var shaderProgramObject_cube = null;
var vao_cube = null;
var vbo_position_cube = null;
var vbo_texture_cube = null;

var mvpMatrixUniform_cube = 0;
var textureSamplerUniform_cube = 0;

var angleCube = 0.0;
var Angle = 0.0;

// Framebuffer dimensions
var FBO_WIDTH = 512;
var FBO_HEIGHT = 512;

var perspectiveProjectionMatrix;
var perspectiveProjectionMatrix_sphere;

function main()
{
    // Get canvas, DOM API
    canvas = document.getElementById("YAG");

    // error checking
    if(canvas == null)
    {
        console.log("Error | Canvas element can't be obtained\n");
        return;
    }
    else
    {
        console.log("Info | Canvas element successfully obtained\n");
        console.log("Info | canvas width:", canvas.width, "canvas height:", canvas.height);

    }

    // Adjust width and height
    canvas_origin_width = canvas.width;
    canvas_origin_height = canvas.height;

    // Get 2d gl from canvas
    gl = canvas.getContext("webgl2");

    // error checking
    if(gl == null)
    {
        console.log("Error | Context cannot be obtained\n");
        return;
    }
    else
    {
        console.log("Info | Context is successfully obtained\n");
    }

    // Register our callback functions as event listeners
    // event bubbling, David Flangan JS inventor orielly book and X windows 
    // false - normal behaviour
    window.addEventListener("keydown", keyDown, false);
    window.addEventListener("click", mouseDown, false);
    window.addEventListener("resize", resize, false);

    // initialize webgl
    initialize();
    
    // warm up resize
    resize();
    
    // start game loop
    display();
    
}

function keyDown(event)
{
    //alert("Key is Pressed");
    // code
    switch(event.keyCode)
    {   
        // F, f
        case 70:
        case 102:
            if(bFullscreen == false)
            {
                toggleFullScreen();
                bFullscreen = true;
            }
            else
            {
                toggleFullScreen();
                bFullscreen = false;
            }
            break;
        
        // L, l - Light toggle
        case 76:
        case 108:
            bLight = !bLight;
            break;
            
        // Esc - exit
        //case 27:
        // 81 - Q - 113 - q 
        case 81:
        case 113:

            uninitialize();
            window.close();
            
        break;
    }
}

function mouseDown()
{
    //alert("Mouse is Clicked");
}

function toggleFullScreen()
{
    // code
    // Fullscreen and exit may not work on all browsers
    // check if you have fullscreen element and check if its null
    var fullscreen_element = document.fullscreenElement || 
                            document.mozFullScreenElement ||        // mozilla
                            document.webkitFullscreenElement ||     // safari
                            document.msFullscreenElement || null;           // microsoft 
                            
    if(fullscreen_element === null)
    {
        // request fullscreen
        // commented to avoid error
        //canvas.requestFullscreen();
        
        // like function pointers
        // check for all browsers
        if(canvas.requestFullscreen)
        {
            canvas.requestFullscreen();
        }
        else if(canvas.mozRequestFullScreen)
        {
            canvas.mozRequestFullScreen();
        }
        else if(canvas.webkitRequestFullscreen)
        {
            canvas.webkitRequestFullscreen();
        }
        else if(canvas.msRequestFullscreen)
        {
            canvas.msRequestFullscreen();
        }
    }
    else
    {

        // exit fullscreen
        // commented to avoid error
        //document.exitFullscreen();

        // call for all browsers
        if(document.exitFullscreen)
        {
            document.exitFullscreen();
        }
        else if(document.mozExitFullScreen)
        {
            document.mozExitFullScreen();
        }
        else if(document.webkitExitFullscreen)
        {
            document.webkitExitFullscreen();
        }
        else if(document.msExitFullscreen)
        {
            document.msExitFullscreen();
        }
    }

}

// Stub Functions
function initialize()
{
    // code

    // Vertex Shader - Three Lights Per Fragment Lighting
    // webgl 2.0 = es 3.0
    var vertexShaderSourceCode = 
    (
    "#version 300 es \n"+
    "precision highp float; \n"+
    "precision highp int; \n"+
    "in vec4 aPosition; \n"+ 
        "in vec3 aNormal; \n"+
        
        "uniform mat4 uMMatrix; \n"+
        "uniform mat4 uVMatrix; \n"+
        "uniform mat4 uPMatrix; \n"+
        
        "uniform vec4 uLightPosition0; \n"+
        "uniform vec4 uLightPosition1; \n"+
        "uniform vec4 uLightPosition2; \n"+
        
        "uniform int uLightKeyPressed; \n"+
        
        "out vec3 out_transformedNormal; \n"+
        "out vec3 out_lightDirection0; \n"+
        "out vec3 out_lightDirection1; \n"+
        "out vec3 out_lightDirection2; \n"+
        "out vec3 out_viewerVector; \n"+
        
        "void main(void)\n"+
        
        "{\n"+
        
            "gl_Position = uPMatrix * uVMatrix * uMMatrix * aPosition; \n"+
            
            "if (uLightKeyPressed == 1)\n"+
            "{\n"+
                "vec4 eyeCoordinates = uVMatrix * uMMatrix * aPosition; \n"+
                
                "mat3 normalMatrix = mat3(uVMatrix * uMMatrix); \n"+
                
                "out_transformedNormal = (normalMatrix * aNormal); \n"+
                
                "out_lightDirection0 = (vec3(uLightPosition0 - eyeCoordinates)); \n"+
                "out_lightDirection1 = (vec3(uLightPosition1 - eyeCoordinates)); \n"+
                "out_lightDirection2 = (vec3(uLightPosition2 - eyeCoordinates)); \n"+
                
                "out_viewerVector = (-eyeCoordinates.xyz); \n"+
            "}\n"+
        "}\n"
    );
    
    var vertexShaderObject = gl.createShader(gl.VERTEX_SHADER);

    gl.shaderSource(vertexShaderObject, vertexShaderSourceCode);

    gl.compileShader(vertexShaderObject);

    if(gl.getShaderParameter(vertexShaderObject, gl.COMPILE_STATUS) == false)
    {
        var error = gl.getShaderInfoLog(vertexShaderObject);
        
        if(error.length > 0)
        {
            alert("Error | Vertex Shader Compilation Failed\n");
            console.log("Info | " + error + "\n");
            uninitialize();
        }    
    }
    else
    {
        console.log("Info | " + "Vertex Shader Compilation Successful" + "\n");
    }
    
    // Fragment Shader - Three Lights Per Fragment Lighting
    var fragmentShaderSourceCode = 
    (
    "#version 300 es \n"+
    "precision highp float; \n" +
    "precision highp int; \n" +
    "out vec4 FragColor; \n"+ 
    
    "in vec3 out_transformedNormal; \n"+
    "in vec3 out_lightDirection0; \n"+
    "in vec3 out_lightDirection1; \n"+
    "in vec3 out_lightDirection2; \n"+
    "in vec3 out_viewerVector; \n"+

    "uniform vec3 uLA0; \n"+
    "uniform vec3 uLD0; \n"+
    "uniform vec3 uLS0; \n"+
    
    "uniform vec3 uLA1; \n"+
    "uniform vec3 uLD1; \n"+
    "uniform vec3 uLS1; \n"+
    
    "uniform vec3 uLA2; \n"+
    "uniform vec3 uLD2; \n"+
    "uniform vec3 uLS2; \n"+
    
    "uniform vec3 uKA; \n"+
    "uniform vec3 uKD; \n"+
    "uniform vec3 uKS; \n"+

    "uniform float uMaterialShininess; \n"+
    "uniform int uLightKeyPressed; \n"+

    "void main(void) \n" +
    "{ \n" + 

        "vec3 phong_ads_light; \n"+
        
        "if (uLightKeyPressed == 1)\n"+
        "{\n"+
    
            "vec3 normalized_transformedNormal = normalize(out_transformedNormal); \n"+
            "vec3 normalized_lightDirection0 = normalize(out_lightDirection0); \n"+
            "vec3 normalized_lightDirection1 = normalize(out_lightDirection1); \n"+
            "vec3 normalized_lightDirection2 = normalize(out_lightDirection2); \n"+
            "vec3 normalized_viewerVector = normalize(out_viewerVector); \n"+

            "vec3 ambientLight = (uLA0 * uKA) + (uLA1 * uKA) + (uLA2 * uKA); \n"+
            "vec3 diffuseLight = (uLD0 * uKD * max(dot(normalized_lightDirection0, normalized_transformedNormal), 0.0)) + (uLD1 * uKD * max(dot(normalized_lightDirection1, normalized_transformedNormal), 0.0)) + (uLD2 * uKD * max(dot(normalized_lightDirection2, normalized_transformedNormal), 0.0)); \n"+
            "vec3 reflectionVector0 = reflect(-normalized_lightDirection0, normalized_transformedNormal); \n"+
            "vec3 reflectionVector1 = reflect(-normalized_lightDirection1, normalized_transformedNormal); \n"+
            "vec3 reflectionVector2 = reflect(-normalized_lightDirection2, normalized_transformedNormal); \n"+

            "vec3 specularLight = (uLS0 * uKS * pow(max(dot(reflectionVector0, normalized_viewerVector), 0.0), uMaterialShininess)) + (uLS1 * uKS * pow(max(dot(reflectionVector1, normalized_viewerVector), 0.0), uMaterialShininess)) + (uLS2 * uKS * pow(max(dot(reflectionVector2, normalized_viewerVector), 0.0), uMaterialShininess)); \n"+

            "phong_ads_light = ambientLight + diffuseLight + specularLight; \n"+

            "FragColor = vec4(phong_ads_light, 1.0); \n" +
        
        "}\n"+

        "else\n"+
        "{\n"+
            "FragColor = vec4(1.0, 1.0, 1.0, 1.0); \n" +
        "}\n"+
    "} \n"
    );
    
    var fragmentShaderObject = gl.createShader(gl.FRAGMENT_SHADER);

    gl.shaderSource(fragmentShaderObject, fragmentShaderSourceCode);

    gl.compileShader(fragmentShaderObject);

    if(gl.getShaderParameter(fragmentShaderObject, gl.COMPILE_STATUS) == false)
    {
        var error = gl.getShaderInfoLog(fragmentShaderObject);
        
        if(error.length > 0)
        {
            alert("Error | Fragment Shader Compilation Failed\n");
            console.log("Info | " + error + "\n");
            uninitialize();
        }    
    }
    else
    {
        console.log("Info | " + "Fragment Shader Compilation Successful" + "\n");
    }
    
    // Shader Program
    shaderProgramObject = gl.createProgram();
    
    // Attach Shader
    gl.attachShader(shaderProgramObject, vertexShaderObject);
    gl.attachShader(shaderProgramObject, fragmentShaderObject);
    
    // Bind Shader
    gl.bindAttribLocation(shaderProgramObject, MyAttributes.AMC_ATTRIBUTE_POSITION, "aPosition");
    gl.bindAttribLocation(shaderProgramObject, MyAttributes.AMC_ATTRIBUTE_NORMAL, "aNormal");

    // Link Shader
    gl.linkProgram(shaderProgramObject);
    
    if(gl.getProgramParameter(shaderProgramObject, gl.LINK_STATUS) == false)
    {
        var error = gl.getProgramInfoLog(shaderProgramObject);
        
        if(error.length > 0)
        {
            alert("Error | Shader Program Linking Failed\n");
            console.log("Info | " + error + "\n");
            uninitialize();
        }    
    }
    else
    {
        console.log("Info | " + "Shader Program Linking Successful" + "\n");
    }

    // Get the required uniformed location from shader
    // 0th index of uniform position in gpu
    // attributes = data does not change on runtime
    modelMatrixUniform = gl.getUniformLocation(shaderProgramObject, "uMMatrix");
    viewMatrixUniform = gl.getUniformLocation(shaderProgramObject, "uVMatrix");
    projectionMatrixUniform = gl.getUniformLocation(shaderProgramObject, "uPMatrix");
    
    // Lights 0
    laUniform0 = gl.getUniformLocation(shaderProgramObject, "uLA0");
    ldUniform0 = gl.getUniformLocation(shaderProgramObject, "uLD0");
    lsUniform0 = gl.getUniformLocation(shaderProgramObject, "uLS0");
    lightPositionUniform0 = gl.getUniformLocation(shaderProgramObject, "uLightPosition0");
    
    // Lights 1
    laUniform1 = gl.getUniformLocation(shaderProgramObject, "uLA1");
    ldUniform1 = gl.getUniformLocation(shaderProgramObject, "uLD1");
    lsUniform1 = gl.getUniformLocation(shaderProgramObject, "uLS1");
    lightPositionUniform1 = gl.getUniformLocation(shaderProgramObject, "uLightPosition1");
    
    // Lights 2
    laUniform2 = gl.getUniformLocation(shaderProgramObject, "uLA2");
    ldUniform2 = gl.getUniformLocation(shaderProgramObject, "uLD2");
    lsUniform2 = gl.getUniformLocation(shaderProgramObject, "uLS2");
    lightPositionUniform2 = gl.getUniformLocation(shaderProgramObject, "uLightPosition2");
    
    kaUniform = gl.getUniformLocation(shaderProgramObject, "uKA");
    kdUniform = gl.getUniformLocation(shaderProgramObject, "uKD");
    ksUniform = gl.getUniformLocation(shaderProgramObject, "uKS");
    materialShininessUniform = gl.getUniformLocation(shaderProgramObject, "uMaterialShininess");
    
    lightKeyPressedUniform = gl.getUniformLocation(shaderProgramObject, "uLightKeyPressed");
    
    sphere = new Mesh();
	makeSphere(sphere, 0.5, 90, 90);
	sphere.prepareToDraw();

    // Depth Initialization
    gl.clearDepth(1.0);
    gl.enable(gl.DEPTH_TEST);
    gl.depthFunc(gl.LEQUAL);

    // gl_matrix_min.js use
    perspectiveProjectionMatrix = mat4.create();
    mat4.identity(perspectiveProjectionMatrix);
    
    perspectiveProjectionMatrix_sphere = mat4.create();
    mat4.identity(perspectiveProjectionMatrix_sphere);

    gl.clearColor(0.0, 0.0, 0.0, 1.0);
    
    // Initialize cube shader for rendering FBO texture
    initializeCubeShader();
    
    // Create framebuffer
    if(createAndPrepareFboForDrawing(FBO_WIDTH, FBO_HEIGHT))
    {
        console.log("FBO creation successful");
        fboResult = 0;
    }
    else
    {
        console.log("FBO creation failed");
        fboResult = -1;
    }

}

function resize()
{
    // code
    if(bFullscreen == true)
    {
        canvas.width = window.innerWidth;
        canvas.height = window.innerHeight;
    }
    else
    {
        canvas.width = canvas_origin_width;
        canvas.height = canvas_origin_height;
    }

    // set perspective
    mat4.perspective(perspectiveProjectionMatrix, 45.0 * Math.PI / 180.0, (parseFloat(canvas.width) / parseFloat(canvas.height)), 0.1, 100.0);

        // set viewport width and viewport height
    // Hard coded adjustment not done before
    gl.viewportWidth = canvas.width;
    gl.viewportHeight = canvas.height;

    gl.viewport(0, 0, gl.viewportWidth, gl.viewportHeight);

}

function initializeCubeShader()
{
    // Cube vertex shader
    var cubeVertexShaderCode = 
    "#version 300 es\n" +
    "precision highp float;\n" +
    "in vec4 aPosition;\n" +
    "in vec2 aTexCoord;\n" +
    "uniform mat4 uMVPMatrix;\n" +
    "out vec2 TexCoord;\n" +
    "void main(void)\n" +
    "{\n" +
    "    TexCoord = aTexCoord;\n" +
    "    gl_Position = uMVPMatrix * aPosition;\n" +
    "}\n";
    
    var cubeVertexShader = gl.createShader(gl.VERTEX_SHADER);
    gl.shaderSource(cubeVertexShader, cubeVertexShaderCode);
    gl.compileShader(cubeVertexShader);
    
    if(!gl.getShaderParameter(cubeVertexShader, gl.COMPILE_STATUS))
    {
        console.log("Cube Vertex Shader Error: " + gl.getShaderInfoLog(cubeVertexShader));
    }
    
    // Cube fragment shader
    var cubeFragmentShaderCode = 
    "#version 300 es\n" +
    "precision highp float;\n" +
    "in vec2 TexCoord;\n" +
    "uniform sampler2D uTextureSampler;\n" +
    "out vec4 FragColor;\n" +
    "void main(void)\n" +
    "{\n" +
    "    FragColor = texture(uTextureSampler, TexCoord);\n" +
    "}\n";
    
    var cubeFragmentShader = gl.createShader(gl.FRAGMENT_SHADER);
    gl.shaderSource(cubeFragmentShader, cubeFragmentShaderCode);
    gl.compileShader(cubeFragmentShader);
    
    if(!gl.getShaderParameter(cubeFragmentShader, gl.COMPILE_STATUS))
    {
        console.log("Cube Fragment Shader Error: " + gl.getShaderInfoLog(cubeFragmentShader));
    }
    
    // Create program
    shaderProgramObject_cube = gl.createProgram();
    gl.attachShader(shaderProgramObject_cube, cubeVertexShader);
    gl.attachShader(shaderProgramObject_cube, cubeFragmentShader);
    gl.bindAttribLocation(shaderProgramObject_cube, MyAttributes.AMC_ATTRIBUTE_POSITION, "aPosition");
    gl.bindAttribLocation(shaderProgramObject_cube, MyAttributes.AMC_ATTRIBUTE_TEXTURE, "aTexCoord");
    gl.linkProgram(shaderProgramObject_cube);
    
    if(!gl.getProgramParameter(shaderProgramObject_cube, gl.LINK_STATUS))
    {
        console.log("Cube Shader Program Link Error: " + gl.getProgramInfoLog(shaderProgramObject_cube));
    }
    
    mvpMatrixUniform_cube = gl.getUniformLocation(shaderProgramObject_cube, "uMVPMatrix");
    textureSamplerUniform_cube = gl.getUniformLocation(shaderProgramObject_cube, "uTextureSampler");
    
    // Create cube VAO and VBO with proper triangle data (6 vertices per face)
    var cubeVertices = [
        // Front face (2 triangles)
        -1.0, -1.0,  1.0,  0.0, 0.0,
         1.0, -1.0,  1.0,  1.0, 0.0,
         1.0,  1.0,  1.0,  1.0, 1.0,
        -1.0, -1.0,  1.0,  0.0, 0.0,
         1.0,  1.0,  1.0,  1.0, 1.0,
        -1.0,  1.0,  1.0,  0.0, 1.0,
        // Right face (2 triangles)
         1.0, -1.0,  1.0,  0.0, 0.0,
         1.0, -1.0, -1.0,  1.0, 0.0,
         1.0,  1.0, -1.0,  1.0, 1.0,
         1.0, -1.0,  1.0,  0.0, 0.0,
         1.0,  1.0, -1.0,  1.0, 1.0,
         1.0,  1.0,  1.0,  0.0, 1.0,
        // Back face (2 triangles)
         1.0, -1.0, -1.0,  0.0, 0.0,
        -1.0, -1.0, -1.0,  1.0, 0.0,
        -1.0,  1.0, -1.0,  1.0, 1.0,
         1.0, -1.0, -1.0,  0.0, 0.0,
        -1.0,  1.0, -1.0,  1.0, 1.0,
         1.0,  1.0, -1.0,  0.0, 1.0,
        // Left face (2 triangles)
        -1.0, -1.0, -1.0,  0.0, 0.0,
        -1.0, -1.0,  1.0,  1.0, 0.0,
        -1.0,  1.0,  1.0,  1.0, 1.0,
        -1.0, -1.0, -1.0,  0.0, 0.0,
        -1.0,  1.0,  1.0,  1.0, 1.0,
        -1.0,  1.0, -1.0,  0.0, 1.0,
        // Top face (2 triangles)
        -1.0,  1.0,  1.0,  0.0, 0.0,
         1.0,  1.0,  1.0,  1.0, 0.0,
         1.0,  1.0, -1.0,  1.0, 1.0,
        -1.0,  1.0,  1.0,  0.0, 0.0,
         1.0,  1.0, -1.0,  1.0, 1.0,
        -1.0,  1.0, -1.0,  0.0, 1.0,
        // Bottom face (2 triangles)
        -1.0, -1.0, -1.0,  0.0, 0.0,
         1.0, -1.0, -1.0,  1.0, 0.0,
         1.0, -1.0,  1.0,  1.0, 1.0,
        -1.0, -1.0, -1.0,  0.0, 0.0,
         1.0, -1.0,  1.0,  1.0, 1.0,
        -1.0, -1.0,  1.0,  0.0, 1.0
    ];
    
    vao_cube = gl.createVertexArray();
    gl.bindVertexArray(vao_cube);
    
    vbo_position_cube = gl.createBuffer();
    gl.bindBuffer(gl.ARRAY_BUFFER, vbo_position_cube);
    gl.bufferData(gl.ARRAY_BUFFER, new Float32Array(cubeVertices), gl.STATIC_DRAW);
    
    gl.vertexAttribPointer(MyAttributes.AMC_ATTRIBUTE_POSITION, 3, gl.FLOAT, false, 5 * 4, 0);
    gl.enableVertexAttribArray(MyAttributes.AMC_ATTRIBUTE_POSITION);
    
    gl.vertexAttribPointer(MyAttributes.AMC_ATTRIBUTE_TEXTURE, 2, gl.FLOAT, false, 5 * 4, 3 * 4);
    gl.enableVertexAttribArray(MyAttributes.AMC_ATTRIBUTE_TEXTURE);
    
    gl.bindBuffer(gl.ARRAY_BUFFER, null);
    gl.bindVertexArray(null);
}

function createAndPrepareFboForDrawing(textureWidth, textureHeight)
{
    // Create framebuffer
    FBO = gl.createFramebuffer();
    gl.bindFramebuffer(gl.FRAMEBUFFER, FBO);
    
    // Create renderbuffer for depth
    RBO = gl.createRenderbuffer();
    gl.bindRenderbuffer(gl.RENDERBUFFER, RBO);
    gl.renderbufferStorage(gl.RENDERBUFFER, gl.DEPTH_COMPONENT16, textureWidth, textureHeight);
    
    // Create texture for color attachment
    fboTexture = gl.createTexture();
    gl.bindTexture(gl.TEXTURE_2D, fboTexture);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.LINEAR);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.LINEAR);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE);
    // Allocate texture storage with proper data format to avoid lazy initialization
    gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGB, textureWidth, textureHeight, 0, gl.RGB, gl.UNSIGNED_BYTE, new Uint8Array(textureWidth * textureHeight * 3));
    gl.generateMipmap(gl.TEXTURE_2D);
    
    // Attach texture to framebuffer
    gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0, gl.TEXTURE_2D, fboTexture, 0);
    gl.framebufferRenderbuffer(gl.FRAMEBUFFER, gl.DEPTH_ATTACHMENT, gl.RENDERBUFFER, RBO);
    
    // Check framebuffer status
    if(gl.checkFramebufferStatus(gl.FRAMEBUFFER) != gl.FRAMEBUFFER_COMPLETE)
    {
        console.log("Framebuffer is not complete");
        return false;
    }
    
    // Unbind framebuffer
    gl.bindFramebuffer(gl.FRAMEBUFFER, null);
    
    return true;
}

function display()
{
    // Render sphere to framebuffer
    if(fboResult == 0)
    {
        displaySphere();
    }
    
    // Restore viewport and clear color for cube rendering
    gl.viewport(0, 0, gl.viewportWidth, gl.viewportHeight);
    gl.clearColor(1.0, 1.0, 1.0, 1.0);
    gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
    
    // Render cube with FBO texture
    gl.useProgram(shaderProgramObject_cube);
    
    // Transformations for cube
    var rotationMatrixX = mat4.create();
    var rotationMatrixY = mat4.create();
    var rotationMatrixZ = mat4.create();
    var rotationMatrix = mat4.create();
    var translationMatrix = mat4.create();
    var scaleMatrix = mat4.create();
    var modelMatrix = mat4.create();
    var mvpMatrix = mat4.create();
    
    mat4.rotateX(rotationMatrixX, rotationMatrixX, angleCube * Math.PI / 180.0);
    mat4.rotateY(rotationMatrixY, rotationMatrixY, angleCube * Math.PI / 180.0);
    mat4.rotateZ(rotationMatrixZ, rotationMatrixZ, angleCube * Math.PI / 180.0);
    
    mat4.multiply(rotationMatrix, rotationMatrixX, rotationMatrixY);
    mat4.multiply(rotationMatrix, rotationMatrix, rotationMatrixZ);
    
    mat4.translate(translationMatrix, translationMatrix, [0.0, 0.0, -6.0]);
    mat4.scale(scaleMatrix, scaleMatrix, [0.75, 0.75, 0.75]);
    
    // Correct order: translation * scale * rotation
    mat4.multiply(modelMatrix, translationMatrix, scaleMatrix);
    mat4.multiply(modelMatrix, modelMatrix, rotationMatrix);
    
    mat4.multiply(mvpMatrix, perspectiveProjectionMatrix, modelMatrix);
    
    gl.uniformMatrix4fv(mvpMatrixUniform_cube, false, mvpMatrix);
    
    // Bind texture
    gl.activeTexture(gl.TEXTURE0);
    gl.bindTexture(gl.TEXTURE_2D, fboTexture);
    gl.uniform1i(textureSamplerUniform_cube, 0);
    
    // Draw cube (6 vertices per face, GL_TRIANGLES)
    gl.bindVertexArray(vao_cube);
    gl.drawArrays(gl.TRIANGLES, 0, 6);   // Front face
    gl.drawArrays(gl.TRIANGLES, 6, 6);   // Right face
    gl.drawArrays(gl.TRIANGLES, 12, 6);  // Back face
    gl.drawArrays(gl.TRIANGLES, 18, 6);  // Left face
    gl.drawArrays(gl.TRIANGLES, 24, 6);  // Top face
    gl.drawArrays(gl.TRIANGLES, 30, 6);  // Bottom face
    
    gl.bindTexture(gl.TEXTURE_2D, null);
    gl.bindVertexArray(null);
    gl.useProgram(null);
    
    // update
    update();
    // Double Buffering - Game Loop - Recursion
    requestAnimationFrame(display, canvas);
}

function displaySphere()
{
    // Bind framebuffer for rendering sphere
    if(FBO)
    {
        gl.bindFramebuffer(gl.FRAMEBUFFER, FBO);
    }
    
    // Set viewport and clear color for sphere
    gl.viewport(0, 0, FBO_WIDTH, FBO_HEIGHT);
    gl.clearColor(0.0, 0.0, 0.0, 1.0);
    gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
    
    // Set up sphere projection matrix
    mat4.perspective(perspectiveProjectionMatrix_sphere, 45.0 * Math.PI / 180.0, (FBO_WIDTH / FBO_HEIGHT), 0.1, 100.0);
    
    gl.useProgram(shaderProgramObject);
    
    // Calculate moving light positions
    var theta = (Angle * Math.PI / 180.0);
    var x = 5.0 + 5.0 * Math.sin(theta);
    var z = 0.0 + 5.0 * Math.cos(theta);
    lightPosition0 = [x, 0.0, z, 1.0];
    
    var z1 = 5.0 + 5.0 * Math.sin(theta);
    var y = 0.0 + 5.0 * Math.cos(theta);
    lightPosition1 = [0.0, y, z1, 1.0];
    
    var y1 = 5.0 + 5.0 * Math.sin(theta);
    var x1 = 0.0 + 5.0 * Math.cos(theta);
    lightPosition2 = [x1, y1, 0.0, 1.0];
    
    // Transformations
    var modelMatrix = mat4.create();
    var viewMatrix = mat4.create();
    var translationMatrix = mat4.create();
    
    mat4.translate(translationMatrix, translationMatrix, [0.0, 0.0, -2.0]);
    mat4.copy(modelMatrix, translationMatrix);
    
    gl.uniformMatrix4fv(modelMatrixUniform, false, modelMatrix);
    gl.uniformMatrix4fv(viewMatrixUniform, false, viewMatrix);
    gl.uniformMatrix4fv(projectionMatrixUniform, false, perspectiveProjectionMatrix_sphere);
    
    // Set lighting uniforms
    if(bLight == true)
    {
        gl.uniform4fv(lightPositionUniform0, lightPosition0);
        gl.uniform3fv(laUniform0, lightAmbient0);
        gl.uniform3fv(ldUniform0, lightDiffuse0);
        gl.uniform3fv(lsUniform0, lightSpecular0);
        
        gl.uniform4fv(lightPositionUniform1, lightPosition1);
        gl.uniform3fv(laUniform1, lightAmbient1);
        gl.uniform3fv(ldUniform1, lightDiffuse1);
        gl.uniform3fv(lsUniform1, lightSpecular1);
        
        gl.uniform4fv(lightPositionUniform2, lightPosition2);
        gl.uniform3fv(laUniform2, lightAmbient2);
        gl.uniform3fv(ldUniform2, lightDiffuse2);
        gl.uniform3fv(lsUniform2, lightSpecular2);
        
        gl.uniform3fv(kaUniform, materialAmbient);
        gl.uniform3fv(kdUniform, materialDiffuse);
        gl.uniform3fv(ksUniform, materialSpecular);
        gl.uniform1f(materialShininessUniform, materialShininess);
        
        gl.uniform1i(lightKeyPressedUniform, 1);
    }
    else
    {
        gl.uniform1i(lightKeyPressedUniform, 0);
    }
    
    // Draw sphere
    gl.bindVertexArray(sphere.vertexArrayObject);
    sphere.draw();
    gl.bindVertexArray(null);
    
    gl.useProgram(null);
    
    // Unbind framebuffer
    if(FBO)
    {
        gl.bindFramebuffer(gl.FRAMEBUFFER, null);
    }
}

function update()
{
    // Update cube rotation angle
    angleCube += 0.5;
    if(angleCube >= 360.0)
    {
        angleCube -= 360.0;
    }
    
    // Update sphere light angle
    Angle += 0.5;
    if(Angle >= 360.0)
    {
        Angle -= 360.0;
    }
}

function uninitialize()
{
    // code
    
    // restore fullscreen
    if(bFullscreen == true)
    {
        toggleFullScreen();
    }

    if (sphere)
	{
		sphere.deallocate();
		sphere = null;
	}

    // free vbo_position
    if(vbo)
    {
        gl.deleteBuffer(vbo);
        vbo = null;
    }
    
    if(vbo_normal)
    {
        gl.deleteBuffer(vbo_normal);
        vbo_normal = null;
    }
    

    // free vao
    if(vao)
    {
        gl.deleteVertexArray(vao);
        vao = null;
    }
    
    // Free framebuffer resources
    if(RBO)
    {
        gl.deleteRenderbuffer(RBO);
        RBO = null;
    }
    
    if(FBO)
    {
        gl.deleteFramebuffer(FBO);
        FBO = null;
    }
    
    if(fboTexture)
    {
        gl.deleteTexture(fboTexture);
        fboTexture = null;
    }
    
    // Free cube resources
    if(vbo_texture_cube)
    {
        gl.deleteBuffer(vbo_texture_cube);
        vbo_texture_cube = null;
    }
    
    if(vbo_position_cube)
    {
        gl.deleteBuffer(vbo_position_cube);
        vbo_position_cube = null;
    }
    
    if(vao_cube)
    {
        gl.deleteVertexArray(vao_cube);
        vao_cube = null;
    }
        
    // Detach and Delete shaderProgramObject and shaderobjects
    // Generic for all shaders any no. and type
    if(shaderProgramObject)
    {
        gl.useProgram(shaderProgramObject);
            
        var shaderObjects = gl.getAttachedShaders(shaderProgramObject);
                                
        // loop for shaders, detach, delete
        for(let i = 0; i < shaderObjects.length; i++)
        {
            gl.detachShader(shaderProgramObject, shaderObjects[i]);
            gl.deleteShader(shaderObjects[i]);
            shaderObjects[i] = null;
        }
   
        // delete
        gl.useProgram(null);
        gl.deleteProgram(shaderProgramObject);
        shaderProgramObject = null;
    }
    
    // Detach and Delete cube shader program
    if(shaderProgramObject_cube)
    {
        gl.useProgram(shaderProgramObject_cube);
        
        var cubeShaderObjects = gl.getAttachedShaders(shaderProgramObject_cube);
        
        for(let i = 0; i < cubeShaderObjects.length; i++)
        {
            gl.detachShader(shaderProgramObject_cube, cubeShaderObjects[i]);
            gl.deleteShader(cubeShaderObjects[i]);
            cubeShaderObjects[i] = null;
        }
        
        gl.useProgram(null);
        gl.deleteProgram(shaderProgramObject_cube);
        shaderProgramObject_cube = null;
    }

}

