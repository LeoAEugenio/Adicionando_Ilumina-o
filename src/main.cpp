#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cmath>

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

using namespace std;

// Controle da camera
float cameraDistance = 3.0f;
float cameraSpeed = 0.05f;

// Controle das parcelas da iluminacao
bool useAmbient = true;
bool useDiffuse = true;
bool useSpecular = true;

// Controle para evitar alternar varias vezes com uma tecla pressionada
bool key1Pressed = false;
bool key2Pressed = false;
bool key3Pressed = false;

struct Material
{
    glm::vec3 Ka = glm::vec3(0.2f, 0.2f, 0.2f); // ambiente
    glm::vec3 Kd = glm::vec3(0.8f, 0.2f, 0.1f); // difusa
    glm::vec3 Ks = glm::vec3(1.0f, 1.0f, 1.0f); // especular
    float Ns = 32.0f;                            // brilho
};

// Carrega arquivo .MTL e recupera Ka, Kd, Ks e Ns
Material loadMTL(string filePATH)
{
    Material material;

    ifstream arqEntrada(filePATH);

    if (!arqEntrada.is_open())
    {
        cerr << "Erro ao tentar ler o arquivo MTL: " << filePATH << endl;
        cerr << "Usando material padrao." << endl;
        return material;
    }

    string line;

    while (getline(arqEntrada, line))
    {
        istringstream ssline(line);
        string word;

        ssline >> word;

        if (word == "Ka")
        {
            ssline >> material.Ka.r >> material.Ka.g >> material.Ka.b;
        }
        else if (word == "Kd")
        {
            ssline >> material.Kd.r >> material.Kd.g >> material.Kd.b;
        }
        else if (word == "Ks")
        {
            ssline >> material.Ks.r >> material.Ks.g >> material.Ks.b;
        }
        else if (word == "Ns")
        {
            ssline >> material.Ns;
        }
    }

    arqEntrada.close();

    cout << "Material carregado com sucesso." << endl;
    cout << "Ka: " << material.Ka.r << " " << material.Ka.g << " " << material.Ka.b << endl;
    cout << "Kd: " << material.Kd.r << " " << material.Kd.g << " " << material.Kd.b << endl;
    cout << "Ks: " << material.Ks.r << " " << material.Ks.g << " " << material.Ks.b << endl;
    cout << "Ns: " << material.Ns << endl;

    return material;
}

// Carrega arquivo .OBJ com posicao + textura + normal
int loadSimpleOBJ(string filePATH, int &nVertices)
{
    vector<glm::vec3> vertices;
    vector<glm::vec2> texCoords;
    vector<glm::vec3> normals;
    vector<GLfloat> vBuffer;

    ifstream arqEntrada(filePATH);

    if (!arqEntrada.is_open())
    {
        cerr << "Erro ao tentar ler o arquivo OBJ: " << filePATH << endl;
        return -1;
    }

    string line;

    while (getline(arqEntrada, line))
    {
        istringstream ssline(line);
        string word;

        ssline >> word;

        if (word == "v")
        {
            glm::vec3 vert;
            ssline >> vert.x >> vert.y >> vert.z;
            vertices.push_back(vert);
        }
        else if (word == "vt")
        {
            glm::vec2 vt;
            ssline >> vt.s >> vt.t;
            texCoords.push_back(vt);
        }
        else if (word == "vn")
        {
            glm::vec3 normal;
            ssline >> normal.x >> normal.y >> normal.z;
            normals.push_back(normal);
        }
        else if (word == "f")
        {
            while (ssline >> word)
            {
                int vi = 0;
                int ti = 0;
                int ni = 0;

                istringstream ss(word);
                string index;

                if (getline(ss, index, '/'))
                {
                    vi = !index.empty() ? stoi(index) - 1 : 0;
                }

                if (getline(ss, index, '/'))
                {
                    ti = !index.empty() ? stoi(index) - 1 : 0;
                }

                if (getline(ss, index))
                {
                    ni = !index.empty() ? stoi(index) - 1 : 0;
                }

                // Posicao: x, y, z
                vBuffer.push_back(vertices[vi].x);
                vBuffer.push_back(vertices[vi].y);
                vBuffer.push_back(vertices[vi].z);

                // Coordenada de textura: s, t
                if (!texCoords.empty() && ti >= 0 && ti < (int)texCoords.size())
                {
                    vBuffer.push_back(texCoords[ti].s);
                    vBuffer.push_back(texCoords[ti].t);
                }
                else
                {
                    vBuffer.push_back(0.0f);
                    vBuffer.push_back(0.0f);
                }

                // Normal: nx, ny, nz
                if (!normals.empty() && ni >= 0 && ni < (int)normals.size())
                {
                    vBuffer.push_back(normals[ni].x);
                    vBuffer.push_back(normals[ni].y);
                    vBuffer.push_back(normals[ni].z);
                }
                else
                {
                    vBuffer.push_back(0.0f);
                    vBuffer.push_back(0.0f);
                    vBuffer.push_back(1.0f);
                }
            }
        }
    }

    arqEntrada.close();

    GLuint VBO;
    GLuint VAO;

    glGenVertexArrays(1, &VAO);
    glBindVertexArray(VAO);

    glGenBuffers(1, &VBO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    glBufferData(
        GL_ARRAY_BUFFER,
        vBuffer.size() * sizeof(GLfloat),
        vBuffer.data(),
        GL_STATIC_DRAW
    );

    // Cada vertice possui 8 floats:
    // 0,1,2 -> posicao
    // 3,4   -> textura
    // 5,6,7 -> normal

    // location 0 - posicao
    glVertexAttribPointer(
        0,
        3,
        GL_FLOAT,
        GL_FALSE,
        8 * sizeof(GLfloat),
        (GLvoid*)0
    );
    glEnableVertexAttribArray(0);

    // location 1 - coordenada de textura
    glVertexAttribPointer(
        1,
        2,
        GL_FLOAT,
        GL_FALSE,
        8 * sizeof(GLfloat),
        (GLvoid*)(3 * sizeof(GLfloat))
    );
    glEnableVertexAttribArray(1);

    // location 2 - normal
    glVertexAttribPointer(
        2,
        3,
        GL_FLOAT,
        GL_FALSE,
        8 * sizeof(GLfloat),
        (GLvoid*)(5 * sizeof(GLfloat))
    );
    glEnableVertexAttribArray(2);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    nVertices = vBuffer.size() / 8;

    cout << "OBJ carregado com sucesso." << endl;
    cout << "Total de vertices: " << nVertices << endl;

    return VAO;
}

GLuint compileShader(const char* source, GLenum type)
{
    GLuint shader = glCreateShader(type);

    glShaderSource(shader, 1, &source, NULL);
    glCompileShader(shader);

    int success;
    char infoLog[512];

    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

    if (!success)
    {
        glGetShaderInfoLog(shader, 512, NULL, infoLog);
        cerr << "Erro compilando shader: " << infoLog << endl;
    }

    return shader;
}

GLuint createShaderProgram()
{
    const char* vertexShaderSource = R"(
        #version 330 core

        layout (location = 0) in vec3 aPos;
        layout (location = 1) in vec2 aTexCoord;
        layout (location = 2) in vec3 aNormal;

        out vec3 FragPos;
        out vec3 Normal;
        out vec2 TexCoord;

        uniform mat4 model;
        uniform mat4 view;
        uniform mat4 projection;

        void main()
        {
            FragPos = vec3(model * vec4(aPos, 1.0));
            Normal = mat3(transpose(inverse(model))) * aNormal;
            TexCoord = aTexCoord;

            gl_Position = projection * view * vec4(FragPos, 1.0);
        }
    )";

    const char* fragmentShaderSource = R"(
        #version 330 core

        in vec3 FragPos;
        in vec3 Normal;
        in vec2 TexCoord;

        out vec4 FragColor;

        uniform vec3 lightPos;
        uniform vec3 viewPos;

        uniform vec3 Ka;
        uniform vec3 Kd;
        uniform vec3 Ks;
        uniform float Ns;

        uniform bool useAmbient;
        uniform bool useDiffuse;
        uniform bool useSpecular;

        void main()
        {
            vec3 norm = normalize(Normal);
            vec3 lightDir = normalize(lightPos - FragPos);
            vec3 viewDir = normalize(viewPos - FragPos);

            vec3 ambient = vec3(0.0);
            vec3 diffuse = vec3(0.0);
            vec3 specular = vec3(0.0);

            // Parcela ambiente
            if (useAmbient)
            {
                ambient = Ka;
            }

            // Parcela difusa
            if (useDiffuse)
            {
                float diff = max(dot(norm, lightDir), 0.0);
                diffuse = Kd * diff;
            }

            // Parcela especular
            if (useSpecular)
            {
                vec3 reflectDir = reflect(-lightDir, norm);
                float spec = pow(max(dot(viewDir, reflectDir), 0.0), Ns);
                specular = Ks * spec;
            }

            vec3 result = ambient + diffuse + specular;

            FragColor = vec4(result, 1.0);
        }
    )";

    GLuint vertexShader = compileShader(vertexShaderSource, GL_VERTEX_SHADER);
    GLuint fragmentShader = compileShader(fragmentShaderSource, GL_FRAGMENT_SHADER);

    GLuint program = glCreateProgram();

    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);

    glLinkProgram(program);

    int success;
    char infoLog[512];

    glGetProgramiv(program, GL_LINK_STATUS, &success);

    if (!success)
    {
        glGetProgramInfoLog(program, 512, NULL, infoLog);
        cerr << "Erro linkando shader program: " << infoLog << endl;
    }

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    return program;
}

int main()
{
    if (!glfwInit())
    {
        cerr << "Erro ao inicializar GLFW." << endl;
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(
        800,
        600,
        "Modelo de Phong - OBJ + MTL",
        nullptr,
        nullptr
    );

    if (!window)
    {
        cerr << "Erro ao criar janela GLFW." << endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        cerr << "Erro ao inicializar GLAD." << endl;
        glfwTerminate();
        return -1;
    }

    glEnable(GL_DEPTH_TEST);

    int nVertices = 0;

    GLuint objVAO = loadSimpleOBJ("../assets/Modelos3D/cube.obj", nVertices);

    if (objVAO == (GLuint)-1)
    {
        cerr << "Erro ao carregar OBJ." << endl;
        glfwTerminate();
        return -1;
    }

    Material material = loadMTL("../assets/Modelos3D/cube.mtl");

    GLuint shaderProgram = createShaderProgram();

    cout << endl;
    cout << "Controles:" << endl;
    cout << "W - Aproximar camera" << endl;
    cout << "S - Afastar camera" << endl;
    cout << "1 - Ligar/Desligar luz ambiente" << endl;
    cout << "2 - Ligar/Desligar luz difusa" << endl;
    cout << "3 - Ligar/Desligar luz especular" << endl;
    cout << "ESC - Fechar janela" << endl;
    cout << endl;

    glm::mat4 projection = glm::perspective(
        glm::radians(45.0f),
        800.0f / 600.0f,
        0.1f,
        100.0f
    );

    while (!glfwWindowShouldClose(window))
    {
        // Fecha com ESC
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        {
            glfwSetWindowShouldClose(window, true);
        }

        // Aproxima com W
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        {
            cameraDistance -= cameraSpeed;
        }

        // Afasta com S
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        {
            cameraDistance += cameraSpeed;
        }

        // Limites da camera
        if (cameraDistance < 1.5f)
        {
            cameraDistance = 1.5f;
        }

        if (cameraDistance > 10.0f)
        {
            cameraDistance = 10.0f;
        }

        // Liga/desliga ambiente com tecla 1
        if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS && !key1Pressed)
        {
            useAmbient = !useAmbient;
            key1Pressed = true;
            cout << "Ambiente: " << (useAmbient ? "ON" : "OFF") << endl;
        }

        if (glfwGetKey(window, GLFW_KEY_1) == GLFW_RELEASE)
        {
            key1Pressed = false;
        }

        // Liga/desliga difusa com tecla 2
        if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS && !key2Pressed)
        {
            useDiffuse = !useDiffuse;
            key2Pressed = true;
            cout << "Difusa: " << (useDiffuse ? "ON" : "OFF") << endl;
        }

        if (glfwGetKey(window, GLFW_KEY_2) == GLFW_RELEASE)
        {
            key2Pressed = false;
        }

        // Liga/desliga especular com tecla 3
        if (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS && !key3Pressed)
        {
            useSpecular = !useSpecular;
            key3Pressed = true;
            cout << "Especular: " << (useSpecular ? "ON" : "OFF") << endl;
        }

        if (glfwGetKey(window, GLFW_KEY_3) == GLFW_RELEASE)
        {
            key3Pressed = false;
        }

        float time = glfwGetTime();

        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(shaderProgram);

        // Camera recalculada a cada frame
        glm::vec3 cameraPos = glm::vec3(0.0f, 0.0f, cameraDistance);

        glm::mat4 view = glm::lookAt(
            cameraPos,
            glm::vec3(0.0f, 0.0f, 0.0f),
            glm::vec3(0.0f, 1.0f, 0.0f)
        );

        // Modelo rotacionando
        glm::mat4 model = glm::rotate(
            glm::mat4(1.0f),
            time,
            glm::vec3(0.5f, 1.0f, 0.0f)
        );

        // Posicao da luz
        glm::vec3 lightPos = glm::vec3(2.0f, 2.0f, 2.0f);

        // Envia matrizes para o vertex shader
        glUniformMatrix4fv(
            glGetUniformLocation(shaderProgram, "model"),
            1,
            GL_FALSE,
            glm::value_ptr(model)
        );

        glUniformMatrix4fv(
            glGetUniformLocation(shaderProgram, "view"),
            1,
            GL_FALSE,
            glm::value_ptr(view)
        );

        glUniformMatrix4fv(
            glGetUniformLocation(shaderProgram, "projection"),
            1,
            GL_FALSE,
            glm::value_ptr(projection)
        );

        // Envia dados de luz/camera/material para o fragment shader
        glUniform3f(
            glGetUniformLocation(shaderProgram, "lightPos"),
            lightPos.x,
            lightPos.y,
            lightPos.z
        );

        glUniform3f(
            glGetUniformLocation(shaderProgram, "viewPos"),
            cameraPos.x,
            cameraPos.y,
            cameraPos.z
        );

        glUniform3f(
            glGetUniformLocation(shaderProgram, "Ka"),
            material.Ka.r,
            material.Ka.g,
            material.Ka.b
        );

        glUniform3f(
            glGetUniformLocation(shaderProgram, "Kd"),
            material.Kd.r,
            material.Kd.g,
            material.Kd.b
        );

        glUniform3f(
            glGetUniformLocation(shaderProgram, "Ks"),
            material.Ks.r,
            material.Ks.g,
            material.Ks.b
        );

        glUniform1f(
            glGetUniformLocation(shaderProgram, "Ns"),
            material.Ns
        );

        glUniform1i(
            glGetUniformLocation(shaderProgram, "useAmbient"),
            useAmbient
        );

        glUniform1i(
            glGetUniformLocation(shaderProgram, "useDiffuse"),
            useDiffuse
        );

        glUniform1i(
            glGetUniformLocation(shaderProgram, "useSpecular"),
            useSpecular
        );

        glBindVertexArray(objVAO);
        glDrawArrays(GL_TRIANGLES, 0, nVertices);
        glBindVertexArray(0);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();

    return 0;
}