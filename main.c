#include "raylib.h"
#include "raymath.h"
#include <math.h>
#include "car.h"
#include "terrain.h"

#define MAX_POINT 200


const int screenWidth = 1000;
const int screenHeight = 600;

Vector2 screenv = {screenWidth, screenHeight};

const float gravity = 1000.0f;
int gameOver = 0;

int main()
{
	//INIT
	InitWindow(screenWidth, screenHeight, "Car");
	
	HideCursor();
	
	//pointers
	Car carObj = {0};
	Car* car = &carObj;
	
	Wheel wheelObj = {0};
	Wheel backWheelObj = {0};
	Body bodyObj = {0};
	Camera2D cameraObj = {0};
	Rectangle recObj = {0};
	Wheel* wheel = &wheelObj;
	Wheel* backWheel = &backWheelObj;
	Body* body = &bodyObj;
	Camera2D* camera = &cameraObj;
	Rectangle* rec = &recObj;
	
	car->wheel = *wheel;
	car->backWheel = *backWheel;
	car->body = *body;
	car->fuel = 100.0f;
	car->enginePower = 1.0f;
	car->suspensionPower = 1.0f;
	car->tirePower = 1.0f;

	float friction = 0.999f;
	
	car->wheel.radius = 20.0f;
	
	car->backWheel.radius = 20.0f;
	
	car->wheel.position = (Vector2){0,0};
	car->wheel.velocity = (Vector2){0,0};
	car->wheel.onAir = 0;
	car->wheel.color = BLACK;
	
	car->backWheel.color = BLACK;
	
	camera->offset = (Vector2){screenWidth/2, screenHeight/2+100};
	camera->rotation = 0.0f;
	camera->zoom = 1.0f;
	
	car->backWheel.position = (Vector2){0,0};
	
	
	
	car->body.width = 100; 
	car->body.height = 50;
	
	rec->height = car->body.height;
	rec->width = car->body.width;

	car->body.rec = *rec;
	car->body.color = BLACK;
	
	//INIT END
	
	while(!WindowShouldClose()){
		
		//GAME LOOP
		
		camera->target = car->wheel.position;
		
		car->backWheel.velocity = car->wheel.velocity;
		
		float wheelOffset = 100.0f; 
		
		car->backWheel.position = (Vector2){car->wheel.position.x - wheelOffset, car->wheel.position.y};
	
		
		
		float dt = GetFrameTime();
		
		float base = GetBase(car->wheel.position.x);
		
		float backwheelBase = GetBase(car->backWheel.position.x);
		

		if(IsKeyDown(KEY_RIGHT))
		{
			if(car->wheel.velocity.x<300)
			car->wheel.velocity.x += 1.0f;
		}
		
		if(IsKeyDown(KEY_LEFT))
		{
			if(car->wheel.velocity.x > 0)
			{
				car->wheel.velocity.x -= 0.2f;
			}
			else
			{
				if(car->wheel.velocity.x>-200)
				car->wheel.velocity.x -= 1.0f;
			}
		}
		
		if(car->wheel.position.y + car->wheel.radius*2 >= base)
		{
			car->wheel.position.y = base-car->wheel.radius;
			car->wheel.onAir = 0;
		}
		
		else
			car->wheel.onAir = 1;
		
		
		if(car->backWheel.position.y + car->backWheel.radius*2 >= backwheelBase)
		{
			car->backWheel.position.y = backwheelBase-car->backWheel.radius;
			car->backWheel.onAir = 0;
		}
		
		else 
			car->backWheel.onAir = 1;
		
		if(car->wheel.onAir)
			car->wheel.velocity.y = car->wheel.velocity.y + gravity*dt;
		
		
		else
		{
			Vector2 vel = getSlopeX((Vector2){0,screenHeight/2}, (Vector2){screenWidth/2,screenHeight/1.5f}, car->wheel.velocity);
			car->wheel.velocity.x = vel.x *friction;
			car->wheel.velocity.y = vel.y * gravity*dt;
		}
		
		if(car->backWheel.onAir)
			car->backWheel.velocity.y = car->backWheel.velocity.y + gravity*dt;
			
		
		
		if(car->backWheel.onAir && !car->wheel.onAir)
			car->backWheel.position.y = backwheelBase-car->backWheel.radius;
		
		else
		{
			Vector2 vel = getSlopeX((Vector2){0,screenHeight/2}, (Vector2){screenWidth/2,screenHeight/1.5f}, car->backWheel.velocity);
			car->backWheel.velocity.x = vel.x * friction;
			car->backWheel.velocity.y = vel.y * gravity*dt;
		}
		
		Vector2 distance = Vector2Subtract(car->backWheel.position, car->wheel.position);
		
		car->body.position.x = car->backWheel.position.x;
		car->body.position.y = car->backWheel.position.y - 200.0f;
		
		car->body.rotation = atan2f(distance.y, distance.x) * (180.0f / PI);
		
		rec->x = car->body.position.x;
		rec->y = car->body.position.y;
		
		car->wheel.position.y = car->wheel.position.y + car->wheel.velocity.y*dt;
		car->wheel.position.x = car->wheel.position.x + car->wheel.velocity.x*dt;
		
		car->backWheel.position.y = car->backWheel.position.y + car->backWheel.velocity.y*dt;
		car->backWheel.position.x = car->backWheel.position.x + car->backWheel.velocity.x*dt;
		
		//GAME LOOP END
		
		//DRAWING
		
		BeginDrawing();	
		
		
		ClearBackground(WHITE);
			
		BeginMode2D(*camera);
		
		float beginX = car->wheel.position.x - screenWidth/2.0f;
		float endX = car->wheel.position.x + screenWidth/2.0f;
		for(float i=beginX; i<endX; i+=15.0f){
			DrawLineEx((Vector2){i, GetBase(i)}, (Vector2){i+15.0f, GetBase(i+15.0f)}, 4.0f, BLACK);
		}
		
		DrawCircleV((Vector2){car->wheel.position.x, car->wheel.position.y}, car->wheel.radius, car->wheel.color);
		DrawCircleV((Vector2){car->backWheel.position.x, car->backWheel.position.y}, car->backWheel.radius, car->backWheel.color);
		
		DrawRectanglePro(*rec, (Vector2){car->body.position.x/2.0f, car->body.position.y/2.0f}, car->body.rotation, car->body.color);
		
		EndDrawing();
		
		//DRAWING END

	}
	
	CloseWindow();
	
}



