#include "Graphics/Renderer.hpp"

#include <cmath>
#include <cstring>
#include <iostream>

namespace Gambit {
namespace {

const char* vertexShader = R"(
attribute vec3 aPosition;
attribute vec3 aColor;
uniform mat4 uMVP;
varying vec3 vColor;

void main() {
    gl_Position = uMVP * vec4(aPosition, 1.0);
    vColor = aColor;
}
)";

const char* fragmentShader = R"(
precision mediump float;
varying vec3 vColor;

void main() {
    gl_FragColor = vec4(vColor, 1.0);
}
)";

struct Vertex {
    float x, y, z;
    float r, g, b;
};

const Vertex ground[] = {
    {-12,0,-12, 0.12f,0.22f,0.17f},
    { 12,0,-12, 0.12f,0.22f,0.17f},
    { 12,0, 12, 0.12f,0.22f,0.17f},
    {-12,0,-12, 0.12f,0.22f,0.17f},
    { 12,0, 12, 0.12f,0.22f,0.17f},
    {-12,0, 12, 0.12f,0.22f,0.17f}
};

const Vertex cube[] = {
    // Front
    {-0.5f,-0.5f, 0.5f, 0.1f,0.5f,0.9f},
    { 0.5f,-0.5f, 0.5f, 0.1f,0.5f,0.9f},
    { 0.5f, 0.5f, 0.5f, 0.2f,0.7f,1.0f},
    {-0.5f,-0.5f, 0.5f, 0.1f,0.5f,0.9f},
    { 0.5f, 0.5f, 0.5f, 0.2f,0.7f,1.0f},
    {-0.5f, 0.5f, 0.5f, 0.2f,0.7f,1.0f},

    // Back
    { 0.5f,-0.5f,-0.5f, 0.05f,0.3f,0.65f},
    {-0.5f,-0.5f,-0.5f, 0.05f,0.3f,0.65f},
    {-0.5f, 0.5f,-0.5f, 0.1f,0.4f,0.8f},
    { 0.5f,-0.5f,-0.5f, 0.05f,0.3f,0.65f},
    {-0.5f, 0.5f,-0.5f, 0.1f,0.4f,0.8f},
    { 0.5f, 0.5f,-0.5f, 0.1f,0.4f,0.8f},

    // Left
    {-0.5f,-0.5f,-0.5f, 0.08f,0.4f,0.75f},
    {-0.5f,-0.5f, 0.5f, 0.08f,0.4f,0.75f},
    {-0.5f, 0.5f, 0.5f, 0.15f,0.6f,0.9f},
    {-0.5f,-0.5f,-0.5f, 0.08f,0.4f,0.75f},
    {-0.5f, 0.5f, 0.5f, 0.15f,0.6f,0.9f},
    {-0.5f, 0.5f,-0.5f, 0.15f,0.6f,0.9f},

    // Right
    {0.5f,-0.5f, 0.5f, 0.08f,0.35f,0.7f},
    {0.5f,-0.5f,-0.5f, 0.08f,0.35f,0.7f},
    {0.5f, 0.5f,-0.5f, 0.15f,0.5f,0.85f},
    {0.5f,-0.5f, 0.5f, 0.08f,0.35f,0.7f},
    {0.5f, 0.5f,-0.5f, 0.15f,0.5f,0.85f},
    {0.5f, 0.5f, 0.5f, 0.15f,0.5f,0.85f},

    // Top
    {-0.5f,0.5f, 0.5f, 0.3f,0.75f,1.0f},
    { 0.5f,0.5f, 0.5f, 0.3f,0.75f,1.0f},
    { 0.5f,0.5f,-0.5f, 0.2f,0.6f,0.9f},
    {-0.5f,0.5f, 0.5f, 0.3f,0.75f,1.0f},
    { 0.5f,0.5f,-0.5f, 0.2f,0.6f,0.9f},
    {-0.5f,0.5f,-0.5f, 0.2f,0.6f,0.9f},

    // Bottom
    {-0.5f,-0.5f,-0.5f, 0.04f,0.2f,0.4f},
    { 0.5f,-0.5f,-0.5f, 0.04f,0.2f,0.4f},
    { 0.5f,-0.5f, 0.5f, 0.04f,0.2f,0.4f},
    {-0.5f,-0.5f,-0.5f, 0.04f,0.2f,0.4f},
    { 0.5f,-0.5f, 0.5f, 0.04f,0.2f,0.4f},
    {-0.5f,-0.5f, 0.5f, 0.04f,0.2f,0.4f}
};

void multiply(const float* a, const float* b, float* out) {
    float result[16]{};
    for (int col = 0; col < 4; ++col)
        for (int row = 0; row < 4; ++row)
            for (int k = 0; k < 4; ++k)
                result[col*4+row] += a[k*4+row] * b[col*4+k];
    for (int i = 0; i < 16; ++i) out[i] = result[i];
}

void perspective(float* m, float aspect) {
    for (int i=0;i<16;++i) m[i]=0;
    const float f = 1.0f / std::tan(45.0f * 3.14159265f / 360.0f);
    m[0]=f/aspect;
    m[5]=f;
    m[10]=-(100.0f+0.1f)/(100.0f-0.1f);
    m[11]=-1;
    m[14]=-(2.0f*100.0f*0.1f)/(100.0f-0.1f);
}

void cameraMatrix(float* m) {
    const float eye[3]={4.0f,3.2f,6.0f};
    const float target[3]={0.0f,0.7f,0.0f};

    float z[3]={eye[0]-target[0],eye[1]-target[1],eye[2]-target[2]};
    float length=std::sqrt(z[0]*z[0]+z[1]*z[1]+z[2]*z[2]);
    for(float& v:z)v/=length;

    float x[3]={z[2],0,-z[0]};
    length=std::sqrt(x[0]*x[0]+x[2]*x[2]);
    for(float& v:x)v/=length;

    float y[3]={
        z[1]*x[2]-z[2]*x[1],
        z[2]*x[0]-z[0]*x[2],
        z[0]*x[1]-z[1]*x[0]
    };

    const float view[16]={
        x[0],y[0],z[0],0,
        x[1],y[1],z[1],0,
        x[2],y[2],z[2],0,
        -(x[0]*eye[0]+x[1]*eye[1]+x[2]*eye[2]),
        -(y[0]*eye[0]+y[1]*eye[1]+y[2]*eye[2]),
        -(z[0]*eye[0]+z[1]*eye[1]+z[2]*eye[2]),1
    };
    for(int i=0;i<16;++i)m[i]=view[i];
}

GLuint compileShader(GLenum type,const char* source) {
    GLuint shader=glCreateShader(type);
    glShaderSource(shader,1,&source,nullptr);
    glCompileShader(shader);
    GLint ok=0;
    glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);
    if(!ok) {
        char log[1024]{};
        glGetShaderInfoLog(shader,sizeof(log),nullptr,log);
        std::cerr<<"Shader error: "<<log<<'\n';
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

}

bool Renderer::createProgram() {
    GLuint vs=compileShader(GL_VERTEX_SHADER,vertexShader);
    GLuint fs=compileShader(GL_FRAGMENT_SHADER,fragmentShader);
    if(!vs||!fs)return false;

    program=glCreateProgram();
    glAttachShader(program,vs);
    glAttachShader(program,fs);
    glBindAttribLocation(program,0,"aPosition");
    glBindAttribLocation(program,1,"aColor");
    glLinkProgram(program);
    glDeleteShader(vs);
    glDeleteShader(fs);

    GLint ok=0;
    glGetProgramiv(program,GL_LINK_STATUS,&ok);
    if(!ok) {
        char log[1024]{};
        glGetProgramInfoLog(program,sizeof(log),nullptr,log);
        std::cerr<<"Program link error: "<<log<<'\n';
        return false;
    }

    positionLocation=0;
    colorLocation=1;
    matrixLocation=glGetUniformLocation(program,"uMVP");
    return true;
}

bool Renderer::initialize(const char* title,int width,int height) {
    if(SDL_Init(SDL_INIT_VIDEO)!=0) {
        std::cerr<<"SDL error: "<<SDL_GetError()<<'\n';
        return false;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,0);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,24);

    // Request high-DPI rendering where supported.
    Uint32 windowFlags = SDL_WINDOW_OPENGL |
                         SDL_WINDOW_SHOWN |
                         SDL_WINDOW_RESIZABLE |
                         SDL_WINDOW_ALLOW_HIGHDPI;

#ifndef __EMSCRIPTEN__
    // Start at 1080p when the desktop display supports it.
    SDL_DisplayMode displayMode{};
    if (SDL_GetDesktopDisplayMode(0, &displayMode) == 0) {
        width = displayMode.w >= 1920 ? 1920 : displayMode.w;
        height = displayMode.h >= 1080 ? 1080 : displayMode.h;
    }
#endif

    window = SDL_CreateWindow(title,
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        width, height, windowFlags);

    if(!window) {
        std::cerr<<"Window error: "<<SDL_GetError()<<'\n';
        shutdown();
        return false;
    }

    context=SDL_GL_CreateContext(window);
    if(!context) {
        std::cerr<<"OpenGL context error: "<<SDL_GetError()<<'\n';
        shutdown();
        return false;
    }

    SDL_GL_SetSwapInterval(1);

    if(!createProgram()) {
        shutdown();
        return false;
    }

 
   Vertex sceneVertices[42];
   std::memcpy(sceneVertices, ground, sizeof(ground));
   std::memcpy(sceneVertices + 6, cube, sizeof(cube));

   glGenBuffers(1, &vertexBuffer);
   glBindBuffer(GL_ARRAY_BUFFER, vertexBuffer);
   glBufferData(GL_ARRAY_BUFFER, sizeof(sceneVertices),
                sceneVertices, GL_STATIC_DRAW);
   glBindBuffer(GL_ARRAY_BUFFER, 0);

   glEnable(GL_DEPTH_TEST);
    glViewport(0,0,width,height);
    running=true;

    std::cout<<"GAMBIT WebGL/OpenGL ES renderer initialized.\n";
    return true;
}

void Renderer::render() {
    if(!window||!program)return;

    int width=1,height=1;
    SDL_GL_GetDrawableSize(window,&width,&height);
    if(height<1)height=1;
    glViewport(0,0,width,height);

    glClearColor(0.035f,0.055f,0.09f,1.0f);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glUseProgram(program);

    float projection[16],view[16],pv[16],model[16],mvp[16];
    perspective(projection,float(width)/float(height));
    cameraMatrix(view);
    multiply(projection,view,pv);

    glBindBuffer(GL_ARRAY_BUFFER, vertexBuffer);
   glEnableVertexAttribArray(positionLocation);
    glEnableVertexAttribArray(colorLocation);

    auto draw=[&](int first, int count, const float* transform) {
       glVertexAttribPointer(positionLocation, 3, GL_FLOAT, GL_FALSE,
           sizeof(Vertex), reinterpret_cast<const void*>(0));
       glVertexAttribPointer(colorLocation, 3, GL_FLOAT, GL_FALSE,
           sizeof(Vertex), reinterpret_cast<const void*>(3 * sizeof(float)));
       multiply(pv, transform, mvp);
       glUniformMatrix4fv(matrixLocation, 1, GL_FALSE, mvp);
       glDrawArrays(GL_TRIANGLES, first, count);
   };

    const float identity[16]={
        1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1
    };
    draw(0,6,identity);

    const float c=std::cos(angle),s=std::sin(angle);
    const float cubeModel[16]={
        c,0,-s,0,
        0,1,0,0,
        s,0,c,0,
        0,0.8f,0,1
    };
    draw(6,36,cubeModel);

    glDisableVertexAttribArray(positionLocation);
    glDisableVertexAttribArray(colorLocation);
    SDL_GL_SwapWindow(window);
    angle+=0.008f;
}

bool Renderer::processEvents() {
    SDL_Event event;
    while(SDL_PollEvent(&event)) {
        if(event.type==SDL_QUIT)running=false;
        if(event.type==SDL_KEYDOWN&&event.key.keysym.sym==SDLK_ESCAPE)
            running=false;
    }
    return running;
}

void Renderer::shutdown() {
    running=false;
    if(vertexBuffer){glDeleteBuffers(1,&vertexBuffer);vertexBuffer=0;}
   if(program){glDeleteProgram(program);program=0;}
    if(context){SDL_GL_DeleteContext(context);context=nullptr;}
    if(window){SDL_DestroyWindow(window);window=nullptr;}
    SDL_Quit();
}

}
