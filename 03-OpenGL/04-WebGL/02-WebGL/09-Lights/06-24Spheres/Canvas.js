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

// Lights
var lightAmbient = [0.0, 0.0, 0.0];	// no light (vec3)
var lightDiffuse = [1.0, 1.0, 1.0];	// white light (vec3)
var lightSpecular = [1.0, 1.0, 1.0];	// white light (vec3)
var lightPosition = [0.0, 0.0, 100.0, 1.0];	// x,y,z,w (vec4)

// Light rotation angles
var angleForXRotation = 0.0;
var angleForYRotation = 0.0;
var angleForZRotation = 0.0;
var keyPressed = 0;  // 0=no rotation, 1=X-axis, 2=Y-axis, 3=Z-axis
var radius = 100.0;

// 24 Materials array (Superbible 7th edition)
var materials = [
    // Column 1: Emerald, Jade, Obsidian, Pearl, Ruby, Turquoise
    {Ka: [0.0215, 0.1745, 0.0215], Kd: [0.07568, 0.61424, 0.07568], Ks: [0.633, 0.727811, 0.633], shininess: 0.6 * 128},
    {Ka: [0.135, 0.2225, 0.1575], Kd: [0.54, 0.89, 0.63], Ks: [0.316228, 0.316228, 0.316228], shininess: 0.1 * 128},
    {Ka: [0.05375, 0.05, 0.06625], Kd: [0.18275, 0.17, 0.22525], Ks: [0.332741, 0.328634, 0.346435], shininess: 0.3 * 128},
    {Ka: [0.25, 0.20725, 0.20725], Kd: [1.0, 0.829, 0.829], Ks: [0.296648, 0.296648, 0.296648], shininess: 0.088 * 128},
    {Ka: [0.1745, 0.01175, 0.01175], Kd: [0.61424, 0.04136, 0.04136], Ks: [0.727811, 0.626959, 0.626959], shininess: 0.6 * 128},
    {Ka: [0.1, 0.18725, 0.1745], Kd: [0.396, 0.74151, 0.69102], Ks: [0.297254, 0.30829, 0.306678], shininess: 0.1 * 128},
    
    // Column 2: Brass, Bronze, Chrome, Copper, Gold, Silver
    {Ka: [0.329412, 0.223529, 0.027451], Kd: [0.780392, 0.568627, 0.113725], Ks: [0.992157, 0.941176, 0.807843], shininess: 0.21794872 * 128},
    {Ka: [0.2125, 0.1275, 0.054], Kd: [0.714, 0.4284, 0.18144], Ks: [0.393548, 0.271906, 0.166721], shininess: 0.2 * 128},
    {Ka: [0.25, 0.25, 0.25], Kd: [0.4, 0.4, 0.4], Ks: [0.774597, 0.774597, 0.774597], shininess: 0.6 * 128},
    {Ka: [0.19125, 0.0735, 0.0225], Kd: [0.7038, 0.27048, 0.0828], Ks: [0.256777, 0.137622, 0.086014], shininess: 0.1 * 128},
    {Ka: [0.24725, 0.1995, 0.0745], Kd: [0.75164, 0.60648, 0.22648], Ks: [0.628281, 0.555802, 0.366065], shininess: 0.4 * 128},
    {Ka: [0.19225, 0.19225, 0.19225], Kd: [0.50754, 0.50754, 0.50754], Ks: [0.508273, 0.508273, 0.508273], shininess: 0.4 * 128},
    
    // Column 3: Black plastic, Cyan plastic, Green plastic, Red plastic, White plastic, Yellow plastic
    {Ka: [0.0, 0.0, 0.0], Kd: [0.01, 0.01, 0.01], Ks: [0.50, 0.50, 0.50], shininess: 0.25 * 128},
    {Ka: [0.0, 0.1, 0.06], Kd: [0.0, 0.50980392, 0.50980392], Ks: [0.50196078, 0.50196078, 0.50196078], shininess: 0.25 * 128},
    {Ka: [0.0, 0.0, 0.0], Kd: [0.1, 0.35, 0.1], Ks: [0.45, 0.55, 0.45], shininess: 0.25 * 128},
    {Ka: [0.0, 0.0, 0.0], Kd: [0.5, 0.0, 0.0], Ks: [0.7, 0.6, 0.6], shininess: 0.25 * 128},
    {Ka: [0.0, 0.0, 0.0], Kd: [0.55, 0.55, 0.55], Ks: [0.70, 0.70, 0.70], shininess: 0.25 * 128},
    {Ka: [0.0, 0.0, 0.0], Kd: [0.5, 0.5, 0.0], Ks: [0.60, 0.60, 0.50], shininess: 0.25 * 128},
    
    // Column 4: Black rubber, Cyan rubber, Green rubber, Red rubber, White rubber, Yellow rubber
    {Ka: [0.02, 0.02, 0.02], Kd: [0.01, 0.01, 0.01], Ks: [0.4, 0.4, 0.4], shininess: 0.078125 * 128},
    {Ka: [0.0, 0.05, 0.05], Kd: [0.4, 0.5, 0.5], Ks: [0.04, 0.7, 0.7], shininess: 0.078125 * 128},
    {Ka: [0.0, 0.05, 0.0], Kd: [0.4, 0.5, 0.4], Ks: [0.04, 0.7, 0.04], shininess: 0.078125 * 128},
    {Ka: [0.05, 0.0, 0.0], Kd: [0.5, 0.4, 0.4], Ks: [0.7, 0.04, 0.04], shininess: 0.078125 * 128},
    {Ka: [0.05, 0.05, 0.05], Kd: [0.5, 0.5, 0.5], Ks: [0.7, 0.7, 0.7], shininess: 0.078125 * 128},
    {Ka: [0.05, 0.05, 0.0], Kd: [0.5, 0.5, 0.4], Ks: [0.7, 0.7, 0.04], shininess: 0.078125 * 128}
];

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
        
        // X, x - Rotate light around X-axis
        case 88:
        case 120:
            keyPressed = 1;
            break;
        
        // Y, y - Rotate light around Y-axis
        case 89:
        case 121:
            keyPressed = 2;
            break;
        
        // Z, z - Rotate light around Z-axis
        case 90:
        case 122:
            keyPressed = 3;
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

    gl.clearColor(0.25, 0.25, 0.25, 1.0);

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

    // Store viewport dimensions for display function
    gl.viewportWidth = canvas.width;
    gl.viewportHeight = canvas.height;

    // Set full viewport initially (will be changed per sphere in display)
    gl.viewport(0, 0, gl.viewportWidth, gl.viewportHeight);

}

function display()
{
    // code
    gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);

    gl.useProgram(shaderProgramObject);

    // Create view matrix - simple translation for viewport approach
    var viewMatrix = mat4.create();
    mat4.translate(viewMatrix, viewMatrix, [0.0, 0.0, -2.0]);

    // Update light position based on rotation
    var angleRad;
    if(keyPressed == 1) // Rotate around X axis
    {
        angleRad = angleForXRotation * Math.PI / 180.0;
        lightPosition[0] = 0.0;
        lightPosition[1] = radius * Math.cos(angleRad); // Y
        lightPosition[2] = radius * Math.sin(angleRad); // Z
        lightPosition[3] = 1.0;
    }
    else if(keyPressed == 2) // Rotate around Y axis
    {
        angleRad = angleForYRotation * Math.PI / 180.0;
        lightPosition[0] = radius * Math.sin(angleRad); // X
        lightPosition[1] = 0.0;
        lightPosition[2] = radius * Math.cos(angleRad); // Z
        lightPosition[3] = 1.0;
    }
    else if(keyPressed == 3) // Rotate around Z axis
    {
        angleRad = angleForZRotation * Math.PI / 180.0;
        lightPosition[0] = radius * Math.cos(angleRad); // X
        lightPosition[1] = radius * Math.sin(angleRad); // Y
        lightPosition[2] = 0.0;
        lightPosition[3] = 1.0;
    }

    // Set light uniforms (same for all spheres)
    if(bLight == true)
    {
        gl.uniform4fv(lightPositionUniform, lightPosition);
        gl.uniform3fv(laUniform, lightAmbient);
        gl.uniform3fv(ldUniform, lightDiffuse);
        gl.uniform3fv(lsUniform, lightSpecular);
        gl.uniform1i(lightKeyPressedUniform, 1);
    }
    else
    {
        gl.uniform1i(lightKeyPressedUniform, 0);
    }

    // Bind the VAO once for all spheres
    gl.bindVertexArray(sphere.vertexArrayObject);

    // Draw 24 spheres using viewports (4 columns x 6 rows)
    for(var i = 0; i < 24; i++)
    {
        // Calculate position based on column and row
        var col = Math.floor(i / 6);  // 0, 1, 2, 3 (columns)
        var row = i % 6;              // 0, 1, 2, 3, 4, 5 (rows)
        
        // Calculate viewport position
        // 4 columns: width/4 spacing
        // 6 rows: height/6 spacing
        var vpX = Math.floor(col * gl.viewportWidth / 4.0);
        var vpY = Math.floor(gl.viewportHeight - ((row + 1) * gl.viewportHeight / 6.0));
        var vpWidth = Math.floor(gl.viewportWidth / 6.0);
        var vpHeight = Math.floor(gl.viewportHeight / 6.0);
        
        // Set viewport for this sphere
        gl.viewport(vpX, vpY, vpWidth, vpHeight);
        
        // Simple model matrix - just at origin since viewport handles positioning
        var modelMatrix = mat4.create();
        mat4.identity(modelMatrix);
        
        // Set matrix uniforms
        gl.uniformMatrix4fv(modelMatrixUniform, false, modelMatrix);
        gl.uniformMatrix4fv(viewMatrixUniform, false, viewMatrix);
        gl.uniformMatrix4fv(projectionMatrixUniform, false, perspectiveProjectionMatrix);
        
        // Set material uniforms for this sphere
        gl.uniform3fv(kaUniform, materials[i].Ka);
        gl.uniform3fv(kdUniform, materials[i].Kd);
        gl.uniform3fv(ksUniform, materials[i].Ks);
        gl.uniform1f(materialShininessUniform, materials[i].shininess);
        
        // Draw this sphere
        sphere.draw();
    }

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
    // Update only the active rotation based on keyPressed
    if(keyPressed == 1) // X rotation
    {
        angleForXRotation += 0.5;
        if(angleForXRotation >= 360.0)
        {
            angleForXRotation -= 360.0;
        }
    }
    else if(keyPressed == 2) // Y rotation
    {
        angleForYRotation += 0.5;
        if(angleForYRotation >= 360.0)
        {
            angleForYRotation -= 360.0;
        }
    }
    else if(keyPressed == 3) // Z rotation
    {
        angleForZRotation += 0.5;
        if(angleForZRotation >= 360.0)
        {
            angleForZRotation -= 360.0;
        }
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

