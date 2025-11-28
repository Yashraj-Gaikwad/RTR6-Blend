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
	makeSphere(sphere, 1.0, 90, 90);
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
    var viewMatrix = mat4.create();

    var translationMatrix = mat4.create();

    // 1. Create the Translation Matrix
    mat4.translate(translationMatrix, translationMatrix, [0.0, 0.0, -4.0]);
    
    // Use translation only (no rotation)
    mat4.copy(modelMatrix, translationMatrix);
    
    gl.uniformMatrix4fv(modelMatrixUniform, false, modelMatrix);
    gl.uniformMatrix4fv(viewMatrixUniform, false, viewMatrix);
    
    gl.uniformMatrix4fv(projectionMatrixUniform, false, perspectiveProjectionMatrix);
    
    if(bLight == true)
    {
        // Lights 0
        gl.uniform4fv(lightPositionUniform0, lightPosition0);
        gl.uniform3fv(laUniform0, lightAmbient0);
        gl.uniform3fv(ldUniform0, lightDiffuse0);
        gl.uniform3fv(lsUniform0, lightSpecular0);
        
        // Lights 1
        gl.uniform4fv(lightPositionUniform1, lightPosition1);
        gl.uniform3fv(laUniform1, lightAmbient1);
        gl.uniform3fv(ldUniform1, lightDiffuse1);
        gl.uniform3fv(lsUniform1, lightSpecular1);
        
        // Lights 2
        gl.uniform4fv(lightPositionUniform2, lightPosition2);
        gl.uniform3fv(laUniform2, lightAmbient2);
        gl.uniform3fv(ldUniform2, lightDiffuse2);
        gl.uniform3fv(lsUniform2, lightSpecular2);
        
        // Material properties
        gl.uniform3fv(kaUniform, materialAmbient);
        gl.uniform3fv(kdUniform, materialDiffuse);
        gl.uniform3fv(ksUniform, materialSpecular);
        gl.uniform1f(materialShininessUniform, materialShininess);
        
        gl.uniform1i(lightKeyPressedUniform, 1);
    }
    else
    {
        // no light in shader
        gl.uniform1i(lightKeyPressedUniform, 0);
    }
            
    // Bind the VAO before drawing
    gl.bindVertexArray(vao);
    
    // Draw the vertex arrays
    sphere.draw();
    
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
    // Update angles
    lightAngle0 += 0.5;
    if(lightAngle0 >= 360.0)
    {
        lightAngle0 -= 360.0;
    }
    
    lightAngle1 += 0.5;
    if(lightAngle1 >= 360.0)
    {
        lightAngle1 -= 360.0;
    }
    
    lightAngle2 += 0.5;
    if(lightAngle2 >= 360.0)
    {
        lightAngle2 -= 360.0;
    }
    
    // Calculate light positions based on angles
    // --- Red Light Rotation (around X-axis) ---
    var radius0 = 100.0;
    var angleRad0 = lightAngle0 * Math.PI / 180.0;
    lightPosition0[0] = 0.0;                           // X remains constant
    lightPosition0[1] = radius0 * Math.cos(angleRad0); // Y
    lightPosition0[2] = radius0 * Math.sin(angleRad0); // Z

    // --- Green Light Rotation (around Y-axis) ---
    var radius1 = 100.0;
    var angleRad1 = lightAngle1 * Math.PI / 180.0;
    lightPosition1[0] = radius1 * Math.cos(angleRad1); // X
    lightPosition1[1] = 0.0;                           // Y remains constant
    lightPosition1[2] = radius1 * Math.sin(angleRad1); // Z

    // --- Blue Light Rotation (around Z-axis) ---
    var radius2 = 100.0;
    var angleRad2 = lightAngle2 * Math.PI / 180.0;
    lightPosition2[0] = radius2 * Math.cos(angleRad2); // X
    lightPosition2[1] = radius2 * Math.sin(angleRad2); // Y
    lightPosition2[2] = 0.0;                           // Z remains constant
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

