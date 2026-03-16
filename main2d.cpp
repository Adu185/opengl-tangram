//Getting the toolkits for printing, list and graphcis
#include <iostream>
#include <vector>

#define GLEW_STATIC
#include <GL/glew.h>
#include <GLFW/glfw3.h>
//Get our main toolkits for points (vec3) and "move instructions" (mat4)
#include <glm/vec3.hpp>       // Toolkit for 3D points (X, Y, Z)
#include <glm/mat4x4.hpp>     // Toolkit for 4x4 "instruction matrices" (for moving, rotating, scaling)
#include <glm/gtc/matrix_transform.hpp> // Helpers to build those instruction matrices
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/compatibility.hpp>

#include "shader.h" // The other code file that loads the shaders 

//These are the blueprints for our 7 shapes
//Each line is one corner 
//Numbers are: Position (X,Y,Z), then Colour (Red,Green.Blue)
static const GLfloat largeTriangle1[] = {
    //  Position (X,Y,Z)     Color (R,G,B)
    0.00f, 0.00f, 0.0f,   1.0f, 0.4f, 0.7f, // 1st corner
    0.00f, 0.50f, 0.0f,   1.0f, 0.4f, 0.7f, // 2nd corner
    0.25f, 0.25f, 0.0f,   1.0f, 0.4f, 0.7f  // 3rd corner
};
static const GLfloat largeTriangle2[] = {
    0.00f, 0.50f, 0.0f,   0.0f, 0.5f, 1.0f,
    0.50f, 0.50f, 0.0f,   0.0f, 0.5f, 1.0f,
    0.25f, 0.25f, 0.0f,   0.0f, 0.5f, 1.0f
};
static const GLfloat smallTriangle1[] = {
    0.125f, 0.125f, 0.0f,   0.1f, 0.7f, 0.6f,
    0.375f, 0.125f, 0.0f,   0.1f, 0.7f, 0.6f,
    0.25f, 0.25f, 0.0f,   0.1f, 0.7f, 0.6f
};
static const GLfloat smallTriangle2[] = {
    0.50f, 0.25f, 0.0f,   1.0f, 0.0f, 0.0f,
    0.50f, 0.50f, 0.0f,   1.0f, 0.0f, 0.0f,
    0.375f, 0.375f, 0.0f,   1.0f, 0.0f, 0.0f
};
static const GLfloat mediumTriangle[] = {
    0.25f, 0.0f, 0.0f,   0.5f, 0.2f, 0.8f,
    0.50f, 0.0f, 0.0f,   0.5f, 0.2f, 0.8f,
    0.50f, 0.25f, 0.0f,   0.5f, 0.2f, 0.8f
};
// The square and parallelogram are made of two triangles (6 corners total)
static const GLfloat tangramSquare[] = {
    0.25f, 0.25f, 0.0f,   0.0f, 0.8f, 0.2f,
    0.375f,0.125f, 0.0f,   0.0f, 0.8f, 0.2f,
    0.50f, 0.25f, 0.0f,   0.0f, 0.8f, 0.2f, // First triangle
    0.25f, 0.25f, 0.0f,   0.0f, 0.8f, 0.2f,
    0.50f, 0.25f, 0.0f,   0.0f, 0.8f, 0.2f,
    0.375f,0.375f, 0.0f,   0.0f, 0.8f, 0.2f  // Second triangle
};
static const GLfloat parallelogram[] = {
    0.00f, 0.00f, 0.0f,   1.0f, 0.5f, 0.0f,
    0.25f, 0.00f, 0.0f,   1.0f, 0.5f, 0.0f,
    0.375f,0.125f, 0.0f,   1.0f, 0.5f, 0.0f, // First triangle
    0.00f, 0.00f, 0.0f,   1.0f, 0.5f, 0.0f,
    0.375f,0.125f, 0.0f,   1.0f, 0.5f, 0.0f,
    0.125f,0.125f, 0.0f,   1.0f, 0.5f, 0.0f  // Second triangle
};

//This is a "staorage box" to hold all info for one tanagram piece.
struct TangramPiece {
    // These numbers are like ID tags for the data we send to the graphics card
    GLuint vao;//declares a vertex array ob=ject iud which stores information about hot he bvertext datat is organised (organises teh data)
    GLuint vbo;//decaklares a vertex buffer id and stores the vertex data, colourds, texture corrdinates etc

    // These properties describe the shape itself like:
    const GLfloat* vertexData; // declares a pointer called vertex data const means the data it points to can not be changes glfloat specifies the data is a sequence of floating point number the astriks (*) indicates its a pointer holding the meory address of the start of the data
    GLsizeiptr dataSize;     // This variable is used to store the total size in bytes of the vertex data in vbo which will help opengl figure out the size of the data we are worki g with.
    int vertexCount;         // How many corners to draw

    // Info for animation 
    glm::vec3 pivot;      // The center point we rotate the piece around
    glm::vec3 startPos;   // Wherew the piece shoudl start
    glm::vec3 endPos;     // Where the piece ends up
    float startDeg;       // The starting angle
    float endDeg;         // The final angle
    glm::vec3 startScale; // The starting size
    glm::vec3 endScale;   // The final size (we use this to "flip" the parallelogram)
};

//These are instructons to run if the window is resized
//It keep the drawring area a perfect square 
static void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    int side = (width < height) ? width : height; // Finf the smaller side
    int vx = (width - side) / 2;  // Calculate horizontal centering
    int vy = (height - side) / 2; // Calculate vertical centering
    glViewport(vx, vy, side, side); // Tell OpenGL to only draw in this new square area
}

//Instrucrtion for creating the pop up window
static bool initWindow(GLFWwindow** window, int width, int height, const char* title) {
    if (!glfwInit()) return false; // Start up the window system. If it fails, stop.

    // Tell the window system what version of OpenGL we want (3.3)
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // Try to create the window.
    *window = glfwCreateWindow(width, height, title, nullptr, nullptr);
    if (!*window) { // If it failed
        glfwTerminate(); //shut down the window system and stop.
        return false;
    }

    //Tell OpenGl to use this new window 
    glfwMakeContextCurrent(*window);
    // Tell the window to use our "framebuffer_size_callback" instruction
    // whenever the window gets resized.
    glfwSetFramebufferSizeCallback(*window, framebuffer_size_callback);

    // Start the GLEW toolkit
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) {
        std::cout << "Failed to init GLEW\n"; // Print an error if it fails
        return false;
    }

    // Set the first time size of our sqauer drawring area 
    int w, h;
    glfwGetFramebufferSize(*window, &w, &h);
    framebuffer_size_callback(*window, w, h); // Call our resizing instruction once to set it up

    return true; // it works 
}

//This sends one shape blueprint (its corners) to the graphci card
static void createShapeBuffers(TangramPiece& piece) {
    // Ask the graphics card for two "ID tags" 
    glGenVertexArrays(1, &piece.vao);
    glGenBuffers(1, &piece.vbo);

    //load the data
    glBindVertexArray(piece.vao);
    // "Activate" the VBO (Vertex Buffer Object). 
    glBindBuffer(GL_ARRAY_BUFFER, piece.vbo);
    // Copy the shape's numbers iinto that folder
    glBufferData(GL_ARRAY_BUFFER, piece.dataSize, piece.vertexData, GL_STATIC_DRAW);//Is used to copy data into a buffer object into opengl it like how you send vertext data to the graphic card for rendering

    //Tell the graphic card how to read numbers 
    // First 3 numbers are the psoition
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(GLfloat), (GLvoid*)0);//sets up how opengl reads my vertex data 0 is teh sattribute locatiopn and 3 is the number of components like x, y z and gl float is teh data type 6 is teh strite and the final 0 is teh offset. 6 indicates there might be 6 bytes of data like colour which are packed inbetween the daata
    glEnableVertexAttribArray(0);
    // The next 3 numbers are the Color.
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(GLfloat), (GLvoid*)(3 * sizeof(GLfloat)));
    glEnableVertexAttribArray(1); 

    glBindVertexArray(0); // close it we are done
}

//This does the animation math
//It figures out exactly where the piece should be right now
static glm::mat4 calculateModelMatrix(
    glm::vec3 startPos, glm::vec3 endPos,
    float startDeg, float endDeg,
    glm::vec3 startScale, glm::vec3 endScale,
    glm::vec3 pivot, float t) // 't' is the animation progress (0.0 to 1.0)
{
    
   //Find teh inbetween position, angle, and size based on t.
    glm::vec3 currentPos = startPos + (endPos - startPos) * t;
    float     currentAngle = startDeg + (endDeg - startDeg) * t;
    glm::vec3 currentScale = startScale + (endScale - startScale) * t;
    
    //build the move instucton matrix
    glm::mat4 model(1.0f);
    // We apply transformations in reverse order for some reason its a computer graphci thing 
    model = glm::translate(model, currentPos);//Move to a new position
    model = glm::rotate(model, glm::radians(currentAngle), glm::vec3(0, 0, 1));//Rotate
    model = glm::scale(model, currentScale);//Scale
    model = glm::translate(model, -pivot);//Move to its handle
    return model;
}


//This is the main function
int main() {
    GLFWwindow* window; // A box to hold our window 

    // Try to build the window 
    if (!initWindow(&window, 1000, 800, "COS6021-B Tangram 2D")) {
        return -1; // If it failed quit the program
    }

    //set some simple 2D drawring rule 
    glDisable(GL_DEPTH_TEST); 
    glDisable(GL_CULL_FACE);  
    glClearColor(0.95f, 0.95f, 0.95f, 1.0f); // Set the background to a light grey color.

    //Mkae and empty list to hold all of our 7 shapes
    std::vector<TangramPiece> pieces;

    //Set up all 7 pieces 
    //We fill a storage box (TanagramPiece) with info
    //then add it to our list

    // Piece 1 Large Traingle 
    TangramPiece piece1;
    piece1.vertexData = largeTriangle1;      // Use the 'largeTriangle1' blueprint
    piece1.dataSize = sizeof(largeTriangle1);  // Tell it how big the blueprint is
    piece1.vertexCount = 3;                    // It's a triangle, so 3 corners
    piece1.pivot = glm::vec3(0.25f, 0.25f, 0.0f); // Set its middle point
    piece1.startPos = glm::vec3(0.25f, 0.25f, 0.0f); // Set its start position
    piece1.endPos = glm::vec3(0.3f, -0.1f, 0.0f);   // Set its end position
    piece1.startDeg = 0.0f;                    // Start angle
    piece1.endDeg = -45.0f;                    // End angle
    piece1.startScale = glm::vec3(1.0f);       // Start size 
    piece1.endScale = glm::vec3(1.0f);         // End size 
    pieces.push_back(piece1); // Add to list

    // Piece 2 another Large Traingle
    TangramPiece piece2;
    piece2.vertexData = largeTriangle2;
    piece2.dataSize = sizeof(largeTriangle2);
    piece2.vertexCount = 3;
    piece2.pivot = glm::vec3(0.25f, 0.25f, 0.0f);
    piece2.startPos = glm::vec3(0.25f, 0.25f, 0.0f);
    piece2.endPos = glm::vec3(0.3f, 0.05f, 0.0f);
    piece2.startDeg = 0.0f;
    piece2.endDeg = -45.0f;
    piece2.startScale = glm::vec3(1.0f);
    piece2.endScale = glm::vec3(1.0f);
    pieces.push_back(piece2);

    // Piece 3 Medium traingle 
    TangramPiece piece3;
    piece3.vertexData = mediumTriangle;
    piece3.dataSize = sizeof(mediumTriangle);
    piece3.vertexCount = 3;
    piece3.pivot = glm::vec3(0.50f, 0.00f, 0.0f);
    piece3.startPos = glm::vec3(0.50f, 0.00f, 0.0f);
    piece3.endPos = glm::vec3(-0.05f, 0.15f, 0.0f);
    piece3.startDeg = 0.0f;
    piece3.endDeg = 180.0f;
    piece3.startScale = glm::vec3(1.0f);
    piece3.endScale = glm::vec3(1.0f);
    pieces.push_back(piece3);

    // Piece 4 small triangle 
    TangramPiece piece4;
    piece4.vertexData = smallTriangle1;
    piece4.dataSize = sizeof(smallTriangle1);
    piece4.vertexCount = 3;
    piece4.pivot = glm::vec3(0.25f, 0.25f, 0.0f);
    piece4.startPos = glm::vec3(0.25f, 0.25f, 0.0f);
    piece4.endPos = glm::vec3(0.476f, 0.579f, 0.0f);
    piece4.startDeg = 0.0f;
    piece4.endDeg = -45.0f;
    piece4.startScale = glm::vec3(1.0f);
    piece4.endScale = glm::vec3(1.0f);
    pieces.push_back(piece4);

    // Piece 5 another small triangle 
    TangramPiece piece5;
    piece5.vertexData = smallTriangle2;
    piece5.dataSize = sizeof(smallTriangle2);
    piece5.vertexCount = 3;
    piece5.pivot = glm::vec3(0.375f, 0.375f, 0.0f);
    piece5.startPos = glm::vec3(0.375f, 0.375f, 0.0f);
    piece5.endPos = glm::vec3(0.075f, 0.275f, 0.0f);
    piece5.startDeg = 0.0f;
    piece5.endDeg = 270.0f;
    piece5.startScale = glm::vec3(1.0f);
    piece5.endScale = glm::vec3(1.0f);
    pieces.push_back(piece5);

    // Piece 6 square
    TangramPiece piece6;
    piece6.vertexData = tangramSquare;
    piece6.dataSize = sizeof(tangramSquare);
    piece6.vertexCount = 6; // 2 trinagles = 6
    piece6.pivot = glm::vec3(0.375f, 0.25f, 0.0f);
    piece6.startPos = glm::vec3(0.375f, 0.25f, 0.0f);
    piece6.endPos = glm::vec3(0.566f, -0.039f, 0.0f);
    piece6.startDeg = 0.0f;
    piece6.endDeg = -45.0f;
    piece6.startScale = glm::vec3(1.0f);
    piece6.endScale = glm::vec3(1.0f);
    pieces.push_back(piece6);

    // Piece 7  Parallelogram
    TangramPiece piece7;
    piece7.vertexData = parallelogram;
    piece7.dataSize = sizeof(parallelogram);
    piece7.vertexCount = 6; // Also 2 triangles
    piece7.pivot = glm::vec3(0.1875f, 0.0625f, 0.0f);
    piece7.startPos = glm::vec3(0.1875f, 0.0625f, 0.0f);
    piece7.endPos = glm::vec3(0.3875f, 0.4028f, 0.0f);
    piece7.startDeg = 0.0f;
    piece7.endDeg = 135.0f;
    piece7.startScale = glm::vec3(1.0f);
    //This is the flip
    piece7.endScale = glm::vec3(-1.0f, 1.0f, 1.0f);
    pieces.push_back(piece7);

    // Now this is going to send all of our 7 shapes to the graphic card
    for (auto& piece : pieces) {
        createShapeBuffers(piece);
    }

    //Load our 2 shader programs (ver2d and frag2d.glsl)
    GLuint shaderProgram = initShader("vert2d.glsl", "frag2d.glsl");
    glUseProgram(shaderProgram); // Tell OpenGL to use these programs to draw them

    //Find our transform variabvle inside teh shader program 
    GLint transformLoc = glGetUniformLocation(shaderProgram, "transform");

    //Create a master instruction to center and zoom our drawring
    float viewScale = 0.98f; //Small border 
    glm::mat4 screenTransform(1.0f);
    screenTransform = glm::translate(screenTransform, glm::vec3(-0.5f, -0.5f, 0.0f)); // Center it
    screenTransform = glm::scale(screenTransform, glm::vec3(2.0f * viewScale, 2.0f * viewScale, 1.0f)); // Scale it up

    //Set up the animation timing
    double startTime = glfwGetTime(); // Get the time the program started
    double staticPauseDuration = 2.0; // We want to wait 2 seconds at the start
    double animDuration = 5.0;        // The animation should take 5 seconds
    double animStartTime = startTime + staticPauseDuration; // When the animation should start
    double animEndTime = animStartTime + animDuration;    // When the animation should end

    //The main loop this should run 60 times a second
    while (!glfwWindowShouldClose(window)) {

        //Animation
        double currentTime = glfwGetTime(); // Get the current time
        float animProgress = 0.0f; // 0.0 = start, 1.0 = end

        // Figure out the animation progress 
        if (currentTime < animStartTime) {
            // We're still in the pause
            animProgress = 0.0f;
        }
        else if (currentTime < animEndTime) {
            // Aniamting
            animProgress = (float)((currentTime - animStartTime) / animDuration);
        }
        else {
            // The animation is finished.
            animProgress = 1.0f;
        }

        //Drawring

        //Wipe the window clean
        glClear(GL_COLOR_BUFFER_BIT);

        // 2. Loop through all 7 pieces 
        for (const auto& piece : pieces) {
            // 3. Call our math isntruction to get the "instruction matrix"
            //    for this shape at this current momemts in the animation.
            glm::mat4 model = calculateModelMatrix(
                piece.startPos, piece.endPos,
                piece.startDeg, piece.endDeg,
                piece.startScale, piece.endScale,
                piece.pivot, animProgress
            );

            //Combine the piece's move with the widnows zoom
            glm::mat4 finalTransform = screenTransform * model;

            // 5. Send this final master isntruction to our shader program
            glUniformMatrix4fv(transformLoc, 1, GL_FALSE, glm::value_ptr(finalTransform));

            //Get ready to draw thsi piece shape 
            glBindVertexArray(piece.vao);
            //Start drawring it 
            glDrawArrays(GL_TRIANGLES, 0, piece.vertexCount);
        }

        // 8. Tell OpenGL we're done drawing for now.
        glBindVertexArray(0);

        //Show the picture we just draw 
        glfwSwapBuffers(window);

        // 10. check is the user is trying to close the window 
        glfwPollEvents();
    } // End of the main loop. Go back to the while and repeat.


    //Cleanup this will run asfter the window is closed 

    // Go through all our pieces
    for (const auto& piece : pieces) {
        // and tell the graphics card to delete the shape data to free up memory.
        glDeleteVertexArrays(1, &piece.vao);
        glDeleteBuffers(1, &piece.vbo);
    }
    // Delete the shader programs
    glDeleteProgram(shaderProgram);

    // Shut down the window system
    glfwTerminate();
    return 0; // End the program.
}
