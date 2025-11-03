function main()
{
    // Get canvas, DOM API
    var canvas = document.getElementById("YAG");

    // error checking
    if(canvas == null)
    {
        console.log("Canvas element cannot be obtained");
        return;
    }
    else
    {
        console.log("Canvas element is successfully obtained");
    }

    // Get 2d context from canvas
    var context = canvas.getContext("2d");

    // error checking
    if(context == null)
    {
        console.log("Context cannot be obtained");
        return;
    }
    else
    {
        console.log("Context is successfully obtained");
    }

    // Set canvas to black
    context.fillStyle = "black";    // we can use "#000000" or "rgb(0, 0, 0)"

    // fill canvas
    context.fillRect(0, 0, canvas.width, canvas.height);

    // draw text
    drawText("Hello World!!");

    // Register our callback functions as event listeners
    // event bubbling, David Flangan JS inventor orielly book and X windows 
    // false - normal behaviour
    window.addEventListener("keydown", keyDown, false);
    window.addEventListener("click", mouseDown, false);

    
}

function keyDown(event)
{
    alert("Key is Pressed");
}

function mouseDown()
{
    alert("Mouse is Clicked");
}


function drawText(text)
{
    // code
    // to show center text set text properties
    context.textAlign = "center";
    context.textBaseline = "middle";
    
    // set text font
    context.font = "50px sans-serif";
    
    // set color
    context.fillStyle = "#00FF00";  // lime 

    // set text
    context.fillText(text, canvas.width/2, canvas.height/2);

}