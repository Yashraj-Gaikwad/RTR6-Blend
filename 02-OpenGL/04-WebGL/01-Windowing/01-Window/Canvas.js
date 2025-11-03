function main()
{
    // Get canvas, DOM API
    var canvas = document.getElementById("YAG");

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

    // Get 2d context from canvas
    var context = canvas.getContext("2d");

    // error checking
    if(context == null)
    {
        console.log("Error | Context cannot be obtained\n");
        return;
    }
    else
    {
        console.log("Info | Context is successfully obtained\n");
    }

    // Set canvas to black
    context.fillStyle = "black";    // we can use "#000000" or "rgb(0, 0, 0)"

    // fill canvas
    context.fillRect(0, 0, canvas.width, canvas.height);

    // to show center text set text properties
    context.textAlign = "center";
    context.textBaseline = "middle";
    
    // set text font
    context.font = "50px sans-serif";
    
    // set color
    context.fillStyle = "#00FF00";  // lime 

    // set text
    var str = "Hello World!!";
    context.fillText(str, canvas.width/2, canvas.height/2);

}