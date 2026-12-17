#ifndef MOVEMENT_H
#define MOVEMENT_H 

#include "raylib.h"
#include "star.h"

#define SHIP_START_SPEED 20.0f
#define SHIP_MIN_SPEED 0.0f
#define SHIP_MAX_SPEED 10000.0f
#define SHIP_SPEED_CHANGE 10.0f
#define CAMERA_ROTATION_SPEED 3.0f
#define CAMERA_PIVOT_DISTANCE 60.0f
#define CAMERA_REBASE_DISTANCE 1000.0f

extern Camera3D mainCamera;
extern float shipSpeed;

void speedControl(float deltaTime, float *currentSpeed);
void cameraMovement(Camera3D *camera, float deltaTime, float shipSpeed);
void rebaseStarField(StarField *field, Camera3D *camera, Vector3 *worldOffset);

#endif // MOVEMENT_H