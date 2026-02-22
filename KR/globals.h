#pragma once

#include <glm/glm.hpp>

//Набор глобальных переменных и констант для управления сценой

#define PI 3.14159265358979323846f  

//Единичная матрица. Для быстрого сброса значений
extern const glm::mat4 WorldMatrix;

//Ширина окна
extern int WinWidth;

//Высота окна
extern int WinHeight;

//Направление вращения модели
extern bool RotationMode;

//Позиция камеры
extern glm::vec3 CamPosition;

//Позиция цели камеры
extern glm::vec3 CamTarget;

//Вектор направления "вверх" для камеры
extern glm::vec3 CamUp;

//Двигалась ли камера после предыдущего кадра
extern bool CamMoved;

//Скорость камеры
extern GLfloat CamSpeed;

//Для управления свободной камерой
extern glm::vec3 freeCamPosition;
extern glm::vec3 freeCamFront;
extern glm::vec3 freeCamUp;
extern glm::vec3 freeCamRight;
extern float freeCamYaw;
extern float freeCamPitch;
extern float freeCamSpeed;
extern float freeCamSensitivity;

//Режим камеры: true - свободная камера, false - орбитальная камера
extern bool FreeCameraMode;

//Для управления болидом
extern bool CarMoved;
extern glm::vec3 CarPosition;
extern glm::vec3 CarRotation;

//Ограничения для движения болида
extern float CAR_MIN_X;
extern float CAR_MAX_X;
extern float CAR_MIN_Z;
extern float CAR_MAX_Z;
extern float CAR_SPEED;
extern float CAR_ROTATION_SPEED;
extern float CAR_MOVE_SPEED;
extern float CAR_MAX_ROTATION;

//Для камеры от третьего лица
extern bool ThirdPersonCameraMode;
extern float thirdPersonDistance;
extern float thirdPersonHeight;
extern float thirdPersonAngle;

//Глобальный источник света
extern glm::vec3 GlobalLightPos;
extern glm::vec3 GlobalLightColor;
extern float GlobalAmbientStrength;
extern float GlobalSpecularStrength;
extern float GlobalShininess;

extern glm::mat4 lightSpaceMatrix;
extern GLuint depthMapFBO;
extern GLuint depthMap;
extern const unsigned int SHADOW_WIDTH;
extern const unsigned int SHADOW_HEIGHT;