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
#include <algorithm>

using namespace std;

//Загрузка шейдера из файлаю
string LoadShader(const char* filename);

//Функция инициализации всего и создания окна.
GLFWwindow* InitAll(int w = 640, int h = 480, bool Fullscreen = false);

///Функция для корректного завершения программы.
void EndAll();

//Набор функций для обработки событий

//Обработчик изменения размера окна.
void window_size_callback(GLFWwindow* window, int width, int height);

//Обработчик нажатия клавиш.
void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods);

//Обработчик движения мыши.
void mouse_callback(GLFWwindow* window, double xpos, double ypos);