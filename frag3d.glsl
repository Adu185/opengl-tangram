// Fragment Shader — runs once for each pixel on screen.
//
// It decides what colour each pixel should be
// based on the light position, object colour, and viewing angle.
// This is what creates the shiny, realistic lighting.
#version 330 core
in vec3 FragPos;
in vec3 Normal;
in vec3 LocalPos;
out vec4 FragColor;

uniform vec3 objectColor;
uniform vec3 lightColor;
uniform vec3 lightPos;
uniform vec3 viewPos;

uniform bool isLight;
// draw the lamp cube
uniform bool useTexture;  // apply procedural checker
uniform float texScale;   // checker density 
uniform vec3 texTint;
// tint for the checker 

void main() {
    if (isLight) { FragColor = vec4(lightColor, 1.0); return;
    }

    // Lighting
    vec3 N = normalize(Normal);
    vec3 L = normalize(lightPos - FragPos);
    vec3 V = normalize(viewPos  - FragPos);


    float ambientStrength = 0.22;
    vec3 ambient  = ambientStrength * lightColor;
    float diff    = max(dot(N, L), 0.0);
    vec3 diffuse  = diff * lightColor;
    vec3 R = reflect(-L, N);
    float specularStrength = 0.20;
    float spec = pow(max(dot(V, R), 0.0), 16.0);
    vec3 specular = specularStrength * spec * lightColor;

    vec3 baseColor = objectColor;
    // Procedural checker for textured pieces (square only in our draw loop)
    if (useTexture) {
        // Use LocalPos.xy so it sticks to the piece even if moved/rotated
        float u = floor(LocalPos.x * texScale);
        float v = floor(LocalPos.y * texScale);
        float checker = mod(u + v, 2.0);
        // 0 or 1
        vec3 lightTile = texTint;
        // e.g., white
        vec3 darkTile  = texTint * vec3(0.75,0.75,0.75);
        // darker
        vec3 texCol = mix(lightTile, darkTile, checker);
        // Mix with the piece's object color so it fits your palette
        baseColor = mix(objectColor, texCol, 0.40);
    }

    vec3 result = (ambient + diffuse + specular) * baseColor;
    FragColor = vec4(result, 1.0);
}