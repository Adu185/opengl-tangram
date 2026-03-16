
#version 330 core

//This program runs for every corner of the shape
//Its job is to figure out where that corner goes on the screen.

// The corner's position 
layout (location = 0) in vec3 position;
// The corner's color 
layout (location = 1) in vec3 color;

//  Send the color to the next program
out vec3 interpColor;

//  The "master move instruction" (
uniform mat4 transform;

// This program starts here
void main()
{
    // 1. Pass the color along.
    interpColor = color;
    
    // 2. The main job is to calculate the corner final spot on the screen
    gl_Position = transform * vec4(position, 1.0);
}