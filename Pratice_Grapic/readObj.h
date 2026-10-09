#pragma once

#include <string>
#include <vector>

struct ObjVertex
{
	float x{}, y{}, z{};
	float w = 1.0f;
};

struct ObjTexture
{
	float s{}, t{}, w{};
};

struct ObjNormal
{
	float x{}, y{}, z{};
};

struct ObjFacePoint
{
	int vertex_idx = -1;
	int texture_idx = -1;
	int normal_idx = -1;
};

struct ObjFace
{
	std::vector<ObjFacePoint> points;
};

// 실습 파일에서 각 목록에 직접 접근한다. OBJ의 좌표와 원래 면을 보존한다.
struct Data
{
	std::vector<ObjVertex> vertices;
	std::vector<ObjTexture> textures;
	std::vector<ObjNormal> normals;
	std::vector<ObjFace> faces;
};

// 저장된 인덱스는 0부터 시작한다. 생략된 텍스처/법선 인덱스는 -1이다.
// 성공하면 output을 교체한다. 실패하면 output을 유지하고 error에 이유를 전달한다.
// o, g, s, mtllib, usemtl은 건너뛴다. 삼각분할/화면 변환/재질 로딩은 호출자 역할이다.
bool Parsing_OBJ(const std::string& path, Data& output, std::string* error = nullptr);
