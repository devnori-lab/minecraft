#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/trigonometric.hpp>
#include <iostream>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "Camera.h"
#include "Shader.h"
#include "Texture.h"
#include "World.h"
#include "LineMesh.h"
#include <vector>
#include "Player.h"
#include "TextRenderer.h"
#include "UIRenderer.h"

using namespace std;


 
// resize
void resize(GLFWwindow*, int width, int height){
    //(void)window; // not needed
    glViewport(0, 0, width, height);
}

static double g_scroll = 0.0;  
void onScroll(GLFWwindow*, double /*xoffset*/, double yoffset) {
    g_scroll += yoffset;
}

// ---- block grid layout (pixels) ----
constexpr int   GRID_COLS = 8;
constexpr float SLOT = 48.0f;   // one cell
constexpr float ICON = 36.0f;   // block picture inside a cell
constexpr float PAD  = 12.0f;   // panel border around the cells

constexpr int GRID_BLOCKS = static_cast<int>(BlockType::Count) - 1;   // every block except Air

struct Grid {
    float left, top;   // top-left of the first cell
    int rows;
};

// grid centred on the screen
Grid gridLayout(int fbw, int fbh) {
    int rows = (GRID_BLOCKS + GRID_COLS - 1) / GRID_COLS;   // divide rounding UP
    return { (fbw - GRID_COLS * SLOT) / 2.0f, (fbh - rows * SLOT) / 2.0f, rows };
}

// top-left of cell i. Used by BOTH drawing and clicking.
glm::vec2 slotPos(const Grid& g, int i) {
    return { g.left + (i % GRID_COLS) * SLOT, g.top + (i / GRID_COLS) * SLOT };
}


int main (){
    // start GLFW
    if (!glfwInit()){
        cout<<"Failed to init GLFW\n";
        return 1;
    }
    // ask for context
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // create window
    GLFWwindow* window = glfwCreateWindow(1280, 720, "Minecraft", nullptr, nullptr);
    if(!window){
        cout<<"failed to create window\n";
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, resize);
    glfwSetScrollCallback(window, onScroll);
    // time to use glew: loading opengl functions
    GLenum error = glewInit();
    if(error!= GLEW_OK && error!= GLEW_ERROR_NO_GLX_DISPLAY){
        cout << "failed to init glew: "<< glewGetErrorString(error)<<endl;
        glfwTerminate();
        return 1;
    }
    cout << "OpenGl: "<< glGetString(GL_VERSION)<<endl;


    // hides and lock the cursor
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    if(glfwRawMouseMotionSupported()){
        glfwSetInputMode(window, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);
    }
    glfwSwapInterval(1);//vsync: waiting for monitor refresh

    {
        Shader shader(ASSET_DIR "shaders/basic.vert", ASSET_DIR "shaders/basic.frag");
        Texture atlas(ASSET_DIR "textures/atlas.png", 4);   // 16px tiles → max mip level 4
        shader.use();
        shader.setInt("uTexture",0);
        
        Shader lineShader(ASSET_DIR "shaders/line.vert", ASSET_DIR "shaders/line.frag");

        // 12 edges of a 1x1x1 cube from (0,0,0) to (1,1,1)
        LineMesh outline({
            0,0,0, 1,0,0,   1,0,0, 1,0,1,   1,0,1, 0,0,1,   0,0,1, 0,0,0,   // bottom square
            0,1,0, 1,1,0,   1,1,0, 1,1,1,   1,1,1, 0,1,1,   0,1,1, 0,1,0,   // top square
            0,0,0, 0,1,0,   1,0,0, 1,1,0,   1,0,1, 1,1,1,   0,0,1, 0,1,1,   // 4 vertical edges
        });

        // a "+" in the middle of the screen, in NDC
        const float s = 0.02f;
        LineMesh crosshair({
            -s, 0, 0,   s, 0, 0,
             0,-s, 0,   0, s, 0,
        });

        BlockType selected = BlockType::Planks;
        bool leftWasDown = false, rightWasDown = false;
      

        World world;
        // world.generateArea(4);
       


        Camera camera(glm::vec3(0.0f, 50.0f, 30.0f));
        camera.pitch = -30.0f;
        Player player(glm::vec3(0.5f, 60.0f, 0.5f));   // drop in from the sky
        bool fWasDown = false;







        glEnable(GL_DEPTH_TEST); // going 3d!!
        glEnable(GL_CULL_FACE); // back of triangle becomes invisible
        

        double lastX, lastY;
        glfwGetCursorPos(window, &lastX, &lastY);
        double lastTime = glfwGetTime();

        // game loop
        bool wireframe = false;
        bool f1WasDown = false;
        BlockType shownInTitle = BlockType::Air;


        TextRenderer text;
        Shader uiShader(ASSET_DIR "shaders/ui.vert", ASSET_DIR "shaders/ui.frag");
        uiShader.use();
        uiShader.setInt("uTexture", 0);
        UIRenderer ui;
        bool inventoryOpen = false, eWasDown = false;

        bool showDebug = false, f3WasDown = false;
        int frames = 0, fps = 0;
        double fpsTimer = glfwGetTime();

        while (!glfwWindowShouldClose(window)){
            glfwPollEvents(); // handles input and window event

            // E: open/close the block grid
            bool eDown = glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS;
            if (eDown && !eWasDown) {
                inventoryOpen = !inventoryOpen;
                glfwSetInputMode(window, GLFW_CURSOR,
                                 inventoryOpen ? GLFW_CURSOR_NORMAL : GLFW_CURSOR_DISABLED);
                glfwGetCursorPos(window, &lastX, &lastY);   // forget the jump → camera won't spin
            }
            eWasDown = eDown;

            // camera control
            double time = glfwGetTime();
            float dt = (float)(time-lastTime);
            dt = min(dt, 0.1f);   // after a freeze (dragging the window), don't simulate a giant step
            lastTime=time;
            frames++;
            if (time - fpsTimer >= 0.5) {               // update twice a second, so it's readable
                fps = static_cast<int>(frames / (time - fpsTimer) + 0.5);
                frames = 0;
                fpsTimer = time;
            }

            double mx, my;
            glfwGetCursorPos(window, &mx, &my);
            if (!inventoryOpen) camera.MouseControl((float)(mx-lastX), (float)(my-lastY));
            lastX = mx;
            lastY = my;













            // ---- player input ----
            float f = 0.0f, r = 0.0f;  // gravity still works
            if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) f += 1.0f;
            if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) f -= 1.0f;
            if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) r += 1.0f;
            if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) r -= 1.0f;
            bool space = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;
            bool shift = glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS;
            if (inventoryOpen) { f = r = 0.0f; space = shift = false; } 

            // F: toggle flying
            bool fDown = glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS;
            if (fDown && !fWasDown) {
                player.flying = !player.flying;
                player.velocity = glm::vec3(0.0f);
            }
            fWasDown = fDown;

            // ---- physics (only once the ground under us exists) ----
            if (world.isLoadedAt(player.position.x, player.position.z)) {
                player.update(world, f, r, space, shift, camera.yaw, dt);
            }
            camera.position = player.eyePosition();

            world.update(player.position);


















            // F1: toggle wireframe (only on the frame the key goes down)
            bool f1Down = glfwGetKey(window, GLFW_KEY_F1) == GLFW_PRESS;
            if (f1Down && !f1WasDown) {
                wireframe = !wireframe;
                glPolygonMode(GL_FRONT_AND_BACK, wireframe ? GL_LINE : GL_FILL);
            }
            f1WasDown = f1Down;
            bool f3Down = glfwGetKey(window, GLFW_KEY_F3) == GLFW_PRESS;
            if (f3Down && !f3WasDown) showDebug = !showDebug;
            f3WasDown = f3Down;
            if (glfwGetKey(window, GLFW_KEY_ESCAPE)==GLFW_PRESS){
                glfwSetWindowShouldClose(window, true);
            }
            glClearColor(0.5f, 0.8f, 0.8f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); // pipe means both buffer get delete simultaneously

            // glUseProgram(shaderProg);
            shader.use(); // program is used here // every update comes after this

            atlas.bind(0);
     
            int fbw, fbh; // frame buffer width/height
            glfwGetFramebufferSize(window, &fbw, &fbh);
            // float aspect = fbw/fbh;
            float aspect = (fbh>0) ? (float)fbw/(float)fbh : 1.0f;

            // glm::mat4 model = glm::rotate(glm::mat4(1.0f), (float)glfwGetTime(), glm::vec3(0.5f, 1.0f, 0.0f)); // vec3 is the axis of rotation

            // glm::mat4 view = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, -3.0f)); // camera at a distance
            glm::mat4 view = camera.getViewMatrix();
        
            glm::mat4 projection = glm::perspective(glm::radians(camera.fov), aspect, 0.1f, 500.0f);



            // shader.setMat4("uModel", model);
            shader.setMat4("uView", view);
            shader.setMat4("uProjection", projection);

            world.update(camera.position);            
///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
            // ---- what am I looking at? ----
            RayHit hit = world.raycast(camera.position, camera.getFront(), 6.0f);

            // ---- left click: break ----
            bool leftDown = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
            if (leftDown && !leftWasDown && hit.hit &&
                isBreakable(world.getBlock(hit.block.x, hit.block.y, hit.block.z))) {
                world.setBlock(hit.block.x, hit.block.y, hit.block.z, BlockType::Air);
            }
                        // ---- block grid: which cell is under the mouse? ----
            int hovered = -1;
            float mousePx = 0.0f, mousePy = 0.0f;
            if (inventoryOpen) {
                int ww, wh;
                glfwGetWindowSize(window, &ww, &wh);
                if (ww > 0 && wh > 0) {
                    // cursor is in WINDOW units; we draw in FRAMEBUFFER pixels
                    mousePx = (float)(mx * fbw / ww);
                    mousePy = (float)(my * fbh / wh);
                }
                Grid g = gridLayout(fbw, fbh);
                for (int i = 0; i < GRID_BLOCKS; i++) {
                    glm::vec2 s = slotPos(g, i);
                    if (mousePx >= s.x && mousePx < s.x + SLOT &&
                        mousePy >= s.y && mousePy < s.y + SLOT) hovered = i;
                }
                if (leftDown && !leftWasDown && hovered >= 0) {
                    selected = static_cast<BlockType>(hovered + 1);   // cell 0 = type 1 (skip Air)
                }
            }
            leftWasDown = leftDown;

            // ---- right click: place against the hit face ----
            bool rightDown = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
            if (rightDown && !rightWasDown && hit.hit && hit.normal != glm::ivec3(0)) {
                glm::ivec3 p = hit.block + hit.normal;
                if (!player.overlapsBlock(p)) {
                    world.setBlock(p.x, p.y, p.z, selected);
                }
            }
            rightWasDown = rightDown;


            for (int n = 1; n <= 9; n++) {
                if (glfwGetKey(window, GLFW_KEY_0 + n) == GLFW_PRESS) {
                    selected = static_cast<BlockType>(n);
                }
            }
            if (g_scroll != 0.0) {
                int count = static_cast<int>(BlockType::Count) - 1;   // 15 real blocks
                int idx   = static_cast<int>(selected) - 1;           // 0..14
                int step  = (g_scroll > 0.0) ? -1 : 1;                 // wheel up = previous
                idx = (idx + step + count) % count;                    // wrap both ways
                selected = static_cast<BlockType>(idx + 1);
                g_scroll = 0.0;
            }
            if (selected != shownInTitle) {
                string title = string("Minecraft - ") + getBlockInfo(selected).name;
                glfwSetWindowTitle(window, title.c_str());
                shownInTitle = selected;
            }
///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
            world.draw(shader);
            // ---- outline around the targeted block ----
            if (hit.hit) {
                glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(hit.block) - glm::vec3(0.002f));
                model = glm::scale(model, glm::vec3(1.004f));   // a hair bigger than the block
                lineShader.use();
                lineShader.setMat4("uMVP", projection * view * model);
                lineShader.setVec3("uColor", glm::vec3(0.0f));   // black
                outline.draw();
            }

            // ---- crosshair, on top of everything ----
            lineShader.use();
            lineShader.setMat4("uMVP", glm::scale(glm::mat4(1.0f), glm::vec3((float)fbh / (float)fbw, 1.0f, 1.0f)));
            lineShader.setVec3("uColor", glm::vec3(1.0f));       // white
            glDisable(GL_DEPTH_TEST);
            crosshair.draw();
            glEnable(GL_DEPTH_TEST);

            // ---- block grid ----
            if (inventoryOpen) {
                glDisable(GL_DEPTH_TEST);
                glDisable(GL_CULL_FACE);                              // flipped y reverses winding
                glEnable(GL_BLEND);
                glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);    // src*a + dst*(1-a)
                if (wireframe) glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

                Grid g = gridLayout(fbw, fbh);
                float panelW = GRID_COLS * SLOT + 2 * PAD;
                float panelH = g.rows * SLOT + 2 * PAD;

                // painter's order: back to front
                ui.rect(0, 0, (float)fbw, (float)fbh, glm::vec4(0, 0, 0, 0.45f));      // dim world
                ui.rect(g.left - PAD, g.top - PAD, panelW, panelH, glm::vec4(0.78f, 0.78f, 0.78f, 1));
                ui.border(g.left - PAD, g.top - PAD, panelW, panelH, 3, glm::vec4(0.2f, 0.2f, 0.2f, 1));

                for (int i = 0; i < GRID_BLOCKS; i++) {
                    glm::vec2 s = slotPos(g, i);
                    BlockType type = static_cast<BlockType>(i + 1);
                    float off = (SLOT - ICON) / 2.0f;

                    ui.rect(s.x + 2, s.y + 2, SLOT - 4, SLOT - 4, glm::vec4(0.55f, 0.55f, 0.55f, 1)); // cell
                    ui.tile(s.x + off, s.y + off, ICON, ICON, getBlockInfo(type).side);               // icon
                    if (i == hovered)
                        ui.rect(s.x + 2, s.y + 2, SLOT - 4, SLOT - 4, glm::vec4(1, 1, 1, 0.35f));     // glow
                    if (type == selected)
                        ui.border(s.x, s.y, SLOT, SLOT, 3, glm::vec4(1.0f, 0.85f, 0.1f, 1));          // picked
                }
                ui.flush(uiShader, glm::ortho(0.0f, (float)fbw, (float)fbh, 0.0f));

                // tooltip: block name next to the mouse (font units = pixels / 2)
                if (hovered >= 0) {
                    lineShader.use();
                    lineShader.setMat4("uMVP", glm::scale(glm::ortho(0.0f, (float)fbw, (float)fbh, 0.0f),
                                                          glm::vec3(2.0f, 2.0f, 1.0f)));
                    lineShader.setVec3("uColor", glm::vec3(1.0f));
                    text.draw(mousePx / 2 + 8, mousePy / 2 - 6,
                              getBlockInfo(static_cast<BlockType>(hovered + 1)).name);
                }

                if (wireframe) glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
                glDisable(GL_BLEND);
                glEnable(GL_CULL_FACE);
                glEnable(GL_DEPTH_TEST);
            }

















            // ---- F3 debug screen ----
            if (showDebug) {
                glm::vec3 p = player.position;
                glm::ivec3 b(glm::floor(p));
                int cx = static_cast<int>(floor(p.x / Chunk_Size));
                int cz = static_cast<int>(floor(p.z / Chunk_Size));

                // yaw -90 = looking down -Z. Minecraft calls -Z north, +X east.
                static const char* DIRS[] = { "east (+X)", "south (+Z)", "west (-X)", "north (-Z)" };
                float a = fmod(fmod(camera.yaw, 360.0f) + 360.0f, 360.0f);   // 0..360, even for negative yaw
                const char* facing = DIRS[static_cast<int>((a + 45.0f) / 90.0f) % 4];

                char target[96] = "Looking at: nothing";
                if (hit.hit) {
                    snprintf(target, sizeof(target), "Looking at: %d %d %d  %s",
                             hit.block.x, hit.block.y, hit.block.z,
                             getBlockInfo(world.getBlock(hit.block.x, hit.block.y, hit.block.z)).name);
                }

                char info[1024];
                snprintf(info, sizeof(info),
                    "OpenGL Minecraft   %d fps\n"
                    "\n"
                    "XYZ: %.3f / %.3f / %.3f\n"
                    "Block: %d %d %d\n"
                    "Chunk: %d %d %d in %d %d\n"
                    "Facing: %s  (%.1f / %.1f)\n"
                    "\n"
                    "Mode: %s   On ground: %s\n"
                    "Velocity: %.2f / %.2f / %.2f\n"
                    "Chunks loaded: %zu\n"
                    "Selected: %s\n"
                    "%s\n",
                    fps,
                    p.x, p.y, p.z,
                    b.x, b.y, b.z,
                    b.x - cx * Chunk_Size, b.y, b.z - cz * Chunk_Size, cx, cz,
                    facing, camera.yaw, camera.pitch,
                    player.flying ? "flying" : "walking", player.onGround ? "yes" : "no",
                    player.velocity.x, player.velocity.y, player.velocity.z,
                    world.chunkCount(),
                    getBlockInfo(selected).name,
                    target);

                // 2D overlay: no depth, no culling (the flipped y reverses the winding), always filled
                glDisable(GL_DEPTH_TEST);
                glDisable(GL_CULL_FACE);
                if (wireframe) glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

                // (0,0) = top-left pixel, y down, like the font. Then 2x bigger.
                glm::mat4 screen = glm::ortho(0.0f, (float)fbw, (float)fbh, 0.0f);
                screen = glm::scale(screen, glm::vec3(2.0f, 2.0f, 1.0f));

                lineShader.use();
                // shadow: black copy shifted 1 unit right/down → readable on any background
                lineShader.setMat4("uMVP", glm::translate(screen, glm::vec3(1.0f, 1.0f, 0.0f)));
                lineShader.setVec3("uColor", glm::vec3(0.0f));
                text.draw(4, 4, info);
                lineShader.setMat4("uMVP", screen);
                lineShader.setVec3("uColor", glm::vec3(1.0f));
                text.draw(4, 4, info);

                if (wireframe) glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
                glEnable(GL_CULL_FACE);
                glEnable(GL_DEPTH_TEST);
            }




            glfwSwapBuffers(window);
        }

    }
    
    // glDeleteProgram(shaderProg);
    glfwDestroyWindow(window);
    glfwTerminate();
    


    return 0;
}