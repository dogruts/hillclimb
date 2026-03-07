#include "raylib.h"
#include "raymath.h"
#include "terrain.h"
#include "car.h"

#define BACK 0
#define FRONT 1

void ApplyGravity(Car* car, float gravity, float dt){
	ApplyGravityWheel(&car->wheels[FRONT], gravity, dt);
	ApplyGravityWheel(&car->wheels[BACK], gravity, dt);
	ApplyGravityBody(&car->body, gravity);
}

void CarGas(Car* car, float gas){
	gas = gas * car->carPower.enginePower;
	car->wheels[BACK].velocity.x += gas;
}

void UpdateCar(Car* car, float dt, float gravity, float friction, float screenHeight, float screenWidth){
	GetInputs(car);
	for(int i=0; i<2; i++){
			car->wheels[i].position.y += car->wheels[i].velocity.y*dt;
			car->wheels[i].position.x += car->wheels[i].velocity.x*dt;
			car->wheels[i].base = GetBase(car->wheels[i].position.x);
	}
	
	if(car->wheels[FRONT].onAir)
		ApplyGravityWheel(&car->wheels[FRONT], gravity, dt);
	
	
	else
	{
		GetSlope(&car->wheels[FRONT], friction, gravity, dt, screenHeight, screenWidth);
	}
	
	if(car->wheels[BACK].onAir)
		ApplyGravityWheel(&car->wheels[BACK], gravity, dt);
	
	
	
	else
	{
		GetSlope(&car->wheels[BACK], friction, gravity, dt, screenHeight, screenWidth);
	}
	
	car->body.position.y = car->body.velocity.y*dt + car->body.position.y;
	car->body.position.x = car->body.position.x + car->body.velocity.x*dt;
	
	
	
	UpdateBodyFromWheels(car);
	
	

	FixAxle(car);
	
	DetectCollisionWheel(&car->wheels[FRONT]);
	DetectCollisionWheel(&car->wheels[BACK]);
}

void DrawCar(Car* car){
	for(int i=0; i<2; i++){
		DrawCircleV(car->wheels[i].position, car->wheels[i].radius, car->wheels[i].color);
	}
	DrawRectanglePro(
					 car->body.rec,
					 (Vector2){car->body.width -car->axleLength, car->body.height -20.0f},  // center origin
					 car->body.rotation,
					 car->body.color
					 );
}

void DetectCollisionWheel(Wheel* wheel){
	if(wheel->position.y+wheel->radius-2.0f >= wheel->base){
		wheel->position.y = wheel->base-wheel->radius;
		wheel->onAir = 0;
	}
	else
		wheel->onAir = 1;
}

void ApplyGravityWheel(Wheel* wheel, float gravity, float dt){
	wheel->velocity.y = wheel->velocity.y + gravity*dt;
}

void ApplyGravityBody(Body* body, float gravity){
	float dt = GetFrameTime();
	body->velocity.y = body->velocity.y + gravity*dt;
}

Vector2 GetCarPos(Car* car){
	Vector2 carPos = {0};
	Vector2 distance = Vector2Subtract(car->wheels[FRONT].position, car->wheels[BACK].position);
	Vector2 distanceCenter = (Vector2){distance.x/2, distance.y/2};
	Vector2 distance2 = Vector2Subtract(car->body.position, distanceCenter);
	carPos = (Vector2){distance2.x/2, distance2.y/2};
	return carPos;
}

void SetCarPos(Car *car){
	Vector2 carPos = GetCarPos(car);
	car->position = carPos;
}

void CarInit(Car* car){
	Wheel wheelObj = {0};
	Wheel backWheelObj = {0};
	Body bodyObj = {0};
	Power carpowerObj = {0};
	Wheel* wheel = &wheelObj;
	Wheel* backWheel = &backWheelObj;
	Body* body = &bodyObj;
	Power* carpower = &carpowerObj;
	Rectangle rec;
		
	
	car->body = *body;
	carpower->fuel = 100.0f;
	carpower->enginePower = 1.0f;
	carpower->suspensionPower = 1.0f;
	carpower->tirePower = 1.0f;
	car->carPower = *carpower;
	car->axleLength = 100.0f;
	car->body.width = car->axleLength;
	car->body.height = 50;
	car->body.color = BLACK;
	car->body.rec = (Rectangle){
		car->body.position.x,
		car->body.position.y,
		car->body.width,
		car->body.height
	};
	//front wheel
	car->wheels[FRONT] = *wheel;
	car->wheels[FRONT].radius = 20.0f;
	car->wheels[FRONT].position = Vector2Zero();
	car->wheels[FRONT].velocity = (Vector2){0,GetBase(car->wheels[FRONT].position.x)-200};
	car->wheels[FRONT].onAir = 0;
	car->wheels[FRONT].color = BLACK;
	car->wheels[FRONT].base = GetBase(car->wheels[FRONT].position.x);
	
	//back wheel
	car->wheels[BACK] = *backWheel;
	car->wheels[BACK].position = (Vector2){car->wheels[FRONT].position.x-car->axleLength, GetBase(car->wheels[FRONT].position.x)-200};
	car->wheels[BACK].velocity = (Vector2){0,0};
	car->wheels[BACK].onAir = 0;
	car->wheels[BACK].radius = 20.0f;
	car->wheels[BACK].color = BLACK;
	car->wheels[BACK].base = GetBase(car->wheels[BACK].position.x);
}

Vector2 GetSlopeV(Wheel *wheel, float base){
	float nextBase = GetBase(wheel->position.x+1.0f);
	Vector2 tangent = (Vector2){1.0f, nextBase-base};
	tangent = (Vector2){-tangent.y, tangent.x};
	return tangent;
}

void FixDistance(Wheel *wheel, Wheel* backWheel, float offset){
	float distance = wheel->position.y - backWheel->position.y;
	if(abs(distance)>offset){
		backWheel->position.y -= abs(backWheel->position.y - offset);
	}
}

void GetSlope(Wheel* wheel, float friction, float gravity, float dt, float screenHeight, float screenWidth){
	Vector2 vel = getSlopeX((Vector2){0,screenHeight/2}, (Vector2){screenWidth/2,screenHeight/1.5f}, wheel->velocity);
	wheel->velocity.x = vel.x *friction;
	wheel->velocity.y = vel.y * gravity*dt;
}

void GetInputs(Car *car){
			if(IsKeyDown(KEY_RIGHT))
			{
				if(car->wheels[BACK].velocity.x<500)
					CarGas(car, 1.0f);
			}
	
	if(IsKeyDown(KEY_LEFT))
	{
		if(car->wheels[FRONT].velocity.x > 0)
		{
			CarGas(car, -0.2f);
		}
		else
		{
			if(car->wheels[FRONT].velocity.x>-200)
				CarGas(car, -1.0f);
		}
	}
}

void FixAxle(Car *car){
	Vector2 distance = Vector2Subtract(car->wheels[FRONT].position, car->wheels[BACK].position);
	float distanceL = Vector2Length(distance);
	if (distanceL <0.1f) distance = (Vector2){1.0f, 0.0f};
	Vector2 direction = Vector2Normalize(distance);
	Vector2 corrected = Vector2Scale(direction, car->axleLength);
	car->wheels[FRONT].position = Vector2Add(car->wheels[BACK].position, corrected);
}

void UpdateBodyFromWheels(Car *car) {
	// midpoint between wheels
	Vector2 mid = {
	(car->wheels[FRONT].position.x + car->wheels[BACK].position.x) * 0.5f,
	(car->wheels[FRONT].position.y + car->wheels[BACK].position.y) * 0.5f
};
	
	// angle of axle
	float angle = atan2f(
						 car->wheels[FRONT].position.y - car->wheels[BACK].position.y,
						 car->wheels[FRONT].position.x - car->wheels[BACK].position.x
						 );
	
	// perpendicular up from axle
	Vector2 up = { sinf(angle), -cosf(angle) };
	float bodyHeight = 35.0f;
	
	// place body above midpoint
	car->body.position.x = mid.x + up.x * bodyHeight;
	car->body.position.y = mid.y + up.y * bodyHeight;
	car->body.rotation   = angle * RAD2DEG;
	
	// sync rec
	car->body.rec.x = car->body.position.x - car->body.width  / 2.0f;
	car->body.rec.y = car->body.position.y - car->body.height / 2.0f;
}
