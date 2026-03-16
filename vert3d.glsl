//Vertex shader - runs for each corner of each shape 

//it psoitons each vertex in 3D space and sends information to the next shader for lighting
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

out vec3 FragPos;
out vec3 Normal;
out vec3 LocalPos;  // 

void main() {
    vec4 wp = model * vec4(aPos, 1.0);
    FragPos = wp.xyz;

   
    mat3 normalMatrix = transpose(inverse(mat3(model)));
    Normal = normalize(normalMatrix * aNormal);

    LocalPos = aPos;
    // piece-local coordinates
    gl_Position = projection * view * wp;
}