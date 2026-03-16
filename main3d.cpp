//3D Tanagram Part 2

// There are two camera modes:
//   - "Aligned mode": this gives a flat, front view of the tangram — used for submission.
//   - "Free mode": this lets you move the camera around and look at it in 3D.

// Controls:
//   F  -> Aligned mode (Front View)
//   G  -> Free mode (Orbit Mode/ free mode)
//   Arrow keys -> orbit camera (Free mode only)
//   W / S     -> zoom in/out (Free mode only)
//   P / O     -> toggle Perspective / Orthographic (Free mode only)
//   R         -> reset camera (Free mode only)
#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>

#define GLEW_STATIC
#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <glm/mat4x4.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "shader.h" // initShader("vert.glsl","frag.glsl")

// This function automatically updates the size of the drawing area
// if the user resizes the window.
static void framebuffer_size_callback(GLFWwindow*, int w, int h) { glViewport(0, 0, w, h); }//ensure that the application adapts correctly specifically to any changes in the widnow or frame buffer size to keep the window correc
//This function sets up erveything needed to open a window the 3d scene will be drawn.
//It also prepares the OpenGL so that graphic commands willl work properly.
static bool makeWindow(GLFWwindow** out, int w, int h, const char* title) {//declares a function make window, statsic bool means teh function is loimted tot he current file and bool means tjhe function returns as a boolean file. True or false. if the window is created successfully
    //Create a window with the given width, height and title.
    //If anyhting fails, it waill safely stop the program.
    if (!glfwInit()) return false;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);//error checks to see if the window was correctly made if not it would termiante the window
    *out = glfwCreateWindow(w, h, title, nullptr, nullptr);
    if (!*out) { glfwTerminate(); return false; }
    glfwMakeContextCurrent(*out);
    glfwSetFramebufferSizeCallback(*out, framebuffer_size_callback);
    glewExperimental = GL_TRUE;
    return glewInit() == GLEW_OK;
}

// mesh types
struct V { glm::vec3 p, n; };
//A "vertex" is one corner point of a 3D shape
//Each Vertex stores two things:
// - p; the position (where the corner is in 3D Space)
// - n: the normal (which way the surface is facing, for lightning)
struct Mesh { GLuint vao = 0, vbo = 0; GLsizei cnt = 0; };//Minimal mesh container: a VAO+VBO pair and the number of vertices.

// add one triangle to a CPU-side buffer
static void tri(std::vector<V>& v, glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 n) {
    //This helper function adds one traingle o to our list of points 
    //OpenGL draws everything using small triangles joined toegther 
    //We save the three corners (a,b,c) and which direction this triangle faces (n).
    v.push_back({ a,n }); v.push_back({ b,n }); v.push_back({ c,n });
}
//This function takes a flat 2D outline (like a triangle or square)
//and turns it into a solid 3D block by giving it thickness 

//It builds a front face (the front surface), a back face(back surface) and side walls (the edge connecting the two)
//Then we tell OpenGL to store this block in its memory
//Which it can then be drawn later 
static Mesh makePrism(const std::vector<glm::vec2>& poly, float thickness) {
    //"Poly" is a ;list of 2D points
    //"thickness" controls how thich the shape is 
    //Each face is made of tiny traingles so the computer can render it 
    std::vector<V> vv; if (poly.size() < 3) return {};
    float hz = thickness * 0.5f;
    auto P = [&](glm::vec2 q, float z) { return glm::vec3(q.x, q.y, z); };

    // front and backs
    glm::vec3 nF(0, 0, 1), nB(0, 0, -1);
    for (size_t i = 1; i + 1 < poly.size(); ++i) {
        tri(vv, P(poly[0], +hz), P(poly[i], +hz), P(poly[i + 1], +hz), nF);
        tri(vv, P(poly[0], -hz), P(poly[i + 1], -hz), P(poly[i], -hz), nB);
    }
    // sides
    for (size_t i = 0; i < poly.size(); ++i) {
        size_t j = (i + 1) % poly.size();
        glm::vec3 a = P(poly[i], +hz), b = P(poly[j], +hz), c = P(poly[j], -hz), d = P(poly[i], -hz);
        glm::vec3 n = glm::normalize(glm::cross(c - a, b - a));
        tri(vv, a, b, c, n);
        tri(vv, a, c, d, n);
    }

    // upload
    Mesh m;
    glGenVertexArrays(1, &m.vao);
    glGenBuffers(1, &m.vbo);
    glBindVertexArray(m.vao);
    glBindBuffer(GL_ARRAY_BUFFER, m.vbo);
    glBufferData(GL_ARRAY_BUFFER, vv.size() * sizeof(V), vv.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(V), (void*)offsetof(V, p)); glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(V), (void*)offsetof(V, n)); glEnableVertexAttribArray(1);
    glBindVertexArray(0);
    m.cnt = (GLsizei)vv.size();
    return m;
}

// small cube (to show light position)
static Mesh makeUnitCube() {
    const float s = .5f;
    glm::vec3 P[] = { {-s,-s,-s},{ s,-s,-s},{ s, s,-s},{-s, s,-s},
                   {-s,-s, s},{ s,-s, s},{ s, s, s},{-s, s, s} };
    int f[6][4] = { {0,1,2,3},{4,5,6,7},{3,2,6,7},{0,1,5,4},{0,3,7,4},{1,2,6,5} };
    glm::vec3 n[6] = { {0,0,-1},{0,0,1},{0,1,0},{0,-1,0},{-1,0,0},{1,0,0} };
    std::vector<V> vv;
    for (int i = 0; i < 6; ++i) {
        auto a = P[f[i][0]], b = P[f[i][1]], c = P[f[i][2]], d = P[f[i][3]];
        tri(vv, a, b, c, n[i]); tri(vv, a, c, d, n[i]);
    }
    Mesh m;
    glGenVertexArrays(1, &m.vao); glGenBuffers(1, &m.vbo);
    glBindVertexArray(m.vao);
    glBindBuffer(GL_ARRAY_BUFFER, m.vbo);
    glBufferData(GL_ARRAY_BUFFER, vv.size() * sizeof(V), vv.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(V), (void*)offsetof(V, p)); glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(V), (void*)offsetof(V, n)); glEnableVertexAttribArray(1);
    glBindVertexArray(0);
    m.cnt = (GLsizei)vv.size();
    return m;
}
//This builds a simple cube made from 12 triangle
// The cube is used as a tiny "lamp" symbol that shows where the light source is
// It helps to see the light moving around the tangram 
//

//This structure holds all the information for one tanagram piece
//Like for example; its colour, shape, starting position, and ending position
//It also stores how the piece rotataes or moves during the animation 
struct Piece {
    Mesh mesh; glm::vec3 col;//Mesh mesh - The actual 3D shape of the piece, glm::vec3 col; - teh colour of the piece
    glm::vec3 pivot, p0, p1, s0, s1;//glm::vec3 pivot; - the point around which it roataes, p0 - where it starts, p1 - where it enmds, s0 - starting scale, s1 - endingf scale 
    float r0, r1;//r0 - starting rotation, r1 - ending roatation 
    float z; // float z - small height offset so piece dont overlap visually 
};
//This purpose of this is to decide where each piece should be at any given moment 
//between the start and the end of the animation 

// model matrix at time t ∈ [0,1]
static glm::mat4 pieceModel(const Piece& P, float t) {
    glm::vec3 pos = glm::mix(P.p0, P.p1, t); pos.z += P.z;//t - is a value from 0 to 1
    float     ang = glm::mix(P.r0, P.r1, t);//t = 0 means the begining (the square)
    glm::vec3 scl = glm::mix(P.s0, P.s1, t);// t = 1 means the final tanagram picture 
    float lift = (t > 0 && t < 1) ? 0.06f * sin(t * 3.1415926f) : 0.0f;
    //I decided to lift the piece slightly in the air while its moving to make the animation look more natural and 3D
    glm::mat4 M(1.f);
    M = glm::translate(M, pos + glm::vec3(0, 0, lift));
    M = glm::rotate(M, glm::radians(ang), { 0,0,1 });
    M = glm::scale(M, scl);
    return glm::translate(M, -P.pivot);
}

//This handles how I plan on viewing the tangram 
//In alligned mode, the camera looks straight from the front 
//In Free mode, you are able to move the camer around to see from any angle
//aswell as zoom in and out, and switch between perspective and orthographic views 
struct Camera {
    bool freeMode = false; //This is asking if we are in free mode or aligned mode.
    bool persp = false;//Also asking the same for perspective on/off
    float yaw = 0.f, pitch = 0.f, dist = 3.f;//yaw - left-right angle, pitch - up-down angle, dist - distnace from the tangram 

    glm::mat4 view(const glm::vec3& target) const {
        float cp = cosf(pitch), sp = sinf(pitch), cy = cosf(yaw), sy = sinf(yaw);
        glm::vec3 f = glm::normalize(glm::vec3(sy * cp, sp, cy * cp));
        glm::vec3 eye = target - f * (persp ? dist : 3.f);
        return glm::lookAt(eye, target, { 0,1,0 });
    }//This builds the the "view" matrix which basically tells the program where teh camera is and what its looking at
    glm::vec3 eye(const glm::vec3& target) const {
        float cp = cosf(pitch), sp = sinf(pitch), cy = cosf(yaw), sy = sinf(yaw);
        glm::vec3 f = glm::normalize(glm::vec3(sy * cp, sp, cy * cp));
        return target - f * (persp ? dist : 3.f);
    }//Returns the camera's exact position in the world, used by lighting system to calculate reflections 
    void handle(GLFWwindow* w) {
        if (!freeMode) return;
        if (glfwGetKey(w, GLFW_KEY_LEFT) == GLFW_PRESS)  yaw -= 0.02f;
        if (glfwGetKey(w, GLFW_KEY_RIGHT) == GLFW_PRESS) yaw += 0.02f;
        if (glfwGetKey(w, GLFW_KEY_UP) == GLFW_PRESS)    pitch += 0.02f;
        if (glfwGetKey(w, GLFW_KEY_DOWN) == GLFW_PRESS)  pitch -= 0.02f;
        if (glfwGetKey(w, GLFW_KEY_W) == GLFW_PRESS)     dist -= 0.05f;
        if (glfwGetKey(w, GLFW_KEY_S) == GLFW_PRESS)     dist += 0.05f;
        if (glfwGetKey(w, GLFW_KEY_P) == GLFW_PRESS)     persp = true;
        if (glfwGetKey(w, GLFW_KEY_O) == GLFW_PRESS)     persp = false;
        if (glfwGetKey(w, GLFW_KEY_R) == GLFW_PRESS) { yaw = 0; pitch = 0; dist = 3; }
        pitch = glm::clamp(pitch, -1.2f, 1.2f);
        dist = glm::clamp(dist, 1.5f, 6.0f);
    }//This part handles keyboard input when in free mode, arrow keys handles teh camera angle
    //W and S zoom In/Out, P and O toggle perspective view, R resets the camera 
} cam;

// This makes the light slowly move in a circle around the tanagram
//This was done to show both sides of the tangram catching light over time 
struct LightOrbit {
    float R = 1.2f, H = 1.05f, speed = 0.6f;//R = how wide the circle is, H = height above the tanagram, speed = how fast it rotates 
    glm::vec3 pos(double t) const {//Uses  sin() and cos() to calculate he circular path
        float a = float(t) * speed;
        return { R * std::cos(a), H, R * std::sin(a) };
    }
} light;
//The main function runs the whole program step by step 
//First, we open a window and prepare OpenGL so we can draw 3D graphics 
//Then we define all seven tanagram pieces, their colours, shapes, and position 
//After that, we load the lighting shaders and starts the animation 
int main() {
    GLFWwindow* win = nullptr;
    const int W = 1000, H = 800;
    if (!makeWindow(&win, W, H, "COS6021-B Tangram 3D")) return -1;

    glEnable(GL_DEPTH_TEST);//Enable 3D depth so closer objects hide behind others 
    glClearColor(0.94f, 0.94f, 0.96f, 1);// Set the background colour 

    // colours
    glm::vec3 cLT1(1.0f, 0.4f, 0.7f), cLT2(0.0f, 0.5f, 1.0f),
        cST1(0.1f, 0.7f, 0.6f), cST2(1.0f, 0.0f, 0.0f),
        cMT(0.5f, 0.2f, 0.8f), cSQ(0.0f, 0.8f, 0.2f),
        cPAR(1.0f, 0.5f, 0.0f);//Define the colours for each tangram piece 

    // unit-square polygons
    auto LT1 = std::vector<glm::vec2>{ {0.00f,0.00f},{0.00f,0.50f},{0.25f,0.25f} };
    auto LT2 = std::vector<glm::vec2>{ {0.00f,0.50f},{0.50f,0.50f},{0.25f,0.25f} };
    auto ST1 = std::vector<glm::vec2>{ {0.125f,0.125f},{0.375f,0.125f},{0.25f,0.25f} };
    auto ST2 = std::vector<glm::vec2>{ {0.50f,0.25f},{0.50f,0.50f},{0.375f,0.375f} };
    auto MT = std::vector<glm::vec2>{ {0.25f,0.00f},{0.50f,0.00f},{0.50f,0.25f} };
    auto SQ = std::vector<glm::vec2>{ {0.25f,0.25f},{0.375f,0.125f},{0.50f,0.25f},{0.375f,0.375f} };
    auto PAR = std::vector<glm::vec2>{ {0.00f,0.00f},{0.25f,0.00f},{0.375f,0.125f},{0.125f,0.125f} };
    //Define the flat 2D outline of each piece in the rangle of 0 - 1 so they fit in the square grid.

    // meshes
    const float T = 0.20f;
    Mesh mLT1 = makePrism(LT1, T), mLT2 = makePrism(LT2, T), mST1 = makePrism(ST1, T),
        mST2 = makePrism(ST2, T), mMT = makePrism(MT, T), mSQ = makePrism(SQ, T),
        mPAR = makePrism(PAR, T), lamp = makeUnitCube();
    //Tuirn tthose outlines into real 3d objects 

    // unit square → centred
    glm::mat4 frame(1.f);
    frame = glm::translate(frame, { -0.5f,-0.5f,0 });
    frame = glm::scale(frame, { 2.0f * 0.98f, 2.0f * 0.98f, 1 });
    //Center everyhting in the window so its visible and neat.

    // pieces + animation targets
    //This sets up how each piece moves from the starting square to its final position in the tanagram picture 
    std::vector<Piece> P;
    glm::vec3 one(1, 1, 1); float z = 0, dz = 0.005f;
    P.push_back({ mLT1,cLT1,{0.25f,0.25f,0},{0.25f,0.25f,0},{0.30f,-0.10f,0},one,one,  0,-45,z }); z += dz;
    P.push_back({ mLT2,cLT2,{0.25f,0.25f,0},{0.25f,0.25f,0},{0.30f, 0.05f,0},one,one,  0,-45,z }); z += dz;
    P.push_back({ mMT ,cMT ,{0.50f,0.00f,0},{0.50f,0.00f,0},{-0.05f,0.15f,0},one,one,  0,180,z }); z += dz;
    P.push_back({ mST1,cST1,{0.25f,0.25f,0},{0.25f,0.25f,0},{0.476f,0.579f,0},one,one,0,-45,z }); z += dz;
    P.push_back({ mST2,cST2,{0.375f,0.375f,0},{0.375f,0.375f,0},{0.075f,0.275f,0},one,one,0,270,z }); z += dz;
    P.push_back({ mSQ ,cSQ ,{0.375f,0.25f,0},{0.375f,0.25f,0},{0.566f,-0.039f,0},one,one,0,-45,z }); z += dz;
    P.push_back({ mPAR,cPAR,{0.1875f,0.0625f,0},{0.1875f,0.0625f,0},{0.3875f,0.4028f,0},one,{-1,1,1},0,135,z });
    //Each pieces lien defines: what shape it is (mesh), what colour it is, where it starts (p0), where it ends (p1), 
    // its roataiuon and any flipping (like for the parralellagram) and finally a small z offset (so they dont overlap visually)

    //shader are tiny programes that tell the gpu how to draw shapes and colours 
    // shaders + uniforms
    GLuint prog = initShader("vert3d.glsl", "frag3d.glsl");//teh vertex shader (vert.glsl) moves the point of each shape
    //into the correct psoition on screen
    //The fragment shader (frag.glsl) decides the colour of each pixel based on the lighting and material colour 
    glUseProgram(prog);
    GLint uM = glGetUniformLocation(prog, "model"),//matrix that transforms, positioning, scales and rotates the triangles
        uV = glGetUniformLocation(prog, "view"),//matrix that transforms the coordinates of the entire scene to mathch the camera perspective to see the tangram
        uP = glGetUniformLocation(prog, "projection"),//matrix that define how the 3d delements are displayed on my 2d screen
        uC = glGetUniformLocation(prog, "objectColor"), //its a  uniform that passes the colour data to teh shader program which then uses irt to colour each triangle on the screen
        uLC = glGetUniformLocation(prog, "lightColor"), //is the uniform that passes the coour for the light in the animation
        uLP = glGetUniformLocation(prog, "lightPos"), // is the uniform that passes the position of the light to the shaders, so that they can calculate how the light hits the triangles so they can workout the positon of the shadows
        uEV = glGetUniformLocation(prog, "viewPos"), //coordinates of the camera in the 3d space
        uL = glGetUniformLocation(prog, "isLight"), //boolean for light
        uTex = glGetUniformLocation(prog, "useTexture"),//use texture is the uniform that tells the shader to apply textures to my trinagles
        uTexScale = glGetUniformLocation(prog, "texScale"),// textscale is the uniform that passes teh saclling information to the shaders so that they know how to properly tile and fit the trinagles properly
        uTexTint = glGetUniformLocation(prog, "texTint");// select which shape should get the texture
    //here we load both shaders, connect them and tell the program where to find all the input
    //variables like "model", "view", "projection", etc.


    // timing: 2s hold then 5s assemble
    //This decides when the animation starts and how long it runs
    const double start = glfwGetTime();
    const double hold = 2.0, dur = 5.0;// hold  = how long the tangarm stays as a square before moving 
    const double tStart = start + hold, tEnd = tStart + dur;// dur = how long the animation last until all pieces reach the final positioon

    std::cout << "F=Aligned, G=Free, arrows rotate, W/S zoom, P/O proj, R reset\n";

    //This loop repeats many times per second 
    //Each time, it clears the screen, update the light and camera, 
    //and redraws all the shapes in their new psotions
    while (!glfwWindowShouldClose(win)) {
        glfwPollEvents();

        // mode toggle
        if (glfwGetKey(win, GLFW_KEY_F) == GLFW_PRESS) { cam.freeMode = false; cam.persp = false; cam.yaw = cam.pitch = 0; cam.dist = 3; }
        if (glfwGetKey(win, GLFW_KEY_G) == GLFW_PRESS) { cam.freeMode = true; }
        //check keyboard input F -> switches to submission view, G -> free mode.
        //The camera will only move if its in free mode 
        cam.handle(win);
        //clear the old frame before drawring the new one 
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // normalised animation time
        //calculate how far through the animation we are (t).
        //t = 0 means just started, t = 1 means fully finished 
        double now = glfwGetTime();
        float t = (now < tStart) ? 0.f : ((now < tEnd) ? float((now - tStart) / dur) : 1.f);

        // view / projection
        //update teh camera and light positions 
        glm::vec3 target(0, 0, 0);
        glm::mat4 V = cam.view(target);//camera view 
        float aspect = float(W) / float(H);
        glm::mat4 Pj = cam.persp//camera projection 
            ? glm::perspective(glm::radians(45.f), aspect, 0.1f, 100.f)
            : glm::ortho(-1.45f, 1.45f, -1.45f / aspect, 1.45f / aspect, 0.1f, 100.f);

        // orbiting light
        glm::vec3 Lpos = light.pos(now);//light rbit 

        // common uniforms
        //send camera and light info to the shader
        //This lets the gpu calculate lighting correctly 
        glUseProgram(prog);
        glUniformMatrix4fv(uV, 1, GL_FALSE, glm::value_ptr(V));
        glUniformMatrix4fv(uP, 1, GL_FALSE, glm::value_ptr(Pj));
        glUniform3f(uLC, 1, 1, 1);
        glUniform3f(uLP, Lpos.x, Lpos.y, Lpos.z);
        glm::vec3 eye = cam.eye(target);
        glUniform3f(uEV, eye.x, eye.y, eye.z);

        // draw pieces
        //draW each tanagram piece in its correct position for this frame
        //we multiply teh base "frame" by the model for that piece.
        glUniform1i(uL, GL_FALSE);
        for (const auto& x : P) {

            if (x.col == cSQ) {
                glUniform1i(uTex, GL_TRUE);
                glUniform1f(uTexScale, 8.0f);
                glUniform3f(uTexTint, 1.0f, 1.0f, 1.0f);
            }

            glm::mat4 M = frame * pieceModel(x, t);//Send colour and model matrix to GPU, then draw triangles 
            glUniformMatrix4fv(uM, 1, GL_FALSE, glm::value_ptr(M));
            glUniform3f(uC, x.col.r, x.col.g, x.col.b);
            glBindVertexArray(x.mesh.vao);
            glDrawArrays(GL_TRIANGLES, 0, x.mesh.cnt);

            glUniform1i(uTex, GL_FALSE);
        }
        glBindVertexArray(0);

        // light marker
        //Draw the small cube that shaows the moving light position 
        //It will glow white and move in a circle above the tangram 
        glUniform1i(uL, GL_TRUE);
        glm::mat4 ML = glm::translate(glm::mat4(1), Lpos)//
            * glm::scale(glm::mat4(1), glm::vec3(0.045f));
        glUniformMatrix4fv(uM, 1, GL_FALSE, glm::value_ptr(ML));
        glBindVertexArray(lamp.vao);
        glDrawArrays(GL_TRIANGLES, 0, lamp.cnt);
        glBindVertexArray(0);
        glUniform1i(uL, GL_FALSE);

        glfwSwapBuffers(win);// Swap biuffers this will make the new frame appear on screen 
    }
    //when you close the program this section deletes verything stored in the GPU ( shapes, buffer and sahders)
    //to free up memory before shuing
    auto kill = [&](Mesh& m) { glDeleteVertexArrays(1, &m.vao); glDeleteBuffers(1, &m.vbo); };
    for (auto& x : P) kill(x.mesh);
    kill(lamp);
    glDeleteProgram(prog);
    glfwTerminate();
    return 0;
}
