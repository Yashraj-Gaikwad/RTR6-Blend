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
var mvpMatrixUniform;
var colorUniform;

// VAOs and VBOs for different shapes
var vao_graph = null, vbo_graph = null;
var vao_axes = null, vbo_axes = null;
var vao_circle = null, vbo_circle = null;
var vao_square = null, vbo_square = null;
var vao_triangle = null, vbo_triangle = null;

var perspectiveProjectionMatrix;

// Vertex counts
var graphVertexCount = 0;
var circleVertexCount = 0;

// Toggle flags
var gbCircleKeyPressed = false;
var gbSquareKeyPressed = false;
var gbTriangleKeyPressed = false;
var gbGraphKeyPressed = false;
var gbZeroKeyPressed = false;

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
        
        // C, c - Circle
        case 67:
        case 99:
            gbCircleKeyPressed = !gbCircleKeyPressed;
            if(!gbGraphKeyPressed) {
                gbGraphKeyPressed = true;
            }
            break;
        
        // S, s - Square
        case 83:
        case 115:
            gbSquareKeyPressed = !gbSquareKeyPressed;
            if(!gbGraphKeyPressed) {
                gbGraphKeyPressed = true;
            }
            break;
        
        // T, t - Triangle
        case 84:
        case 116:
            gbTriangleKeyPressed = !gbTriangleKeyPressed;
            if(!gbGraphKeyPressed) {
                gbGraphKeyPressed = true;
            }
            break;
        
        // G, g - Graph
        case 71:
        case 103:
            gbGraphKeyPressed = !gbGraphKeyPressed;
            break;
        
        // Z, z - Clear/Zero
        case 90:
        case 122:
            gbZeroKeyPressed = !gbZeroKeyPressed;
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
    "void main(void) \n"+ 
    "{ \n"+ 
        "gl_Position = uMVPMatrix * aPosition; \n"+ 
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
    "uniform vec3 uColor; \n"+
    "out vec4 FragColor; \n"+ 
    "void main(void) \n"+ 
    "{ \n"+ 
        "FragColor = vec4(uColor, 1.0); \n"+ 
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
    mvpMatrixUniform = gl.getUniformLocation(shaderProgramObject, "uMVPMatrix");
    colorUniform = gl.getUniformLocation(shaderProgramObject, "uColor");
    
    // ========== SETUP GRAPH PAPER GRID ==========
    var graphVertices = [];
    var totalLines = 20;
    var spacing = 0.05;
    
    // Horizontal lines (above and below X-axis)
    for(var i = 1; i <= totalLines; i++) {
        var yPosUp = i * spacing;
        var yPosDown = -i * spacing;
        
        // Line above X-axis
        graphVertices.push(-1.0, yPosUp, 0.0, 1.0, yPosUp, 0.0);
        // Line below X-axis
        graphVertices.push(-1.0, yPosDown, 0.0, 1.0, yPosDown, 0.0);
    }
    
    // Vertical lines (left and right of Y-axis)
    for(var i = 1; i <= totalLines; i++) {
        var xPosRight = i * spacing;
        var xPosLeft = -i * spacing;
        
        // Line right of Y-axis
        graphVertices.push(xPosRight, -1.0, 0.0, xPosRight, 1.0, 0.0);
        // Line left of Y-axis
        graphVertices.push(xPosLeft, -1.0, 0.0, xPosLeft, 1.0, 0.0);
    }
    
    graphVertexCount = graphVertices.length / 3;
    
    vao_graph = gl.createVertexArray();
    gl.bindVertexArray(vao_graph);
    vbo_graph = gl.createBuffer();
    gl.bindBuffer(gl.ARRAY_BUFFER, vbo_graph);
    gl.bufferData(gl.ARRAY_BUFFER, new Float32Array(graphVertices), gl.STATIC_DRAW);
    gl.vertexAttribPointer(MyAttributes.AMC_ATTRIBUTE_POSITION, 3, gl.FLOAT, false, 0, 0);
    gl.enableVertexAttribArray(MyAttributes.AMC_ATTRIBUTE_POSITION);
    gl.bindBuffer(gl.ARRAY_BUFFER, null);
    gl.bindVertexArray(null);
    
    // ========== SETUP AXES (X and Y) ==========
    var axesVertices = new Float32Array([
        -1.0, 0.0, 0.0,  1.0, 0.0, 0.0,  // X-axis
         0.0, -1.0, 0.0,  0.0, 1.0, 0.0   // Y-axis
    ]);
    
    vao_axes = gl.createVertexArray();
    gl.bindVertexArray(vao_axes);
    vbo_axes = gl.createBuffer();
    gl.bindBuffer(gl.ARRAY_BUFFER, vbo_axes);
    gl.bufferData(gl.ARRAY_BUFFER, axesVertices, gl.STATIC_DRAW);
    gl.vertexAttribPointer(MyAttributes.AMC_ATTRIBUTE_POSITION, 3, gl.FLOAT, false, 0, 0);
    gl.enableVertexAttribArray(MyAttributes.AMC_ATTRIBUTE_POSITION);
    gl.bindBuffer(gl.ARRAY_BUFFER, null);
    gl.bindVertexArray(null);
    
    // ========== SETUP CIRCLE ==========
    var numSegments = 100;
    var circleVertices = [];
    var radius = 0.2;
    for(var i = 0; i < numSegments; i++) {
        var theta = 2.0 * Math.PI * (i / numSegments);
        circleVertices.push(radius * Math.cos(theta), radius * Math.sin(theta), 0.0);
    }
    circleVertexCount = numSegments;
    
    vao_circle = gl.createVertexArray();
    gl.bindVertexArray(vao_circle);
    vbo_circle = gl.createBuffer();
    gl.bindBuffer(gl.ARRAY_BUFFER, vbo_circle);
    gl.bufferData(gl.ARRAY_BUFFER, new Float32Array(circleVertices), gl.STATIC_DRAW);
    gl.vertexAttribPointer(MyAttributes.AMC_ATTRIBUTE_POSITION, 3, gl.FLOAT, false, 0, 0);
    gl.enableVertexAttribArray(MyAttributes.AMC_ATTRIBUTE_POSITION);
    gl.bindBuffer(gl.ARRAY_BUFFER, null);
    gl.bindVertexArray(null);
    
    // ========== SETUP SQUARE ==========
    var squareVertices = new Float32Array([
        -0.2,  0.2, 0.0,  -0.2, -0.2, 0.0,  // Left edge
        -0.2, -0.2, 0.0,   0.2, -0.2, 0.0,  // Bottom edge
         0.2, -0.2, 0.0,   0.2,  0.2, 0.0,  // Right edge
        -0.2,  0.2, 0.0,   0.2,  0.2, 0.0   // Top edge
    ]);
    
    vao_square = gl.createVertexArray();
    gl.bindVertexArray(vao_square);
    vbo_square = gl.createBuffer();
    gl.bindBuffer(gl.ARRAY_BUFFER, vbo_square);
    gl.bufferData(gl.ARRAY_BUFFER, squareVertices, gl.STATIC_DRAW);
    gl.vertexAttribPointer(MyAttributes.AMC_ATTRIBUTE_POSITION, 3, gl.FLOAT, false, 0, 0);
    gl.enableVertexAttribArray(MyAttributes.AMC_ATTRIBUTE_POSITION);
    gl.bindBuffer(gl.ARRAY_BUFFER, null);
    gl.bindVertexArray(null);
    
    // ========== SETUP TRIANGLE ==========
    var triangleVertices = new Float32Array([
         0.0,  0.2, 0.0,  -0.2, -0.2, 0.0,  // Left edge
         0.0,  0.2, 0.0,   0.2, -0.2, 0.0,  // Right edge
        -0.2, -0.2, 0.0,   0.2, -0.2, 0.0   // Bottom edge
    ]);
    
    vao_triangle = gl.createVertexArray();
    gl.bindVertexArray(vao_triangle);
    vbo_triangle = gl.createBuffer();
    gl.bindBuffer(gl.ARRAY_BUFFER, vbo_triangle);
    gl.bufferData(gl.ARRAY_BUFFER, triangleVertices, gl.STATIC_DRAW);
    gl.vertexAttribPointer(MyAttributes.AMC_ATTRIBUTE_POSITION, 3, gl.FLOAT, false, 0, 0);
    gl.enableVertexAttribArray(MyAttributes.AMC_ATTRIBUTE_POSITION);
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

    // Setup matrices
    var modelMatrix = mat4.create();
    var viewMatrix = mat4.create();
    mat4.translate(viewMatrix, viewMatrix, [0.0, 0.0, -2.5]);
    var mvpMatrix = mat4.create();
    mat4.multiply(mvpMatrix, perspectiveProjectionMatrix, viewMatrix);
    mat4.multiply(mvpMatrix, mvpMatrix, modelMatrix);
    
    gl.uniformMatrix4fv(mvpMatrixUniform, false, mvpMatrix);
    
    // ========== DRAW GRAPH PAPER ==========
    if(gbGraphKeyPressed) {
        // Draw blue grid lines
        gl.uniform3f(colorUniform, 0.0, 0.0, 1.0); // Blue
        gl.lineWidth(2.0);
        gl.bindVertexArray(vao_graph);
        gl.drawArrays(gl.LINES, 0, graphVertexCount);
        
        // Draw red X-axis
        gl.uniform3f(colorUniform, 1.0, 0.0, 0.0); // Red
        gl.lineWidth(8.0);
        gl.bindVertexArray(vao_axes);
        gl.drawArrays(gl.LINES, 0, 2);
        
        // Draw green Y-axis
        gl.uniform3f(colorUniform, 0.0, 1.0, 0.0); // Green
        gl.drawArrays(gl.LINES, 2, 2);
    }
    
    // ========== DRAW CIRCLE ==========
    if(gbCircleKeyPressed) {
        gl.uniform3f(colorUniform, 1.0, 1.0, 0.0); // Yellow
        gl.lineWidth(4.0);
        gl.bindVertexArray(vao_circle);
        gl.drawArrays(gl.LINE_LOOP, 0, circleVertexCount);
    }
    
    // ========== DRAW SQUARE ==========
    if(gbSquareKeyPressed) {
        gl.uniform3f(colorUniform, 1.0, 1.0, 0.0); // Yellow
        gl.lineWidth(4.0);
        gl.bindVertexArray(vao_square);
        gl.drawArrays(gl.LINES, 0, 8);
    }
    
    // ========== DRAW TRIANGLE ==========
    if(gbTriangleKeyPressed) {
        gl.uniform3f(colorUniform, 1.0, 1.0, 0.0); // Yellow
        gl.lineWidth(4.0);
        gl.bindVertexArray(vao_triangle);
        gl.drawArrays(gl.LINES, 0, 6);
    }
    
    // ========== CLEAR SCREEN ==========
    if(gbZeroKeyPressed) {
        gl.clearColor(0.0, 0.0, 0.0, 1.0);
        gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
    }
    
    // Unbind and cleanup
    gl.bindVertexArray(null);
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

    // Free all VBOs
    if(vbo_graph) {
        gl.deleteBuffer(vbo_graph);
        vbo_graph = null;
    }
    if(vbo_axes) {
        gl.deleteBuffer(vbo_axes);
        vbo_axes = null;
    }
    if(vbo_circle) {
        gl.deleteBuffer(vbo_circle);
        vbo_circle = null;
    }
    if(vbo_square) {
        gl.deleteBuffer(vbo_square);
        vbo_square = null;
    }
    if(vbo_triangle) {
        gl.deleteBuffer(vbo_triangle);
        vbo_triangle = null;
    }
    
    // Free all VAOs
    if(vao_graph) {
        gl.deleteVertexArray(vao_graph);
        vao_graph = null;
    }
    if(vao_axes) {
        gl.deleteVertexArray(vao_axes);
        vao_axes = null;
    }
    if(vao_circle) {
        gl.deleteVertexArray(vao_circle);
        vao_circle = null;
    }
    if(vao_square) {
        gl.deleteVertexArray(vao_square);
        vao_square = null;
    }
    if(vao_triangle) {
        gl.deleteVertexArray(vao_triangle);
        vao_triangle = null;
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

