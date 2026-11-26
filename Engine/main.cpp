#include <fstream>
#include <iostream>
#include <math.h>
#include <vector>
#include <string>
#include "CSceneManager.h"

// Inclusões do OpenGL Legacy nativo
#include <windows.h>
#include <GL/gl.h>
#include <GL/glu.h>

#include "stb_image.h" 

#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "glu32.lib")

#define PI 3.14159265358979323846f

// Timing e Câmara Livre
float deltaTime = 0.0f, lastFrame = 0.0f;
float camX = 0.0f, camY = 3.0f, camZ = 16.0f;
float yaw = -90.0f, pitch = 0.0f;
float lastMouseX = 400.0f, lastMouseY = 300.0f;
bool firstMouse = true;
bool modoLinha = false;
bool tabPressionado = false;

// IDs das Texturas
GLuint texCasa, texChao;

struct Vertice {
    float x, y, z;
    float u, v;
};

std::vector<Vertice> modeloCasa;

// Leitor do arquivo .txt
void CarregaModelo(const std::string& caminho) {
    std::ifstream arquivo(caminho);
    if (!arquivo.is_open()) {
        std::cout << "AVISO: Nao foi possivel abrir o arquivo " << caminho << "\n";
        return;
    }

    std::string palavra;
    std::vector<float> valoresLimpos;

    while (arquivo >> palavra) {
        if (!palavra.empty() && palavra.back() == ',') {
            palavra.pop_back();
        }
        try {
            valoresLimpos.push_back(std::stof(palavra));
        }
        catch (...) {}
    }

    for (size_t i = 0; i + 4 < valoresLimpos.size(); i += 5) {
        Vertice v;
        v.x = valoresLimpos[i];
        v.y = valoresLimpos[i + 1];
        v.z = valoresLimpos[i + 2];
        v.u = valoresLimpos[i + 3];
        v.v = valoresLimpos[i + 4];
        modeloCasa.push_back(v);
    }
    std::cout << "Sucesso! Modelo carregado com " << modeloCasa.size() << " vertices.\n";
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}
void PrintOpenGLInfo() {}

GLuint CarregaTextura(const char* caminho) {
    GLuint textureID = 0;
    int width, height, nrChannels;

    // Inversão ligada como padrão
    stbi_set_flip_vertically_on_load(true);

    unsigned char* data = stbi_load(caminho, &width, &height, &nrChannels, 0);

    if (data) {
        glGenTextures(1, &textureID);
        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        GLenum format = (nrChannels == 4) ? GL_RGBA : GL_RGB;
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        stbi_image_free(data);
    }
    return textureID;
}

void CarregaTodasAsTexturas() {
    // ATENÇÃO: COLOQUE AQUI O NOME DA IMAGEM DE PEDRA DO EXERCÍCIO 4
    texCasa = CarregaTextura("CasaTex.jpg");

    texChao = CarregaTextura("grama.bmp");
}

void DesenhaChao() {
    glBindTexture(GL_TEXTURE_2D, texChao);
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glTexCoord2f(0.0f, 20.0f); glVertex3f(-25.0f, 0.0f, -25.0f);
    glTexCoord2f(0.0f, 0.0f);  glVertex3f(-25.0f, 0.0f, 25.0f);
    glTexCoord2f(20.0f, 0.0f); glVertex3f(25.0f, 0.0f, 25.0f);
    glTexCoord2f(20.0f, 20.0f); glVertex3f(25.0f, 0.0f, -25.0f);
    glEnd();
}

void DesenhaModeloCarregado() {
    if (modeloCasa.empty()) return;

    glBindTexture(GL_TEXTURE_2D, texCasa);
    glColor3f(1.0f, 1.0f, 1.0f);

    // A SOLUÇÃO: O ficheiro Casa.txt é composto por triângulos!
    glBegin(GL_TRIANGLES);
    for (const auto& v : modeloCasa) {
        glNormal3f(0.0f, 1.0f, 0.0f);
        glTexCoord2f(v.u, v.v);
        glVertex3f(v.x, v.y, v.z);
    }
    glEnd();
}

int main()
{
    if (!glfwInit()) return -1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_COMPAT_PROFILE);

    GLFWmonitor* primary = glfwGetPrimaryMonitor();
    const GLFWvidmode* mode = glfwGetVideoMode(primary);
    int monitorX, monitorY;
    glfwGetMonitorPos(primary, &monitorX, &monitorY);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Exercicio 4 - Loader Final", NULL, NULL);
    if (window == NULL) { glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    glfwSetWindowPos(window, monitorX + (mode->width - SCR_WIDTH) / 2, monitorY + (mode->height - SCR_HEIGHT) / 2);
    glfwShowWindow(window);

    InputManager& input = InputManager::GetInstance();
    input.Initialize(window);
    input.SetCursorMode(GLFW_CURSOR_DISABLED);

    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) return -1;

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    glEnable(GL_TEXTURE_2D);

    CarregaTodasAsTexturas();
    CarregaModelo("Casa.txt");

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init();

    CSceneManager* pSceneManager = new CSceneManager();

    while (!glfwWindowShouldClose(window))
    {
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        float currentFrame = (float)glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // ===== CÂMARA LIVRE =====
        double mouseX, mouseY;
        glfwGetCursorPos(window, &mouseX, &mouseY);
        if (firstMouse) { lastMouseX = (float)mouseX; lastMouseY = (float)mouseY; firstMouse = false; }
        yaw += ((float)mouseX - lastMouseX) * 0.1f;
        pitch += (lastMouseY - (float)mouseY) * 0.1f;
        lastMouseX = (float)mouseX; lastMouseY = (float)mouseY;
        if (pitch > 89.0f) pitch = 89.0f;
        if (pitch < -89.0f) pitch = -89.0f;

        float dirX = cos(yaw * PI / 180.0f) * cos(pitch * PI / 180.0f);
        float dirY = sin(pitch * PI / 180.0f);
        float dirZ = sin(yaw * PI / 180.0f) * cos(pitch * PI / 180.0f);

        float rightX = -dirZ, rightZ = dirX;
        float length = sqrt(rightX * rightX + rightZ * rightZ);
        if (length > 0) { rightX /= length; rightZ /= length; }

        float velocity = 15.0f * deltaTime;
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) { camX += dirX * velocity; camY += dirY * velocity; camZ += dirZ * velocity; }
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) { camX -= dirX * velocity; camY -= dirY * velocity; camZ -= dirZ * velocity; }
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) { camX -= rightX * velocity; camZ -= rightZ * velocity; }
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) { camX += rightX * velocity; camZ += rightZ * velocity; }
        if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) camY += velocity;
        if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) camY -= velocity;
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) glfwSetWindowShouldClose(window, true);

        // ===== CONTROLE DO MODO LINE COM TAB =====
        if (glfwGetKey(window, GLFW_KEY_TAB) == GLFW_PRESS) {
            if (!tabPressionado) {
                modoLinha = !modoLinha;
                tabPressionado = true;

                if (modoLinha) {
                    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
                    glDisable(GL_TEXTURE_2D);
                }
                else {
                    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
                    glEnable(GL_TEXTURE_2D);
                }
            }
        }
        else {
            tabPressionado = false;
        }

        // ===== RENDERIZAÇÃO =====
        glClearColor(0.5f, 0.7f, 1.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glUseProgram(0);

        GLfloat lightPos[] = { 10.0f, 20.0f, 15.0f, 1.0f };
        glLightfv(GL_LIGHT0, GL_POSITION, lightPos);

        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        gluPerspective(45.0, (double)SCR_WIDTH / (double)SCR_HEIGHT, 0.1, 100.0);

        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        gluLookAt(camX, camY, camZ, camX + dirX, camY + dirY, camZ + dirZ, 0.0, 1.0, 0.0);

        DesenhaChao();

        glPushMatrix();
        glTranslatef(0.0f, 0.1f, 0.0f);
        DesenhaModeloCarregado();
        glPopMatrix();

        input.Update();
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    if (pSceneManager) delete pSceneManager;

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwTerminate();
    return 0;
}