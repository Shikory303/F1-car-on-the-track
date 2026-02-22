#include "Model.h"
#include "func.h"
#include "globals.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

void Model::render(glm::mat4 modelMatrix, glm::mat4 viewMatrix, glm::mat4 projMatrix, GLuint mode)
{
    glUseProgram(shader_programme);

    // Матрицы преобразований
    GLuint lightSpaceMatrixLoc = glGetUniformLocation(shader_programme, "lightSpaceMatrix");
    glUniformMatrix4fv(lightSpaceMatrixLoc, 1, GL_FALSE, &lightSpaceMatrix[0][0]);

    GLuint shadowMapLoc = glGetUniformLocation(shader_programme, "shadowMap");
    glUniform1i(shadowMapLoc, 1);

    // Текстуры
    if (texture_id != -1 && use_texture_flag) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texture_id);
        GLuint textureLoc = glGetUniformLocation(shader_programme, "texture_sampler");
        glUniform1i(textureLoc, 0);

        GLuint useTextureLoc = glGetUniformLocation(shader_programme, "use_texture");
        glUniform1i(useTextureLoc, 1);
    }
    else {
        GLuint useTextureLoc = glGetUniformLocation(shader_programme, "use_texture");
        glUniform1i(useTextureLoc, 0);
    }

    // Матрицы модели, вида и проекции
    GLuint Matrix = glGetUniformLocation(shader_programme, "M");
    glUniformMatrix4fv(Matrix, 1, GL_FALSE, &modelMatrix[0][0]);
    Matrix = glGetUniformLocation(shader_programme, "V");
    glUniformMatrix4fv(Matrix, 1, GL_FALSE, &viewMatrix[0][0]);
    Matrix = glGetUniformLocation(shader_programme, "P");
    glUniformMatrix4fv(Matrix, 1, GL_FALSE, &projMatrix[0][0]);

    // Параметры освещения
    GLuint lightPosLoc = glGetUniformLocation(shader_programme, "globalLightPos");
    GLuint viewPosLoc = glGetUniformLocation(shader_programme, "globalViewPos");
    GLuint lightColorLoc = glGetUniformLocation(shader_programme, "globalLightColor");
    GLuint ambientStrengthLoc = glGetUniformLocation(shader_programme, "globalAmbientStrength");
    GLuint specularStrengthLoc = glGetUniformLocation(shader_programme, "globalSpecularStrength");

    glUniform3f(lightPosLoc, GlobalLightPos.x, GlobalLightPos.y, GlobalLightPos.z);
    glUniform3f(viewPosLoc, CamPosition.x, CamPosition.y, CamPosition.z);
    glUniform3f(lightColorLoc, GlobalLightColor.r, GlobalLightColor.g, GlobalLightColor.b);
    glUniform1f(ambientStrengthLoc, GlobalAmbientStrength);
    glUniform1f(specularStrengthLoc, GlobalSpecularStrength);

    // Параметры материалов из MTL - правильные имена uniform
    GLuint matAmbientLoc = glGetUniformLocation(shader_programme, "matAmbient");
    GLuint matDiffuseLoc = glGetUniformLocation(shader_programme, "matDiffuse");
    GLuint matSpecularLoc = glGetUniformLocation(shader_programme, "matSpecular");
    GLuint matShininessLoc = glGetUniformLocation(shader_programme, "matShininess");

    // Добавить проверки и вывод отладки
    if (matAmbientLoc == -1) std::cout << "Warning: matAmbient uniform not found" << std::endl;
    if (matDiffuseLoc == -1) std::cout << "Warning: matDiffuse uniform not found" << std::endl;
    if (matSpecularLoc == -1) std::cout << "Warning: matSpecular uniform not found" << std::endl;
    if (matShininessLoc == -1) std::cout << "Warning: matShininess uniform not found" << std::endl;

    glUniform3f(matAmbientLoc, matAmbient.r, matAmbient.g, matAmbient.b);
    glUniform3f(matDiffuseLoc, matDiffuse.r, matDiffuse.g, matDiffuse.b);
    glUniform3f(matSpecularLoc, matSpecular.r, matSpecular.g, matSpecular.b);
    glUniform1f(matShininessLoc, matShininess);

    // Рендеринг
    glBindVertexArray(vao);
    if (indices_count > 0)
        glDrawElements(mode, indices_count, GL_UNSIGNED_INT, 0);
    else
        glDrawArrays(mode, 0, verteces_count);
}

void Model::setMaterialFromMTL(float KaX, float KaY, float KaZ,
    float KdX, float KdY, float KdZ,
    float KsX, float KsY, float KsZ,
    float Ns) {
    matAmbient = glm::vec3(KaX, KaY, KaZ);
    matDiffuse = glm::vec3(KdX, KdY, KdZ);
    matSpecular = glm::vec3(KsX, KsY, KsZ);
    matShininess = Ns;

    matDiffuse = glm::clamp(matDiffuse * 2.0f, 0.0f, 1.0f);
}

void Model::load_coords(glm::vec3* verteces, size_t count)
{
    //Сохранение размера массива
    verteces_count = count;

    //Создание VBO
    GLuint coords_vbo = 0;
    glGenBuffers(1, &coords_vbo);
    glBindBuffer(GL_ARRAY_BUFFER, coords_vbo);
    glBufferData(GL_ARRAY_BUFFER, count * sizeof(glm::vec3), verteces, GL_STATIC_DRAW);

    //Так как VAO уже создан, то можно сразу связать с ним
    glBindVertexArray(vao);

    //Собственно связь
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, NULL);

    //Подключение атрибута
    glEnableVertexAttribArray(0);

}

void Model::load_colors(glm::vec3* colors, size_t count)
{
    GLuint colors_vbo = 0;
    glGenBuffers(1, &colors_vbo);
    glBindBuffer(GL_ARRAY_BUFFER, colors_vbo);
    glBufferData(GL_ARRAY_BUFFER, count * sizeof(glm::vec3), colors, GL_STATIC_DRAW);

    glBindVertexArray(vao);

    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, NULL);

    glEnableVertexAttribArray(1);
}

void Model::load_indices(GLuint* indices, size_t count)
{
    //Сохранение числа индексов
    indices_count = count;

    glBindVertexArray(vao);

    GLuint elementbuffer;
    glGenBuffers(1, &elementbuffer); //Генерация одного объекта буфера вершин
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, elementbuffer); //Привязка элементного буфера
    //Загрузка индексов в используемый элементный буфер
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, count * sizeof(GLuint), indices, GL_STATIC_DRAW);

}

void Model::load_shaders(const char* vect, const char* frag)
{
    //Переменные под результат компиляции программы
    GLint result = GL_FALSE;
    int infoLogLength;

    //Создание шейдерной программы
    shader_programme = glCreateProgram();

    //Загрузка текстов шейдеров из файлов
    string vstext = LoadShader(vect);
    const char* vertex_shader = vstext.c_str();
    string fstext = LoadShader(frag);
    const char* fragment_shader = fstext.c_str();

    //Создание вершинного шейдера
    GLuint vs = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vs, 1, &vertex_shader, NULL);
    glCompileShader(vs);

    //Проверка результата компиляции
    glGetShaderiv(vs, GL_COMPILE_STATUS, &result);
    glGetShaderiv(vs, GL_INFO_LOG_LENGTH, &infoLogLength);
    //Вывод сообщения об ошибке если что-то пошло не так
    if (infoLogLength > 0)
    {
        char* errorMessage = new char[infoLogLength + 1];
        glGetShaderInfoLog(vs, infoLogLength, NULL, errorMessage);
        std::cout << errorMessage;
        delete errorMessage;
    }

    //Аналогично с фрагментным шейдером
    GLuint fs = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fs, 1, &fragment_shader, NULL);
    glCompileShader(fs);

    glGetShaderiv(fs, GL_COMPILE_STATUS, &result);
    glGetShaderiv(fs, GL_INFO_LOG_LENGTH, &infoLogLength);
    if (infoLogLength > 0)
    {
        char* errorMessage = new char[infoLogLength + 1];
        glGetShaderInfoLog(fs, infoLogLength, NULL, errorMessage);
        std::cout << errorMessage;
        delete errorMessage;
    }

    //Сборка программы
    glAttachShader(shader_programme, vs);
    glAttachShader(shader_programme, fs);

    glBindAttribLocation(shader_programme, 0, "vertex_position");
    glBindAttribLocation(shader_programme, 1, "vertex_color");

    //Компоновка шейдерной программы
    glLinkProgram(shader_programme);

}

void Model::load_texcoords(glm::vec2* texcoords, size_t count)
{
    GLuint texcoords_vbo = 0;
    glGenBuffers(1, &texcoords_vbo);
    glBindBuffer(GL_ARRAY_BUFFER, texcoords_vbo);
    glBufferData(GL_ARRAY_BUFFER, count * sizeof(glm::vec2), texcoords, GL_STATIC_DRAW);

    glBindVertexArray(vao);

    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(2);
}

bool Model::load_bmp_texture(const char* filename)
{
    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Failed to open BMP file: " << filename << std::endl;
        return false;
    }

    //Читаем заголовок BMP
    unsigned char header[54];
    file.read(reinterpret_cast<char*>(header), 54);

    //Проверяем сигнатуру BMP
    if (header[0] != 'B' || header[1] != 'M') {
        std::cerr << "Not a valid BMP file: " << filename << std::endl;
        return false;
    }

    //Извлекаем информацию о изображении
    int dataPos = *(int*)&(header[0x0A]);
    int imageSize = *(int*)&(header[0x22]);
    int width = *(int*)&(header[0x12]);
    int height = *(int*)&(header[0x16]);
    short bitsPerPixel = *(short*)&(header[0x1C]);

    std::cout << "BMP Info: " << width << "x" << height << ", " << bitsPerPixel << " bpp" << std::endl;

    //Проверяем что это 24-bit BMP
    if (bitsPerPixel != 24) {
        std::cerr << "Only 24-bit BMP files are supported" << std::endl;
        return false;
    }

    //Если некоторые поля отсутствуют, вычисляем их
    if (imageSize == 0) imageSize = width * height * 3;
    if (dataPos == 0) dataPos = 54;

    //Выделяем память для данных изображения
    unsigned char* data = new unsigned char[imageSize];
    file.seekg(dataPos, std::ios::beg);
    file.read(reinterpret_cast<char*>(data), imageSize);
    file.close();

    //BMP хранится в формате BGR, конвертируем в RGB
    for (int i = 0; i < imageSize; i += 3) {
        std::swap(data[i], data[i + 2]);
    }

    glGenTextures(1, &texture_id);
    glBindTexture(GL_TEXTURE_2D, texture_id);

    //Устанавливаем параметры текстуры
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);

    delete[] data;
    std::cout << "BMP texture loaded successfully: " << filename << " (" << width << "x" << height << ")" << std::endl;
    return true;
}

bool Model::load_png_texture(const char* filename)
{
    int width, height, nrChannels;
    stbi_set_flip_vertically_on_load(true); //PNG обычно хранится сверху вниз

    unsigned char* data = stbi_load(filename, &width, &height, &nrChannels, 0);
    if (!data) {
        std::cerr << "Failed to load PNG texture: " << filename << std::endl;
        std::cerr << "STB Image error: " << stbi_failure_reason() << std::endl;
        return false;
    }

    std::cout << "Loaded PNG: " << filename << " (" << width << "x" << height << ", " << nrChannels << " channels)" << std::endl;

    glGenTextures(1, &texture_id);
    glBindTexture(GL_TEXTURE_2D, texture_id);

    //Устанавливаем параметры текстуры
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    //Определяем формат в зависимости от количества каналов
    GLenum format;
    if (nrChannels == 1)
        format = GL_RED;
    else if (nrChannels == 3)
        format = GL_RGB;
    else if (nrChannels == 4)
        format = GL_RGBA;

    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);

    stbi_image_free(data);

    std::cout << "PNG texture loaded successfully: " << filename << std::endl;
    return true;
}

void Model::set_use_texture(bool use)
{
    use_texture_flag = use;
    glUseProgram(shader_programme);
    GLuint useTextureLoc = glGetUniformLocation(shader_programme, "use_texture");
    glUniform1i(useTextureLoc, use);
}

void Model::load_normals(glm::vec3* normals, size_t count)
{
    GLuint normals_vbo = 0;
    glGenBuffers(1, &normals_vbo);
    glBindBuffer(GL_ARRAY_BUFFER, normals_vbo);
    glBufferData(GL_ARRAY_BUFFER, count * sizeof(glm::vec3), normals, GL_STATIC_DRAW);

    glBindVertexArray(vao);

    glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, 0, NULL);
    glEnableVertexAttribArray(3);
}

void Model::renderDepthOnly()
{
    glBindVertexArray(vao);
    if (indices_count > 0)
        glDrawElements(GL_TRIANGLES, indices_count, GL_UNSIGNED_INT, 0);
    else
        glDrawArrays(GL_TRIANGLES, 0, verteces_count);
}