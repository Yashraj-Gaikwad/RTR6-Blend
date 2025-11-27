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
    AMC_ATTRIBUTE_TEXTURE:1,
};

// var = automatic type inference
var shaderProgramObject = null;

// undefined, delayed declarative statement
var mvpUniform;
var textureSamplerUniform;
var keyPressUniform = -1;

var vao = null;
var vbo = null;
var vbo_cube_texture = null;

var perspectiveProjectionMatrix;

var texture_smiley = null;
var SmileyKeyPressed = -1;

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
        
        // key1
        case 49:
			SmileyKeyPressed = 1;
		break;
		
		// key2
		case 50:
			SmileyKeyPressed = 2;
		break;
		
		// key3
		case 51:
			SmileyKeyPressed = 3;
		break;
		
		// key4
		case 52:
			SmileyKeyPressed = 4;
		break;
        
        // Esc - exit
        //case 27:
        // 81 - Q - 113 - q 
        case 81:
        case 113:

            uninitialize();
            window.close();
            
        break;

        default:
			SmileyKeyPressed = -1;			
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
        "in vec2 aTexCoord; \n"+
        
        "uniform mat4 uMVPMatrix; \n"+

        "out vec2 TexCoord; \n"+
        
        "void main(void)\n"+
        
        "{\n"+
            
            "TexCoord = aTexCoord; \n"+

            "gl_Position = uMVPMatrix * aPosition; \n"+
        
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
    "in vec2 TexCoord; \n" +

        "out vec4 FragColor; \n" +
        
        "uniform highp sampler2D uTextureSampler; \n" +
        "uniform mediump int uSingleTap; \n" +

        "void main(void) \n" +

        "{ \n" +

        "if(uSingleTap != 1 && uSingleTap != 2 && uSingleTap != 3 && uSingleTap != 4) \n"  +
        "{ \n"  +
            "FragColor = vec4(1.0, 1.0, 1.0, 1.0); \n"  +
        "} \n"  +
        
        "else \n" +
        "{ \n"  +
            "FragColor = texture(uTextureSampler, TexCoord); \n"  +
        "} \n"  +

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
    gl.bindAttribLocation(shaderProgramObject, MyAttributes.AMC_ATTRIBUTE_TEXTURE, "aTexCoord");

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
    textureSamplerUniform = gl.getUniformLocation(shaderProgramObject, "uTextureSampler");
    keyPressUniform = gl.getUniformLocation(shaderProgramObject, "uSingleTap");

    var rectangle_position = new Float32Array ([
                                                -1.0, 1.0, 0.0,
                                                1.0, 1.0, 0.0,
                                                1.0, -1.0, 0.0,
                                                -1.0, -1.0, 0.0
                                                ]);

                                                
    vao = gl.createVertexArray();

    gl.bindVertexArray(vao);

    vbo = gl.createBuffer();

    gl.bindBuffer(gl.ARRAY_BUFFER, vbo);

    gl.bufferData(gl.ARRAY_BUFFER, rectangle_position, gl.STATIC_DRAW);

    gl.vertexAttribPointer(MyAttributes.AMC_ATTRIBUTE_POSITION, 3, gl.FLOAT, false, 0, 0);

    gl.enableVertexAttribArray(MyAttributes.AMC_ATTRIBUTE_POSITION);

    gl.bindBuffer(gl.ARRAY_BUFFER, null);


    vbo_cube_texture = gl.createBuffer();

    gl.bindBuffer(gl.ARRAY_BUFFER, vbo_cube_texture);

    var buffer = new Float32Array(4 * 2); // For 4 vertices, 2 floats each
    gl.bufferData(gl.ARRAY_BUFFER, buffer, gl.DYNAMIC_DRAW);

    gl.vertexAttribPointer(MyAttributes.AMC_ATTRIBUTE_TEXTURE, 2, gl.FLOAT, false, 0, 0);

    gl.enableVertexAttribArray(MyAttributes.AMC_ATTRIBUTE_TEXTURE);

    gl.bindBuffer(gl.ARRAY_BUFFER, null);

    gl.bindVertexArray(null);

    // Depth Initialization
    gl.clearDepth(1.0);
    gl.enable(gl.DEPTH_TEST);
    gl.depthFunc(gl.LEQUAL);

    // gl_matrix_min.js use
    perspectiveProjectionMatrix = mat4.create();
    mat4.identity(perspectiveProjectionMatrix);

    // Load Smiley Texture
    texture_smiley = loadGLTexture("smiley.png");
    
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
        gl.pixelStorei(gl.UNPACK_FLIP_Y_WEBGL, true);
        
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
    var modelViewMatrix = mat4.create();
    var translationMatrix = mat4.create();
    var rotationMatrix = mat4.create();

    // sourceMatrix, targetMatrix, changes
    mat4.translate(translationMatrix, translationMatrix, [0.0, 0.0, -4.0]);

    mat4.multiply(modelViewMatrix, translationMatrix, rotationMatrix);

    // multiplication order is important
    mat4.multiply(modelViewMatrix, perspectiveProjectionMatrix, modelViewMatrix);
    
    gl.uniformMatrix4fv(mvpMatrixUniform, false, modelViewMatrix);

    // Bind texture
    gl.activeTexture(gl.TEXTURE0);
    gl.bindTexture(gl.TEXTURE_2D, texture_smiley);
    gl.uniform1i(textureSamplerUniform, 0);
    
    // Bind the VAO before drawing
    gl.bindVertexArray(vao);
    
    var rectangle_texture_coordinates = [0.5, 0.5, 0.0, 0.5, 0.0, 0.0, 0.5, 0.0];

    // White Rectangle
	if(SmileyKeyPressed == -1)
	{
        gl.uniform1i(keyPressUniform, -1);
	}
    // Only Smile half
	else if(SmileyKeyPressed == 1)
	{
        gl.uniform1i(keyPressUniform, 1);
        rectangle_texture_coordinates[0] = 0.5;
        rectangle_texture_coordinates[1] = 0.5;
        rectangle_texture_coordinates[2] = 0.0;
        rectangle_texture_coordinates[3] = 0.5;
        rectangle_texture_coordinates[4] = 0.0;
        rectangle_texture_coordinates[5] = 0.0;
        rectangle_texture_coordinates[6] = 0.5;
        rectangle_texture_coordinates[7] = 0.0;

        gl.bindBuffer(gl.ARRAY_BUFFER, vbo_cube_texture);
        gl.bufferData(gl.ARRAY_BUFFER, new Float32Array(rectangle_texture_coordinates), gl.DYNAMIC_DRAW);
        gl.vertexAttribPointer(MyAttributes.AMC_ATTRIBUTE_TEXTURE, 2, gl.FLOAT, false, 0, 0);
        gl.enableVertexAttribArray(MyAttributes.AMC_ATTRIBUTE_TEXTURE);
        gl.bindBuffer(gl.ARRAY_BUFFER, null);

	}
    else if(SmileyKeyPressed == 2)
	{
        gl.uniform1i(keyPressUniform, 2);
        rectangle_texture_coordinates[0] = 1.0;
        rectangle_texture_coordinates[1] = 1.0;
        rectangle_texture_coordinates[2] = 0.0;
        rectangle_texture_coordinates[3] = 1.0;
        rectangle_texture_coordinates[4] = 0.0;
        rectangle_texture_coordinates[5] = 0.0;
        rectangle_texture_coordinates[6] = 1.0;
        rectangle_texture_coordinates[7] = 0.0;
		
        gl.bindBuffer(gl.ARRAY_BUFFER, vbo_cube_texture);
        gl.bufferData(gl.ARRAY_BUFFER, new Float32Array(rectangle_texture_coordinates), gl.DYNAMIC_DRAW);
        gl.vertexAttribPointer(MyAttributes.AMC_ATTRIBUTE_TEXTURE, 2, gl.FLOAT, false, 0, 0);
        gl.enableVertexAttribArray(MyAttributes.AMC_ATTRIBUTE_TEXTURE);
        gl.bindBuffer(gl.ARRAY_BUFFER, null);

	}
    else if(SmileyKeyPressed == 3)
	{
        gl.uniform1i(keyPressUniform, 3);
        rectangle_texture_coordinates[0] = 2.0;
        rectangle_texture_coordinates[1] = 2.0;
        rectangle_texture_coordinates[2] = 0.0;
        rectangle_texture_coordinates[3] = 2.0;
        rectangle_texture_coordinates[4] = 0.0;
        rectangle_texture_coordinates[5] = 0.0;
        rectangle_texture_coordinates[6] = 2.0;
        rectangle_texture_coordinates[7] = 0.0;
		
        gl.bindBuffer(gl.ARRAY_BUFFER, vbo_cube_texture);
        gl.bufferData(gl.ARRAY_BUFFER, new Float32Array(rectangle_texture_coordinates), gl.DYNAMIC_DRAW);
        gl.vertexAttribPointer(MyAttributes.AMC_ATTRIBUTE_TEXTURE, 2, gl.FLOAT, false, 0, 0);
        gl.enableVertexAttribArray(MyAttributes.AMC_ATTRIBUTE_TEXTURE);
        gl.bindBuffer(gl.ARRAY_BUFFER, null);

	}
    else if(SmileyKeyPressed == 4)
	{
        gl.uniform1i(keyPressUniform, 4);
        rectangle_texture_coordinates[0] = 0.5;
        rectangle_texture_coordinates[1] = 0.5;
        rectangle_texture_coordinates[2] = 0.5;
        rectangle_texture_coordinates[3] = 0.5;
        rectangle_texture_coordinates[4] = 0.5;
        rectangle_texture_coordinates[5] = 0.5;
        rectangle_texture_coordinates[6] = 0.5;
        rectangle_texture_coordinates[7] = 0.5;

        gl.bindBuffer(gl.ARRAY_BUFFER, vbo_cube_texture);
        gl.bufferData(gl.ARRAY_BUFFER, new Float32Array(rectangle_texture_coordinates), gl.DYNAMIC_DRAW);
        gl.vertexAttribPointer(MyAttributes.AMC_ATTRIBUTE_TEXTURE, 2, gl.FLOAT, false, 0, 0);
        gl.enableVertexAttribArray(MyAttributes.AMC_ATTRIBUTE_TEXTURE);
        gl.bindBuffer(gl.ARRAY_BUFFER, null);

	}

    // Draw the vertex arrays
    gl.drawArrays(gl.TRIANGLE_FAN, 0, 4);	// 4 vertices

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
    
    if(vbo_cube_texture)
    {
        gl.deleteBuffer(vbo_cube_texture);
        vbo_cube_texture = null;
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

