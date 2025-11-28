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
    AMC_ATTRIBUTE_COLOR:1,
    AMC_ATTRIBUTE_TEXCOORD:2,
    AMC_ATTRIBUTE_NORMAL:3,
};

// var = automatic type inference
var shaderProgramObject = null;

// undefined, delayed declarative statement
var textureSamplerUniform;

// Matrices
var modelMatrixUniform;
var viewMatrixUniform;
var projectionMatrixUniform;

var vao = null;
var vbo = null;

var perspectiveProjectionMatrix;

var texture_marble = null;

// Lights
var laUniform;   // light ambient
var ldUniform;   // light diffused
var lsUniform;   // light specular
var lightPositionUniform;

// Materials
var kaUniform;   // material ambient
var kdUniform;   // material diffused
var ksUniform;   // material specular
var materialShininessUniform;

// Other
var lightKeyPressedUniform;

var bLight = false;

// Lights
var lightAmbient = [0.0, 0.0, 0.0, 1.0];
var lightDiffuse = [1.0, 1.0, 1.0, 1.0];
var lightSpecular = [1.0, 1.0, 1.0, 1.0];
var lightPosition = [100.0, 100.0, 100.0, 1.0];

// Materials
var materialAmbient = [0.25, 0.25, 0.25, 1.0];
var materialDiffuse = [1.0, 1.0, 1.0, 1.0];
var materialSpecular = [1.0, 1.0, 1.0, 1.0];
var materialShininess = 128.0;

// Rotation angles
var angleCube = 0.0;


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

    // Vertex Shader
    // webgl 2.0 = es 3.0
    var vertexShaderSourceCode = 
    (
    "#version 300 es \n"+
    "precision highp float; \n"+
    "precision highp int; \n"+
    
    "in vec4 aPosition; \n"+
    "in vec4 aColor; \n"+
    "in vec2 aTexCoord; \n"+
    "in vec3 aNormal; \n"+
    
    "uniform mat4 uMMatrix; \n"+
    "uniform mat4 uVMatrix; \n"+
    "uniform mat4 uPMatrix; \n"+
    
    "uniform vec4 uLightPosition; \n"+
    "uniform highp int uLightKeyPressed; \n"+
    
    "out vec3 out_transformedNormal; \n"+
    "out vec3 out_lightDirection; \n"+
    "out vec3 out_viewerVector; \n"+
    
    "out vec4 fs_in_color; \n"+
    "out vec2 TexCoord; \n"+
    
    "void main(void)\n"+
    "{\n"+
        "TexCoord = aTexCoord; \n"+
        "gl_Position = uPMatrix * uVMatrix * uMMatrix * aPosition; \n"+
        "fs_in_color = aColor; \n"+
        
        "if (uLightKeyPressed == 1)\n"+
        "{\n"+
            "vec4 eyeCoordinates = uVMatrix * uMMatrix * aPosition; \n"+
            "mat3 normalMatrix = mat3(uVMatrix * uMMatrix); \n"+
            "out_transformedNormal = (normalMatrix * aNormal); \n"+
            "out_lightDirection = (vec3(uLightPosition - eyeCoordinates)); \n"+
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
    
    // Fragment Shader
    var fragmentShaderSourceCode = 
    (   
        "#version 300 es \n" +
        "precision highp float; \n" +
        "precision highp int; \n"+
        
        "in vec4 fs_in_color; \n"+
        "in vec2 TexCoord; \n" +
        
        "out vec4 FragColor; \n" +
        
        "in vec3 out_transformedNormal; \n"+
        "in vec3 out_lightDirection; \n"+
        "in vec3 out_viewerVector; \n"+
        
        "uniform vec4 uLA; \n"+
        "uniform vec4 uLD; \n"+
        "uniform vec4 uLS; \n"+
        
        "uniform vec4 uKA; \n"+
        "uniform vec4 uKD; \n"+
        "uniform vec4 uKS; \n"+
        
        "uniform float uMaterialShininess; \n"+
        "uniform highp int uLightKeyPressed; \n"+
        
        "uniform highp sampler2D uTextureSampler; \n" +

        "void main(void) \n" +
        "{ \n" +
            "vec4 phong_ads_light; \n"+
            
            "if (uLightKeyPressed == 1)\n"+
            "{\n"+
                "vec3 normalized_transformedNormal = normalize(out_transformedNormal); \n"+
                "vec3 normalized_lightDirection = normalize(out_lightDirection); \n"+
                "vec3 normalized_viewerVector = normalize(out_viewerVector); \n"+
                
                "vec4 ambientLight = uLA * uKA; \n"+
                "vec4 diffuseLight = uLD * uKD * max(dot(normalized_lightDirection, normalized_transformedNormal), 0.0); \n"+
                "vec3 reflectionVector = reflect(-normalized_lightDirection, normalized_transformedNormal); \n"+
                "vec4 specularLight = uLS * uKS * pow(max(dot(reflectionVector, normalized_viewerVector), 0.0), uMaterialShininess); \n"+
                
                "phong_ads_light = ambientLight + diffuseLight + specularLight; \n"+
                "FragColor = fs_in_color * texture(uTextureSampler, TexCoord) * phong_ads_light; \n"+
            "}\n"+
            "else\n"+
            "{\n"+
                "FragColor = fs_in_color * texture(uTextureSampler, TexCoord); \n"+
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
    gl.bindAttribLocation(shaderProgramObject, MyAttributes.AMC_ATTRIBUTE_COLOR, "aColor");
    gl.bindAttribLocation(shaderProgramObject, MyAttributes.AMC_ATTRIBUTE_TEXCOORD, "aTexCoord");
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
    modelMatrixUniform = gl.getUniformLocation(shaderProgramObject, "uMMatrix");
    viewMatrixUniform = gl.getUniformLocation(shaderProgramObject, "uVMatrix");
    projectionMatrixUniform = gl.getUniformLocation(shaderProgramObject, "uPMatrix");
    
    lightPositionUniform = gl.getUniformLocation(shaderProgramObject, "uLightPosition");
    lightKeyPressedUniform = gl.getUniformLocation(shaderProgramObject, "uLightKeyPressed");
    
    laUniform = gl.getUniformLocation(shaderProgramObject, "uLA");
    ldUniform = gl.getUniformLocation(shaderProgramObject, "uLD");
    lsUniform = gl.getUniformLocation(shaderProgramObject, "uLS");
    
    kdUniform = gl.getUniformLocation(shaderProgramObject, "uKD");
    kaUniform = gl.getUniformLocation(shaderProgramObject, "uKA");
    ksUniform = gl.getUniformLocation(shaderProgramObject, "uKS");
    
    materialShininessUniform = gl.getUniformLocation(shaderProgramObject, "uMaterialShininess");
    textureSamplerUniform = gl.getUniformLocation(shaderProgramObject, "uTextureSampler");
    
    // Interleaved array: Position(3) + Color(3) + Normal(3) + TexCoord(2) = 11 floats per vertex
    const cube_PCNT = new Float32Array([
        // front
        // position              // color             // normals           // texcoords
        1.0,  1.0,  1.0,    1.0, 0.0, 0.0,    0.0,  0.0,  1.0,    1.0, 1.0,
        -1.0,  1.0,  1.0,    1.0, 0.0, 0.0,    0.0,  0.0,  1.0,    0.0, 1.0,
        -1.0, -1.0,  1.0,    1.0, 0.0, 0.0,    0.0,  0.0,  1.0,    0.0, 0.0,
        1.0, -1.0,  1.0,    1.0, 0.0, 0.0,    0.0,  0.0,  1.0,    1.0, 0.0,
        
        // right
        // position              // color             // normals           // texcoords
        1.0,  1.0, -1.0,    0.0, 0.0, 1.0,    1.0,  0.0,  0.0,    1.0, 1.0,
        1.0,  1.0,  1.0,    0.0, 0.0, 1.0,    1.0,  0.0,  0.0,    0.0, 1.0,
        1.0, -1.0,  1.0,    0.0, 0.0, 1.0,    1.0,  0.0,  0.0,    0.0, 0.0,
        1.0, -1.0, -1.0,    0.0, 0.0, 1.0,    1.0,  0.0,  0.0,    1.0, 0.0,
        
        // back
        // position              // color             // normals           // texcoords
        1.0,  1.0, -1.0,    1.0, 1.0, 0.0,    0.0,  0.0, -1.0,    1.0, 1.0,
        -1.0,  1.0, -1.0,    1.0, 1.0, 0.0,    0.0,  0.0, -1.0,    0.0, 1.0,
        -1.0, -1.0, -1.0,    1.0, 1.0, 0.0,    0.0,  0.0, -1.0,    0.0, 0.0,
        1.0, -1.0, -1.0,    1.0, 1.0, 0.0,    0.0,  0.0, -1.0,    1.0, 0.0,
        
        // left
        // position              // color             // normals           // texcoords
        -1.0,  1.0,  1.0,    1.0, 0.0, 1.0,   -1.0,  0.0,  0.0,    1.0, 1.0,
        -1.0,  1.0, -1.0,    1.0, 0.0, 1.0,   -1.0,  0.0,  0.0,    0.0, 1.0,
        -1.0, -1.0, -1.0,    1.0, 0.0, 1.0,   -1.0,  0.0,  0.0,    0.0, 0.0,
        -1.0, -1.0,  1.0,    1.0, 0.0, 1.0,   -1.0,  0.0,  0.0,    1.0, 0.0,
        
        // top
        // position              // color             // normals           // texcoords
        1.0,  1.0, -1.0,    0.0, 1.0, 0.0,    0.0,  1.0,  0.0,    1.0, 1.0,
        -1.0,  1.0, -1.0,    0.0, 1.0, 0.0,    0.0,  1.0,  0.0,    0.0, 1.0,
        -1.0,  1.0,  1.0,    0.0, 1.0, 0.0,    0.0,  1.0,  0.0,    0.0, 0.0,
        1.0,  1.0,  1.0,    0.0, 1.0, 0.0,    0.0,  1.0,  0.0,    1.0, 0.0,
        
        // bottom
        // position              // color             // normals           // texcoords
        1.0, -1.0,  1.0,    1.0, 0.5, 0.0,    0.0, -1.0,  0.0,    1.0, 1.0,
        -1.0, -1.0,  1.0,    1.0, 0.5, 0.0,    0.0, -1.0,  0.0,    0.0, 1.0,
        -1.0, -1.0, -1.0,    1.0, 0.5, 0.0,    0.0, -1.0,  0.0,    0.0, 0.0,
        1.0, -1.0, -1.0,    1.0, 0.5, 0.0,    0.0, -1.0,  0.0,    1.0, 0.0,
    ]);
    
    vao = gl.createVertexArray();
    gl.bindVertexArray(vao);
    
    // Create a single VBO for interleaved data
    vbo = gl.createBuffer();
    gl.bindBuffer(gl.ARRAY_BUFFER, vbo);
    gl.bufferData(gl.ARRAY_BUFFER, cube_PCNT, gl.STATIC_DRAW);
    
    // Stride = 11 floats * 4 bytes = 44 bytes per vertex
    var stride = 11 * 4;
    
    // Position: offset 0, 3 floats
    gl.vertexAttribPointer(MyAttributes.AMC_ATTRIBUTE_POSITION, 3, gl.FLOAT, false, stride, 0);
    gl.enableVertexAttribArray(MyAttributes.AMC_ATTRIBUTE_POSITION);
    
    // Color: offset 3 floats * 4 bytes = 12 bytes, 3 floats
    gl.vertexAttribPointer(MyAttributes.AMC_ATTRIBUTE_COLOR, 3, gl.FLOAT, false, stride, 3 * 4);
    gl.enableVertexAttribArray(MyAttributes.AMC_ATTRIBUTE_COLOR);
    
    // Normal: offset 6 floats * 4 bytes = 24 bytes, 3 floats
    gl.vertexAttribPointer(MyAttributes.AMC_ATTRIBUTE_NORMAL, 3, gl.FLOAT, false, stride, 6 * 4);
    gl.enableVertexAttribArray(MyAttributes.AMC_ATTRIBUTE_NORMAL);
    
    // TexCoord: offset 9 floats * 4 bytes = 36 bytes, 2 floats
    gl.vertexAttribPointer(MyAttributes.AMC_ATTRIBUTE_TEXCOORD, 2, gl.FLOAT, false, stride, 9 * 4);
    gl.enableVertexAttribArray(MyAttributes.AMC_ATTRIBUTE_TEXCOORD);
    
    gl.bindBuffer(gl.ARRAY_BUFFER, null);
    gl.bindVertexArray(null);

    // Depth Initialization
    gl.clearDepth(1.0);
    gl.enable(gl.DEPTH_TEST);
    gl.depthFunc(gl.LEQUAL);

    // gl_matrix_min.js use
    perspectiveProjectionMatrix = mat4.create();
    mat4.identity(perspectiveProjectionMatrix);

    // Load Marble Texture
    texture_marble = loadGLTexture("marble.bmp");
    
    gl.clearColor(0.0, 0.0, 0.0, 1.0);

}

function loadGLTexture(imageFileName)
{
    // code

    var tex = gl.createTexture();
    
    var image = new Image();
    
    image.src = imageFileName;
    
    // lambda or closure or unnamed functions
    image.onload = function() 
    {
        // my program is working without fliping the image
        //gl.pixelStorei(gl.UNPACK_FLIP_Y_WEBGL, true);
        
        gl.bindTexture(gl.TEXTURE_2D, tex);

        gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.LINEAR);
        gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.LINEAR_MIPMAP_LINEAR);

        gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, gl.RGBA, gl.UNSIGNED_BYTE, image);

        gl.generateMipmap(gl.TEXTURE_2D);

        gl.bindTexture(gl.TEXTURE_2D, null);
    };

    return tex;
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
    mat4.perspective(perspectiveProjectionMatrix,  45.0, (parseFloat(canvas.width) / parseFloat(canvas.height)), 0.1, 100.0);

        // set viewport width and viewport height
    // Hard coded adjustment not done before
    gl.viewportWidth = canvas.width;
    gl.viewportHeight = canvas.height;

    gl.viewport(0, 0, gl.viewportWidth, gl.viewportHeight);
}

function display()
{
    // code
    gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);

    gl.useProgram(shaderProgramObject);

    // transformations
    var modelMatrix = mat4.create();
    var viewMatrix = mat4.create();
    var translationMatrix = mat4.create();
    var rotationMatrixX = mat4.create();
    var rotationMatrixY = mat4.create();
    var rotationMatrixZ = mat4.create();
    var scaleMatrix = mat4.create();

    // Translation
    mat4.translate(translationMatrix, translationMatrix, [0.0, 0.0, -7.0]);
    modelMatrix = mat4.clone(translationMatrix);
    
    // Rotations
    mat4.rotate(rotationMatrixX, rotationMatrixX, angleCube, [1.0, 0.0, 0.0]);
    mat4.rotate(rotationMatrixY, rotationMatrixY, angleCube, [0.0, 1.0, 0.0]);
    mat4.rotate(rotationMatrixZ, rotationMatrixZ, angleCube, [0.0, 0.0, 1.0]);
    
    var cube_rotationMatrix = mat4.create();
    mat4.multiply(cube_rotationMatrix, rotationMatrixX, rotationMatrixY);
    mat4.multiply(cube_rotationMatrix, cube_rotationMatrix, rotationMatrixZ);
    
    // Scale
    mat4.scale(scaleMatrix, scaleMatrix, [0.75, 0.75, 0.75]);
    
    // Apply scale and rotation
    mat4.multiply(modelMatrix, modelMatrix, scaleMatrix);
    mat4.multiply(modelMatrix, modelMatrix, cube_rotationMatrix);
    
    gl.uniformMatrix4fv(modelMatrixUniform, false, modelMatrix);
    gl.uniformMatrix4fv(viewMatrixUniform, false, viewMatrix);
    gl.uniformMatrix4fv(projectionMatrixUniform, false, perspectiveProjectionMatrix);
    
    if(bLight) {
        gl.uniform4fv(lightPositionUniform, lightPosition);
        gl.uniform4fv(laUniform, lightAmbient);
        gl.uniform4fv(ldUniform, lightDiffuse);
        gl.uniform4fv(lsUniform, lightSpecular);
        
        gl.uniform4fv(kdUniform, materialDiffuse);
        gl.uniform4fv(kaUniform, materialAmbient);
        gl.uniform4fv(ksUniform, materialSpecular);
        gl.uniform1f(materialShininessUniform, materialShininess);
        
        gl.uniform1i(lightKeyPressedUniform, 1);
    } else {
        gl.uniform1i(lightKeyPressedUniform, 0);
    }

    // Bind texture
    gl.activeTexture(gl.TEXTURE0);
    gl.bindTexture(gl.TEXTURE_2D, texture_marble);
    gl.uniform1i(textureSamplerUniform, 0);
    
    // Bind the VAO before drawing
    gl.bindVertexArray(vao);
    
    // Draw the vertex arrays
    gl.drawArrays(gl.TRIANGLE_FAN, 0, 4);	// 4 vertices
    gl.drawArrays(gl.TRIANGLE_FAN, 4, 4);
    gl.drawArrays(gl.TRIANGLE_FAN, 8, 4);
    gl.drawArrays(gl.TRIANGLE_FAN, 12, 4);
    gl.drawArrays(gl.TRIANGLE_FAN, 16, 4);
    gl.drawArrays(gl.TRIANGLE_FAN, 20, 4);

    gl.bindTexture(gl.TEXTURE_2D, null);

    // Unbind VAO
    gl.bindVertexArray(null);

    // Un-use shaderProgramObject
    gl.useProgram(null);


    // update
    update();
    // Double Buffering - Game Loop - Recursion
    requestAnimationFrame(display, canvas);
}

function update()
{
    // code
    angleCube += 0.01;
    if(angleCube >= 360.0) {
        angleCube -= 360.0;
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

    // free texture
    if(texture_marble) {
        gl.deleteTexture(texture_marble);
        texture_marble = null;
    }
    
    // free vbo
    if(vbo) {
        gl.deleteBuffer(vbo);
        vbo = null;
    }
    
    // free vao
    if(vao)
    {
        gl.deleteVertexArray(vao);
        vao = null;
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

}

