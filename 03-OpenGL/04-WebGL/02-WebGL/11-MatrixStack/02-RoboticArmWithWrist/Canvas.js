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

// Robotic arm related variables
var shoulder = 0;
var elbow = 0;
var palm = 0;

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
        
        // S - Rotate shoulder clockwise
        case 83:
            shoulder = (shoulder + 3) % 360;
            break;
        
        // s - Rotate shoulder counter-clockwise
        case 115:
            shoulder = (shoulder - 3) % 360;
            break;
        
        // E - Rotate elbow clockwise
        case 69:
            elbow = (elbow + 3) % 360;
            break;
        
        // e - Rotate elbow counter-clockwise
        case 101:
            elbow = (elbow - 3) % 360;
            break;
        
        // P - Rotate palm/wrist clockwise
        case 80:
            palm = (palm + 3) % 360;
            break;
        
        // p - Rotate palm/wrist counter-clockwise
        case 112:
            palm = (palm - 3) % 360;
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
	makeSphere(sphere, 0.5, 90, 90);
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

    // Set brown material for robotic arm
    var brownMaterialDiffuse = [0.5, 0.35, 0.05];
    
    // Set lighting uniforms
    if(bLight == true)
    {
        gl.uniform4fv(lightPositionUniform, lightPosition);
        gl.uniform3fv(laUniform, lightAmbient);
        gl.uniform3fv(ldUniform, lightDiffused);
        gl.uniform3fv(lsUniform, lightSpecular);
        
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

    // Create base matrices
    var modelMatrix = mat4.create();
    mat4.identity(modelMatrix);
    
    var viewMatrix = mat4.create();
    mat4.identity(viewMatrix);

    // Do basic translation - go behind by 7
    mat4.translate(modelMatrix, modelMatrix, [-2.0, 0.0, -7.0]);

    // Push base matrix onto stack
    matrixStack.push(mat4.clone(modelMatrix));

    // *** ARM (Upper Arm) ***
    // Z axis rotation for shoulder
    mat4.rotateZ(modelMatrix, modelMatrix, shoulder * Math.PI / 180.0);

    // Translate to x
    mat4.translate(modelMatrix, modelMatrix, [1.0, 0.0, 0.0]);

    // Push matrix for forearm (save arm state)
    matrixStack.push(mat4.clone(modelMatrix));

    // Scale along x, y, z for arm
    var armFinalMatrix = mat4.create();
    mat4.copy(armFinalMatrix, modelMatrix);
    mat4.scale(armFinalMatrix, armFinalMatrix, [1.05, 0.3, 0.5]);

    // Set brown color
    gl.uniform3fv(kdUniform, brownMaterialDiffuse);

    // Draw arm sphere
    gl.uniformMatrix4fv(modelMatrixUniform, false, armFinalMatrix);
    gl.uniformMatrix4fv(viewMatrixUniform, false, viewMatrix);
    gl.uniformMatrix4fv(projectionMatrixUniform, false, perspectiveProjectionMatrix);
    sphere.draw();

    // Pop matrix to restore arm state
    modelMatrix = matrixStack.pop();

    // *** FOREARM ***
    // Go ahead on x axis
    mat4.translate(modelMatrix, modelMatrix, [0.5, 0.0, 0.0]);

    // Z axis rotation for elbow
    mat4.rotateZ(modelMatrix, modelMatrix, elbow * Math.PI / 180.0);

    // Go ahead on x axis
    mat4.translate(modelMatrix, modelMatrix, [0.5, 0.0, 0.0]);

    // Push matrix for palm (save forearm state)
    matrixStack.push(mat4.clone(modelMatrix));

    // Scale along x, y, z for forearm
    var forearmFinalMatrix = mat4.create();
    mat4.copy(forearmFinalMatrix, modelMatrix);
    mat4.scale(forearmFinalMatrix, forearmFinalMatrix, [1.05, 0.3, 0.5]);

    // Draw forearm sphere
    gl.uniformMatrix4fv(modelMatrixUniform, false, forearmFinalMatrix);
    gl.uniformMatrix4fv(viewMatrixUniform, false, viewMatrix);
    gl.uniformMatrix4fv(projectionMatrixUniform, false, perspectiveProjectionMatrix);
    sphere.draw();

    // Pop matrix to restore forearm state
    modelMatrix = matrixStack.pop();

    // *** PALM (Wrist) ***
    // Translate
    mat4.translate(modelMatrix, modelMatrix, [0.5, 0.0, 0.0]);

    // Z axis rotation for palm
    mat4.rotateZ(modelMatrix, modelMatrix, palm * Math.PI / 180.0);

    // Go ahead on x axis
    mat4.translate(modelMatrix, modelMatrix, [0.1, 0.0, 0.0]);

    // Push matrix for fingers (save palm state)
    matrixStack.push(mat4.clone(modelMatrix));

    // Draw palm sphere (0.3 radius)
    var palmFinalMatrix = mat4.create();
    mat4.copy(palmFinalMatrix, modelMatrix);
    mat4.scale(palmFinalMatrix, palmFinalMatrix, [0.3, 0.3, 0.3]);
    
    gl.uniformMatrix4fv(modelMatrixUniform, false, palmFinalMatrix);
    gl.uniformMatrix4fv(viewMatrixUniform, false, viewMatrix);
    gl.uniformMatrix4fv(projectionMatrixUniform, false, perspectiveProjectionMatrix);
    sphere.draw();

    // Pop matrix to restore palm state
    modelMatrix = matrixStack.pop();

    // *** FINGERS ***

    // Thumb
    matrixStack.push(mat4.clone(modelMatrix));
    mat4.translate(modelMatrix, modelMatrix, [0.0, 0.25, 0.0]);
    mat4.rotateZ(modelMatrix, modelMatrix, 80.0 * Math.PI / 180.0);
    var thumbFinalMatrix = mat4.create();
    mat4.copy(thumbFinalMatrix, modelMatrix);
    mat4.scale(thumbFinalMatrix, thumbFinalMatrix, [0.165, 0.09, 0.15]);
    gl.uniformMatrix4fv(modelMatrixUniform, false, thumbFinalMatrix);
    gl.uniformMatrix4fv(viewMatrixUniform, false, viewMatrix);
    gl.uniformMatrix4fv(projectionMatrixUniform, false, perspectiveProjectionMatrix);
    sphere.draw();
    modelMatrix = matrixStack.pop();

    // Index finger (2nd)
    matrixStack.push(mat4.clone(modelMatrix));
    mat4.translate(modelMatrix, modelMatrix, [0.2, 0.15, 0.0]);
    var indexFinalMatrix = mat4.create();
    mat4.copy(indexFinalMatrix, modelMatrix);
    mat4.scale(indexFinalMatrix, indexFinalMatrix, [0.2, 0.08, 0.2]);
    gl.uniformMatrix4fv(modelMatrixUniform, false, indexFinalMatrix);
    gl.uniformMatrix4fv(viewMatrixUniform, false, viewMatrix);
    gl.uniformMatrix4fv(projectionMatrixUniform, false, perspectiveProjectionMatrix);
    sphere.draw();
    modelMatrix = matrixStack.pop();

    // Middle finger (3rd)
    matrixStack.push(mat4.clone(modelMatrix));
    mat4.translate(modelMatrix, modelMatrix, [0.3, 0.05, 0.0]);
    var middleFinalMatrix = mat4.create();
    mat4.copy(middleFinalMatrix, modelMatrix);
    mat4.scale(middleFinalMatrix, middleFinalMatrix, [0.32, 0.08, 0.2]);
    gl.uniformMatrix4fv(modelMatrixUniform, false, middleFinalMatrix);
    gl.uniformMatrix4fv(viewMatrixUniform, false, viewMatrix);
    gl.uniformMatrix4fv(projectionMatrixUniform, false, perspectiveProjectionMatrix);
    sphere.draw();
    modelMatrix = matrixStack.pop();

    // Ring finger (4th)
    matrixStack.push(mat4.clone(modelMatrix));
    mat4.translate(modelMatrix, modelMatrix, [0.25, -0.05, 0.0]);
    var ringFinalMatrix = mat4.create();
    mat4.copy(ringFinalMatrix, modelMatrix);
    mat4.scale(ringFinalMatrix, ringFinalMatrix, [0.26, 0.08, 0.2]);
    gl.uniformMatrix4fv(modelMatrixUniform, false, ringFinalMatrix);
    gl.uniformMatrix4fv(viewMatrixUniform, false, viewMatrix);
    gl.uniformMatrix4fv(projectionMatrixUniform, false, perspectiveProjectionMatrix);
    sphere.draw();
    modelMatrix = matrixStack.pop();

    // Pinky finger (5th)
    matrixStack.push(mat4.clone(modelMatrix));
    mat4.translate(modelMatrix, modelMatrix, [0.15, -0.15, 0.0]);
    var pinkyFinalMatrix = mat4.create();
    mat4.copy(pinkyFinalMatrix, modelMatrix);
    mat4.scale(pinkyFinalMatrix, pinkyFinalMatrix, [0.2, 0.06, 0.2]);
    gl.uniformMatrix4fv(modelMatrixUniform, false, pinkyFinalMatrix);
    gl.uniformMatrix4fv(viewMatrixUniform, false, viewMatrix);
    gl.uniformMatrix4fv(projectionMatrixUniform, false, perspectiveProjectionMatrix);
    sphere.draw();
    modelMatrix = matrixStack.pop();

    // Pop base matrix from stack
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

