#include "raylib.h"
#include "raymath.h"

#include "movement.h"
#include "controls.h"
#include "star.h"

#include <stddef.h>

Camera3D mainCamera = {.fovy = 45.0f, 
    .position = (Vector3){0.0f, 0.0f, 0.0f}, 
    .target = (Vector3){1.0f, 0.0f, 0.0f}, 
    .up = (Vector3){0.0f, 0.0f, 1.0f},
    .projection = CAMERA_PERSPECTIVE};

float shipSpeed = SHIP_START_SPEED;

static void cameraControlInternal(Camera3D *camera, float deltaTime, Vector3 *forward) {
    Vector3 up = camera->up;

    float yaw = 0.0f;
    if (IsKeyDown(KEY_CAMERA_LEFT)) yaw += CAMERA_ROTATION_SPEED * deltaTime;
    if (IsKeyDown(KEY_CAMERA_RIGHT)) yaw -= CAMERA_ROTATION_SPEED * deltaTime;
    if (yaw != 0.0f) {
        Quaternion yawRotation = QuaternionFromAxisAngle(up, yaw * DEG2RAD);
        *forward = Vector3RotateByQuaternion(*forward, yawRotation);
        up = Vector3RotateByQuaternion(up, yawRotation);
    }

    float pitch = 0.0f;
    if (IsKeyDown(KEY_CAMERA_UP)) pitch += CAMERA_ROTATION_SPEED * deltaTime;
    if (IsKeyDown(KEY_CAMERA_DOWN)) pitch -= CAMERA_ROTATION_SPEED * deltaTime;
    if (pitch != 0.0f) {
        Vector3 right = Vector3Normalize(Vector3CrossProduct(*forward, up));
        Quaternion pitchRotation = QuaternionFromAxisAngle(right, pitch * DEG2RAD);
        *forward = Vector3RotateByQuaternion(*forward, pitchRotation);
        up = Vector3RotateByQuaternion(up, pitchRotation);
    }

    camera->up = Vector3Normalize(up);
}

void speedControl(float deltaTime, float *currentSpeed) {
    if (deltaTime <= 0.0f) return;

    if (IsKeyDown(KEY_SPEED_UP)) *currentSpeed += SHIP_SPEED_CHANGE * deltaTime;
    if (IsKeyDown(KEY_SPEED_DOWN)) *currentSpeed -= SHIP_SPEED_CHANGE * deltaTime;
    *currentSpeed = Clamp(*currentSpeed, SHIP_MIN_SPEED, SHIP_MAX_SPEED);
}

void cameraMovement(Camera3D *camera, float deltaTime, float shipSpeed) {
    if (camera == NULL || deltaTime <= 0.0f) return;

    Vector3 forward = Vector3Normalize(Vector3Subtract(camera->target, camera->position));
    Vector3 originalForward = forward;
    Vector3 originalPosition = camera->position;

    cameraControlInternal(camera, deltaTime, &forward);

    if (forward.x != originalForward.x ||
        forward.y != originalForward.y ||
        forward.z != originalForward.z) {
        Vector3 pivot = Vector3Subtract(
            originalPosition,
            Vector3Scale(originalForward, CAMERA_PIVOT_DISTANCE)
        );
        camera->position = Vector3Add(
            pivot,
            Vector3Scale(forward, CAMERA_PIVOT_DISTANCE)
        );
    }

    Vector3 movement = Vector3Scale(forward, shipSpeed * deltaTime);
    camera->position = Vector3Add(camera->position, movement);
    camera->target = Vector3Add(camera->position, forward);
}

void rebaseStarField(StarField *field, Camera3D *camera, Vector3 *worldOffset) {
    float positionLengthSquared =
        camera->position.x * camera->position.x +
        camera->position.y * camera->position.y +
        camera->position.z * camera->position.z;
    if (positionLengthSquared < CAMERA_REBASE_DISTANCE * CAMERA_REBASE_DISTANCE) return;

    Vector3 offset = camera->position;
    for (int i = 0; i < field->count; i++) {
        field->stars[i].position = Vector3Subtract(field->stars[i].position, offset);
    }

    camera->target = Vector3Subtract(camera->target, offset);
    camera->position = (Vector3){0.0f, 0.0f, 0.0f};
    *worldOffset = Vector3Add(*worldOffset, offset);
}