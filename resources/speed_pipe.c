#ifdef _WIN32

#define WIN32_LEAN_AND_MEAN
#define NOGDI
#define NOUSER
#include <windows.h>

#include "speed_pipe.h"

#include <stdio.h>
#include <string.h>
#include <stdbool.h>

static HANDLE speedPipe = INVALID_HANDLE_VALUE;
static HANDLE speedMonitorProcess = NULL;
static DWORD speedMonitorError = ERROR_SUCCESS;
static bool speedPipeConnected = false;

bool startSpeedMonitor(void) {
    char monitorPath[MAX_PATH];
    DWORD pathLength = GetModuleFileNameA(NULL, monitorPath, MAX_PATH);
    if (pathLength == 0 || pathLength >= MAX_PATH) {
        speedMonitorError = pathLength == 0 ? GetLastError() : ERROR_BUFFER_OVERFLOW;
        return false;
    }

    char *lastSeparator = strrchr(monitorPath, '\\');
    if (lastSeparator == NULL) {
        speedMonitorError = ERROR_INVALID_NAME;
        return false;
    }

    size_t directoryLength = (size_t)(lastSeparator - monitorPath) + 1;
    static const char monitorName[] = "speed_monitor.exe";
    if (directoryLength + sizeof(monitorName) > sizeof(monitorPath)) {
        speedMonitorError = ERROR_BUFFER_OVERFLOW;
        return false;
    }
    memcpy(monitorPath + directoryLength, monitorName, sizeof(monitorName));

    HANDLE pipe = CreateNamedPipeA(
        SHIP_SPEED_PIPE_NAME,
        PIPE_ACCESS_OUTBOUND,
        PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_NOWAIT,
        1,
        128,
        128,
        0,
        NULL
    );
    if (pipe == INVALID_HANDLE_VALUE) {
        speedMonitorError = GetLastError();
        return false;
    }

    HANDLE existingMonitor = OpenMutexA(
        SYNCHRONIZE,
        FALSE,
        SHIP_SPEED_MONITOR_MUTEX_NAME
    );
    if (existingMonitor != NULL) {
        CloseHandle(existingMonitor);
        speedPipe = pipe;
        speedMonitorProcess = NULL;
        speedPipeConnected = false;
        return true;
    }
    if (GetLastError() != ERROR_FILE_NOT_FOUND) {
        speedMonitorError = GetLastError();
        CloseHandle(pipe);
        return false;
    }

    STARTUPINFOA startupInfo = {0};
    startupInfo.cb = sizeof(startupInfo);
    PROCESS_INFORMATION processInfo = {0};
    if (!CreateProcessA(
            monitorPath,
            NULL,
            NULL,
            NULL,
            FALSE,
            CREATE_NEW_CONSOLE,
            NULL,
            NULL,
            &startupInfo,
            &processInfo)) {
            speedMonitorError = GetLastError();
        CloseHandle(pipe);
        return false;
    }
    CloseHandle(processInfo.hThread);

    speedPipe = pipe;
    speedMonitorProcess = processInfo.hProcess;
    speedPipeConnected = false;
    return true;
}

void showSpeedMonitorError(void) {
    AllocConsole();
    if (freopen("CONOUT$", "w", stderr) == NULL) return;

    SetConsoleTitleA("Speed monitor error");
    fprintf(stderr, "Could not start the ship speed monitor (Windows error %lu).\n",
            (unsigned long)speedMonitorError);
    fflush(stderr);
}

void sendShipTelemetry(float speed, Vector3 cameraPosition) {
    if (speedPipe == INVALID_HANDLE_VALUE || speedMonitorError != ERROR_SUCCESS) return;

    char message[256];
    int messageLength = snprintf(
        message,
        sizeof(message),
        "Ship speed: %.2f | mainCamera position: X=%.2f Y=%.2f Z=%.2f\n",
        speed,
        cameraPosition.x,
        cameraPosition.y,
        cameraPosition.z
    );
    if (messageLength < 0 || (size_t)messageLength >= sizeof(message)) return;

    if (!speedPipeConnected) {
        if (speedMonitorProcess != NULL &&
            WaitForSingleObject(speedMonitorProcess, 0) == WAIT_OBJECT_0) {
            speedMonitorError = ERROR_PROCESS_ABORTED;
            showSpeedMonitorError();
            return;
        }

        BOOL connected = ConnectNamedPipe(speedPipe, NULL);
        DWORD connectionError = connected ? ERROR_SUCCESS : GetLastError();
        if (!connected && connectionError == ERROR_PIPE_LISTENING) return;
        if (!connected && connectionError != ERROR_PIPE_CONNECTED) {
            speedMonitorError = connectionError;
            showSpeedMonitorError();
            return;
        }
        speedPipeConnected = true;
    }

    DWORD bytesWritten;
    if (!WriteFile(speedPipe, message, (DWORD)messageLength, &bytesWritten, NULL)) {
        speedMonitorError = GetLastError();
        showSpeedMonitorError();
    }
}

void stopSpeedMonitor(void) {
    if (speedPipe != INVALID_HANDLE_VALUE) {
        if (speedPipeConnected) DisconnectNamedPipe(speedPipe);
        CloseHandle(speedPipe);
        speedPipe = INVALID_HANDLE_VALUE;
        speedPipeConnected = false;
    }
    if (speedMonitorProcess != NULL) {
        CloseHandle(speedMonitorProcess);
        speedMonitorProcess = NULL;
    }
}
#endif