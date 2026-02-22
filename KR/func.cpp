#include "func.h"
#include "globals.h"

bool firstMouse = true;
float lastX = 0.0f, lastY = 0.0f;

string LoadShader(const char* filename)
{
    string res;
    ifstream file(filename, ios::in);
    if (file.is_open()) {
        std::stringstream sstr; //Буфер для чтения
        sstr << file.rdbuf(); //Считываем файл
        res = sstr.str();   //Получаем строку из буфера
        file.close();       //Закрываем файл
    }
    return res;
}

GLFWwindow* InitAll(int w, int h, bool Fullscreen)
{
    //В глобальные переменные сохраняем размеры окна
    WinWidth = w;
    WinHeight = h;

    //Создаём переменную для хранения ID окна
    GLFWwindow* window = nullptr;

    //Подключение GLFW
    if (!glfwInit()) {
        cerr << "ERROR: could not start GLFW3\n";
        exit(-1);
    }

    //В зависимости от режима экрана создаётся окно с заголовком Capybara OpenGL
    if (Fullscreen)
    {

        GLFWmonitor* mon = glfwGetPrimaryMonitor();
        const GLFWvidmode* vmode = glfwGetVideoMode(mon);
        WinWidth = vmode->width;
        WinHeight = vmode->height;
        window = glfwCreateWindow(WinWidth, WinHeight, "KGG_PR5", mon, NULL);

    }
    else
        window = glfwCreateWindow(WinWidth, WinHeight, "KGG_PR5", NULL, NULL);

    //Привязываются функции для обработки событий
    glfwSetWindowSizeCallback(window, window_size_callback);
    glfwSetKeyCallback(window, key_callback);
    glfwSetCursorPosCallback(window, mouse_callback);

    //Настройка мыши
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    //Активируется контекст окна
    glfwMakeContextCurrent(window);

    glewExperimental = GL_TRUE;

    //Подключение функций OpenGL
    if (glewInit() != GLEW_OK) {
        cerr << "ERROR: could not start GLEW\n";
        return nullptr;
    }

    //Если дошли до сюда - возвращаем окно
    return window;
}

void EndAll()
{
    //Просто выключение GLFW
    glfwTerminate();
}

void window_size_callback(GLFWwindow* window, int width, int height)
{
    WinWidth = width;
    WinHeight = height;
}

//Функция для обработки движения мыши
void mouse_callback(GLFWwindow* window, double xpos, double ypos)
{
    if (firstMouse)
    {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos;
    lastX = xpos;
    lastY = ypos;

    //Только для режима свободной камеры
    if (FreeCameraMode)
    {
        xoffset *= freeCamSensitivity;
        yoffset *= freeCamSensitivity;

        freeCamYaw += xoffset;
        freeCamPitch += yoffset;

        //Ограничиваем угол наклона, чтобы камера не переворачивалась
        if (freeCamPitch > 89.0f)
            freeCamPitch = 89.0f;
        if (freeCamPitch < -89.0f)
            freeCamPitch = -89.0f;

        //Обновляем векторы направления камеры
        glm::vec3 front;
        front.x = cos(glm::radians(freeCamYaw)) * cos(glm::radians(freeCamPitch));
        front.y = sin(glm::radians(freeCamPitch));
        front.z = sin(glm::radians(freeCamYaw)) * cos(glm::radians(freeCamPitch));
        freeCamFront = glm::normalize(front);

        //Пересчитываем правый и верхний векторы
        freeCamRight = glm::normalize(glm::cross(freeCamFront, glm::vec3(0.0f, 1.0f, 0.0f)));
        freeCamUp = glm::normalize(glm::cross(freeCamRight, freeCamFront));

        CamMoved = true;
    }
}

void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    //Переключение между камерой от третьего лица и свободной камерой
    if (key == GLFW_KEY_TAB && action == GLFW_PRESS)
    {
        FreeCameraMode = !FreeCameraMode;
        ThirdPersonCameraMode = !FreeCameraMode;

        if (FreeCameraMode)
        {
            //Переход в свободную камеру - устанавливаем позицию из текущей камеры
            freeCamPosition = CamPosition;
            freeCamFront = glm::normalize(CamTarget - CamPosition);
            freeCamUp = glm::vec3(0.0f, 1.0f, 0.0f);

            //Расчет yaw и pitch из направления взгляда
            glm::vec3 front = freeCamFront;
            freeCamYaw = glm::degrees(atan2(front.z, front.x));
            freeCamPitch = glm::degrees(asin(front.y));

            freeCamRight = glm::normalize(glm::cross(freeCamFront, freeCamUp));

            std::cout << "Switched to FREE camera mode" << std::endl;
        }
        else
        {
            //Переход в камеру от третьего лица
            std::cout << "Switched to THIRD PERSON camera mode" << std::endl;
        }

        CamMoved = true;
        firstMouse = true; //Сброс мыши для плавного перехода
    }

    //Управление болидом
    static bool keyUpPressed = false;
    static bool keyDownPressed = false;
    static bool keyLeftPressed = false;
    static bool keyRightPressed = false;

    if (action == GLFW_PRESS || action == GLFW_RELEASE) {
        bool pressed = (action == GLFW_PRESS);

        switch (key) {
        case GLFW_KEY_UP: keyUpPressed = pressed; break;
        case GLFW_KEY_DOWN: keyDownPressed = pressed; break;
        case GLFW_KEY_LEFT: keyLeftPressed = pressed; break;
        case GLFW_KEY_RIGHT: keyRightPressed = pressed; break;
        }
    }

    if (keyUpPressed || keyDownPressed || keyLeftPressed || keyRightPressed) {
        float moveSpeed = CAR_MOVE_SPEED;
        float rotationSpeed = CAR_ROTATION_SPEED;

        //Учитываем начальный поворот модели при расчете направления
        float totalRotation = CarRotation.y - 90.0f;
        float radRotation = glm::radians(totalRotation);

        //Движение вперед/назад
        if (keyUpPressed && !keyDownPressed) {
            //Движение вперед
            CarPosition.x += sin(radRotation) * moveSpeed;
            CarPosition.z += cos(radRotation) * moveSpeed;

            //Поворот при движении
            if (keyLeftPressed && !keyRightPressed) {
                CarRotation.y += rotationSpeed;
            }
            else if (keyRightPressed && !keyLeftPressed) {
                CarRotation.y -= rotationSpeed;
            }
        }
        else if (keyDownPressed && !keyUpPressed) {
            //Движение назад
            CarPosition.x -= sin(radRotation) * moveSpeed * 0.5;
            CarPosition.z -= cos(radRotation) * moveSpeed * 0.5;

            if (keyLeftPressed && !keyRightPressed) {
                CarRotation.y += rotationSpeed * 0.3f;
            }
            else if (keyRightPressed && !keyLeftPressed) {
                CarRotation.y -= rotationSpeed * 0.3f;
            }
        }
        else {
            //Только поворот
            if (keyLeftPressed && !keyRightPressed) {
                CarRotation.y += rotationSpeed;
            }
            else if (keyRightPressed && !keyLeftPressed) {
                CarRotation.y -= rotationSpeed;
            }
        }

        //Ограничения по границам
        CarPosition.x = glm::clamp(CarPosition.x, CAR_MIN_X, CAR_MAX_X);
        CarPosition.z = glm::clamp(CarPosition.z, CAR_MIN_Z, CAR_MAX_Z);

        //Нормализация угла
        if (CarRotation.y > 360.0f) CarRotation.y -= 360.0f;
        if (CarRotation.y < -360.0f) CarRotation.y += 360.0f;

        CarMoved = true;
        //При движении болида также обновляем камеру в режиме от третьего лица
        if (ThirdPersonCameraMode) {
            CamMoved = true;
        }
    }

    //Сброс положения болида
    if (key == GLFW_KEY_C && action == GLFW_PRESS) {
        CarPosition = glm::vec3(0.0f, 0.1f, 4.0f);
        CarRotation = glm::vec3(0.0f, -90.0f, 0.0f);
        CarMoved = true;
        if (ThirdPersonCameraMode) {
            CamMoved = true;
        }
    }

    //Управление свободной камерой
    if (FreeCameraMode)
    {
        if (key == GLFW_KEY_W && (action == GLFW_REPEAT || action == GLFW_PRESS))
        {
            freeCamPosition += freeCamFront * freeCamSpeed;
            CamMoved = true;
        }
        if (key == GLFW_KEY_S && (action == GLFW_REPEAT || action == GLFW_PRESS))
        {
            freeCamPosition -= freeCamFront * freeCamSpeed;
            CamMoved = true;
        }
        if (key == GLFW_KEY_A && (action == GLFW_REPEAT || action == GLFW_PRESS))
        {
            freeCamPosition -= freeCamRight * freeCamSpeed;
            CamMoved = true;
        }
        if (key == GLFW_KEY_D && (action == GLFW_REPEAT || action == GLFW_PRESS))
        {
            freeCamPosition += freeCamRight * freeCamSpeed;
            CamMoved = true;
        }
        if (key == GLFW_KEY_SPACE && (action == GLFW_REPEAT || action == GLFW_PRESS))
        {
            freeCamPosition += freeCamUp * freeCamSpeed;
            CamMoved = true;
        }
        if (key == GLFW_KEY_LEFT_SHIFT && (action == GLFW_REPEAT || action == GLFW_PRESS))
        {
            freeCamPosition -= freeCamUp * freeCamSpeed;
            CamMoved = true;
        }

        //Ускорение камеры
        if (key == GLFW_KEY_LEFT_CONTROL && action == GLFW_PRESS)
        {
            freeCamSpeed *= 3.0f;
        }
        if (key == GLFW_KEY_LEFT_CONTROL && action == GLFW_RELEASE)
        {
            freeCamSpeed /= 3.0f;
        }
    }

    //Управление камерой от третьего лица
    if (ThirdPersonCameraMode)
    {
        //Управление дистанцией камеры
        if (key == GLFW_KEY_EQUAL && (action == GLFW_REPEAT || action == GLFW_PRESS))
        {
            thirdPersonDistance -= 0.5f;
            if (thirdPersonDistance < 3.0f) thirdPersonDistance = 3.0f;
            CamMoved = true;
        }
        if (key == GLFW_KEY_MINUS && (action == GLFW_REPEAT || action == GLFW_PRESS))
        {
            thirdPersonDistance += 0.5f;
            if (thirdPersonDistance > 20.0f) thirdPersonDistance = 20.0f;
            CamMoved = true;
        }

        //Управление высотой камеры
        if (key == GLFW_KEY_PAGE_UP && (action == GLFW_REPEAT || action == GLFW_PRESS))
        {
            thirdPersonHeight += 0.5f;
            if (thirdPersonHeight > 10.0f) thirdPersonHeight = 10.0f;
            CamMoved = true;
        }
        if (key == GLFW_KEY_PAGE_DOWN && (action == GLFW_REPEAT || action == GLFW_PRESS))
        {
            thirdPersonHeight -= 0.5f;
            if (thirdPersonHeight < 1.0f) thirdPersonHeight = 1.0f;
            CamMoved = true;
        }
    }

    //Сброс камеры
    if (key == GLFW_KEY_R && action == GLFW_PRESS)
    {
        if (FreeCameraMode)
        {
            freeCamPosition = glm::vec3(0.0f, 5.0f, 15.0f);
            freeCamYaw = -90.0f;
            freeCamPitch = 0.0f;

            //Пересчет векторов направления
            glm::vec3 front;
            front.x = cos(glm::radians(freeCamYaw)) * cos(glm::radians(freeCamPitch));
            front.y = sin(glm::radians(freeCamPitch));
            front.z = sin(glm::radians(freeCamYaw)) * cos(glm::radians(freeCamPitch));
            freeCamFront = glm::normalize(front);
            freeCamRight = glm::normalize(glm::cross(freeCamFront, glm::vec3(0.0f, 1.0f, 0.0f)));
            freeCamUp = glm::normalize(glm::cross(freeCamRight, freeCamFront));
        }
        else
        {
            //Сброс камеры от третьего лица к значениям по умолчанию
            thirdPersonDistance = 8.0f;
            thirdPersonHeight = 3.0f;
        }
        CamMoved = true;
    }
}