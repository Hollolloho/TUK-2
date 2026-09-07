#include <iostream>
#include <algorithm>
#include <limits>
#include <vector>

using namespace std;

const int list_max = 10;
bool use_f = false;

struct Vertex
{
	int x;
	int y;
	int z;
};

struct Distance
{
	Vertex vec1;
	Vertex vec2;
	int distance;
};

struct Origin_Distance
{
	Vertex vertex;
	int distance;
};

class Vertex_List
{
	vector<Vertex> list;
	bool used[list_max];

public:
	Vertex_List();
	void Add_Top_List(int x, int y, int z);
	void Delete_Top_List();
	void Add_Bottom_List(int x, int y, int z);
	void Delete_Bottom_List();
	void Clear_List();
	void Rotate_List();
	void Distance_List();

	void Print_List() const;	// const를 붙여 클래스 내부 변수를 바꾸지 않는다는 것을 의미함.
	void Print_vertex() const;
};

void Clear_Input()
{
	cin.clear();
	cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

void Input_Key(char cmd, Vertex_List& vertex)
{
	switch (cmd)
	{
	case '+':
	{
		int x, y, z;
		cout << "추가할 좌표를 입력해주세요";
		cin >> x >> y >> z;

		if (cin.fail())
		{
			Clear_Input();
			cout << "정확한 좌표가 아닙니다." << endl;
			return;
		}

		vertex.Add_Top_List(x, y, z);

		break;
	}
	case '-':
	{
		vertex.Delete_Top_List();
		break;
	}
	case 'a':
	{
		vertex.Print_vertex();
		break;
	}
	case 'b':
	{
		vertex.Rotate_List();
		break;
	}
	case 'c':
	{
		vertex.Clear_List();
		break;
	}
	case'd':
	{
		vertex.Delete_Bottom_List();
		break;
	}
	case'e':
	{
		int x, y, z;
		cout << "추가할 좌표를 입력해주세요";
		cin >> x >> y >> z;

		if (cin.fail())
		{
			Clear_Input();
			cout << "정확한 좌표가 아닙니다." << endl;
			return;
		}


		vertex.Add_Bottom_List(x, y, z);
		break;
	}
	case 'f':
	{
		if (!use_f)
		{
			use_f = true;
		}
		else
		{
			use_f = false;
		}
		break;
	}
	case 'g':
	{
		vertex.Distance_List();
		break;
	}
	case 'q':
	{
		exit(0);
		break;
	}

	default:
		Clear_Input();
		cout << "잘못된 명령입니다." << endl;
		return;
	}
}


Vertex_List::Vertex_List() : list(list_max), used{} {}

void Vertex_List::Add_Top_List(int x, int y, int z)
{
	int top_idx = -1;
	for (int i = list_max - 1; i >= 0; --i)
	{
		if (used[i])
		{
			top_idx = i;
			break;
		}
	}

	int target_idx = top_idx + 1;

	if (top_idx >= list_max - 1)
	{
		target_idx = -1;

		for (int i = 0; i < list_max; ++i)
		{
			if (!used[i])
			{
				target_idx = i;
				break;
			}
		}

		if (target_idx == -1)
		{
			cout << "빈칸이 없습니다." << endl;
			return;
		}
	}

	list[target_idx] = Vertex{ x, y, z };
	used[target_idx] = true;
}

void Vertex_List::Delete_Top_List()
{
	for (int i = list_max - 1; i >= 0; --i)
	{
		if (used[i])
		{
			used[i] = false;
			cout << "삭제되었습니다." << endl;
			return;
		}
	}

	cout << "삭제할 좌표가 없습니다." << endl;
}


void Vertex_List::Add_Bottom_List(int x, int y, int z) 
{
	int top_idx = -1;

	for (int i = list_max - 1; i >= 0; --i)
	{
		if (used[i])
		{
			top_idx = i;
			break;
		}
	}

	int shift_end = top_idx + 1;

	if (top_idx >= list_max - 1)
	{
		shift_end = -1;

		for (int i = 0; i < list_max; ++i)
		{
			if (!used[i])
			{
				shift_end = i;
				break;
			}
		}

		if (shift_end == -1)
		{
			cout << "빈칸이 없습니다." << endl;
			return;
		}
	}

	for (int i = shift_end; i > 0; --i)
	{
		list[i] = list[i - 1];
		used[i] = used[i - 1];
	}

	list[0] = Vertex{ x, y, z };
	used[0] = true;
}

void Vertex_List::Delete_Bottom_List()
{
	for (int i = 0; i < list_max; ++i)
	{
		if (used[i])
		{
			used[i] = false;
			cout << "삭제되었습니다." << endl;
			return;
		}
	}

	cout << "삭제할 좌표가 없습니다." << endl;
}

void Vertex_List::Print_List() const
{
	vector<Origin_Distance> result;

	if (use_f)
	{
		result.reserve(list_max);

		for (int i = 0; i < list_max; ++i)
		{
			if (used[i])
			{
				const Vertex& vertex = list[i];
				int distance =
					(vertex.x * vertex.x) +
					(vertex.y * vertex.y) +
					(vertex.z * vertex.z);

				result.push_back({ vertex, distance });
			}
		}

		std::sort(result.begin(), result.end(),
			[](const Origin_Distance& a, const Origin_Distance& b)
			{
				return a.distance < b.distance;
			});
	}

	for (int i = list_max - 1; i >= 0; --i)
	{
		cout << i;

		if (use_f)
		{
			if (i < static_cast<int>(result.size()))
			{
				const Origin_Distance& value = result[i];
				cout << "    " << value.vertex.x << ' ' << value.vertex.y << ' ' << value.vertex.z;
				cout << "    거리: " << value.distance;
			}
		}
		else if (used[i])
		{
			cout << "    " << list[i].x << ' ' << list[i].y << ' ' << list[i].z;
		}

		cout << endl;
	}
}

void Vertex_List::Print_vertex() const
{
	int count = 0;
	for (bool is_used : used)
	{
		if (is_used)
		{
			++count;
		}
	}

	cout << "정점의 갯수는 " << count << "개" << endl;
}

void Vertex_List::Clear_List()
{
	for (bool& is_used : used)
	{
		is_used = false;
	}
}

void Vertex_List::Rotate_List()
{
	std::rotate(list.begin(), list.begin() + 1, list.end());
	std::rotate(used, used + 1, used + list_max);
}

void Vertex_List::Distance_List()
{
	vector<Vertex> vertices;
	vertices.reserve(list_max);

	for (int i = 0; i < list_max; ++i)
	{
		if (used[i])
		{
			vertices.push_back(list[i]);
		}
	}

	if (vertices.size() < 2)
	{
		cout << "거리를 비교하려면 점이 2개 이상 필요합니다." << endl;
		return;
	}

	Distance far_result{};
	Distance near_result{};

	far_result.distance = -1;
	near_result.distance = numeric_limits<int>::max();	// <>안 형식의 최대값.

	for (int i = 0; i < static_cast<int>(vertices.size()); ++i) {
		for (int j = i + 1; j < static_cast<int>(vertices.size()); ++j) {
			//pow는 제곱함수.

			int dx = (vertices[i].x - vertices[j].x);
			int dy = (vertices[i].y - vertices[j].y);
			int dz = (vertices[i].z - vertices[j].z);

			int dist = dx * dx + dy * dy + dz * dz;

			if (dist > far_result.distance)
			{
				far_result = {vertices[i], vertices[j], dist};
			}	

			if (dist < near_result.distance)
			{
				near_result = { vertices[i], vertices[j], dist };
			}
		}
	}

	

	cout << "가장 가까운 점: " << near_result.vec1.x << ", " << near_result.vec1.y << ", " << near_result.vec1.z
		<< endl << '\t' << near_result.vec2.x << ", " << near_result.vec2.y << ", " << near_result.vec2.z <<
		endl << "거리: " << near_result.distance << endl;

	cout << "가장 먼 점: " << far_result.vec1.x << ", " << far_result.vec1.y << ", " << far_result.vec1.z
		<< endl << '\t' << far_result.vec2.x << ", " << far_result.vec2.y << ", " << far_result.vec2.z <<
		endl << "거리: " << far_result.distance << endl;
}

int main()
{
	Vertex_List vertex{};
	char cmd{};
	while (true){
		cout << "명령어를 입력하세요: ";
		cin >> cmd;

		
		if (cin.fail())
		{
			cout << endl << "잘못된 명령어 입니다." << endl;
			Clear_Input();
		}
		else
		{
			Input_Key(cmd, vertex);
			vertex.Print_List();	
		}
	}
}
