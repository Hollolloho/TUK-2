#define main Practice17Main
#include "../Pratice_17.cpp"
#undef main
#include <cassert>
#include <cstdio>
#include <fstream>

int main()
{
	assert(InitVertex());
	assert(objVertices.size() == 8 && textures.size() == 14 && normals.size() == 6);
	assert(faceNum == 6 && faces.size() == 6 && faces[0].points.size() == 4);
	assert(vertices.size() == objVertices.size());
	for (size_t index = 0; index < vertices.size(); ++index)
	{
		assert(vertices[index].pos == glm::vec3(
			objVertices[index].x, objVertices[index].y, objVertices[index].z));
	}
	string error = "old error";
	assert(Parsing_OBJ("model/test/pyramid.obj", objVertices, textures, normals, faces, faceNum, &error));
	assert(error.empty());
	assert(objVertices.size() == 5 && textures.size() == 11 && normals.size() == 5);
	assert(faceNum == 5 && faces.size() == 5 && faces[2].points.size() == 4);
	const char* fixture = "x64/Debug/readobj_fixture.obj";
	{
		std::ofstream file(fixture);
		assert(file);
		file << "\xEF\xBB\xBF# test\nv 0 0 0\nv 1 0 0 2\nv 0 1 0\n"
			"vt 0.5 0.25\nvn 0 0 1\nf 1 2 3 # vertices\n"
			"f 1/1 2/1 3/1\nf 1//1 2//1 3//1\nf -3/-1/-1 -2/-1/-1 -1/-1/-1\n";
	}
	assert(Parsing_OBJ(fixture, objVertices, textures, normals, faces, faceNum, &error));
	assert(faceNum == 4 && faces.size() == 4 && objVertices[0].w == 1.f && objVertices[1].w == 2.f);
	assert(faces[0].points[0].texture_idx == -1 && faces[0].points[0].normal_idx == -1);
	assert(faces[1].points[0].texture_idx == 0 && faces[1].points[0].normal_idx == -1);
	assert(faces[2].points[0].texture_idx == -1 && faces[2].points[0].normal_idx == 0);
	assert(faces[3].points[0].vertex_idx == 0 && faces[3].points[2].vertex_idx == 2);
	assert(faces[3].points[0].texture_idx == 0 && faces[3].points[0].normal_idx == 0);
	const auto* savedVertices = objVertices.data();
	const auto* savedTextures = textures.data();
	const auto* savedNormals = normals.data();
	const auto* savedFaces = faces.data();
	{
		std::ofstream file(fixture);
		assert(file);
		file << "v 9 9 9\nf 0 1 2\n";
	}
	assert(!Parsing_OBJ(fixture, objVertices, textures, normals, faces, faceNum, &error));
	assert(error.find(":2: Invalid face index: 0") != string::npos);
	assert(objVertices.data() == savedVertices && textures.data() == savedTextures);
	assert(normals.data() == savedNormals && faces.data() == savedFaces);
	assert(faceNum == 4 && objVertices.size() == 3 && objVertices[1].x == 1.f && faces.size() == 4);
	assert(std::remove(fixture) == 0);
	assert(!Parsing_OBJ(fixture, objVertices, textures, normals, faces, faceNum, &error));
	assert(error.find("Failed to open OBJ file") != string::npos);
	assert(faceNum == 4 && objVertices.data() == savedVertices && faces.data() == savedFaces);
	assert(InitVertex() && vertices.size() == 8 && faceNum == 6 && faces.size() == 6);
	cout << "PASS: Practice 17 globals, faceNum by reference, cube/pyramid, four face formats, negative indices, errors preserve outputs\n";
}
