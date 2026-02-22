#include "Model.h"
#include "func.h"
#include "OBJ_Loader.h"
#include <vector>

const glm::mat4 WorldMatrix = glm::mat4(1.0f);

//Размеры окна
int WinWidth;
int WinHeight;

//Для камеры от третьего лица
glm::vec3 CamPosition;
glm::vec3 CamTarget = glm::vec3(0);
glm::vec3 CamUp = glm::vec3(0.0f, 1.0f, 0.0f);
bool CamMoved = false;
GLfloat CamSpeed = 0.05f;

//Для управления свободной камерой
glm::vec3 freeCamPosition = glm::vec3(0.0f, 5.0f, 15.0f);
glm::vec3 freeCamFront = glm::vec3(0.0f, 0.0f, -1.0f);
glm::vec3 freeCamUp = glm::vec3(0.0f, 1.0f, 0.0f);
glm::vec3 freeCamRight = glm::vec3(1.0f, 0.0f, 0.0f);
float freeCamYaw = -90.0f;
float freeCamPitch = 0.0f;
float freeCamSpeed = 0.1f;
float freeCamSensitivity = 0.1f;

//Режим камеры
bool ThirdPersonCameraMode = true; //По умолчанию камеру от третьего лица
bool FreeCameraMode = false;
float thirdPersonDistance = 8.0f;
float thirdPersonHeight = 3.0f;

//Структура для хранения данных меша
struct MeshData {
    std::vector<glm::vec3> vertices;
    std::vector<glm::vec3> colors;
    std::vector<glm::vec2> texcoords;
    std::vector<glm::vec3> normals;
    std::vector<GLuint> indices;

    // Материальные параметры из MTL
    glm::vec3 ambientColor;
    glm::vec3 diffuseColor;
    glm::vec3 specularColor;
    float shininess;
    float transparency;
    int illuminationModel;

    std::string texturePath;
};

//Структура для объектов сцены
struct SceneObject {
    Model* model;
    glm::vec3 position;
    glm::vec3 rotation;
    glm::vec3 scale;

    //Конструктор
    SceneObject(Model* m, const glm::vec3& pos, const glm::vec3& rot, const glm::vec3& scl)
        : model(m), position(pos), rotation(rot), scale(scl) {
    }
};

//Глобальные векторы для объектов сцены
std::vector<SceneObject> roadPieces; //Фрагменты дороги
std::vector<SceneObject> tribunes; //Трибуны
std::vector<SceneObject> grass; //Трава
std::vector<SceneObject> cars; //Болиды
std::vector<Model*> allModels; //Все модельки

//Функция обработки мешей
void MeshProcessing(GLFWwindow* window, objl::Loader& Loader, std::vector<MeshData>& meshesData, std::vector<SceneObject>& targetObjects, const std::vector<glm::vec3>& positions, const std::vector<glm::vec3>& scales, const std::vector<glm::vec3>& rotations = {});

//Функция для очистки памяти
void CleanupModels();

//Для управления болидом
bool CarMoved = false;
glm::vec3 CarPosition = glm::vec3(0.0f, 0.1f, 4.0f);
glm::vec3 CarRotation = glm::vec3(0.0f, -90.0f, 0.0f);

//Ограничения для движения болида
float CAR_ROTATION_SPEED = 3.0f;
float CAR_MOVE_SPEED = 0.2f;
float CAR_MAX_ROTATION = 45.0f;
float CAR_MIN_X = -4.5f;
float CAR_MAX_X = 4.5f;
float CAR_MIN_Z = -18.5f;
float CAR_MAX_Z = 4.2f;

//Функция обновления камеры от третьего лица
void updateThirdPersonCamera();

// Глобальный источник света
glm::vec3 GlobalLightPos = glm::vec3(16.0f, 15.0f, 5.0f);
glm::vec3 GlobalLightColor = glm::vec3(1.0f, 1.0f, 1.0f);
float GlobalAmbientStrength = 0.2f;
float GlobalSpecularStrength = 0.5f;
float GlobalShininess = 32.0f;

//Глобальные переменные для теней
glm::mat4 lightSpaceMatrix;
GLuint depthMapFBO;
GLuint depthMap;
const unsigned int SHADOW_WIDTH = 2048, SHADOW_HEIGHT = 2048;

// Шейдерная программа для теней
GLuint shadowShaderProgram = 0;

// Функция для компиляции шейдеров теней
GLuint compileShadowShaders();

// Функция инициализации карты теней
void initShadowMapping();

// Функция рендеринга глубины для теней
void renderSceneForShadows();

int main() {
    srand(time(nullptr));

    GLFWwindow* window = InitAll(1920, 1080, false);
    if (window == nullptr)
    {
        EndAll();
        return -1;
    }

    //Инициализация системы теней
    initShadowMapping();

    double start_time = glfwGetTime();

    //Загрузка модели дороги
    objl::Loader RoadLoader;
    bool roadLoadout = RoadLoader.LoadFile("road.obj");

    if (!roadLoadout) {
        std::cerr << "ERROR: Failed to load road OBJ file" << std::endl;
        EndAll();
        return -1;
    }

    if (RoadLoader.LoadedMeshes.empty()) {
        std::cerr << "ERROR: No meshes found in road OBJ file" << std::endl;
        EndAll();
        return -1;
    }

    std::cout << "Loaded " << RoadLoader.LoadedMeshes.size() << " road meshes" << std::endl;

    //Загрузка модели трибуны
    objl::Loader TribuneLoader;
    bool tribuneLoadout = TribuneLoader.LoadFile("generic medium.obj");

    if (!tribuneLoadout) {
        std::cerr << "ERROR: Failed to load tribune OBJ file" << std::endl;
        std::cout << "Continuing without tribunes..." << std::endl;
    }
    else if (TribuneLoader.LoadedMeshes.empty()) {
        std::cerr << "ERROR: No meshes found in tribune OBJ file" << std::endl;
    }
    else {
        std::cout << "Loaded " << TribuneLoader.LoadedMeshes.size() << " tribune meshes" << std::endl;
    }

    //Загрузка модели травы
    objl::Loader GrassLoader;
    bool grassLoadout = GrassLoader.LoadFile("10450_Rectangular_Grass_Patch_v1_iterations-2.obj");

    if (!grassLoadout) {
        std::cerr << "ERROR: Failed to load grass OBJ file" << std::endl;
        std::cout << "Continuing without grass..." << std::endl;
    }
    else if (GrassLoader.LoadedMeshes.empty()) {
        std::cerr << "ERROR: No meshes found in grass OBJ file" << std::endl;
    }
    else {
        std::cout << "Loaded " << GrassLoader.LoadedMeshes.size() << " grass meshes" << std::endl;
    }

    //Загрузка модели болида
    objl::Loader CarLoader;
    bool carLoadout = CarLoader.LoadFile("Formula 1 mesh.obj");

    if (!carLoadout) {
        std::cerr << "ERROR: Failed to load car OBJ file" << std::endl;
        std::cout << "Continuing without car..." << std::endl;
    }
    else if (CarLoader.LoadedMeshes.empty()) {
        std::cerr << "ERROR: No meshes found in car OBJ file" << std::endl;
    }
    else {
        std::cout << "Loaded " << CarLoader.LoadedMeshes.size() << " car meshes" << std::endl;
    }

    //Векторы для хранения данных мешей
    std::vector<MeshData> roadMeshesData;
    std::vector<MeshData> tribuneMeshesData;
    std::vector<MeshData> grassMeshesData;
    std::vector<MeshData> carMeshesData;

    //Позиции для 5 дорожных элементов
    std::vector<glm::vec3> roadPositions = {
        glm::vec3(0.0f, 0.0f, 0.0f),
        glm::vec3(0.0f, 0.0f, 5.0f),
        glm::vec3(0.0f, 0.0f, -5.0f),
        glm::vec3(0.0f, 0.0f, 10.0f),
        glm::vec3(0.0f, 0.0f, -10.0f)
    };

    //Размеры фрагментов дороги
    std::vector<glm::vec3> roadScales = {
        glm::vec3(0.5f),
        glm::vec3(0.5f),
        glm::vec3(0.5f),
        glm::vec3(0.5f),
        glm::vec3(0.5f)
    };

    //Позиции для 4 трибун
    std::vector<glm::vec3> tribunePositions = {
        glm::vec3(10.0f, 0.0f, -1.0f),    //Трибуна справа 1
        glm::vec3(-10.0f, 0.0f, -1.0f),   //Трибуна слева 1
        glm::vec3(10.0f, 0.0f, -12.8f),    //Трибуна справа 2
        glm::vec3(-10.0f, 0.0f, -12.8f)   //Трибуна слева 2
    };

    //Размеры трибун
    std::vector<glm::vec3> tribuneScales = {
        glm::vec3(0.5f),
        glm::vec3(0.5f),
        glm::vec3(0.5f),
        glm::vec3(0.5f)
    };

    //Поворот трибун
    std::vector<glm::vec3> tribuneRotations = {
        glm::vec3(0.0f, -90.0f, 0.0f),
        glm::vec3(0.0f, 90.0f, 0.0f),
        glm::vec3(0.0f, -90.0f, 0.0f),
        glm::vec3(0.0f, 90.0f, 0.0f)
    };

    //Позиции для травы
    std::vector<glm::vec3> grassPositions = {
       glm::vec3(3.63f, -0.15f, -7.1f),    //Трава справа
       glm::vec3(-3.63f, -0.15f, -7.1f),   //Трава слева
    };

    //Размеры травы
    std::vector<glm::vec3> grassScales = {
        glm::vec3(0.015f, 0.03f, 0.0835f),
        glm::vec3(0.015f, 0.03f, 0.0835f)
    };

    //Поворот травы
    std::vector<glm::vec3> grassRotations = {
        glm::vec3(270.0f, 0.0f, 0.0f),
        glm::vec3(270.0f, 0.0f, 0.0f)
    };

    //Позиция болида
    std::vector<glm::vec3> carPositions = {
     CarPosition
    };

    // Размеры болида
    std::vector<glm::vec3> carScales = {
        glm::vec3(0.004f)
    };

    // Поворот болида
    std::vector<glm::vec3> carRotations = {
        CarRotation
    };

    //Обработка фрагментов дороги
    if (roadLoadout && !RoadLoader.LoadedMeshes.empty()) {
        MeshProcessing(window, RoadLoader, roadMeshesData, roadPieces, roadPositions, roadScales);
    }

    //Обработка трибун
    if (tribuneLoadout && !TribuneLoader.LoadedMeshes.empty()) {
        MeshProcessing(window, TribuneLoader, tribuneMeshesData, tribunes, tribunePositions, tribuneScales, tribuneRotations);
    }

    //Обработка травы
    if (grassLoadout && !GrassLoader.LoadedMeshes.empty()) {
        MeshProcessing(window, GrassLoader, grassMeshesData, grass, grassPositions, grassScales, grassRotations);
    }

    //Обработка болидов
    if (carLoadout && !CarLoader.LoadedMeshes.empty()) {
        MeshProcessing(window, CarLoader, carMeshesData, cars, carPositions, carScales, carRotations);
    }

    //Матрицы
    glm::mat4 MMatr = WorldMatrix;
    glm::mat4 VMatr = WorldMatrix;
    glm::mat4 PMatr = WorldMatrix;

    PMatr = glm::perspective(
        glm::radians(45.0f),
        (float)WinWidth / WinHeight,
        0.1f,
        100.0f
    );

    glClearColor(0.5f, 0.7f, 1.0f, 1.0f); //Голубой фон для неба

    float rotation = 0;
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glEnable(GL_CULL_FACE);

    //Инициализация камеры от третьего лица
    updateThirdPersonCamera();
    VMatr = glm::lookAt(CamPosition, CamTarget, CamUp);

    while (!glfwWindowShouldClose(window)) {
        double elapsed = glfwGetTime() - start_time;

        //Рендерим карту глубины
        glViewport(0, 0, SHADOW_WIDTH, SHADOW_HEIGHT);
        glBindFramebuffer(GL_FRAMEBUFFER, depthMapFBO);
        glClear(GL_DEPTH_BUFFER_BIT);
        glEnable(GL_DEPTH_TEST);
        glCullFace(GL_FRONT);

        renderSceneForShadows();

        glCullFace(GL_BACK);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);

        //Основной рендеринг
        glViewport(0, 0, WinWidth, WinHeight);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        //Обновление позиции камеры если она двигалась или двигался болид
        if (CamMoved || CarMoved) {
            if (FreeCameraMode) {
                //Свободная камера
                CamPosition = freeCamPosition;
                CamTarget = freeCamPosition + freeCamFront;
                CamUp = freeCamUp;
            }
            else {
                //Камера от третьего лица
                updateThirdPersonCamera();
            }

            VMatr = glm::lookAt(CamPosition, CamTarget, CamUp);
            CamMoved = false;
        }

        //Обновление позиции болида если он двигался
        if (CarMoved) {
            for (auto& car : cars) {
                car.position = CarPosition;
                car.rotation = CarRotation;
            }
            CarMoved = false;
        }

        //Активируем карту теней для основного шейдера
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, depthMap);

        //Рендерим все фрагменты дороги
        for (auto& roadPiece : roadPieces) {
            glm::mat4 roadMMatr = WorldMatrix;
            roadMMatr = glm::translate(roadMMatr, roadPiece.position);
            roadMMatr = glm::rotate(roadMMatr, glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f));
            roadMMatr = glm::scale(roadMMatr, roadPiece.scale);
            roadMMatr = glm::rotate(roadMMatr, rotation, glm::vec3(0.0, 0.0, 1.0));

            //Рендерим модель дороги
            roadPiece.model->render(roadMMatr, VMatr, PMatr, GL_TRIANGLES);
        }

        //Рендерим всю траву
        for (auto& grassObj : grass) {
            glm::mat4 grassMMatr = WorldMatrix;
            grassMMatr = glm::translate(grassMMatr, grassObj.position);
            grassMMatr = glm::rotate(grassMMatr, glm::radians(grassObj.rotation.y), glm::vec3(0.0f, 1.0f, 0.0f));
            grassMMatr = glm::scale(grassMMatr, grassObj.scale);
            grassMMatr = glm::rotate(grassMMatr, glm::radians(grassObj.rotation.x), glm::vec3(1.0f, 0.0f, 0.0f));
            grassMMatr = glm::rotate(grassMMatr, glm::radians(grassObj.rotation.z), glm::vec3(0.0f, 0.0f, 1.0f));
            grassMMatr = glm::rotate(grassMMatr, rotation, glm::vec3(0.0, 0.0, 1.0));

            //Рендерим модель травы
            grassObj.model->render(grassMMatr, VMatr, PMatr, GL_TRIANGLES);
        }

        //Рендерим все трибуны
        for (auto& tribune : tribunes) {
            glm::mat4 tribuneMMatr = WorldMatrix;
            tribuneMMatr = glm::translate(tribuneMMatr, tribune.position);
            tribuneMMatr = glm::rotate(tribuneMMatr, glm::radians(tribune.rotation.y), glm::vec3(0.0f, 1.0f, 0.0f));
            tribuneMMatr = glm::scale(tribuneMMatr, tribune.scale);
            tribuneMMatr = glm::rotate(tribuneMMatr, glm::radians(tribune.rotation.x), glm::vec3(1.0f, 0.0f, 0.0f));
            tribuneMMatr = glm::rotate(tribuneMMatr, glm::radians(tribune.rotation.z), glm::vec3(0.0f, 0.0f, 1.0f));
            tribuneMMatr = glm::rotate(tribuneMMatr, rotation, glm::vec3(0.0, 0.0, 1.0));

            //Рендерим модель трибуны
            tribune.model->render(tribuneMMatr, VMatr, PMatr, GL_TRIANGLES);
        }

        //Рендерим болид
        for (auto& car : cars) {
            glm::mat4 carMMatr = WorldMatrix;
            carMMatr = glm::translate(carMMatr, car.position);
            carMMatr = glm::rotate(carMMatr, glm::radians(car.rotation.y), glm::vec3(0.0f, 1.0f, 0.0f));
            carMMatr = glm::scale(carMMatr, car.scale);
            carMMatr = glm::rotate(carMMatr, glm::radians(car.rotation.x), glm::vec3(1.0f, 0.0f, 0.0f));
            carMMatr = glm::rotate(carMMatr, glm::radians(car.rotation.z), glm::vec3(0.0f, 0.0f, 1.0f));
            carMMatr = glm::rotate(carMMatr, rotation, glm::vec3(0.0, 0.0, 1.0));

            //Рендерим модель болида
            car.model->render(carMMatr, VMatr, PMatr, GL_TRIANGLES);
        }

        glfwPollEvents();
        glfwSwapBuffers(window);
        if (GLFW_PRESS == glfwGetKey(window, GLFW_KEY_ESCAPE)) {
            glfwSetWindowShouldClose(window, 1);
        }
    }

    //Очистка памяти
    CleanupModels();
    glDeleteFramebuffers(1, &depthMapFBO);
    glDeleteTextures(1, &depthMap);
    glDeleteProgram(shadowShaderProgram);
    EndAll();
    return 0;
}

void MeshProcessing(GLFWwindow* window, objl::Loader& Loader, std::vector<MeshData>& meshesData, std::vector<SceneObject>& targetObjects, const std::vector<glm::vec3>& positions, const std::vector<glm::vec3>& scales, const std::vector<glm::vec3>& rotations)
{
    //Обрабатываем каждый меш
    for (int meshIndex = 0; meshIndex < Loader.LoadedMeshes.size(); meshIndex++) {
        objl::Mesh& curMesh = Loader.LoadedMeshes[meshIndex];

        std::cout << "Processing mesh " << meshIndex << ": " << curMesh.MeshName << std::endl;
        std::cout << "Vertices: " << curMesh.Vertices.size() << std::endl;
        std::cout << "Indices: " << curMesh.Indices.size() << std::endl;
        std::cout << "Material: " << curMesh.MeshMaterial.name << std::endl;
        std::cout << "Mesh " << meshIndex << " name: " << curMesh.MeshName << std::endl;

        //Создаем данные для меша
        MeshData meshData;

        //Конвертируем вершины и текстурные координаты
        for (const auto& vertex : curMesh.Vertices) {
            meshData.vertices.push_back(glm::vec3(
                vertex.Position.X,
                vertex.Position.Y,
                vertex.Position.Z
            ));

            //Загружаем текстурные координаты из OBJ
            meshData.texcoords.push_back(glm::vec2(
                vertex.TextureCoordinate.X,
                vertex.TextureCoordinate.Y
            ));

            //Загружаем нормали из OBJ
            meshData.normals.push_back(glm::vec3(
                vertex.Normal.X,
                vertex.Normal.Y,
                vertex.Normal.Z
            ));
        }

        //Копируем индексы
        meshData.indices = curMesh.Indices;
        meshData.texturePath = curMesh.MeshMaterial.map_Kd;

        //Создаем модели с разными позициями
        int objectCount = positions.size();
        for (int i = 0; i < objectCount; i++) {
            //Создаем модель для этого меша
            Model* meshModel = new Model(window);

            //Загрузка данных с использованием индексов
            meshModel->load_coords(meshData.vertices.data(), meshData.vertices.size());
            meshModel->load_colors(meshData.colors.data(), meshData.colors.size());
            meshModel->load_texcoords(meshData.texcoords.data(), meshData.texcoords.size());

            //Загружаем нормали если они есть
            if (!meshData.normals.empty()) {
                meshModel->load_normals(meshData.normals.data(), meshData.normals.size());
                std::cout << "Loaded " << meshData.normals.size() << " normals" << std::endl;
            }
            else {
                std::cout << "Warning: No normals found in mesh, lighting may not work correctly" << std::endl;
            }

            //Загружаем индексы если они есть
            if (!meshData.indices.empty()) {
                meshModel->load_indices(meshData.indices.data(), meshData.indices.size());
                std::cout << "Object " << i << " - Using indexed rendering with " << meshData.indices.size() << " indices" << std::endl;
            }

            meshModel->load_shaders("vs.glsl", "fs.glsl");

            //Устанавливаем материальные параметры из MTL
            meshModel->setMaterialFromMTL(
                curMesh.MeshMaterial.Ka.X, curMesh.MeshMaterial.Ka.Y, curMesh.MeshMaterial.Ka.Z,
                curMesh.MeshMaterial.Kd.X, curMesh.MeshMaterial.Kd.Y, curMesh.MeshMaterial.Kd.Z,
                curMesh.MeshMaterial.Ks.X, curMesh.MeshMaterial.Ks.Y, curMesh.MeshMaterial.Ks.Z,
                curMesh.MeshMaterial.Ns
            );

            //Пробуем загрузить текстуру из MTL файла
            if (!meshData.texturePath.empty()) {
                std::cout << "Texture file specified in MTL: " << meshData.texturePath << std::endl;

                bool textureLoaded = false;
                std::string textureExt = meshData.texturePath.substr(meshData.texturePath.find_last_of("."));

                //Проверяем расширение файла и загружаем соответствующей функцией
                if (textureExt == ".bmp" || textureExt == ".BMP") {
                    textureLoaded = meshModel->load_bmp_texture(meshData.texturePath.c_str());
                }
                else if (textureExt == ".png" || textureExt == ".PNG") {
                    textureLoaded = meshModel->load_png_texture(meshData.texturePath.c_str());
                }
                else {
                    std::cout << "Unsupported texture format: " << textureExt << ", trying BMP loader..." << std::endl;
                    textureLoaded = meshModel->load_bmp_texture(meshData.texturePath.c_str());
                }

                if (textureLoaded) {
                    meshModel->set_use_texture(true);
                    std::cout << "Successfully loaded texture: " << meshData.texturePath << std::endl;
                }
                else {
                    std::cout << "Failed to load texture, using material color" << std::endl;
                    meshModel->set_use_texture(false);
                }
            }
            else {
                std::cout << "No texture found, using material color" << std::endl;
                meshModel->set_use_texture(false);
            }

            //Определяем поворот
            glm::vec3 rotation = (i < rotations.size()) ? rotations[i] : glm::vec3(0.0f);

            //Создаем объект сцены
            SceneObject sceneObject(meshModel, positions[i], rotation, scales[i]);

            targetObjects.push_back(sceneObject);
            allModels.push_back(meshModel); //Сохраняем для очистки памяти

            std::cout << "Created object " << i << " at position ("
                << positions[i].x << ", "
                << positions[i].y << ", "
                << positions[i].z << ") with scale ("
                << scales[i].x << ", "
                << scales[i].y << ", "
                << scales[i].z << ") and rotation ("
                << rotation.x << ", "
                << rotation.y << ", "
                << rotation.z << ")" << std::endl;

            //Выводим информацию о материале
            std::cout << "Material properties - Ambient: ("
                << meshData.ambientColor.r << ", "
                << meshData.ambientColor.g << ", "
                << meshData.ambientColor.b << "), Diffuse: ("
                << meshData.diffuseColor.r << ", "
                << meshData.diffuseColor.g << ", "
                << meshData.diffuseColor.b << "), Specular: ("
                << meshData.specularColor.r << ", "
                << meshData.specularColor.g << ", "
                << meshData.specularColor.b << "), Shininess: "
                << meshData.shininess << std::endl;
        }

        //Сохраняем данные меша
        meshesData.push_back(meshData);
    }

    std::cout << "Successfully created " << targetObjects.size() << " objects" << std::endl;
}

void CleanupModels() {
    for (auto model : allModels) {
        delete model;
    }
    allModels.clear();
    roadPieces.clear();
    tribunes.clear();
    grass.clear();
    cars.clear();
}

void updateThirdPersonCamera() {
    float totalRotation = CarRotation.y - 90.0f;
    float carRotationRad = glm::radians(totalRotation);

    glm::vec3 carForward = glm::vec3(sin(carRotationRad), 0.0f, cos(carRotationRad));

    //Всегда располагаем камеру сзади болида
    CamPosition = CarPosition - carForward * thirdPersonDistance + glm::vec3(0.0f, thirdPersonHeight, 0.0f);

    CamTarget = CarPosition + carForward * 2.0f;

    CamUp = glm::vec3(0.0f, 1.0f, 0.0f);
}

GLuint compileShadowShaders() {
    //Загружаем шейдеры из файлов
    string vertexShaderText = LoadShader("shadow_vertex.glsl");
    string fragmentShaderText = LoadShader("shadow_fragment.glsl");

    const char* vertexShaderSource = vertexShaderText.c_str();
    const char* fragmentShaderSource = fragmentShaderText.c_str();

    GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);

    //Проверка компиляции вершинного шейдера
    GLint success;
    GLchar infoLog[512];
    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADOW::VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
    }

    GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);

    //Проверка компиляции фрагментного шейдера
    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADOW::FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl;
    }

    //Линковка шейдерной программы
    GLuint shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    //Проверка линковки
    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
        std::cout << "ERROR::SHADOW::PROGRAM::LINKING_FAILED\n" << infoLog << std::endl;
    }

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    return shaderProgram;
}

void initShadowMapping() {
    //Компилируем шейдеры для теней
    shadowShaderProgram = compileShadowShaders();

    //Создаем FBO для карты глубины
    glGenFramebuffers(1, &depthMapFBO);

    //Создаем текстуру для карты глубины
    glGenTextures(1, &depthMap);
    glBindTexture(GL_TEXTURE_2D, depthMap);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT32,
        SHADOW_WIDTH, SHADOW_HEIGHT, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    //Параметры текстуры
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);

    float borderColor[] = { 1.0, 1.0, 1.0, 1.0 };
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);

    //Прикрепляем текстуру глубины как буфер глубины FBO
    glBindFramebuffer(GL_FRAMEBUFFER, depthMapFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthMap, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);

    //Проверка готовности FBO
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cout << "ERROR::FRAMEBUFFER:: Shadow framebuffer is not complete!" << std::endl;
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    std::cout << "Shadow mapping initialized successfully" << std::endl;
}

void renderSceneForShadows() {
    glUseProgram(shadowShaderProgram);

    //Параметры ортографической проекции
    glm::mat4 lightProjection = glm::ortho(-25.0f, 25.0f, -25.0f, 25.0f, 0.5f, 35.0f);
    glm::mat4 lightView = glm::lookAt(GlobalLightPos,
        glm::vec3(0.0f, 5.0f, 0.0f),
        glm::vec3(0.0f, 1.0f, 0.0f));
    lightSpaceMatrix = lightProjection * lightView;

    GLuint lightSpaceMatrixLoc = glGetUniformLocation(shadowShaderProgram, "lightSpaceMatrix");
    glUniformMatrix4fv(lightSpaceMatrixLoc, 1, GL_FALSE, &lightSpaceMatrix[0][0]);

    //Рендерим все объекты для карты глубины
    for (auto& roadPiece : roadPieces) {
        glm::mat4 roadMMatr = WorldMatrix;
        roadMMatr = glm::translate(roadMMatr, roadPiece.position);
        roadMMatr = glm::rotate(roadMMatr, glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        roadMMatr = glm::scale(roadMMatr, roadPiece.scale);

        GLuint modelLoc = glGetUniformLocation(shadowShaderProgram, "M");
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, &roadMMatr[0][0]);

        roadPiece.model->renderDepthOnly();
    }

    //Рендерим трибуны для теней
    for (auto& tribune : tribunes) {
        glm::mat4 tribuneMMatr = WorldMatrix;
        tribuneMMatr = glm::translate(tribuneMMatr, tribune.position);
        tribuneMMatr = glm::rotate(tribuneMMatr, glm::radians(tribune.rotation.y), glm::vec3(0.0f, 1.0f, 0.0f));
        tribuneMMatr = glm::scale(tribuneMMatr, tribune.scale);

        GLuint modelLoc = glGetUniformLocation(shadowShaderProgram, "M");
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, &tribuneMMatr[0][0]);

        tribune.model->renderDepthOnly();
    }

    //Рендерим траву для теней
    for (auto& grassObj : grass) {
        glm::mat4 grassMMatr = WorldMatrix;
        grassMMatr = glm::translate(grassMMatr, grassObj.position);
        grassMMatr = glm::rotate(grassMMatr, glm::radians(grassObj.rotation.y), glm::vec3(0.0f, 1.0f, 0.0f));
        grassMMatr = glm::scale(grassMMatr, grassObj.scale);
        grassMMatr = glm::rotate(grassMMatr, glm::radians(grassObj.rotation.x), glm::vec3(1.0f, 0.0f, 0.0f));

        GLuint modelLoc = glGetUniformLocation(shadowShaderProgram, "M");
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, &grassMMatr[0][0]);

        grassObj.model->renderDepthOnly();
    }

    //Рендерим болид для теней
    for (auto& car : cars) {
        glm::mat4 carMMatr = WorldMatrix;
        carMMatr = glm::translate(carMMatr, car.position);
        carMMatr = glm::rotate(carMMatr, glm::radians(car.rotation.y), glm::vec3(0.0f, 1.0f, 0.0f));
        carMMatr = glm::scale(carMMatr, car.scale);

        GLuint modelLoc = glGetUniformLocation(shadowShaderProgram, "M");
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, &carMMatr[0][0]);

        car.model->renderDepthOnly();
    }
}