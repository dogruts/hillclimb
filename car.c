#include "raylib.h"
#include "raymath.h"
#include "terrain.h"
#include "car.h"


void ApplyGravity(Car* car, float gravity){
	ApplyGravityWheel(&car->wheel, gravity);
	ApplyGravityWheel(&car->backWheel, gravity);
	ApplyGravityBody(&car->body, gravity);
}

void CarGas(Car* car, float gas){
	gas = gas * car->enginePower;
	car->wheel.velocity.x += gas;
	car->backWheel.velocity.x += gas;
	car->body.velocity.x += gas;
}

void UpdateCar(Car* car){
	float dt = GetFrameTime();
	Vector2 distance = Vector2Subtract(car->backWheel.position, car->wheel.position);
	
	//car->body.position.x = car->backWheel.position.x;
	//car->body.position.y = car->backWheel.position.y - 200.0f;
	car->body.position.y = car->body.velocity.y + car->body.position.y;
	car->body.position.x = car->body.position.x + car->body.velocity.x;
	
	car->body.rotation = atan2f(distance.y, distance.x) * (180.0f / PI);
	
	car->body.rec.x = car->body.position.x;
	car->body.rec.y = car->body.position.y;
	
	car->wheel.position.y = car->wheel.position.y + car->wheel.velocity.y*dt;
	car->wheel.position.x = car->wheel.position.x + car->wheel.velocity.x*dt;
	
	car->backWheel.position.y = car->backWheel.position.y + car->backWheel.velocity.y*dt;
	car->backWheel.position.x = car->backWheel.position.x + car->backWheel.velocity.x*dt;
	
}

void DrawCar(Car* car){
	DrawCircleV((Vector2){car->wheel.position.x, car->wheel.position.y}, car->wheel.radius, car->wheel.color);
	DrawCircleV((Vector2){car->backWheel.position.x, car->backWheel.position.y}, car->backWheel.radius, car->backWheel.color);
	
	DrawRectanglePro(car->body.rec, (Vector2){car->body.position.x/2.0f, car->body.position.y/2.0f}, car->body.rotation, car->body.color);
}

void DetectCollisionWheel(Wheel* wheel){
	float base = GetBase(wheel->position.x);
	if(wheel->position.y+wheel->radius*2 >= base){
		wheel->position.y = base-wheel->radius;
		wheel->onAir = 0;
	}
}

void ApplyGravityWheel(Wheel* wheel, float gravity){
	float dt = GetFrameTime();
	wheel->velocity.y = wheel->velocity.y + gravity*dt;
	wheel->position.y = wheel->position.y + wheel->velocity.y;
}

void ApplyGravityBody(Body* body, float gravity){
	float dt = GetFrameTime();
	body->velocity.y = body->velocity.y + gravity*dt;
	body->position.y = body->velocity.y + body->position.y;
}

Vector2 GetCarPos(Car* car){
	Vector2 carPos = {0};
	Vector2 distance = Vector2Subtract(car->wheel.position, car->backWheel.position);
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
	Wheel* wheel = &wheelObj;
	Wheel* backWheel = &backWheelObj;
	Body* body = &bodyObj;
	
	car->wheel = *wheel;
	car->backWheel = *backWheel;
	car->body = *body;
	car->fuel = 100.0f;
	car->enginePower = 1.0f;
	car->suspensionPower = 1.0f;
	car->tirePower = 1.0f;
	

	
	car->wheel.radius = 20.0f;
	
	car->backWheel.radius = 20.0f;
	
	car->wheel.position = (Vector2){0,20};
	car->wheel.velocity = (Vector2){0,0};
	car->wheel.onAir = 0;
	car->wheel.color = BLACK;
	car->backWheel.onAir = 0;
	
	car->backWheel.color = BLACK;
}

Vector2 GetSlopeV(Wheel *wheel, float base){
	float nextBase = GetBase(wheel->position.x+1.0f);
	Vector2 tangent = (Vector2){1.0f, nextBase-base};
	tangent = (Vector2){-tangent.y, tangent.x};
	//Vector2 vel = Vector2Normalize(tangent);
	return tangent;
}
