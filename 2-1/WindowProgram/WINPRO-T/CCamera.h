#pragma once
#include "Common.h"

class CCamera
{
	POINT m_vLookAt;	// 카메라가 주시하는 중심좌표
	POINT m_vScreenSize;	// 윈도우 화면 크기
	POINT m_vOffSet;	// 화면 중앙과 카메라 위치의 차이

public:
	CCamera();
	~CCamera();

	void Init(int screenWidth, int screenHeight);
	void Update(DeltaTime deltatime);
	
	POINT GetScreenPos(POINT worldPos);

	void SetLookAt(POINT targetPos) { m_vLookAt = targetPos; }

};