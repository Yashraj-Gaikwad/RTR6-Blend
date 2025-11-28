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
    AMC_ATTRIBUTE_COLOR:1
};

// var = automatic type inference
var shaderProgramObject = null;

// undefined, delayed declarative statement
var mvpUniform;

var vao_triangle = null;
var vbo_triangle = null;
var vbo_triangle_color = null;

var vao_rectangle = null;
var vbo_rectangle = null;
var vbo_rectangle_color = null;

// Rotation angles
var angleTriangle = 0.0;
var angleRectangle = 0.0;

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
    "in vec4 aPosition; \n"+ 
        "uniform mat4 uMVPMatrix; \n"+ 
        "in vec4 aColor; \n"+ 
        "out vec4 vColor; \n"+ 
        "void main(void) \n"+ 
        "{ \n"+ 
            "gl_Position = uMVPMatrix * aPosition; \n"+ 
            "vColor = aColor; \n"+ 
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
    "in vec4 vColor; \n" +
        "out vec4 Fragcolor; \n" +
        "void main(void) \n" +
        "{ \n" + 
            "Fragcolor = vColor; \n" +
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
    
    var pyramid_color = new Float32Array ([
                                        // Front Face 
                                        // Apex 
                                        1.0, 0.0, 0.0, 
                                        // Left Bottom 
                                        0.0, 1.0, 0.0, 
                                        // Right Bottom 
                                        0.0, 0.0, 1.0, 

    // Right Face 
    // Apex 
    1.0, 0.0, 0.0, 
    // Left Bottom 
    0.0, 0.0, 1.0, 
    // Right Bottom 
    0.0, 1.0, 0.0, 

    // Back Face 
    // Apex 
    1.0, 0.0, 0.0, 
    // Left Face 
    0.0, 1.0, 0.0, 
    // Right Face 
    0.0, 0.0, 1.0, 

    // Left Face 
    // Apex 
    1.0, 0.0, 0.0, 
    // Left Bottom 
    0.0, 0.0, 1.0, 
    // Right Bottom 
    0.0, 1.0, 0.0, 
	
                                    ]);                                            
    
    vao_triangle = gl.createVertexArray();

    gl.bindVertexArray(vao_triangle);

    vbo_triangle = gl.createBuffer();

    gl.bindBuffer(gl.ARRAY_BUFFER, vbo_triangle);

    gl.bufferData(gl.ARRAY_BUFFER, pyramid_position, gl.STATIC_DRAW);

    gl.vertexAttribPointer(MyAttributes.AMC_ATTRIBUTE_POSITION, 3, gl.FLOAT, false, 0, 0);

    gl.enableVertexAttribArray(MyAttributes.AMC_ATTRIBUTE_POSITION);

    gl.bindBuffer(gl.ARRAY_BUFFER, null);


    vbo_triangle_color = gl.createBuffer();

    gl.bindBuffer(gl.ARRAY_BUFFER, vbo_triangle_color);

    gl.bufferData(gl.ARRAY_BUFFER, pyramid_color, gl.STATIC_DRAW);

    gl.vertexAttribPointer(MyAttributes.AMC_ATTRIBUTE_COLOR, 3, gl.FLOAT, false, 0, 0);

    gl.enableVertexAttribArray(MyAttributes.AMC_ATTRIBUTE_COLOR);

    gl.bindBuffer(gl.ARRAY_BUFFER, null);


    gl.bindVertexArray(null);
    
    var rectangle_position = new Float32Array ([
                                                // Front Face										
										1.0, 1.0, 1.0,
										-1.0, 1.0, 1.0,
										-1.0, -1.0, 1.0,
										1.0, -1.0, 1.0,
										
										// Right Face										
										1.0, 1.0, -1.0,
										1.0, 1.0, 1.0,
										1.0, -1.0, 1.0,
										1.0, -1.0, -1.0,
										
										// Back Face										
										-1.0, 1.0, -1.0,
										1.0, 1.0, -1.0,
										1.0, -1.0, -1.0,
										-1.0, -1.0, -1.0,
										
										// Left Face										
										-1.0, 1.0, 1.0,
										-1.0, 1.0, -1.0,
										-1.0, -1.0, -1.0,
										-1.0, -1.0, 1.0,
										
										// Top Face										
										1.0, 1.0, -1.0,
										-1.0, 1.0, -1.0,
										-1.0, 1.0, 1.0,
										1.0, 1.0, 1.0,
										
										// Bottom Face										
										1.0, -1.0, -1.0,
										-1.0, -1.0, -1.0,
										-1.0, -1.0, 1.0,
										1.0, -1.0, 1.0,

                                                ]);
    
    var rectangle_color = new Float32Array ([
                                        // front
	1.0, 0.0, 0.0, // top-right of front
	1.0, 0.0, 0.0, // top-left of front
	1.0, 0.0, 0.0, // bottom-left of front
	1.0, 0.0, 0.0, // bottom-right of front

	// right
	0.0, 0.0, 1.0, // top-right of right
	0.0, 0.0, 1.0, // top-left of right
	0.0, 0.0, 1.0, // bottom-left of right
	0.0, 0.0, 1.0, // bottom-right of right

	// back
	1.0, 1.0, 0.0, // top-right of back
	1.0, 1.0, 0.0, // top-left of back
	1.0, 1.0, 0.0, // bottom-left of back
	1.0, 1.0, 0.0, // bottom-right of back

	// left
	1.0, 0.0, 1.0, // top-right of left
	1.0, 0.0, 1.0, // top-left of left
	1.0, 0.0, 1.0, // bottom-left of left
	1.0, 0.0, 1.0, // bottom-right of left

	// top
	0.0, 1.0, 0.0, // top-right of top
	0.0, 1.0, 0.0, // top-left of top
	0.0, 1.0, 0.0, // bottom-left of top
	0.0, 1.0, 0.0, // bottom-right of top

	// bottom
	1.0, 0.5, 0.0, // top-right of bottom
	1.0, 0.5, 0.0, // top-left of bottom
	1.0, 0.5, 0.0, // bottom-left of bottom
	1.0, 0.5, 0.0, // bottom-right of bottom
                                                ]);
    
    
    vao_rectangle = gl.createVertexArray();

    gl.bindVertexArray(vao_rectangle);

    vbo_rectangle = gl.createBuffer();

    gl.bindBuffer(gl.ARRAY_BUFFER, vbo_rectangle);

    gl.bufferData(gl.ARRAY_BUFFER, rectangle_position, gl.STATIC_DRAW);

    gl.vertexAttribPointer(MyAttributes.AMC_ATTRIBUTE_POSITION, 3, gl.FLOAT, false, 0, 0);

    gl.enableVertexAttribArray(MyAttributes.AMC_ATTRIBUTE_POSITION);

    gl.bindBuffer(gl.ARRAY_BUFFER, null);


    vbo_rectangle_color = gl.createBuffer();

    gl.bindBuffer(gl.ARRAY_BUFFER, vbo_rectangle_color);

    gl.bufferData(gl.ARRAY_BUFFER, rectangle_color, gl.STATIC_DRAW);

    gl.vertexAttribPointer(MyAttributes.AMC_ATTRIBUTE_COLOR, 3, gl.FLOAT, false, 0, 0);

    gl.enableVertexAttribArray(MyAttributes.AMC_ATTRIBUTE_COLOR);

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
    var modelViewMatrix = mat4.create();
    var translationMatrix = mat4.create();
    var rotationMatrix = mat4.create();
    
    // sourceMatrix, targetMatrix, changes
    mat4.translate(translationMatrix, translationMatrix, [-1.5, 0.0, -5.0]);

    mat4.rotate(rotationMatrix, rotationMatrix, angleTriangle, [0.0, 1.0, 0.0]);

    mat4.multiply(modelViewMatrix, translationMatrix, rotationMatrix);

    // multiplication order is important
    mat4.multiply(modelViewMatrix, perspectiveProjectionMatrix, modelViewMatrix);
    
    gl.uniformMatrix4fv(mvpMatrixUniform, false, modelViewMatrix);

    // Bind the VAO before drawing
    gl.bindVertexArray(vao_triangle);
    
    // Draw the vertex arrays
    gl.drawArrays(gl.TRIANGLES, 0, 12);
    
    // Unbind VAO
    gl.bindVertexArray(null);

    // Bind the VAO before drawing
    gl.bindVertexArray(vao_rectangle);

    modelViewMatrix = mat4.create();
    translationMatrix = mat4.create();
    rotationMatrix = mat4.create();
    
    // sourceMatrix, targetMatrix, changes
    mat4.translate(translationMatrix, translationMatrix, [1.5, 0.0, -5.0]);

    mat4.rotate(rotationMatrix, rotationMatrix, angleRectangle, [1.0, 0.0, 0.0]);
    mat4.rotate(rotationMatrix, rotationMatrix, angleRectangle, [0.0, 1.0, 0.0]);
    mat4.rotate(rotationMatrix, rotationMatrix, angleRectangle, [0.0, 0.0, 1.0]);

    mat4.multiply(modelViewMatrix, translationMatrix, rotationMatrix);

    // multiplication order is important
    mat4.multiply(modelViewMatrix, perspectiveProjectionMatrix, modelViewMatrix);
    
    gl.uniformMatrix4fv(mvpMatrixUniform, false, modelViewMatrix);
    
    gl.drawArrays(gl.TRIANGLE_FAN, 0, 4);	// 4 vertices
    gl.drawArrays(gl.TRIANGLE_FAN, 4, 4);
    gl.drawArrays(gl.TRIANGLE_FAN, 8, 4);
    gl.drawArrays(gl.TRIANGLE_FAN, 12, 4);
    gl.drawArrays(gl.TRIANGLE_FAN, 16, 4);
    gl.drawArrays(gl.TRIANGLE_FAN, 20, 4);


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
    angleTriangle = angleTriangle + 0.01;
	if(angleTriangle >= 360.0)
	{
		angleTriangle -= 360.0;
	}

    angleRectangle = angleRectangle + 0.01;
	if(angleRectangle >= 360.0)
	{
		angleRectangle -= 360.0;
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
    if(vbo_triangle)
    {
        gl.deleteBuffer(vbo_triangle);
        vbo_triangle = null;
    }
     
    // free vbo_position
    if(vbo_triangle_color)
    {
        gl.deleteBuffer(vbo_triangle_color);
        vbo_triangle_color = null;
    }

    // free vao_triangle
    if(vao_triangle)
    {
        gl.deleteVertexArray(vao_triangle);
        vao_triangle = null;
    }

    // free vbo_rectangle
    if(vbo_rectangle)
    {
        gl.deleteBuffer(vbo_rectangle);
        vbo_rectangle = null;
    }
    
    if(vbo_rectangle_color)
    {
        gl.deleteBuffer(vbo_rectangle_color);
        vbo_rectangle_color = null;
    }
    
    // free vao_rectangle
    if(vao_rectangle)
    {
        gl.deleteVertexArray(vao_rectangle);
        vao_rectangle = null;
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

