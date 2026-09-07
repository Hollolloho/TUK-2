#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <fstream>
#include <limits> // [Codex 추가] Clear_Input에서 numeric_limits를 사용하므로 필요한 헤더입니다.

using namespace std;

// 3d 좌표
const float small_axis = -1.0f;
const float max_axis = 1.0f;

// 2d 좌표
const float small_2d = 0.0f;
const float max_2d = 1.0f;

struct Vertex
{
	float x, y, z;
};

struct Texture
{
	float s, t;
};

struct FacePoint
{
	int vertex_idx;
	int texture_idx;
};

struct Face
{
	FacePoint point[3];
};

// [Codex 추가] 서로 다른 인덱스라도 실제 3D 좌표가 같을 수 있으므로
// 과제에서 요구한 "정점 좌표값 중복"을 확인하기 위한 함수입니다.
bool Same_Vertex(const Vertex& first, const Vertex& second)
{
	return first.x == second.x &&
		first.y == second.y &&
		first.z == second.z;
}

// [Codex 추가] stoi는 "1abc"도 1로 일부 변환할 수 있으므로,
// 문자열 전체가 1 이상의 정수일 때만 올바른 인덱스로 인정합니다.
bool Convert_Index(const string& text, int& index)	// index 는 변환 후 값을 반환받을 인자
{
	try
	{
		size_t converted_length{};	//	stoi가 변환한 문자의 갯수
		index = stoi(text, &converted_length);

		return converted_length == text.size() && index > 0;	// 변환한 길이가 텍스트의 기이와 같고 index > 0 이면
	}
	catch (const invalid_argument&)	//숫자가 없을 때
	{
		return false;
	}
	catch (const out_of_range&)	// 범위를 벗어났을 때 
	{
		return false;
	}
}

// [Codex 추가] data1·2의 "1/1"과 data3의 "1" 형식을 모두 처리하기 위해
// 한 개의 면 꼭짓점 문자열을 정점/텍스처 인덱스로 분리합니다.
bool Parse_Face_Point(const string& text, FacePoint& point)
{
	size_t slash = text.find('/');

	if (slash == string::npos)	// '/' 가 존재하지 않음
	{
		point.texture_idx = -1;
		return Convert_Index(text, point.vertex_idx);
	}

	// 이번 과제 형식은 v/vt 하나만 허용하므로 빈 번호나 슬래시 두 개는 거부합니다.
	if (slash == 0 || slash == text.size() - 1 ||
		text.find('/', slash + 1) != string::npos)	// slash == 0 이면 처음 자리에 / 가있음 (정점idx가 없으므로 패스)
	{												// slash == text.size() - 1 -> 맨 마지막 자리에 / 가 존재(텍스처 idx가 없으므로 안됨)
		return false;								// text.find('/', slash + 1) != string::npos -> 문장 안에 / 가 2개인지 검사
	}												// v/vt 형식만 있으므로 2개 이상일시 불가

	return Convert_Index(text.substr(0, slash), point.vertex_idx) &&
		Convert_Index(text.substr(slash + 1), point.texture_idx);
}

class Data
{
	vector<Vertex> vertex;
	vector<Texture> texture;
	vector<Face> faces;
	bool duplicate_vertex;

public:
	Data();
	void Input_vertex(float x, float y, float z);
	void Input_texture(float s, float t);
	void Input_Face(Face input);
	void Print_Result(ostream& output) const;

};


Data::Data() : vertex{}, texture{}, faces{}, duplicate_vertex(false) {}

void Data::Input_vertex(float x, float y, float z)
{
	Vertex input{};
	input.x = x;
	input.y = y;
	input.z = z;

	// [Codex 추가] 중복 정점도 저장해야 이후 f 인덱스가 어긋나지 않습니다.
	// 대신 중복 여부를 기록해 마지막 결과와 각 삼각형 검사에 사용합니다.
	for (const Vertex& saved_vertex : vertex)
	{
		if (Same_Vertex(saved_vertex, input))
		{
			duplicate_vertex = true;
			break;
		}
	}

	vertex.push_back(input);
}

void Data::Input_texture(float s, float t)
{
	Texture input{};
	input.s = s;
	input.t = t;

	// [Codex 수정] 텍스처 중복 검사는 과제 요구사항이 아니므로
	// 작성 중이던 빈 반복문을 제거하고 유효 범위 좌표를 그대로 저장합니다.
	texture.push_back(input);
}

void Data::Input_Face(Face input)
{
	// [Codex 추가] f의 인덱스로 vector에 접근하기 전에 범위를 확인해야
	// 존재하지 않는 정점/텍스처 때문에 프로그램이 비정상 종료되지 않습니다.
	bool uses_texture = input.point[0].texture_idx != -1;

	for (int i = 0; i < 3; ++i)
	{
		int vertex_index = input.point[i].vertex_idx;
		int texture_index = input.point[i].texture_idx;

		if (vertex_index < 1 || vertex_index > static_cast<int>(vertex.size()))	// vidx 가 아예 없거나, 혹은 실제 삽입된 정점의 갯수보다 많은지 체크
		{
			cout << "정점 인덱스가 범위를 벗어났습니다: " << vertex_index << endl;
			return;
		}

		// 한 면에서는 세 꼭짓점 모두 텍스처를 사용하거나 모두 생략해야 합니다.
		if ((texture_index != -1) != uses_texture)
		{
			cout << "한 면에서 텍스처 인덱스 형식이 서로 다릅니다." << endl;
			return;
		}

		if (uses_texture &&
			(texture_index < 1 || texture_index > static_cast<int>(texture.size())))	// tidx가 없거나, 원래 갯수를 초과한 idx를 참조하는지 체크
		{
			cout << "텍스처 인덱스가 범위를 벗어났습니다: " << texture_index << endl;
			return;
		}
	}

	// [Codex 추가] 인덱스가 같거나 실제 좌표값이 같은 두 꼭짓점으로는
	// 과제 조건의 정상적인 삼각형을 만들 수 없으므로 해당 면을 저장하지 않습니다.
	for (int i = 0; i < 3; ++i)
	{
		for (int j = i + 1; j < 3; ++j)
		{
			int first_index = input.point[i].vertex_idx;
			int second_index = input.point[j].vertex_idx;

			if (first_index == second_index ||
				Same_Vertex(vertex[first_index - 1], vertex[second_index - 1]))
			{
				cout << "삼각형의 정점이 중복되었습니다." << endl;
				return;
			}
		}
	}

	faces.push_back(input);
}

// [Codex 추가] f에 저장된 인덱스를 실제 v, vt 좌표로 바꾸어
// 과제 예시와 같은 Face별 결과를 콘솔과 결과 파일에 출력합니다.
void Data::Print_Result(ostream& output) const
{
	for (size_t i = 0; i < faces.size(); ++i)
	{
		const Face& face = faces[i];

		output << "Face " << i + 1 << " ("
			<< face.point[0].vertex_idx << ", "
			<< face.point[1].vertex_idx << ", "
			<< face.point[2].vertex_idx << "): vertex";

		for (int j = 0; j < 3; ++j)
		{
			const Vertex& current = vertex[face.point[j].vertex_idx - 1];
			output << " (" << current.x << ", " << current.y << ", " << current.z << ")";
		}
		output << '\n';

		if (face.point[0].texture_idx == -1)
		{
			output << "  texture: none\n";
		}
		else
		{
			output << "  texture";
			for (int j = 0; j < 3; ++j)
			{
				const Texture& current = texture[face.point[j].texture_idx - 1];
				output << " (" << current.s << ", " << current.t << ")";
			}
			output << '\n';
		}
	}

	if (duplicate_vertex)
		output << "Duplicate vertex value\n";
	else
		output << "No duplicate vertex value\n";
}

void Clear_Input()
{
	cin.clear();
	cin.ignore(numeric_limits<streamsize>::max(), '\n');
}



int main(int argc, char* argv[])
{
	// [Codex 추가] 인수를 주지 않으면 기존처럼 data1.txt를 사용하고,
	// 실행 인수로 data2.txt/data3.txt도 소스 수정 없이 검사할 수 있게 했습니다.
	string input_file_name = argc >= 2 ? argv[1] : "data1.txt";
	string output_file_name = argc >= 3 ? argv[2] : "result.txt";
	ifstream file(input_file_name);

	if (!file.is_open())
	{
		cout << "해당하는 파일이 없습니다." << endl;
		return 1; // [Codex 추가] 파일이 없으면 이후 파싱을 진행할 수 없으므로 종료합니다.
	}

	string line{};

	Data data{};
	int line_number{};

	while(getline(file, line))
	{
		++line_number;
		istringstream iss(line);

		string type;
		iss >> type;

		if (type.empty() || type[0] == '#')
			continue;

		if (type == "v")
		{
			float x, y, z{};

			// [Codex 추가] 숫자가 아닌 문자열이나 좌표 부족을 먼저 잡아
			// 초기화되지 않은 값을 저장하지 않도록 합니다.
			if (!(iss >> x >> y >> z))	// 값을 정상적으로 읽으면 값이 들어가 있음
			{
				cout << line_number << "번째 줄: 잘못된 정점 좌표입니다." << endl;
				continue;
			}

			string extra;	//잘못된 값이 들어간걸 막기 위한 방어용 검사
			if (iss >> extra && extra[0] != '#')	
			{
				cout << line_number << "번째 줄: 허용되지 않는 문자가 있습니다." << endl;
				continue;
			}
	
			bool checkX = small_axis <= x && x <= max_axis;
			bool checkY = small_axis <= y && y <= max_axis;
			bool checkZ = small_axis <= z && z <= max_axis;

			bool check = checkX && checkY && checkZ;

			if (check)
			{
				data.Input_vertex(x, y, z);
			}
			else
			{
				cout << "좌표 밖 범위" << endl;
				continue;
			}
		}
		else if (type == "vt")
		{
			float s, t;

			// [Codex 추가] vt도 두 개의 실수가 모두 정상적으로 읽힌 경우만 저장합니다.
			if (!(iss >> s >> t))
			{
				cout << line_number << "번째 줄: 잘못된 텍스처 좌표입니다." << endl;
				continue;
			}

			string extra;
			if (iss >> extra && extra[0] != '#')
			{
				cout << line_number << "번째 줄: 허용되지 않는 문자가 있습니다." << endl;
				continue;
			}

			bool checkS = small_2d <= s && s <= max_2d;
			bool checkT = small_2d <= t && t <= max_2d;

			if (checkS && checkT)
			{
				data.Input_texture(s, t);
			}
			else
			{
				cout << "좌표 범위 밖" << endl;
			}
		}
		else if (type == "f")
		{
			Face input{};
			bool valid_face = true;

			for (int i = 0; i < 3; ++i)
			{
				string faceText;

				if (!(iss >> faceText))
				{
					cout << line_number << "번째 줄: 삼각형의 꼭짓점이 3개가 아닙니다.\n";
					valid_face = false;
					break;
				}

				// [Codex 수정] stoi를 직접 호출하면 예외로 종료될 수 있으므로
				// 두 face 형식을 검사하는 전용 함수를 사용합니다.
				if (!Parse_Face_Point(faceText, input.point[i]))
				{
					cout << line_number << "번째 줄: 잘못된 면 인덱스입니다." << endl;
					valid_face = false;
					break;
				}
			}

			if (!valid_face)
				continue;

			// [Codex 추가] 세 개보다 많은 꼭짓점도 삼각형이 아니므로 거부합니다.
			// 단, 세 값 뒤의 # 주석은 정상 입력으로 허용합니다.
			string extra;
			if (iss >> extra && extra[0] != '#')
			{
				cout << line_number << "번째 줄: 삼각형의 꼭짓점이 3개가 아닙니다." << endl;
				continue;
			}

			data.Input_Face(input);
		}
		else
		{
			// [Codex 추가] v, vt, f, # 이외의 문자열은 과제의 허용 형식이 아닙니다.
			cout << line_number << "번째 줄: 허용되지 않는 데이터 형식입니다: "
				<< type << endl;
		}
	}

	// [Codex 추가] 과제에서 결과를 파일에 적으라고 했으므로 result.txt를 만들고,
	// 확인하기 쉽도록 같은 내용을 콘솔에도 출력합니다.
	ofstream result_file(output_file_name);
	if (!result_file.is_open())
	{
		cout << "결과 파일을 만들 수 없습니다." << endl;
		return 1;
	}

	data.Print_Result(cout);
	data.Print_Result(result_file);

	return 0;
}
