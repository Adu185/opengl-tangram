
#version 330 core
// This program runs for every pixel inside our shapes.

in vec3 interpColor; 
//Gets the blended color for this specific pixel

out vec4 FragColor;
//The finalk colour for the screen 


void main()//This program satrst here
{
    FragColor = vec4(interpColor, 1.0); //The main job colouir this one pixel 
}
