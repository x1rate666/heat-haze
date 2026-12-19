#ifndef HEAT_SYSTEM_GLEW
#define GLEW_STATIC
#pragma comment(lib, "opengl32.lib")
#endif
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <string>
#include <vector>

bool heatHazeOn = true;
bool spacePressed = false;

const char* sceneVS = R"(
#version 330 core
layout (location = 0) in vec2 aPos;
layout (location = 1) in vec3 aColor;
out vec3 vColor;
void main() {
    gl_Position = vec4(aPos, 0.0, 1.0);
    vColor = aColor;
})";

const char* sceneFS = R"(
#version 330 core
in vec3 vColor;
out vec4 FragColor;
void main() { FragColor = vec4(vColor, 1.0); }
)";

const char* postVS = R"(
#version 330 core
layout (location = 0) in vec2 aPos;
layout (location = 1) in vec2 aUV;
out vec2 UV;
void main() {
    gl_Position = vec4(aPos, 0.0, 1.0);
    UV = aUV;
})";

const char* postFS = R"(
#version 330 core
in vec2 UV;
out vec4 FragColor;
uniform sampler2D screenTex;
uniform float time;
uniform bool enable;

void main() {
    vec2 uv = UV;
    if (enable) {
        // Зона нагрева от низа экрана до вершины пирамиды (0.85)
        float mask = pow(clamp(1.0 - uv.y / 0.85, 0.0, 1.0), 1.5);
        
        // Мощные волны горячего воздуха, поднимающиеся вверх
        float waveX = sin(uv.y * 50.0 - time * 7.0) * 0.022 + cos(uv.y * 25.0 - time * 4.0) * 0.01;
        float waveY = cos(uv.x * 40.0 - time * 6.0) * 0.012;
        
        uv.x += waveX * mask;
        uv.y += waveY * mask;
        uv = clamp(uv, 0.002, 0.998);
    }
    FragColor = texture(screenTex, uv);
})";

unsigned int makeShader(const char* vs, const char* fs) {
    unsigned int v = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(v, 1, &vs, NULL); glCompileShader(v);
    unsigned int f = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(f, 1, &fs, NULL); glCompileShader(f);
    unsigned int p = glCreateProgram();
    glAttachShader(p, v); glAttachShader(p, f); glLinkProgram(p);
    GLint ok = 0;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[4096] = {};
        for (auto shader : {v, f}) {
            glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
            std::cerr << log << '\n';
        }
        glGetProgramInfoLog(p, sizeof(log), nullptr, log);
        std::cerr << log << '\n';
    }
    glDeleteShader(v);
    glDeleteShader(f);
    return ok ? p : 0;
}

int main(int argc, char** argv) {
    const bool test = argc == 2 && std::string(argv[1]) == "--test";
    glfwSetErrorCallback([](int, const char* msg){ std::cerr << msg << '\n'; });
    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
    if (test) glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    GLFWwindow* win = glfwCreateWindow(800, 600, "Heat Haze Effect (SPACE - On/Off)", NULL, NULL);
    if (!win) { glfwTerminate(); return 2; }
    glfwMakeContextCurrent(win);
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) { glfwTerminate(); return 3; }
    glGetError(); // GLEW can probe legacy extensions in a core context.
    int width, height;
    glfwGetFramebufferSize(win, &width, &height);

    unsigned int sceneProg = makeShader(sceneVS, sceneFS);
    unsigned int postProg = makeShader(postVS, postFS);

    if (!sceneProg || !postProg) { glfwTerminate(); return 4; }
    // Сцена: небо, пустыня, большая пирамида, малая пирамида и солнце
    float scene[] = {
        // Небо
        -1, 1, 0.15f,0.45f,0.85f,  -1,-0.2f, 0.75f,0.88f,1.0f,   1,-0.2f, 0.75f,0.88f,1.0f,
        -1, 1, 0.15f,0.45f,0.85f,   1,-0.2f, 0.75f,0.88f,1.0f,   1, 1,    0.15f,0.45f,0.85f,
        // Горячая земля
        -1,-0.2f, 0.92f,0.62f,0.28f, -1,-1,  0.55f,0.25f,0.08f,  1,-1,   0.55f,0.25f,0.08f,
        -1,-0.2f, 0.92f,0.62f,0.28f,  1,-1,  0.55f,0.25f,0.08f,  1,-0.2f, 0.92f,0.62f,0.28f,
        // Большая пирамида
        -0.55f,-0.2f, 0.95f,0.55f,0.15f,  0.25f,-0.2f, 0.55f,0.28f,0.05f, -0.15f,0.55f, 1.0f,0.80f,0.35f,
        // Малая пирамида справа
         0.15f,-0.2f, 0.90f,0.50f,0.12f,  0.75f,-0.2f, 0.50f,0.22f,0.05f,  0.45f,0.30f, 0.98f,0.75f,0.30f,
         // Солнце
          0.55f,0.65f, 1.0f,0.95f,0.4f,    0.75f,0.65f, 1.0f,0.85f,0.2f,    0.65f,0.85f, 1.0f,1.0f,0.7f
    };
    float quad[] = { -1,1,0,1, -1,-1,0,0, 1,-1,1,0, -1,1,0,1, 1,-1,1,0, 1,1,1,1 };

    unsigned int sVAO, sVBO, qVAO, qVBO, fbo, tex;
    glGenVertexArrays(1, &sVAO); glGenBuffers(1, &sVBO);
    glBindVertexArray(sVAO); glBindBuffer(GL_ARRAY_BUFFER, sVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(scene), scene, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, 0, 20, 0); glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, 0, 20, (void*)8); glEnableVertexAttribArray(1);

    glGenVertexArrays(1, &qVAO); glGenBuffers(1, &qVBO);
    glBindVertexArray(qVAO); glBindBuffer(GL_ARRAY_BUFFER, qVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, 0, 16, 0); glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, 0, 16, (void*)8); glEnableVertexAttribArray(1);

    glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glGenTextures(1, &tex); glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 800, 600, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        glfwTerminate();
        return 5;
    }
    std::vector<unsigned char> baseline;
    int result = test ? 6 : 0;
    while (!glfwWindowShouldClose(win)) {
        // Корректное переключение по пробелу без дребезга
        if (glfwGetKey(win, GLFW_KEY_SPACE) == GLFW_PRESS) {
            if (!spacePressed) { heatHazeOn = !heatHazeOn; spacePressed = true; }
        }
        else {
            spacePressed = false;
        }
        if (glfwGetKey(win, GLFW_KEY_ESCAPE) == GLFW_PRESS) glfwSetWindowShouldClose(win, true);

        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glViewport(0, 0, 800, 600);
        glClear(GL_COLOR_BUFFER_BIT);
        glUseProgram(sceneProg); glBindVertexArray(sVAO);
        glDrawArrays(GL_TRIANGLES, 0, 21);

        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, width, height);
        if (test) heatHazeOn = !baseline.empty();
        glUseProgram(postProg);
        glUniform1f(glGetUniformLocation(postProg, "time"), test ? 1.0f : (float)glfwGetTime());
        glUniform1i(glGetUniformLocation(postProg, "enable"), heatHazeOn);
        glBindVertexArray(qVAO); glBindTexture(GL_TEXTURE_2D, tex);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        if (test) {
            std::vector<unsigned char> pixels(width * height * 4);
            glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
            if (glGetError() != GL_NO_ERROR) break;
            if (!baseline.empty()) {
                result = pixels == baseline ? 7 : 0;
                break;
            }
            baseline.swap(pixels);
        }
        glfwSwapBuffers(win); glfwPollEvents();
    }
    glfwDestroyWindow(win);
    glfwTerminate();
    return result;
}
