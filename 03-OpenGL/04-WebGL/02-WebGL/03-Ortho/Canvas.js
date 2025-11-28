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
    
};

// var = automatic type inference
var shaderProgramObject = null;

// undefined, delayed declarative statement
var mvpUniform;

var vao = null;
var vbo = null;

var orthographicProjectionMatrix;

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
    "in vec4 vPosition; \n"+ 
    "uniform mat4 uMVPMatrix; \n"+ 
    "void main(void) \n"+ 
    "{ \n"+ 
        "gl_Position = uMVPMatrix * vPosition; \n"+ 
    "} \n"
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
    "#version 300 es \n"+
    "precision highp float; \n" +
    "out vec4 FragColor; \n"+ 
    "void main(void) \n"+ 
    "{ \n"+ 
        "FragColor = vec4(1.0, 1.0, 1.0, 1.0); \n"+ 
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
    gl.bindAttribLocation(shaderProgramObject, MyAttributes.AMC_ATTRIBUTE_POSITION, "vPosition");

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
    mvpMatrixUniform = gl.getUniformLocation(shaderProgramObject, "uMVPMatrix");
    
    const triangle_position = new Float32Array ([0.0, 50.0, 0.0,
										50.0, -50.0, 0.0,
										-50.0, -50.0, 0.0]);
	
    vao = gl.createVertexArray();

    gl.bindVertexArray(vao);

    vbo = gl.createBuffer();

    gl.bindBuffer(gl.ARRAY_BUFFER, vbo);

    gl.bufferData(gl.ARRAY_BUFFER, triangle_position, gl.STATIC_DRAW);

    gl.vertexAttribPointer(MyAttributes.AMC_ATTRIBUTE_POSITION, 3, gl.FLOAT, false, 0, 0);

    gl.enableVertexAttribArray(MyAttributes.AMC_ATTRIBUTE_POSITION);

    gl.bindBuffer(gl.ARRAY_BUFFER, null);

    gl.bindVertexArray(null);

    // Depth Initialization
    gl.clearDepth(1.0);
    gl.enable(gl.DEPTH_TEST);
    gl.depthFunc(gl.LEQUAL);

    // gl_matrix_min.js use
    orthographicProjectionMatrix = mat4.create();
    mat4.identity(orthographicProjectionMatrix);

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

    // Do orthographic Projection
	// when users resizes window to maintain aspect ratio
	if(canvas.width <= canvas.height)
	{
		mat4.ortho(orthographicProjectionMatrix,
				-100.0, 	// left
				100.0, 	// right
				(-100.0 * (parseFloat(canvas.height)/parseFloat(canvas.width))),	// bottom
				(100.0 * (parseFloat(canvas.height)/parseFloat(canvas.width))),	// top
				-100.0,	// near
				100.0);				// far		
		
	}
	
	// width >= height
	else
	{
		mat4.ortho(orthographicProjectionMatrix,
				(-100.0 * (parseFloat(canvas.width)/parseFloat(canvas.height))), 	// left
				(100.0 * (parseFloat(canvas.width)/parseFloat(canvas.height))), 	// right
				-100.0,	// bottom
				100.0,	// top
				-100.0,	// near
				100.0);	// far
	}
	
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
    var modelViewMatrix = mat4.create();
    var modelViewProjectionMatrix = mat4.create();

    // multiplication order is important
    mat4.identity(modelViewMatrix);
    mat4.multiply(modelViewProjectionMatrix, orthographicProjectionMatrix, modelViewMatrix);
    
    gl.uniformMatrix4fv(mvpMatrixUniform, false, modelViewProjectionMatrix);

    // Bind the VAO before drawing
    gl.bindVertexArray(vao);
    
    // Draw the vertex arrays
    gl.drawArrays(gl.TRIANGLES, 0, 3);
    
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

    // free vbo_position
    if(vbo)
    {
        gl.deleteBuffer(vbo);
        vbo = null;
    }
        
    // free vao
    if(vao)
    {
        gl.deleteVertexArrays(vao);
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

