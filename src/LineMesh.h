#pragma once
#include <GL/glew.h>
#include <vector>

class LineMesh{

    public:
        explicit LineMesh(const std::vector<float>& points);
        ~LineMesh();
        LineMesh(const LineMesh&) = delete;
        LineMesh& operator =(const LineMesh) = delete;
        
        void draw() const;
    
    private:
        GLuint m_vao= 0,m_vbo=0;
        GLsizei m_count =0; //no. of pints 

};