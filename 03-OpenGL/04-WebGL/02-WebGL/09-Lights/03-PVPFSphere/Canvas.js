var canvas = null;
var gl = null;
var bFullscreen = false;
var canvas_origin_width;
var canvas_origin_height;

// browser agnostic code
var requestAnimationFrame = window.requestAnimationFrame || window.mozRequestAnimationFrame || window.webkitRequestAnimationFrame || window.msRequestAnimationFrame || window.oRequestAnimationFrame;

// webgl related variables
const MyAttributes =
{
    AMC_ATTRIBUTE_POSITION:0, 
    AMC_ATTRIBUTE_NORMAL:1,
    AMC_ATTRIBUTE_TEXTURE:2
};

// Shader programs - Per Vertex and Per Fragment
var shaderProgramObject_PV = null;  // Per-Vertex lighting
var shaderProgramObject_PF = null;  // Per-Fragment lighting

// Per-Vertex uniforms
var PV_modelMatrixUniform = 0;
var PV_viewMatrixUniform = 0;
var PV_projectionMatrixUniform = 0;
var PV_laUniform = 0;
var PV_ldUniform = 0;
var PV_lsUniform = 0;
var PV_kaUniform = 0;
var PV_kdUniform = 0;
var PV_ksUniform = 0;
var PV_materialShininessUniform = 0;
var PV_lightPositionUniform = 0;
var PV_lightKeyPressedUniform = 0;

// Per-Fragment uniforms
var PF_modelMatrixUniform = 0;
var PF_viewMatrixUniform = 0;
var PF_projectionMatrixUniform = 0;
var PF_laUniform = 0;
var PF_ldUniform = 0;
var PF_lsUniform = 0;
var PF_kaUniform = 0;
var PF_kdUniform = 0;
var PF_ksUniform = 0;
var PF_materialShininessUniform = 0;
var PF_lightPositionUniform = 0;
var PF_lightKeyPressedUniform = 0;

var vao = null;
var vbo = null;
var vbo_normal = null;

var sphere = null;

// Light and Material properties
var lightAmbient = [0.0, 0.0, 0.0];     // no ambient light (vec3)
var lightDiffuse = [1.0, 1.0, 1.0];     // white diffuse light (vec3)
var lightSpecular = [1.0, 1.0, 1.0];    // white specular light (vec3)
var lightPosition = [100.0, 100.0, 100.0, 1.0];  // light position (vec4)

// Materials
var materialAmbient = [0.0, 0.0, 0.0];  // no ambient (vec3)
var materialDiffuse = [1.0, 1.0, 1.0];  // white material (vec3)
var materialSpecular = [1.0, 1.0, 1.0]; // white specular (vec3)
var materialShininess = 50.0;

// Lighting mode flags
var bPerVertexLight = false;
var bPerFragmentLight = false;

var perspectiveProjectionMatrix;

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
    switch(event.keyCode)
    {   
        // F, f - Toggle fullscreen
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
        
        // L, l - Toggle all lights on/off
        case 76:
        case 108:
            if (bPerVertexLight == false && bPerFragmentLight == false)
            {
                // Turn on per-vertex light by default
                bPerVertexLight = true;
                bPerFragmentLight = false;
                console.log("Lighting Mode: Per-Vertex Light");
            }
            else
            {
                // Turn off all lights
                bPerVertexLight = false;
                bPerFragmentLight = false;
                console.log("Lighting Mode: No Light");
            }
            break;
        
        // V, v - Enable per-vertex light only
        case 86:
        case 118:
            bPerVertexLight = true;
            bPerFragmentLight = false;
            console.log("Lighting Mode: Per-Vertex Light");
            break;
        
        // F, f - Enable per-fragment light only (Note: F also toggles fullscreen)
        // Using different key for per-fragment: P for per-fragment
        case 80:
        case 112:
            bPerVertexLight = false;
            bPerFragmentLight = true;
            console.log("Lighting Mode: Per-Fragment Light");
            break;
            
        // Q, q - Exit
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
    // ========== PER-VERTEX LIGHTING SHADER PROGRAM ==========
    
    // Per-Vertex Vertex Shader
    var PV_vertexShaderSourceCode = 
    (
    "#version 300 es \n"+
    "precision highp float; \n"+
    "precision highp int; \n"+
    "in vec4 aPosition; \n"+ 
    "in vec3 aNormal; \n"+
    
    "uniform mat4 uMMatrix; \n"+
    "uniform mat4 uVMatrix; \n"+
    "uniform mat4 uPMatrix; \n"+
    
    "uniform vec3 uLA; \n"+
    "uniform vec3 uLD; \n"+
    "uniform vec3 uLS; \n"+
    
    "uniform vec3 uKA; \n"+
    "uniform vec3 uKD; \n"+
    "uniform vec3 uKS; \n"+
    "uniform float uMaterialShininess; \n"+
    
    "uniform vec4 uLightPosition; \n"+
    "uniform int uLightKeyPressed; \n"+
    
    "out vec3 out_phong_ads_light; \n"+
    
    "void main(void)\n"+
    "{\n"+
        "gl_Position = uPMatrix * uVMatrix * uMMatrix * aPosition; \n"+
        
        "if (uLightKeyPressed == 1)\n"+
        "{\n"+
            "vec4 eyeCoordinates = uVMatrix * uMMatrix * aPosition; \n"+
            "mat3 normalMatrix = mat3(uVMatrix * uMMatrix); \n"+
            "vec3 transformedNormal = normalize(normalMatrix * aNormal); \n"+
            "vec3 lightDirection = normalize(vec3(uLightPosition - eyeCoordinates)); \n"+
            
            "vec3 ambientLight = uLA * uKA; \n"+
            "vec3 diffuseLight = uLD * uKD * max(dot(lightDirection, transformedNormal), 0.0); \n"+
            "vec3 reflectionVector = reflect(-lightDirection, transformedNormal); \n"+
            "vec3 viewerVector = normalize(-eyeCoordinates.xyz); \n"+
            "vec3 specularLight = uLS * uKS * pow(max(dot(reflectionVector, viewerVector), 0.0), uMaterialShininess); \n"+
            
            "out_phong_ads_light = ambientLight + diffuseLight + specularLight; \n"+
        "}\n"+
        
        "else\n"+
        "{\n"+
            "out_phong_ads_light = vec3(1.0, 1.0, 1.0); \n"+
        "}\n"+
    "}\n"
    );
    
    var PV_vertexShaderObject = gl.createShader(gl.VERTEX_SHADER);
    gl.shaderSource(PV_vertexShaderObject, PV_vertexShaderSourceCode);
    gl.compileShader(PV_vertexShaderObject);
    
    if(gl.getShaderParameter(PV_vertexShaderObject, gl.COMPILE_STATUS) == false)
    {
        var error = gl.getShaderInfoLog(PV_vertexShaderObject);
        alert("Error | PV Vertex Shader Compilation Failed\n");
        console.log("Info | " + error + "\n");
        uninitialize();
    }
    else
    {
        console.log("Info | PV Vertex Shader Compilation Successful\n");
    }
    
    // Per-Vertex Fragment Shader
    var PV_fragmentShaderSourceCode = 
    (
    "#version 300 es \n"+
    "precision highp float; \n"+
    "out vec4 FragColor; \n"+ 
    "in vec3 out_phong_ads_light; \n"+
    
    "void main(void) \n"+
    "{ \n"+ 
        "FragColor = vec4(out_phong_ads_light, 1.0); \n"+
    "} \n"
    );
    
    var PV_fragmentShaderObject = gl.createShader(gl.FRAGMENT_SHADER);
    gl.shaderSource(PV_fragmentShaderObject, PV_fragmentShaderSourceCode);
    gl.compileShader(PV_fragmentShaderObject);
    
    if(gl.getShaderParameter(PV_fragmentShaderObject, gl.COMPILE_STATUS) == false)
    {
        var error = gl.getShaderInfoLog(PV_fragmentShaderObject);
        alert("Error | PV Fragment Shader Compilation Failed\n");
        console.log("Info | " + error + "\n");
        uninitialize();
    }
    else
    {
        console.log("Info | PV Fragment Shader Compilation Successful\n");
    }
    
    // Per-Vertex Program
    shaderProgramObject_PV = gl.createProgram();
    gl.attachShader(shaderProgramObject_PV, PV_vertexShaderObject);
    gl.attachShader(shaderProgramObject_PV, PV_fragmentShaderObject);
    gl.bindAttribLocation(shaderProgramObject_PV, MyAttributes.AMC_ATTRIBUTE_POSITION, "aPosition");
    gl.bindAttribLocation(shaderProgramObject_PV, MyAttributes.AMC_ATTRIBUTE_NORMAL, "aNormal");
    gl.linkProgram(shaderProgramObject_PV);
    
    if(gl.getProgramParameter(shaderProgramObject_PV, gl.LINK_STATUS) == false)
    {
        var error = gl.getProgramInfoLog(shaderProgramObject_PV);
        alert("Error | PV Shader Program Linking Failed\n");
        console.log("Info | " + error + "\n");
        uninitialize();
    }
    else
    {
        console.log("Info | PV Shader Program Linking Successful\n");
    }
    
    // Get PV uniform locations
    PV_modelMatrixUniform = gl.getUniformLocation(shaderProgramObject_PV, "uMMatrix");
    PV_viewMatrixUniform = gl.getUniformLocation(shaderProgramObject_PV, "uVMatrix");
    PV_projectionMatrixUniform = gl.getUniformLocation(shaderProgramObject_PV, "uPMatrix");
    PV_laUniform = gl.getUniformLocation(shaderProgramObject_PV, "uLA");
    PV_ldUniform = gl.getUniformLocation(shaderProgramObject_PV, "uLD");
    PV_lsUniform = gl.getUniformLocation(shaderProgramObject_PV, "uLS");
    PV_kaUniform = gl.getUniformLocation(shaderProgramObject_PV, "uKA");
    PV_kdUniform = gl.getUniformLocation(shaderProgramObject_PV, "uKD");
    PV_ksUniform = gl.getUniformLocation(shaderProgramObject_PV, "uKS");
    PV_materialShininessUniform = gl.getUniformLocation(shaderProgramObject_PV, "uMaterialShininess");
    PV_lightPositionUniform = gl.getUniformLocation(shaderProgramObject_PV, "uLightPosition");
    PV_lightKeyPressedUniform = gl.getUniformLocation(shaderProgramObject_PV, "uLightKeyPressed");
    
    // ========== PER-FRAGMENT LIGHTING SHADER PROGRAM ==========
    
    // Per-Fragment Vertex Shader
    var PF_vertexShaderSourceCode = 
    (
    "#version 300 es \n"+
    "precision highp float; \n"+
    "precision highp int; \n"+
    "in vec4 aPosition; \n"+ 
    "in vec3 aNormal; \n"+
    
    "uniform mat4 uMMatrix; \n"+
    "uniform mat4 uVMatrix; \n"+
    "uniform mat4 uPMatrix; \n"+
    
    "uniform vec4 uLightPosition; \n"+
    
    "out vec3 out_transformedNormal; \n"+
    "out vec3 out_lightDirection; \n"+
    "out vec3 out_viewerVector; \n"+
    
    "void main(void)\n"+
    "{\n"+
        "gl_Position = uPMatrix * uVMatrix * uMMatrix * aPosition; \n"+
        
        "vec4 eyeCoordinates = uVMatrix * uMMatrix * aPosition; \n"+
        "mat3 normalMatrix = mat3(uVMatrix * uMMatrix); \n"+
        "out_transformedNormal = (normalMatrix * aNormal); \n"+
        "out_lightDirection = (vec3(uLightPosition - eyeCoordinates)); \n"+
        "out_viewerVector = (-eyeCoordinates.xyz); \n"+
    "}\n"
    );
    
    var PF_vertexShaderObject = gl.createShader(gl.VERTEX_SHADER);
    gl.shaderSource(PF_vertexShaderObject, PF_vertexShaderSourceCode);
    gl.compileShader(PF_vertexShaderObject);
    
    if(gl.getShaderParameter(PF_vertexShaderObject, gl.COMPILE_STATUS) == false)
    {
        var error = gl.getShaderInfoLog(PF_vertexShaderObject);
        alert("Error | PF Vertex Shader Compilation Failed\n");
        console.log("Info | " + error + "\n");
        uninitialize();
    }
    else
    {
        console.log("Info | PF Vertex Shader Compilation Successful\n");
    }
    
    // Per-Fragment Fragment Shader
    var PF_fragmentShaderSourceCode = 
    (
    "#version 300 es \n"+
    "precision highp float; \n"+
    "out vec4 FragColor; \n"+ 
    
    "in vec3 out_transformedNormal; \n"+
    "in vec3 out_lightDirection; \n"+
    "in vec3 out_viewerVector; \n"+
    
    "uniform vec3 uLA; \n"+
    "uniform vec3 uLD; \n"+
    "uniform vec3 uLS; \n"+
    
    "uniform vec3 uKA; \n"+
    "uniform vec3 uKD; \n"+
    "uniform vec3 uKS; \n"+
    
    "uniform float uMaterialShininess; \n"+
    "uniform int uLightKeyPressed; \n"+
    
    "void main(void) \n"+
    "{ \n"+ 
        "vec3 phong_ads_light; \n"+
        
        "if (uLightKeyPressed == 2)\n"+
        "{\n"+
            "vec3 normalized_transformedNormal = normalize(out_transformedNormal); \n"+
            "vec3 normalized_lightDirection = normalize(out_lightDirection); \n"+
            "vec3 normalized_viewerVector = normalize(out_viewerVector); \n"+
            
            "vec3 ambientLight = uLA * uKA; \n"+
            "vec3 diffuseLight = uLD * uKD * max(dot(normalized_lightDirection, normalized_transformedNormal), 0.0); \n"+
            "vec3 reflectionVector = reflect(-normalized_lightDirection, normalized_transformedNormal); \n"+
            "vec3 specularLight = uLS * uKS * pow(max(dot(reflectionVector, normalized_viewerVector), 0.0), uMaterialShininess); \n"+
            
            "phong_ads_light = ambientLight + diffuseLight + specularLight; \n"+
            "FragColor = vec4(phong_ads_light, 1.0); \n" +
        "}\n"+
        "else\n"+
        "{\n"+
            "FragColor = vec4(1.0, 1.0, 1.0, 1.0); \n" +
        "}\n"+
    "} \n"
    );
    
    var PF_fragmentShaderObject = gl.createShader(gl.FRAGMENT_SHADER);
    gl.shaderSource(PF_fragmentShaderObject, PF_fragmentShaderSourceCode);
    gl.compileShader(PF_fragmentShaderObject);
    
    if(gl.getShaderParameter(PF_fragmentShaderObject, gl.COMPILE_STATUS) == false)
    {
        var error = gl.getShaderInfoLog(PF_fragmentShaderObject);
        alert("Error | PF Fragment Shader Compilation Failed\n");
        console.log("Info | " + error + "\n");
        uninitialize();
    }
    else
    {
        console.log("Info | PF Fragment Shader Compilation Successful\n");
    }
    
    // Per-Fragment Program
    shaderProgramObject_PF = gl.createProgram();
    gl.attachShader(shaderProgramObject_PF, PF_vertexShaderObject);
    gl.attachShader(shaderProgramObject_PF, PF_fragmentShaderObject);
    gl.bindAttribLocation(shaderProgramObject_PF, MyAttributes.AMC_ATTRIBUTE_POSITION, "aPosition");
    gl.bindAttribLocation(shaderProgramObject_PF, MyAttributes.AMC_ATTRIBUTE_NORMAL, "aNormal");
    gl.linkProgram(shaderProgramObject_PF);
    
    if(gl.getProgramParameter(shaderProgramObject_PF, gl.LINK_STATUS) == false)
    {
        var error = gl.getProgramInfoLog(shaderProgramObject_PF);
        alert("Error | PF Shader Program Linking Failed\n");
        console.log("Info | " + error + "\n");
        uninitialize();
    }
    else
    {
        console.log("Info | PF Shader Program Linking Successful\n");
    }
    
    // Get PF uniform locations
    PF_modelMatrixUniform = gl.getUniformLocation(shaderProgramObject_PF, "uMMatrix");
    PF_viewMatrixUniform = gl.getUniformLocation(shaderProgramObject_PF, "uVMatrix");
    PF_projectionMatrixUniform = gl.getUniformLocation(shaderProgramObject_PF, "uPMatrix");
    PF_laUniform = gl.getUniformLocation(shaderProgramObject_PF, "uLA");
    PF_ldUniform = gl.getUniformLocation(shaderProgramObject_PF, "uLD");
    PF_lsUniform = gl.getUniformLocation(shaderProgramObject_PF, "uLS");
    PF_kaUniform = gl.getUniformLocation(shaderProgramObject_PF, "uKA");
    PF_kdUniform = gl.getUniformLocation(shaderProgramObject_PF, "uKD");
    PF_ksUniform = gl.getUniformLocation(shaderProgramObject_PF, "uKS");
    PF_materialShininessUniform = gl.getUniformLocation(shaderProgramObject_PF, "uMaterialShininess");
    PF_lightPositionUniform = gl.getUniformLocation(shaderProgramObject_PF, "uLightPosition");
    PF_lightKeyPressedUniform = gl.getUniformLocation(shaderProgramObject_PF, "uLightKeyPressed");
    
    sphere = new Mesh();
	makeSphere(sphere, 1.0, 30, 30);
	sphere.prepareToDraw();

    // Depth Initialization
    gl.clearDepth(1.0);
    gl.enable(gl.DEPTH_TEST);
    gl.depthFunc(gl.LEQUAL);

    // gl_matrix_min.js use
    perspectiveProjectionMatrix = mat4.create();
    mat4.identity(perspectiveProjectionMatrix);

    gl.clearColor(0.0, 0.0, 0.0, 1.0);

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

function display()
{
    // Clear buffers
    gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);

    // Transformations
    var modelMatrix = mat4.create();
    var viewMatrix = mat4.create();
    var translationMatrix = mat4.create();

    // Create the Translation Matrix
    mat4.translate(translationMatrix, translationMatrix, [0.0, 0.0, -4.0]);
    mat4.copy(modelMatrix, translationMatrix);
    
    // Select shader and set uniforms based on lighting mode
    if(bPerVertexLight == true)
    {
        // Use Per-Vertex lighting shader
        gl.useProgram(shaderProgramObject_PV);
        
        // Set matrix uniforms
        gl.uniformMatrix4fv(PV_modelMatrixUniform, false, modelMatrix);
        gl.uniformMatrix4fv(PV_viewMatrixUniform, false, viewMatrix);
        gl.uniformMatrix4fv(PV_projectionMatrixUniform, false, perspectiveProjectionMatrix);
        
        // Set light uniforms
        gl.uniform4fv(PV_lightPositionUniform, lightPosition);
        gl.uniform3fv(PV_laUniform, lightAmbient);
        gl.uniform3fv(PV_ldUniform, lightDiffuse);
        gl.uniform3fv(PV_lsUniform, lightSpecular);
        
        // Set material uniforms
        gl.uniform3fv(PV_kdUniform, materialDiffuse);
        gl.uniform3fv(PV_kaUniform, materialAmbient);
        gl.uniform3fv(PV_ksUniform, materialSpecular);
        gl.uniform1f(PV_materialShininessUniform, materialShininess);
        
        // Enable lighting
        gl.uniform1i(PV_lightKeyPressedUniform, 1);
    }
    else if(bPerFragmentLight == true)
    {
        // Use Per-Fragment lighting shader
        gl.useProgram(shaderProgramObject_PF);
        
        // Set matrix uniforms
        gl.uniformMatrix4fv(PF_modelMatrixUniform, false, modelMatrix);
        gl.uniformMatrix4fv(PF_viewMatrixUniform, false, viewMatrix);
        gl.uniformMatrix4fv(PF_projectionMatrixUniform, false, perspectiveProjectionMatrix);
        
        // Set light uniforms
        gl.uniform4fv(PF_lightPositionUniform, lightPosition);
        gl.uniform3fv(PF_laUniform, lightAmbient);
        gl.uniform3fv(PF_ldUniform, lightDiffuse);
        gl.uniform3fv(PF_lsUniform, lightSpecular);
        
        // Set material uniforms
        gl.uniform3fv(PF_kdUniform, materialDiffuse);
        gl.uniform3fv(PF_kaUniform, materialAmbient);
        gl.uniform3fv(PF_ksUniform, materialSpecular);
        gl.uniform1f(PF_materialShininessUniform, materialShininess);
        
        // Enable lighting
        gl.uniform1i(PF_lightKeyPressedUniform, 2);
    }
    else
    {
        // No lighting - use default PV shader
        gl.useProgram(shaderProgramObject_PV);
        
        // Set matrix uniforms
        gl.uniformMatrix4fv(PV_modelMatrixUniform, false, modelMatrix);
        gl.uniformMatrix4fv(PV_viewMatrixUniform, false, viewMatrix);
        gl.uniformMatrix4fv(PV_projectionMatrixUniform, false, perspectiveProjectionMatrix);
        
        // Disable lighting
        gl.uniform1i(PV_lightKeyPressedUniform, 0);
    }
    
    // Bind the VAO before drawing
    gl.bindVertexArray(vao);
    
    // Draw the sphere
    sphere.draw();
    
    // Unbind VAO
    gl.bindVertexArray(null);

    // Un-use shader program
    gl.useProgram(null);

    // Update and continue animation loop
    update();
    requestAnimationFrame(display, canvas);
}

function update()
{
    // code
    
}

function uninitialize()
{
    // Restore fullscreen
    if(bFullscreen == true)
    {
        toggleFullScreen();
    }

    if (sphere)
    {
        sphere.deallocate();
        sphere = null;
    }

    // Free VBOs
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

    // Free VAO
    if(vao)
    {
        gl.deleteVertexArray(vao);
        vao = null;
    }
    
    // Cleanup Per-Vertex shader program
    if(shaderProgramObject_PV)
    {
        gl.useProgram(shaderProgramObject_PV);
        var shaderObjects = gl.getAttachedShaders(shaderProgramObject_PV);
        for(let i = 0; i < shaderObjects.length; i++)
        {
            gl.detachShader(shaderProgramObject_PV, shaderObjects[i]);
            gl.deleteShader(shaderObjects[i]);
            shaderObjects[i] = null;
        }
        gl.useProgram(null);
        gl.deleteProgram(shaderProgramObject_PV);
        shaderProgramObject_PV = null;
    }
    
    // Cleanup Per-Fragment shader program
    if(shaderProgramObject_PF)
    {
        gl.useProgram(shaderProgramObject_PF);
        var shaderObjects = gl.getAttachedShaders(shaderProgramObject_PF);
        for(let i = 0; i < shaderObjects.length; i++)
        {
            gl.detachShader(shaderProgramObject_PF, shaderObjects[i]);
            gl.deleteShader(shaderObjects[i]);
            shaderObjects[i] = null;
        }
        gl.useProgram(null);
        gl.deleteProgram(shaderProgramObject_PF);
        shaderProgramObject_PF = null;
    }
}

