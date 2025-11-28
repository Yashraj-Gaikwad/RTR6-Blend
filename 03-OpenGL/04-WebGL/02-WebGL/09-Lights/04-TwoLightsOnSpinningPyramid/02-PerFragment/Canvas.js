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
    AMC_ATTRIBUTE_NORMAL:1
};

// var = automatic type inference
var shaderProgramObject = null;

var modelMatrixUniform = 0;
var viewMatrixUniform = 0;
var projectionMatrixUniform = 0;

var vao = null;
var vbo = null;
var vbo_normal = null;

// Lighting uniforms for two lights
var laUniform = [0, 0];   // light ambient
var ldUniform = [0, 0];   // light diffused
var lsUniform = [0, 0];   // light specular
var lightPositionUniform = [0, 0];

// Material uniforms
var kaUniform = 0;   // material ambient
var kdUniform = 0;   // material diffused
var ksUniform = 0;   // material specular
var materialShininessUniform = 0;

var lightKeyPressedUniform = 0;

// Two lights
var light = [
    {
        ambient: [0.0, 0.0, 0.0],
        diffuse: [1.0, 0.0, 0.0],   // red light
        specular: [1.0, 0.0, 0.0],  // red light
        position: [-2.0, 0.0, 0.0, 1.0]  // left side
    },
    {
        ambient: [0.0, 0.0, 0.0],
        diffuse: [0.0, 0.0, 1.0],   // blue light
        specular: [0.0, 0.0, 1.0],  // blue light
        position: [2.0, 0.0, 0.0, 1.0]   // right side
    }
];

// Material properties
var materialAmbient = [0.0, 0.0, 0.0];   // black
var materialDiffused = [1.0, 1.0, 1.0];  // white
var materialSpecular = [1.0, 1.0, 1.0];  // white
var materialShininess = 50.0;

var bLight = false;

// Rotation angles
var anglePyramid = 0.0;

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

    // Vertex Shader - Two Lights Per Vertex Phong ADS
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
    
    "uniform vec3 uLA[2]; \n"+
    "uniform vec3 uLD[2]; \n"+
    "uniform vec3 uLS[2]; \n"+
    "uniform vec4 uLightPosition[2]; \n"+
    
    "uniform vec3 uKA; \n"+
    "uniform vec3 uKD; \n"+
    "uniform vec3 uKS; \n"+
    "uniform float uMaterialShininess; \n"+
    
    "uniform int uLightKeyPressed; \n"+
    
    "out vec3 out_transformedNormal; \n"+
    "out vec3 out_lightDirection[2]; \n"+
    "out vec3 out_viewerVector; \n"+
    
    "void main(void)\n"+
    "{\n"+
        "gl_Position = uPMatrix * uVMatrix * uMMatrix * aPosition; \n"+
        
        "if (uLightKeyPressed == 1)\n"+
        "{\n"+
            "vec4 eyeCoordinates = uVMatrix * uMMatrix * aPosition; \n"+
            "mat3 normalMatrix = mat3(uVMatrix * uMMatrix); \n"+
            "out_transformedNormal = (normalMatrix * aNormal); \n"+
            "out_viewerVector = (-eyeCoordinates.xyz); \n"+
            
            "out_lightDirection[0] = (vec3(uLightPosition[0] - eyeCoordinates)); \n"+
            "out_lightDirection[1] = (vec3(uLightPosition[1] - eyeCoordinates)); \n"+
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
    
    // Fragment Shader - Two Lights Per Vertex Phong ADS
    var fragmentShaderSourceCode = 
    (
    "#version 300 es \n"+
    "precision highp float; \n" +
    
    "precision highp int; \n" +
        "out vec4 Fragcolor; \n" +
        
        "in vec3 out_transformedNormal; \n"+
        "in vec3 out_lightDirection[2]; \n"+
        "in vec3 out_viewerVector; \n"+

        "uniform vec3 uLA[2]; \n"+
        "uniform vec3 uLD[2]; \n"+
        "uniform vec3 uLS[2]; \n"+

        "uniform vec3 uKA; \n"+
        "uniform vec3 uKD; \n"+
        "uniform vec3 uKS; \n"+

        "uniform float uMaterialShininess; \n"+
        "uniform highp int uLightKeyPressed; \n"+

        "void main(void) \n" +
        "{ \n" +
            "vec3 phong_ads_light; \n"+
            "vec3 ambientLight[2]; \n"+
            "vec3 diffuseLight[2]; \n"+
            "vec3 reflectionVector[2]; \n"+
            "vec3 specularLight[2]; \n"+
            "vec3 normalized_lightDirection[2]; \n"+
            
            "if (uLightKeyPressed == 1)\n"+
            "{"+
                "vec3 normalized_transformedNormal = normalize(out_transformedNormal); \n"+
                "vec3 normalized_viewerVector = normalize(out_viewerVector); \n"+
                
                "phong_ads_light = vec3(0.0, 0.0, 0.0); \n"+

                "for(int i = 0; i < 2; i++) \n"+
                "{"+
                    "normalized_lightDirection[i] = normalize(out_lightDirection[i]); \n"+
                    "ambientLight[i] = uLA[i] * uKA; \n"+
                    "diffuseLight[i] = uLD[i] * uKD * max(dot(normalized_lightDirection[i], normalized_transformedNormal), 0.0); \n"+
                    "reflectionVector[i] = reflect(-normalized_lightDirection[i], normalized_transformedNormal); \n"+
                    "specularLight[i] = uLS[i] * uKS * pow(max(dot(reflectionVector[i], normalized_viewerVector), 0.0), uMaterialShininess); \n"+
                    "phong_ads_light = phong_ads_light + ambientLight[i] + diffuseLight[i] + specularLight[i]; \n"+
                "}"+
                "Fragcolor = vec4(phong_ads_light, 1.0f); \n" +
            "}"+
            "else\n"+
            "{"+
                "Fragcolor = vec4(1.0f, 1.0f, 1.0f, 1.0f); \n" +
            "}"+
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
    
    lightKeyPressedUniform = gl.getUniformLocation(shaderProgramObject, "uLightKeyPressed");
    
    laUniform[0] = gl.getUniformLocation(shaderProgramObject, "uLA[0]");
    ldUniform[0] = gl.getUniformLocation(shaderProgramObject, "uLD[0]");
    lsUniform[0] = gl.getUniformLocation(shaderProgramObject, "uLS[0]");
    lightPositionUniform[0] = gl.getUniformLocation(shaderProgramObject, "uLightPosition[0]");
    
    laUniform[1] = gl.getUniformLocation(shaderProgramObject, "uLA[1]");
    ldUniform[1] = gl.getUniformLocation(shaderProgramObject, "uLD[1]");
    lsUniform[1] = gl.getUniformLocation(shaderProgramObject, "uLS[1]");
    lightPositionUniform[1] = gl.getUniformLocation(shaderProgramObject, "uLightPosition[1]");
    
    kdUniform = gl.getUniformLocation(shaderProgramObject, "uKD");
    kaUniform = gl.getUniformLocation(shaderProgramObject, "uKA");
    ksUniform = gl.getUniformLocation(shaderProgramObject, "uKS");
    materialShininessUniform = gl.getUniformLocation(shaderProgramObject, "uMaterialShininess");
    
    var pyramid_position = new Float32Array ([
                                                // Front Face
										0.0, 1.0, 0.0,	
										-1.0, -1.0, 1.0,
										1.0, -1.0, 1.0,
										
										// Right Face
										0.0, 1.0, 0.0,
										1.0, -1.0, 1.0,
										1.0, -1.0, -1.0,
										
										// Back Face
										0.0, 1.0, 0.0,
										1.0, -1.0, -1.0,
										-1.0, -1.0, -1.0,
										
										// Left Face
										0.0, 1.0, 0.0,
										-1.0, -1.0, -1.0,
										-1.0, -1.0, 1.0
                                    ]);
    
    var pyramid_normal = new Float32Array ([
                                                // front
        0.000000, 0.447214,  0.894427, // front-top
        0.000000, 0.447214,  0.894427, // front-left
        0.000000, 0.447214,  0.894427, // front-right
                                
        // right			    
        0.894427, 0.447214,  0.000000, // right-top
        0.894427, 0.447214,  0.000000, // right-left
        0.894427, 0.447214,  0.000000, // right-right

        // back
        0.000000, 0.447214, -0.894427, // back-top
        0.000000, 0.447214, -0.894427, // back-left
        0.000000, 0.447214, -0.894427, // back-right

        // left
        -0.894427, 0.447214,  0.000000, // left-top
        -0.894427, 0.447214,  0.000000, // left-left
        -0.894427, 0.447214,  0.000000, // left-right
                                    ]);
    
    vao = gl.createVertexArray();

    gl.bindVertexArray(vao);

    vbo = gl.createBuffer();

    gl.bindBuffer(gl.ARRAY_BUFFER, vbo);

    gl.bufferData(gl.ARRAY_BUFFER, pyramid_position, gl.STATIC_DRAW);

    gl.vertexAttribPointer(MyAttributes.AMC_ATTRIBUTE_POSITION, 3, gl.FLOAT, false, 0, 0);

    gl.enableVertexAttribArray(MyAttributes.AMC_ATTRIBUTE_POSITION);

    gl.bindBuffer(gl.ARRAY_BUFFER, null);

    vbo_normal = gl.createBuffer();

    gl.bindBuffer(gl.ARRAY_BUFFER, vbo_normal);

    gl.bufferData(gl.ARRAY_BUFFER, pyramid_normal, gl.STATIC_DRAW);

    gl.vertexAttribPointer(MyAttributes.AMC_ATTRIBUTE_NORMAL, 3, gl.FLOAT, false, 0, 0);

    gl.enableVertexAttribArray(MyAttributes.AMC_ATTRIBUTE_NORMAL);

    gl.bindBuffer(gl.ARRAY_BUFFER, null);


    gl.bindVertexArray(null);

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
    var rotationMatrix = mat4.create();
    var translationMatrix = mat4.create();

    // 1. Create the Translation Matrix
    mat4.translate(translationMatrix, translationMatrix, [0.0, 0.0, -4.0]);
    
    // 2. Create the Rotation Matrix (angle in radians, rotate around Y-axis)
    mat4.rotate(rotationMatrix, rotationMatrix, anglePyramid, [0.0, 1.0, 0.0]);
	
    // 3. Combine transformations: modelMatrix = translation * rotation
    mat4.multiply(modelMatrix, translationMatrix, rotationMatrix);
    
    gl.uniformMatrix4fv(modelMatrixUniform, false, modelMatrix);
    gl.uniformMatrix4fv(viewMatrixUniform, false, viewMatrix);
    gl.uniformMatrix4fv(projectionMatrixUniform, false, perspectiveProjectionMatrix);
    
    if(bLight == true)
    {
        // Set light 0 (red light)
        gl.uniform4fv(lightPositionUniform[0], light[0].position);
        gl.uniform3fv(laUniform[0], light[0].ambient);
        gl.uniform3fv(ldUniform[0], light[0].diffuse);
        gl.uniform3fv(lsUniform[0], light[0].specular);
        
        // Set light 1 (blue light)
        gl.uniform4fv(lightPositionUniform[1], light[1].position);
        gl.uniform3fv(laUniform[1], light[1].ambient);
        gl.uniform3fv(ldUniform[1], light[1].diffuse);
        gl.uniform3fv(lsUniform[1], light[1].specular);
        
        // Set material properties
        gl.uniform3fv(kdUniform, materialDiffused);
        gl.uniform3fv(kaUniform, materialAmbient);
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
    gl.drawArrays(gl.TRIANGLES, 0, 12);
    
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
    anglePyramid = anglePyramid + 0.01;
	if(anglePyramid >= 360.0)
	{
		anglePyramid -= 360.0;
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

