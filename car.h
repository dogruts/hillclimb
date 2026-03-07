#ifndef CAR_H
#define CAR_H

#include "raylib.h"

#define BACK 0
#define FRONT 1


typedef struct{
	Vector2 position;
	Vector2 velocity;
	float radius;
	int onAir;
	Color color;
	float rotation;
	Vector2 oldPos;
	float base;
}Wheel;

typedef struct{
	Vector2 oldPos;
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
	float fuel;
	float enginePower;
	float suspensionPower;
	float tirePower;
}Power;

typedef struct{
	Vector2 position;
	Wheel wheels[2];
	Body body;
	Power carPower;
	float axleLength;
}Car;



void ApplyGravity(Car* car, float gravity, float dt);
void CarGas(Car* car, float gas);
void UpdateCar(Car* car, float dt, float gravity, float friction, float screenHeight, float screenWidth);
void DrawCar(Car* car);
void ApplyGravityWheel(Wheel* wheel, float gravity, float dt);
void ApplyGravityBody(Body* body, float gravity);
void DetectCollisionWheel(Wheel* wheel);
Vector2 GetCarPos(Car* car);
void SetCarPos(Car *car);
void CarInit(Car* car);
Vector2 GetSlopeV(Wheel *wheel, float base);
void FixDistance(Wheel *wheel, Wheel* backWheel, float offset);
void GetSlope(Wheel* wheel, float friction, float gravity, float dt, float screenHeight, float screenWidth);
void GetInputs(Car *car);
void FixAxle(Car *car);
void UpdateBodyFromWheels(Car *car);

#endif
