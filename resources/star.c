#include "star.h"
#include "movement.h"
#include "controls.h"

#include "raymath.h"
#include "raylib.h"

#include <stdlib.h>
#include <math.h>
#include <limits.h>

StarField mainStarField = {0};

static void reserveStarCapacity(StarField *field, int requiredCapacity) {
    if (requiredCapacity <= field->capacity) return;

    int newCapacity = field->capacity;
    while (newCapacity < requiredCapacity) {
        if (newCapacity > INT_MAX / 2) {
            newCapacity = requiredCapacity;
            break;
        }
        newCapacity *= 2;
    }

    Star3d *newStars = realloc(
        field->stars,
        (size_t)newCapacity * sizeof(*field->stars)
    );

    field->stars = newStars;
    field->capacity = newCapacity;
}

static Vector3 randomSphereDirection(void) {
    float z = GetRandomValue(-1000, 1000) / 1000.0f;
    float angle = GetRandomValue(0, 2 * 1000 * PI) / 1000.0f;
    float horizontalRadius = sqrtf(1.0f - z * z);
    return (Vector3){cosf(angle) * horizontalRadius, sinf(angle) * horizontalRadius, z};
}

static Vector3 randomScreenDirection(Camera3D camera) {
    Vector3 forward = Vector3Normalize(Vector3Subtract(camera.target, camera.position));
    Vector3 right = Vector3Normalize(Vector3CrossProduct(forward, camera.up));
    Vector3 up = Vector3Normalize(Vector3CrossProduct(right, forward));
    float screenHeight = (float)GetScreenHeight();
    float aspectRatio = screenHeight > 0.0f ? (float)GetScreenWidth() / screenHeight : 1.0f;
    float halfHeight = tanf(camera.fovy * DEG2RAD * 0.5f) * 1.15f;
    float halfWidth = halfHeight * aspectRatio;
    float screenX = GetRandomValue(-1000, 1000) / 1000.0f * halfWidth;
    float screenY = GetRandomValue(-1000, 1000) / 1000.0f * halfHeight;
    Vector3 direction = Vector3Add(
        forward,
        Vector3Add(Vector3Scale(right, screenX), Vector3Scale(up, screenY))
    );

    return Vector3Normalize(direction);
}

static void spawnStar(StarField *field, Camera3D camera, bool mode) {
    reserveStarCapacity(field, field->count + 1);

    float distance = MIN_STAR_DISTANCE +
        (MAX_STAR_DISTANCE - MIN_STAR_DISTANCE) *
        (GetRandomValue(0, 1000) / 1000.0f);

    Vector3 direction;
    if (mode) {
        direction = GetRandomValue(0, 3) == 0
            ? randomSphereDirection()
            : randomScreenDirection(camera);
    } else {
        direction = randomSphereDirection();
    }

    Star3d *newStar = &field->stars[field->count];
    newStar->position = Vector3Add(
        camera.position,
        Vector3Scale(direction, distance)
    );

    newStar->radius = (float)GetRandomValue(10, 20)/10.0f;
    if (GetRandomValue(0, 100) < 5) newStar->radius *= 1.5f;

    newStar->opacity = mode ? 0.0f : 1.0f;
    newStar->color = (Color){GetRandomValue(240, 255), GetRandomValue(240, 255), GetRandomValue(240, 255), 255};

    field->count++;
}





void initializeStarField(StarField *field){
    field->count = 0;
    field->capacity = INITIAL_STAR_CAPACITY;
    field->spawnAccumulator = 0.0f;
    field->stars = malloc((size_t)field->capacity * sizeof(*field->stars));
    if (field->stars == NULL) {
        TraceLog(LOG_ERROR, "Failed to allocate initial star storage");
        exit(EXIT_FAILURE);
    }
}



void initializeStarSpawn(StarField *field, Camera3D camera) {
    for (int i = 0; i < INITIAL_STAR_SPAWN_RATE; i++) {
        spawnStar(field, camera, false);
    }
}



void updateStarField(StarField *field, float deltaTime, Camera3D camera, float shipSpeed) {
    for (Star3d *star = field->stars; star < &field->stars[field->count];) {
        star->opacity += deltaTime * STAR_FADE_IN_DURATION * shipSpeed / SHIP_START_SPEED;
        if (star->opacity > 1.0f) star->opacity = 1.0f;

        float distance = Vector3Distance(star->position, camera.position);

        if (distance < MIN_STAR_DISTANCE) {
            float targetDistance = MIN_STAR_DISTANCE + 1.0f;
            Vector3 direction = Vector3Subtract(star->position, camera.position);
            if (distance > 0.0f) {
                direction = Vector3Scale(direction, targetDistance / distance);
            } else {
                direction = (Vector3){targetDistance, 0.0f, 0.0f};
            }
            star->position = Vector3Add(camera.position, direction);
            star++;

        } else if (distance > MAX_STAR_DISTANCE) {
            *star = field->stars[field->count -1];
            field->count--;

        } else {
            star++;
        }
    }

    field->spawnAccumulator += deltaTime * shipSpeed / SHIP_START_SPEED;
    while (field->spawnAccumulator >= STAR_SPAWN_INTERVAL_SECONDS) {
        spawnStar(field, camera, true);
        field->spawnAccumulator -= STAR_SPAWN_INTERVAL_SECONDS;
    }
}



void drawStarField(const StarField *field, Camera3D camera){
    float screenWidth = (float)GetScreenWidth();
    float screenHeight = (float)GetScreenHeight();
    Vector3 forward = Vector3Normalize(Vector3Subtract(camera.target, camera.position));

    for (int i = 0; i < field->count; i++) {
        const Star3d *star = &field->stars[i];
        Vector3 toStar = Vector3Subtract(star->position, camera.position);

        if (Vector3DotProduct(forward, toStar) <= 0.0f) continue;

        Vector2 position = GetWorldToScreen(star->position, camera);
        if (position.x + star->radius < 0.0f ||
            position.x - star->radius > screenWidth ||
            position.y + star->radius < 0.0f ||
            position.y - star->radius > screenHeight) continue;

        Color fadedColor = Fade(star->color, star->opacity);
        float distanceToStar = Vector3Length(toStar);
        float glowRadius = (star->radius*star->opacity)/(distanceToStar*distanceToStar) * 3e8f;
        DrawCircleGradient(
            position,
            star->radius*star->opacity,
            fadedColor,
            Fade(fadedColor, 0.1f)
        );
        DrawCircleGradient(
            position,
            glowRadius,
            Fade(fadedColor, 0.05f),
            Fade(fadedColor, 0.0f)
        );
        
    }
}