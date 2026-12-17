#define WIN32_LEAN_AND_MEAN
#define NOGDI
#define NOUSER
#include <windows.h>

#include <stdio.h>

#include "speed_pipe.h"

int main(void) {
    SetLastError(ERROR_SUCCESS);
    HANDLE monitorMutex = CreateMutexA(
        NULL,
        FALSE,
        SHIP_SPEED_MONITOR_MUTEX_NAME
    );
    DWORD mutexStatus = GetLastError();
    if (monitorMutex == NULL) {
        fprintf(stderr, "Could not create monitor mutex (error %lu).\n",
                (unsigned long)mutexStatus);
        return 1;
    }
    if (mutexStatus == ERROR_ALREADY_EXISTS) {
        CloseHandle(monitorMutex);
        return 0;
    }

    bool waitingForMain = false;
    for (;;) {
        HANDLE pipe = CreateFileA(
            SHIP_SPEED_PIPE_NAME,
            GENERIC_READ,
            0,
            NULL,
            OPEN_EXISTING,
            0,
            NULL
        );
        if (pipe == INVALID_HANDLE_VALUE) {
            DWORD error = GetLastError();
            if (error != ERROR_FILE_NOT_FOUND && error != ERROR_PIPE_BUSY) {
                fprintf(stderr, "Could not connect to the main program (error %lu).\n",
                        (unsigned long)error);
                return 1;
            }

            if (!waitingForMain) {
                fputs("Waiting for the main program...\n", stdout);
                fflush(stdout);
                waitingForMain = true;
            }
            Sleep(100);
            continue;
        }

        if (waitingForMain) {
            fputs("Connected to the main program.\n", stdout);
            fflush(stdout);
            waitingForMain = false;
        }

        char message[128];
        DWORD bytesRead;
        for (;;) {
            if (!ReadFile(pipe, message, sizeof(message) - 1, &bytesRead, NULL)) {
                DWORD error = GetLastError();
                CloseHandle(pipe);
                if (error == ERROR_BROKEN_PIPE ||
                    error == ERROR_NO_DATA ||
                    error == ERROR_PIPE_NOT_CONNECTED) {
                    fputs("Main program closed. Waiting for reconnection...\n", stdout);
                    fflush(stdout);
                    waitingForMain = true;
                    break;
                }

                fprintf(stderr, "Speed connection ended unexpectedly (error %lu).\n",
                        (unsigned long)error);
                return 1;
            }
            if (bytesRead == 0) {
                CloseHandle(pipe);
                fputs("Main program closed. Waiting for reconnection...\n", stdout);
                fflush(stdout);
                waitingForMain = true;
                break;
            }

            message[bytesRead] = '\0';
            fputs(message, stdout);
            fflush(stdout);
        }
    }
}
