
#include "raylib.h"
#include "raymath.h"
#include <math.h>
#include "car.h"
#include "terrain.h"


#define MAX_POINT 200


const int screenWidth = 1000;
const int screenHeight = 600;

const Vector2 screenv = {screenWidth, screenHeight};

static const float gravity = 800.0f;
const float friction = 0.999f;
int gameOver = 0;


int main()
{
	//INIT
	InitWindow(screenWidth, screenHeight, "Car");
	HideCursor();
	
	//pointers
	Car carObj = {0};
	Car* car = &carObj;
	
	CarInit(car);
	
	Camera2D cameraObj = {0};
	Camera2D* camera = &cameraObj;

	
	
	camera->offset = (Vector2){screenWidth/2, screenHeight/2+100};
	camera->rotation = 0.0f;
	camera->zoom = 1.0f;
	
	
	//INIT END
	
	while(!WindowShouldClose()){
		
		//GAME LOOP
		
		camera->target = (Vector2){
			(car->wheels[FRONT].position.x + car->wheels[BACK].position.x) * 0.5f,
			(car->wheels[FRONT].position.y + car->wheels[BACK].position.y) * 0.5f
		};
		
		float dt = GetFrameTime();
		
		
		//controls
	
		
		//collision
	
		
		//states
		
		
		UpdateCar(car, dt, gravity, friction, screenHeight, screenWidth);
		
		//GAME LOOP END
		
		//DRAWING
		
		BeginDrawing();	
		
		
		ClearBackground(WHITE);
			
		BeginMode2D(*camera);
		
		float beginX = car->wheels[FRONT].position.x - screenWidth/2.0f;
		float endX = car->wheels[FRONT].position.x + screenWidth/2.0f;
		for(float i=beginX; i<endX; i+=15.0f){
			DrawLineEx((Vector2){i, GetBase(i)}, (Vector2){i+15.0f, GetBase(i+15.0f)}, 4.0f, BLACK);
		}
		
		DrawCar(car);
		
		EndDrawing();
		
		//DRAWING END

	}
	
	CloseWindow();
	
}



