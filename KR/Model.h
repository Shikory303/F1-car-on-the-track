#pragma once

#include <GL/glew.h> 
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <string>
#include <fstream>
#include <sstream>
#include <vector>
#include <map> 

// Вместо forward declaration, просто объявляем методы без использования objl::Material в .h
using namespace std;

class Model
{
public:
    //Простой конструктор - создаёт массив вершин, пока пустой. И подключает окно
    Model(GLFWwindow* w) {
        glGenVertexArrays(1, &vao);
        window = w;
    };

    //Деструктор. Так как динамической памяти нет, то он ничего не делает
    ~Model() {};

    //Рендер с независимыми матрицами модели, вида и проекции
    void render(glm::mat4 modelMatrix, glm::mat4 viewMatrix, glm::mat4 projMatrix, GLuint mode);

    //Набор методов для загрузки составляющих массива вершин

    //Метод для загрузки координат вершин
    void load_coords(glm::vec3* verteces, size_t count);

    //Метод для загрузки цветов вершин
    void load_colors(glm::vec3* colors, size_t count);

    //Метод для загрузки массива индексов
    void load_indices(GLuint* indices, size_t count);

    //Метод для загрузки шейдеров. С целью примера загружает только вершинный и фрагментный шейдеры
    void load_shaders(const char* vect, const char* frag);

    //Метод для загрузки текстурных координат
    void load_texcoords(glm::vec2* texcoords, size_t count);

    //Метод для загрузки текстуры из BMP файла
    bool load_bmp_texture(const char* filename);

    //Включить/выключить использование текстуры
    void set_use_texture(bool use);

    //Метод для загрузки PNG текстуры с использованием stb_image
    bool load_png_texture(const char* filename);

    //Метод для загрузки нормалей вершин
    void load_normals(glm::vec3* normals, size_t count);

    //Метод для рендеринга глубины
    void renderDepthOnly();

    //Метод для установки материала
    void setMaterialFromMTL(float KaX, float KaY, float KaZ,
        float KdX, float KdY, float KdZ,
        float KsX, float KsY, float KsZ,
        float Ns);

private:
    //ID массива вершин
    GLuint vao = -1; //Начальное значение - максимальное число, заведомо невозможное

    //Количество вершин
    size_t verteces_count = 0;

    //Количество индексов
    size_t indices_count = 0;

    //ID шейдерной программы
    GLuint shader_programme = -1; //Начальное значение - максимальное число, заведомо невозможное

    //Указатель на окно
    GLFWwindow* window;

    //ID текстуры
    GLuint texture_id = -1;

    //Флаг использования текстуры
    bool use_texture_flag = false;

    // Material properties from MTL
    glm::vec3 matAmbient = glm::vec3(0.2f, 0.2f, 0.2f);
    glm::vec3 matDiffuse = glm::vec3(0.8f, 0.8f, 0.8f);
    glm::vec3 matSpecular = glm::vec3(1.0f, 1.0f, 1.0f);
    float matShininess = 32.0f;
};