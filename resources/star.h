#ifndef STAR_H
#define STAR_H

#include "raylib.h"

#define INITIAL_STAR_CAPACITY 300
#define STAR_SPAWN_INTERVAL_SECONDS 0.05f
#define INITIAL_STAR_SPAWN_RATE 2000
#define STAR_FADE_IN_DURATION 0.03f
#define SPAWN_CIRCLE_RADIUS 50.0f
#define MIN_STAR_DISTANCE 5000.0f
#define MAX_STAR_DISTANCE 7000.0f

typedef struct{
    Vector3 position;
    float radius;
    float opacity;
    Color color;
} Star3d;

typedef struct{
    Star3d *stars;
    int count;
    int capacity;
    float spawnAccumulator;
} StarField;

extern StarField mainStarField;

void initializeStarField(StarField *field);
void initializeStarSpawn(StarField *field, Camera3D camera);
void updateStarField(StarField *field, float deltaTime, Camera3D camera, float shipSpeed);
void drawStarField(const StarField *field, Camera3D camera);

#endif // STAR_H