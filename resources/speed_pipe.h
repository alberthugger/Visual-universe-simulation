#ifndef SPEED_PIPE_H
#define SPEED_PIPE_H

#include <stdbool.h>
#include "raylib.h"

#define SHIP_SPEED_PIPE_NAME "\\\\.\\pipe\\VisualUniverseShipSpeed"
#define SHIP_SPEED_MONITOR_MUTEX_NAME "Local\\VisualUniverseSpeedMonitor"

bool startSpeedMonitor(void);
void sendShipTelemetry(float speed, Vector3 position);
void showSpeedMonitorError(void);
void cleanupSpeedMonitor(void);
void stopSpeedMonitor(void);

#endif // SPEED_PIPE_H
