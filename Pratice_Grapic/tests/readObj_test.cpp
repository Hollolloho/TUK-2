// Build this file together with readObj.cpp as a separate console program.
struct Vertex {}; // The loader must not clash with a renderer's Vertex.
#include "../readObj.h"
#include "../readObj.h"
#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>

int main()
{
	const auto directory = std::filesystem::temp_directory_path() /
		("readObj-test-" + std::to_string(
			std::chrono::steady_clock::now().time_since_epoch().count()));
	std::filesystem::create_directory(directory);
	const auto path = directory / "model.obj";
	Data data;
	std::string error;
	const auto parse = [&](const std::string& text, Data& output)
	{
		{
			std::ofstream file(path, std::ios::binary);
			file << text;
			assert(file.good());
		}
		return Parsing_OBJ(path.string(), output, &error);
	};

	// Interleaved vn/v, all four corner formats, optional components and a quad.
	assert(parse(
		"\xEF\xBB\xBF# OBJ with BOM\r\n"
		"o object\ng group\ns off\nmtllib ignored.mtl\nusemtl red\n"
		"v 10 0 0\nvn 0 0 2\nv 0 10 0\nv 0 0 10\nv -10 0 0 2\n"
		"vt 2 -1 0.5\nvt 0.25\nvt 1 1\nvt -2 3\n"
		"f 1 2 3 # position only\n"
		"f 1/1 2/2 3/3\n"
		"f 1//1 2//1 3//1\n"
		"f 1/1/1 2/2/1 3/3/1\n"
		"f -4/-4/-1 -3/-3/-1 -2/-2/-1 -1/-1/-1\n", data));
	assert(error.empty());
	assert(data.vertices.size() == 4);
	assert(data.vertices[0].x == 10.0f);
	assert(data.vertices[0].w == 1.0f);
	assert(data.vertices[3].w == 2.0f);
	assert(data.normals.size() == 1 && data.normals[0].z == 2.0f);
	assert(data.textures.size() == 4);
	assert(data.textures[0].s == 2.0f && data.textures[0].t == -1.0f);
	assert(data.textures[0].w == 0.5f && data.textures[1].t == 0.0f);
	assert(data.faces.size() == 5);
	assert(data.faces[0].points[0].vertex_idx == 0);
	assert(data.faces[0].points[0].texture_idx == -1);
	assert(data.faces[0].points[0].normal_idx == -1);
	assert(data.faces[1].points[2].texture_idx == 2);
	assert(data.faces[2].points[2].normal_idx == 0);
	assert(data.faces[2].points[2].texture_idx == -1);
	assert(data.faces[3].points[2].vertex_idx == 2);
	assert(data.faces[3].points[2].texture_idx == 2);
	assert(data.faces[3].points[2].normal_idx == 0);
	assert(data.faces[4].points.size() == 4);
	assert(data.faces[4].points[3].vertex_idx == 3);
	assert(data.faces[4].points[3].texture_idx == 3);
	assert(data.faces[4].points[3].normal_idx == 0);

	// Every failure must report a location and preserve ALL caller-owned lists.
	const std::string prefix = "v 0 0 0\nv 1 0 0\nv 0 1 0\n";
	const std::vector<std::string> invalidFiles{
		"", "# comment only\n", "v 0 bad 0\n", "v nan 0 0\n", "v 1e99 0 0\n",
		"vt 0 0 0 0\n", "vn 0 0 1 1\n", "curv 0 1 1 2\n",
		prefix + "f 0 2 3\n", prefix + "f 4 2 3\n", prefix + "f -4 2 3\n",
		prefix + "f 1abc 2 3\n", prefix + "f 9999999999999999 2 3\n",
		prefix + "f 1/ 2 3\n", prefix + "f 1// 2 3\n",
		prefix + "f 1/1 2/1 3/1\n", prefix + "f 1//1 2//1 3//1\n",
		prefix + "f 1/1/1/1 2 3\n", prefix + "f 1 2\n"
	};
	for (const auto& invalid : invalidFiles)
	{
		assert(!parse(invalid, data));
		assert(error.find(path.string() + ":") == 0);
		assert(data.vertices.size() == 4 && data.vertices[0].x == 10.0f);
		assert(data.textures.size() == 4 && data.textures[0].w == 0.5f);
		assert(data.normals.size() == 1 && data.normals[0].z == 2.0f);
		assert(data.faces.size() == 5 && data.faces[4].points.size() == 4);
	}
	assert(!Parsing_OBJ((directory / "missing.obj").string(), data, &error));
	assert(!error.empty() && data.faces.size() == 5);

	// Duplicate positions and original faces are retained, with no geometry filtering.
	Data secondData;
	assert(parse(prefix + "v 0 0 0\nf 1 2 3\nf 1 4 2\n", secondData));
	assert(error.empty());
	assert(secondData.vertices.size() == 4 && secondData.faces.size() == 2);
	assert(data.faces.size() == 5); // Independent data objects.
	assert(Parsing_OBJ(path.string(), data)); // Two-argument call still works.
	assert(data.vertices.size() == 4 && data.faces.size() == 2);
	assert(data.textures.empty() && data.normals.empty()); // Replacement, not append.

	std::filesystem::remove(path);
	std::filesystem::remove(directory);
	std::cout << "readObj tests passed\n";
}
