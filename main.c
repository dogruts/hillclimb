#include "raylib.h"
#include "raymath.h"
#include <math.h>
#define MAX_POINT 200

typedef struct{
	Vector2 position;
	Vector2 velocity;
	float radius;
	int onAir;
	Color color;
}Wheel;
typedef struct{
	Vector2 position;
	//Vector2 velocity;
	int width;
	int height;
	int flipped;
	Color color;
	Rectangle rec;
	float rotation;
}Body;

Wheel wheel = {0};
Wheel backWheel = {0};

void DummyLine();
bool CheckCollision(Vector2 circ, float radius, Vector2 *lines);
Vector2 getSlopeX(Vector2 p1, Vector2 p2, Vector2 velocity);
float GetDistance(Vector2 p1, Vector2 p2, Vector2 pos);
Vector2* CreateTerrain();
void DrawTerrain(Vector2* lines);
float GetBase(float x);
float GeneratePoint(float x);


const int screenWidth = 1000;
const int screenHeight = 600;
Vector2 screenv = {screenWidth, screenHeight};

const float gravity = 1000.0f;
int main(){
	InitWindow(screenWidth, screenHeight, "Car");
	Camera2D camera = {0};
	
	//Vector2 *lines = CreateTerrain();
	float friction = 0.9999f;
	wheel.radius = 20.0f;
	backWheel.radius = 20.0f;
	wheel.position = (Vector2){0,0};
	wheel.velocity = (Vector2){0,0};
	wheel.onAir = 1;
	wheel.color = BLACK;
	backWheel.color = BLACK;
		camera.offset = (Vector2){screenWidth/2, screenHeight/2};
	camera.rotation = 0.0f;
	camera.zoom = 1.0f;
	backWheel.position = (Vector2){0,0};
	
	Body body = {0};
	Rectangle rec = {0};
	//body.position = Vector2Subtract(wheel.position, backWheel.position);
	body.width = 100; //Vector2Length(body.position);
	body.height = 50;
	rec.height = body.height;
	rec.width = body.width;

	body.rec = rec;
	body.color = BLACK;
	while(!WindowShouldClose()){
		camera.target = wheel.position;
		backWheel.velocity = wheel.velocity;
		
		float wheelOffset = 100.0f; 
		backWheel.position = (Vector2){wheel.position.x - wheelOffset, wheel.position.y};
		
		//backWheel.onAir = wheel.onAir;
		float colx = wheel.position.x;
		float leftbase = GetBase(wheel.position.x - wheel.radius);
		float rightbase = GetBase(wheel.position.x + wheel.radius);
		float dt = GetFrameTime();
		float base = GetBase(colx);
		float base2 = GetBase(colx+1.0f);
		float backwheelBase = GetBase(backWheel.position.x);
		float highest = fmin(leftbase, fmin(rightbase, base));
		if(highest == leftbase) colx = wheel.position.x - wheel.radius;
		else if(highest==rightbase) colx = wheel.position.x + wheel.radius;
		//body.velocity = wheel.velocity;
		//body.position = (Vector2){wheel.position.x-body.width, wheel.position.y-body.height-50};
		if(IsKeyDown(KEY_RIGHT)){
			if(wheel.velocity.x<300)
			wheel.velocity.x += 1.0f;
		}
		if(IsKeyDown(KEY_LEFT)){
			if(wheel.velocity.x > 0){
				wheel.velocity.x -= 0.2f;
			}
			else{
				wheel.velocity.x -= 1.0f;
			}
		}
		if(wheel.position.y + wheel.radius*2 >= base){
			wheel.position.y = base-wheel.radius;
			wheel.onAir = 0;
		}
		else{
			wheel.onAir = 1;
		}
		if(backWheel.position.y + backWheel.radius*2 >= backwheelBase){
			backWheel.position.y = backwheelBase-backWheel.radius;
			backWheel.onAir = 0;
		}
		else backWheel.onAir = 1;
		if(wheel.onAir){
			wheel.velocity.y = wheel.velocity.y + gravity*dt;
		}
		else{
			Vector2 vel = getSlopeX((Vector2){0,screenHeight/2}, (Vector2){screenWidth/2,screenHeight/1.5f}, wheel.velocity);
			wheel.velocity.x = vel.x *friction;
			wheel.velocity.y = vel.y * gravity*dt;
			
		}
		if(backWheel.onAir){
			backWheel.velocity.y = backWheel.velocity.y + gravity*dt;
			
		}
		if(backWheel.onAir && !wheel.onAir) backWheel.position.y = backwheelBase-backWheel.radius;
		else{
			Vector2 vel = getSlopeX((Vector2){0,screenHeight/2}, (Vector2){screenWidth/2,screenHeight/1.5f}, backWheel.velocity);
			backWheel.velocity.x = vel.x * friction;
			backWheel.velocity.y = vel.y * gravity*dt;
		}
			Vector2 distance = Vector2Subtract(backWheel.position, wheel.position);
		body.position.x = backWheel.position.x;
		body.position.y = backWheel.position.y - 200.0f;
		body.rotation = atan2f(distance.y, distance.x) * (180.0f / PI);
		rec.x = body.position.x;
		rec.y = body.position.y;
		wheel.position.y = wheel.position.y + wheel.velocity.y*dt;
		wheel.position.x = wheel.position.x + wheel.velocity.x*dt;
		backWheel.position.y = backWheel.position.y + backWheel.velocity.y*dt;
		backWheel.position.x = backWheel.position.x + backWheel.velocity.x*dt;
	
		//body.position.y = body.position.y + body.velocity.y*dt;
		//body.position.x = body.position.x + body.velocity.x*dt;
		
		BeginDrawing();	
		ClearBackground(WHITE);
		BeginMode2D(camera);
		//DrawTerrain(lines);
		float beginX = wheel.position.x - screenWidth/2.0f;
		float endX = wheel.position.x + screenWidth/2.0f;
		for(float i=beginX; i<endX; i+=15.0f){
			DrawLineEx((Vector2){i, GetBase(i)}, (Vector2){i+15.0f, GetBase(i+15.0f)}, 4.0f, BLACK);
		}
		DrawCircleV((Vector2){wheel.position.x, wheel.position.y}, wheel.radius, wheel.color);
		DrawCircleV((Vector2){backWheel.position.x, backWheel.position.y}, backWheel.radius, backWheel.color);
		DrawRectanglePro(rec, (Vector2){body.position.x/2.0f, body.position.y/2.0f}, body.rotation, body.color);
		EndDrawing();

	}
	
	CloseWindow();
	
}



void DummyLine(){
	DrawLineV((Vector2){0,screenHeight/2},(Vector2){screenWidth/2,screenHeight/1.5f},BLACK);
	DrawLineV((Vector2){screenWidth/2, screenHeight/1.5f}, (Vector2){screenWidth, screenHeight/2}, BLACK);
}

Vector2 getSlopeX(Vector2 p1, Vector2 p2, Vector2 velocity){
	Vector2 line = Vector2Subtract(p1, p2);
	Vector2 normal = {-line.y, line.x};
	normal = Vector2Normalize(normal);
	float vPerp = Vector2DotProduct(velocity, normal);
	if(vPerp<0){
	Vector2 new_vector = Vector2Scale(normal, vPerp);
	Vector2 new_velocity = Vector2Subtract(velocity, new_vector);
	return new_velocity;}
	return velocity;
}

bool CheckCollision(Vector2 circ, float radius, Vector2 *lines){
	bool col = false;
	const float offset = radius/100.0f;
	
	for(int i=0; i<MAX_POINT-1; i++){
		if(GetDistance(lines[i], lines[i+1], circ)<radius+10) col = true;
		if(col) return col;
	}
	return false;
}



float GetDistance(Vector2 p1, Vector2 p2, Vector2 pos){
	Vector2 line = Vector2Subtract(p2, p1);
	Vector2 center = Vector2Subtract(pos, p1);
	float lineSqr = Vector2LengthSqr(line);
	float t = Vector2DotProduct(center, line)/lineSqr;
	if(t<0.0f) t = 0.0f;
	if (t>1.0f) t = 1.0f;
	
	Vector2 closest;
	closest.x = p1.x + (t*line.x);
	closest.y = p1.y + (t*line.y);
	
	float distance = Vector2Distance(pos, closest);
	return distance;
}

Vector2* CreateTerrain(){
	static Vector2 points[MAX_POINT];
	for(int i = 0; i<MAX_POINT; i++){
		float x = i*30.0f;
		float aX = x+(float)GetRandomValue(0, 10);
		float y= 300.0f;
		y += sinf(aX * 0.0017f) * 180.0f;
		y += sinf(aX * 0.0053f) * 60.0f;
		y += sinf(aX * 0.0211f) * 15.0f;
		points[i] = (Vector2){x,y};
	}
	return points;
}

void DrawTerrain(Vector2* points){
	for(int i=0; i<MAX_POINT-1; i++){
		DrawLineEx(points[i], points[i+1], 4.0f, BLACK);
	}
}
float GeneratePoint(float x){
	return 300.0f + (sinf(x*0.0005f) * 150.0f) + (sinf(x * 0.02f) * 20.0f);
}

float GetBase(float x){
	float y= 300.0f;
	y += sinf(x * 0.0017f) * 180.0f;
	y += sinf(x * 0.0053f) * 60.0f;
	y += sinf(x * 0.0211f) * 15.0f;
	return y;
}

