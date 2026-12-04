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

using namespace std;


 
// resize
void resize(GLFWwindow*, int width, int height){
    //(void)window; // not needed
    glViewport(0, 0, width, height);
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
        camera.speed = 20.0f;







        glEnable(GL_DEPTH_TEST); // going 3d!!
        glEnable(GL_CULL_FACE); // back of triangle becomes invisible
        

        double lastX, lastY;
        glfwGetCursorPos(window, &lastX, &lastY);
        double lastTime = glfwGetTime();

        // game loop
        bool wireframe = false;
        bool f1WasDown = false;
        while (!glfwWindowShouldClose(window)){
            glfwPollEvents(); // handles input and window events

            // camera control
            double time = glfwGetTime();
            float dt = (float)(time-lastTime);
            lastTime=time;
            double mx, my;
            glfwGetCursorPos(window, &mx, &my);
            camera.MouseControl((float)(mx-lastX), (float)(my-lastY));
            lastX = mx;
            lastY = my;

            // player movements
            float f=0.0f, r=0.0f, u=0.0f;
            if(glfwGetKey(window, GLFW_KEY_W)==GLFW_PRESS) f+=1.0f;
            if(glfwGetKey(window, GLFW_KEY_S)==GLFW_PRESS) f-=1.0f;
            if(glfwGetKey(window, GLFW_KEY_D)==GLFW_PRESS) r+=1.0f;
            if(glfwGetKey(window, GLFW_KEY_A)==GLFW_PRESS) r-=1.0f;
            if(glfwGetKey(window, GLFW_KEY_SPACE)==GLFW_PRESS) u+=1.0f;
            if(glfwGetKey(window, GLFW_KEY_LEFT_SHIFT)==GLFW_PRESS) u-=1.0f;
            camera.move(f,r,u,dt);

                        // F1: toggle wireframe (only on the frame the key goes down)
            bool f1Down = glfwGetKey(window, GLFW_KEY_F1) == GLFW_PRESS;
            if (f1Down && !f1WasDown) {
                wireframe = !wireframe;
                glPolygonMode(GL_FRONT_AND_BACK, wireframe ? GL_LINE : GL_FILL);
            }
            f1WasDown = f1Down;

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
            if (leftDown && !leftWasDown && hit.hit) {
                world.setBlock(hit.block.x, hit.block.y, hit.block.z, BlockType::Air);
            }
            leftWasDown = leftDown;

            // ---- right click: place against the hit face ----
            bool rightDown = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
            if (rightDown && !rightWasDown && hit.hit && hit.normal != glm::ivec3(0)) {
                glm::ivec3 p = hit.block + hit.normal;
                world.setBlock(p.x, p.y, p.z, selected);
            }
            rightWasDown = rightDown;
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








            glfwSwapBuffers(window);
        }

    }
    
    // glDeleteProgram(shaderProg);
    glfwDestroyWindow(window);
    glfwTerminate();
    


    return 0;
}