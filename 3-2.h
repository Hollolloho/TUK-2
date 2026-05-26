#pragma once
#include <windows.h>
#include <math.h>
#include <random>

struct Diagram {
	int left;
	int	right;
	int top;
	int bottom;
	int shape;	// 1이면 원 2면 사각형, 3이면 삼각형
	bool selectShape;
};

struct Direction {
	bool right;
	bool left;
	bool up;
	bool down;
	bool crossDown;
	bool crossUp;
};

struct Orbit {
	int orbitCenterX;   // 공전 중심 x (큰 원의 중심)
	int orbitCenterY;   // 공전 중심 y
	int centerX;        // 실제 작은 원의 현재 위치 x
	int centerY;        // 실제 작은 원의 현재 위치 y
	int radius;         // 공전 반지름
	int shape;
	int spinOrbit;
	Direction direct;
	COLORREF color;
};

