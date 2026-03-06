#ifndef TERRAIN_H
#define TERRAIN_H





#include "raylib.h"

float GetDistance(Vector2 p1, Vector2 p2, Vector2 pos);
Vector2* CreateTerrain();
void DrawTerrain(Vector2* points);
float GeneratePoint(float x);
extern float GetBase(float x);
extern Vector2 getSlopeX(Vector2 p1, Vector2 p2, Vector2 velocity);
bool CheckCollision(Vector2 circ, float radius, Vector2 *lines);







#endif
