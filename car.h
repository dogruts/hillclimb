#ifndef CAR_H
#define CAR_H

#include "raylib.h"

typedef struct{
	Vector2 position;
	Vector2 velocity;
	float radius;
	int onAir;
	Color color;
}Wheel;

typedef struct{
	Vector2 position;
	Vector2 velocity;
	int width;
	int height;
	int flipped;
	Color color;
	Rectangle rec;
	float rotation;
}Body;

typedef struct{
	Vector2 position;
	Wheel wheel;
	Wheel backWheel;
	Body body;
	float fuel;
	float enginePower;
	float suspensionPower;
	float tirePower;
}Car;

void ApplyGravity(Car* car, float gravity);
void CarGas(Car* car, float gas);
void UpdateCar(Car* car);
void DrawCar(Car* car);
void ApplyGravityWheel(Wheel* wheel, float gravity);
void ApplyGravityBody(Body* body, float gravity);
void DetectCollisionWheel(Wheel* wheel);
Vector2 GetCarPos(Car* car);
void SetCarPos(Car *car);
void CarInit(Car* car);
Vector2 GetSlopeV(Wheel *wheel, float base);


#endif
