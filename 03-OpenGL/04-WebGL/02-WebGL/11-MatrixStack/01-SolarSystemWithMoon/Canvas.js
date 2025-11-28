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

// Lights
var laUniform = 0;   // light ambient
var ldUniform = 0;
var lsUniform = 0;   // light specular
var lightPositionUniform = 0;
var lightKeyPressedUniform = 0;

// Materials
var kaUniform = 0;   // material ambient
var kdUniform = 0;   // material diffused
var ksUniform = 0;   // material specular
var materialShininessUniform = 0;

// Albedo PBR Superbible 7th edition
// Lights
var lightAmbient = [0.0, 0.0, 0.0];	// no light (vec3)
var lightDiffused = [1.0, 1.0, 1.0];	// white light (vec3)
var lightSpecular = [1.0, 1.0, 1.0];	// white light (vec3)
var lightPosition = [100.0, 100.0, 100.0, 1.0];	// x,y,z,w (vec4)

// Materials
var materialAmbient = [0.0, 0.0, 0.0];	// no light (vec3)
var materialDiffused = [1.0, 1.0, 1.0];	// white color of object (vec3)
var materialSpecular = [1.0, 1.0, 1.0];	// white (vec3)
var materialShininess = 50.0;

var bLight = false;

// Solar system related variables
var Earthyear = 0;
var Earthdate = 0;
var Moonyear = 0;
var Moondate = 0;

// Matrix stack for hierarchical transformations
var matrixStack = [];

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
        
        // D - Earth rotates on its axis (clockwise)
        case 68:
            Earthdate = (Earthdate + 6) % 360;
            break;
        
        // d - Earth rotates on its axis (counter-clockwise)
        case 100:
            Earthdate = (Earthdate - 6) % 360;
            break;
        
        // Y - Earth revolves around Sun (clockwise)
        case 89:
            Earthyear = (Earthyear + 3) % 360;
            break;
        
        // y - Earth revolves around Sun (counter-clockwise)
        case 121:
            Earthyear = (Earthyear - 3) % 360;
            break;
        
        // M - Moon rotates on its axis (clockwise)
        case 77:
            Moondate = (Moondate + 5) % 360;
            break;
        
        // m - Moon rotates on its axis (counter-clockwise)
        case 109:
            Moondate = (Moondate - 5) % 360;
            break;
        
        // N - Moon revolves around Earth (clockwise)
        case 78:
            Moonyear = (Moonyear + 2) % 360;
            break;
        
        // n - Moon revolves around Earth (counter-clockwise)
        case 110:
            Moonyear = (Moonyear - 2) % 360;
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

    // Vertex Shader - Per Fragment Lighting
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
    
    // Fragment Shader - Per Fragment Lighting
    var fragmentShaderSourceCode = 
    (
    "#version 300 es \n"+
    "precision highp float; \n" +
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

    "void main(void) \n" +
    "{ \n" + 

        "vec3 phong_ads_light; \n"+
        
        "if (uLightKeyPressed == 1)\n"+
        "{\n"+
    
            "vec3 normalized_transformedNormal = normalize(out_transformedNormal); \n"+
            "vec3 normalized_lightDirection = normalize(out_lightDirection); \n"+
            "vec3 normalized_viewerVector = normalize(out_viewerVector); \n"+

            "vec3 ambientLight = uLA * uKA; \n"+
            
            "vec3 diffuseLight = uLD * uKD * max(dot(normalized_lightDirection, normalized_transformedNormal), 0.0); \n"+
            
            "vec3 reflectionVector = reflect(-normalized_lightDirection, normalized_transformedNormal); \n"+
            
            "vec3 viewerVector = normalize(-normalized_transformedNormal); \n"+
            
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
    
    laUniform = gl.getUniformLocation(shaderProgramObject, "uLA");
    ldUniform = gl.getUniformLocation(shaderProgramObject, "uLD");
    lsUniform = gl.getUniformLocation(shaderProgramObject, "uLS");
    
    kaUniform = gl.getUniformLocation(shaderProgramObject, "uKA");
    kdUniform = gl.getUniformLocation(shaderProgramObject, "uKD");
    ksUniform = gl.getUniformLocation(shaderProgramObject, "uKS");
    materialShininessUniform = gl.getUniformLocation(shaderProgramObject, "uMaterialShininess");
    
    lightPositionUniform = gl.getUniformLocation(shaderProgramObject, "uLightPosition");
    lightKeyPressedUniform = gl.getUniformLocation(shaderProgramObject, "uLightKeyPressed");
    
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
    // code
    gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);

    gl.useProgram(shaderProgramObject);

    // transformations
    var modelMatrix = mat4.create();
    mat4.identity(modelMatrix);
    
    var viewMatrix = mat4.create();
    mat4.identity(viewMatrix);
    
    // Create view matrix (equivalent to gluLookAt)
    // eye position: (0, 0, 5), look at: (0, 0, 0), up: (0, 1, 0)
    mat4.lookAt(viewMatrix, [0.0, 0.0, 5.0], [0.0, 0.0, 0.0], [0.0, 1.0, 0.0]);
    
    // Set lighting uniforms
    if(bLight == true)
    {
        gl.uniform4fv(lightPositionUniform, lightPosition);
        gl.uniform3fv(laUniform, lightAmbient);
        gl.uniform3fv(ldUniform, lightDiffused);
        gl.uniform3fv(lsUniform, lightSpecular);
        
        gl.uniform3fv(kdUniform, materialDiffused);
        gl.uniform3fv(kaUniform, materialAmbient);
        gl.uniform3fv(ksUniform, materialSpecular);
        gl.uniform1f(materialShininessUniform, materialShininess);
        
        gl.uniform1i(lightKeyPressedUniform, 1);
    }
    else
    {
        gl.uniform1i(lightKeyPressedUniform, 0);
    }

    // Bind the sphere VAO before drawing
    gl.bindVertexArray(sphere.vertexArrayObject);

    // *** SUN ***
    // Push current matrix onto stack
    matrixStack.push(mat4.clone(modelMatrix));
    
    // Rotate to adjust poles of the sphere
    mat4.rotateX(modelMatrix, modelMatrix, 90.0 * Math.PI / 180.0);
    
    // Set sun material (yellow)
    var sunMaterialDiffuse = [1.0, 1.0, 0.0];
    gl.uniform3fv(kdUniform, sunMaterialDiffuse);
    
    // Draw sun (scale by 0.75)
    var sunScaleMatrix = mat4.create();
    mat4.copy(sunScaleMatrix, modelMatrix);
    mat4.scale(sunScaleMatrix, sunScaleMatrix, [0.75, 0.75, 0.75]);
    
    gl.uniformMatrix4fv(modelMatrixUniform, false, sunScaleMatrix);
    gl.uniformMatrix4fv(viewMatrixUniform, false, viewMatrix);
    gl.uniformMatrix4fv(projectionMatrixUniform, false, perspectiveProjectionMatrix);
    sphere.draw();
    
    // Pop matrix from stack
    modelMatrix = matrixStack.pop();
    
    // *** EARTH ***
    // Push current matrix onto stack
    matrixStack.push(mat4.clone(modelMatrix));
    
    // Apply Earth's revolution around sun
    mat4.rotateY(modelMatrix, modelMatrix, Earthyear * Math.PI / 180.0);
    
    // Translate Earth away from sun
    mat4.translate(modelMatrix, modelMatrix, [1.5, 0.0, 0.0]);
    
    // Adjust poles
    mat4.rotateX(modelMatrix, modelMatrix, 90.0 * Math.PI / 180.0);
    
    // Apply Earth's rotation on its axis
    mat4.rotateZ(modelMatrix, modelMatrix, Earthdate * Math.PI / 180.0);
    
    // Set earth material (blue)
    var earthMaterialDiffuse = [0.4, 0.7, 1.0];
    gl.uniform3fv(kdUniform, earthMaterialDiffuse);
    
    // Draw earth (scale by 0.2)
    var earthScaleMatrix = mat4.create();
    mat4.copy(earthScaleMatrix, modelMatrix);
    mat4.scale(earthScaleMatrix, earthScaleMatrix, [0.2, 0.2, 0.2]);
    
    gl.uniformMatrix4fv(modelMatrixUniform, false, earthScaleMatrix);
    gl.uniformMatrix4fv(viewMatrixUniform, false, viewMatrix);
    gl.uniformMatrix4fv(projectionMatrixUniform, false, perspectiveProjectionMatrix);
    sphere.draw();
    
    // *** MOON ***
    // Push Earth's matrix onto stack (for moon relative to earth)
    matrixStack.push(mat4.clone(modelMatrix));
    
    // Apply Moon's revolution around Earth
    mat4.rotateZ(modelMatrix, modelMatrix, Moonyear * Math.PI / 180.0);
    
    // Translate Moon away from Earth
    mat4.translate(modelMatrix, modelMatrix, [0.5, 0.0, 0.0]);
    
    // Adjust poles
    mat4.rotateZ(modelMatrix, modelMatrix, 90.0 * Math.PI / 180.0);
    
    // Apply Moon's rotation on its axis
    mat4.rotateZ(modelMatrix, modelMatrix, Moondate * Math.PI / 180.0);
    
    // Set moon material (light gray)
    var moonMaterialDiffuse = [0.9, 0.9, 0.85];
    gl.uniform3fv(kdUniform, moonMaterialDiffuse);
    
    // Draw moon (scale by 0.1)
    var moonScaleMatrix = mat4.create();
    mat4.copy(moonScaleMatrix, modelMatrix);
    mat4.scale(moonScaleMatrix, moonScaleMatrix, [0.1, 0.1, 0.1]);
    
    gl.uniformMatrix4fv(modelMatrixUniform, false, moonScaleMatrix);
    gl.uniformMatrix4fv(viewMatrixUniform, false, viewMatrix);
    gl.uniformMatrix4fv(projectionMatrixUniform, false, perspectiveProjectionMatrix);
    sphere.draw();
    
    // Pop matrix from stack (restore to Earth's matrix)
    modelMatrix = matrixStack.pop();
    
    // Pop matrix from stack (restore to original)
    modelMatrix = matrixStack.pop();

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

