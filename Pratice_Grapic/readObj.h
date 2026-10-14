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

// 저장된 인덱스는 0부터 시작한다. 생략된 텍스처/법선 인덱스는 -1이다.
// 호출자가 선언한 벡터에 결과를 저장한다. 성공하면 교체하고 실패하면 유지한다.
// faceNum은 읽은 f 행의 개수이다. 실패하면 기존 값을 유지한다.
// o, g, s, mtllib, usemtl은 건너뛴다. 삼각분할/화면 변환/재질 로딩은 호출자 역할이다.
bool Parsing_OBJ(const std::string& path,
	std::vector<ObjVertex>& vertices, std::vector<ObjTexture>& textures,
	std::vector<ObjNormal>& normals, std::vector<ObjFace>& faces,
	int& faceNum, std::string* error = nullptr);
