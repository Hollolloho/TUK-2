#include "readObj.h"
#include <cmath>
#include <fstream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace
{
// 좌표 개수와 숫자 형식만 검사한다. 화면/텍스처 좌표 범위로 제한하지 않는다.
bool Read_Coordinates(std::istringstream& line, float* values,
	std::size_t minimum, std::size_t maximum)
{
	std::size_t count{};
	std::string text;
	while (line >> text)
	{
		if (count == maximum)
			return false;

		std::istringstream number(text);
		float value{};
		if (!(number >> value) || !number.eof() || !std::isfinite(value))
			return false;
		values[count++] = value;
	}
	return count >= minimum;
}

// 양수는 첫 항목부터, 음수는 이 면을 읽는 시점의 마지막 항목부터 참조한다.
bool Convert_Index(const std::string& text, std::size_t count, int& index)
{
	int original{};
	std::size_t length{};
	try
	{
		original = std::stoi(text, &length);
	}
	catch (const std::invalid_argument&)
	{
		return false;
	}
	catch (const std::out_of_range&)
	{
		return false;
	}
	if (length != text.size() || original == 0)
		return false;

	const long long resolved = original > 0 ? original - 1LL :
		static_cast<long long>(count) + original;
	if (resolved < 0 || static_cast<std::size_t>(resolved) >= count ||
		resolved > std::numeric_limits<int>::max())
		return false;

	index = static_cast<int>(resolved);
	return true;
}

// v, v/vt, v//vn, v/vt/vn 형식을 각 목록의 인덱스로 분리한다.
bool Parse_Face_Point(const std::string& text, const Data& data, ObjFacePoint& point)
{
	const auto firstSlash = text.find('/');
	if (!Convert_Index(text.substr(0, firstSlash), data.vertices.size(), point.vertex_idx))
		return false;
	if (firstSlash == std::string::npos)
		return true;

	const auto secondSlash = text.find('/', firstSlash + 1);
	if (secondSlash == std::string::npos)
		return Convert_Index(text.substr(firstSlash + 1), data.textures.size(), point.texture_idx);
	if (text.find('/', secondSlash + 1) != std::string::npos)
		return false;

	if (secondSlash > firstSlash + 1 &&
		!Convert_Index(text.substr(firstSlash + 1, secondSlash - firstSlash - 1),
			data.textures.size(), point.texture_idx))
		return false;

	return Convert_Index(text.substr(secondSlash + 1), data.normals.size(), point.normal_idx);
}
} // namespace

bool Parsing_OBJ(const std::string& path, Data& output, std::string* error)
{
	if (error)
		error->clear();
	std::size_t lineNumber{};
	const auto fail = [&](const std::string& message)
	{
		if (error)
			*error = path + ":" + std::to_string(lineNumber) + ": " + message;
		return false;
	};

	std::ifstream file(path);
	if (!file.is_open())
		return fail("Failed to open OBJ file");

	Data data;
	std::string line;
	while (std::getline(file, line))
	{
		++lineNumber;
		if (lineNumber == 1 && line.compare(0, 3, "\xEF\xBB\xBF") == 0)
			line.erase(0, 3);
		const auto comment = line.find('#');
		if (comment != std::string::npos)
			line.erase(comment);

		std::istringstream input(line);
		std::string type;
		if (!(input >> type))
			continue;

		if (type == "v" || type == "vn")
		{
			float values[4]{ 0.0f, 0.0f, 0.0f, 1.0f };
			if (!Read_Coordinates(input, values, 3, type == "v" ? 4 : 3))
				return fail("Invalid " + type + " coordinates");

			if (type == "v")
				data.vertices.push_back({ values[0], values[1], values[2], values[3] });
			else
				data.normals.push_back({ values[0], values[1], values[2] });
		}
		else if (type == "vt")
		{
			float values[3]{};
			if (!Read_Coordinates(input, values, 1, 3))
				return fail("Invalid vt coordinates");
			data.textures.push_back({ values[0], values[1], values[2] });
		}
		else if (type == "f")
		{
			ObjFace face;
			std::string text;
			while (input >> text)
			{
				ObjFacePoint point;
				if (!Parse_Face_Point(text, data, point))
					return fail("Invalid face index: " + text);
				face.points.push_back(point);
			}
			if (face.points.size() < 3)
				return fail("A face needs at least 3 vertices");
			data.faces.push_back(std::move(face));
		}
		else if (type != "o" && type != "g" && type != "s" &&
			type != "mtllib" && type != "usemtl")
		{
			return fail("Unsupported OBJ record: " + type);
		}
	}

	if (file.bad() || !file.eof())
		return fail("Failed to read OBJ file");
	if (data.vertices.empty() && data.textures.empty() && data.normals.empty())
		return fail("No supported OBJ data");

	output = std::move(data);
	return true;
}
