#include "raylib.h"
#include "raymath.h"
#include <math.h>
#define MAX_POINT 200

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
	return distance;}
	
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
