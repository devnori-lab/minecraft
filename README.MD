# initial setup

glfw: opens window, creates context (2d/3d)
glew: loads opengl's functions
glm: maths (vectors, matrices etc)




# How the GPU draws
```
your vertex data  →  VERTEX SHADER  →  rasterizer  →  FRAGMENT SHADER  →  screen
(positions in      (runs once per     (works out       (runs once per
 a GPU buffer)      vertex: "where     which pixels     pixel: "what
                    does it go?")      are covered)     colour is it?")



```


helper func: links shaders to program
program: helps us draw on window

VBO-vertex buffer object
VAO-vertex array object
NDC-normalized device coordinates (-1,1) from center of screen



Matrix	::::
-Model	Where is this object, how is it rotated and scaled?	Each chunk's position in the world
-View	Where is the camera, and which way does it face?	The player's eyes (Lesson 5)
-Projection	How does 3D get flattened to 2D?	Field of view, aspect ratio, how far you can see



glm::lookAt(eye,target,up) // this builds a view matrix

delta time: dt: to make fps constant

mipmap: optimizing texture for far objects.


CHUNK PLAN::
render distance R = 8:

  generate (block data only)  within R + 1
  mesh (and draw)             within R, and only if all 4 neighbours exist
  unload                      beyond R + 2



# Build and run
```
cmake -S . -B build -G Ninja && cmake --build build && ./build/mc
```