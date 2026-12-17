#include "raylib.h"
#include "raymath.h"

#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <stdbool.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOGDI
#define NOUSER
#include <windows.h>
#include "speed_pipe.h"
#endif

#include "star.h"
#include "movement.h"

#define width 800
#define height 600



int main(int argc, char *argv[]) {

    const char *windowName = (argc > 1) ? argv[1] : "bertram er sejere end albert";
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_FULLSCREEN_MODE);
    InitWindow(width, height, windowName);
    SetTargetFPS(60);


#ifdef _WIN32
    bool speedMonitorAttempted = false;
    bool speedMonitorRunning = false;
    float speedLogTimer = 0.0f;
#endif


    initializeStarField(&mainStarField);
    initializeStarSpawn(&mainStarField, mainCamera);
    Vector3 worldOffset = {0.0f, 0.0f, 0.0f};



    while (!WindowShouldClose()){
        int fps = GetFPS();
        float deltaTime = GetFrameTime();

        speedControl(deltaTime, &shipSpeed);
        cameraMovement(&mainCamera, deltaTime, shipSpeed);
        rebaseStarField(&mainStarField, &mainCamera, &worldOffset);
        updateStarField(&mainStarField, deltaTime, mainCamera, shipSpeed);


#ifdef _WIN32
        if (speedMonitorRunning) {
            speedLogTimer += deltaTime;
            if (speedLogTimer >= 1.0f) {
                sendShipTelemetry(shipSpeed, Vector3Add(worldOffset, mainCamera.position));
                speedLogTimer -= 1.0f;
            }
        }
#endif


        char fpsString[10];
        char starFieldString[10];
        char shipSpeedString[10];
        sprintf(fpsString, "%d", fps);
        sprintf(starFieldString, "%d", mainStarField.count);
        sprintf(shipSpeedString, "%.2f", shipSpeed);


            BeginDrawing();
            ClearBackground(BLACK);
            
            drawStarField(&mainStarField, mainCamera);

            DrawText(fpsString, 5, 5, 50, RED);
            DrawText(starFieldString, 5, 55, 50, GREEN);
            DrawText(shipSpeedString, 5, 105, 20, WHITE);

            EndDrawing();

#ifdef _WIN32
        if (!speedMonitorAttempted) {
            speedMonitorAttempted = true;
            speedMonitorRunning = startSpeedMonitor();
            if (!speedMonitorRunning) {
                showSpeedMonitorError();
            }
        }
#endif
    }

    free(mainStarField.stars);

#ifdef _WIN32
    stopSpeedMonitor();
#endif

    CloseWindow();
    return 0;
}
