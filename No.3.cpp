#include <iostream>
#include <algorithm>
#include <deque>
#include <limits>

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

class Vertex_List
{
	deque<Vertex> list;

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


Vertex_List::Vertex_List() : list{} {}

void Vertex_List::Add_Top_List(int x, int y, int z)
{
	if (list.size() >= list_max)
	{
		cout << "리스트가 다 찼습니다." << endl;
		return;
	}

	list.push_back({ x, y, z });
}

void Vertex_List::Delete_Top_List()
{
	if (list.empty())
	{
		cout << "삭제할 좌표가 없습니다." << endl;
		return;
	}

	list.pop_back();
	cout << "삭제되었습니다." << endl;
}


void Vertex_List::Add_Bottom_List(int x, int y, int z) 
{
	if (list.size() >= list_max)
	{
		cout << "리스트가 다 찼습니다." << endl;
		return;
	}

	list.push_front({ x, y, z });
}

void Vertex_List::Delete_Bottom_List()
{
	if (list.empty())
	{
		cout << "삭제할 좌표가 없습니다." << endl;
		return;
	}

	list.pop_front();
	cout << "삭제되었습니다." << endl;
}

void Vertex_List::Print_List() const
{
	int result[list_max]{};

	for (int i = list_max - 1; i >= 0; --i)
	{
		cout << i;

		if (i < static_cast<int>(list.size()))
		{
			if (!use_f)
			{
				cout << "    " << list[i].x << ' ' << list[i].y << ' ' << list[i].z;
			}
			else
			{
				result[i] =
					(list[i].x * list[i].x) + (list[i].y * list[i].y) + (list[i].z * list[i].z);

				cout << "    " << list[i].x << ' ' << list[i].y << ' ' << list[i].z;
				cout << "거리: " << result[i];
			}
		}
		cout << endl;
	}

	if (use_f)
	{
		std::sort(result, result + list.size());
		cout << "정렬 결과" << endl;
		for (int i = 0; i < list.size(); ++i) {
			cout << result[i] << endl;
		}
	}
}

void Vertex_List::Print_vertex() const
{
	cout << "정점의 갯수는 " << list.size() << "개" << endl;
}

void Vertex_List::Clear_List()
{
	if (!list.empty()) { list.clear(); }
}

void Vertex_List::Rotate_List()
{
	if (!list.empty())
	{
		std::rotate(list.begin(), list.begin() + 1, list.end());
	}
}

void Vertex_List::Distance_List()
{
	Distance far_result{};
	Distance near_result{};

	far_result.distance = -1;
	near_result.distance = numeric_limits<int>::max();	// <>안 형식의 최대값.

	for (int i = 0; i < list.size(); ++i) {
		for (int j = i + 1; j < list.size(); ++j) {
			//pow는 제곱함수.

			int dx = (list[i].x - list[j].x);
			int dy = (list[i].y - list[j].y);
			int dz = (list[i].z - list[j].z);

			int dist = dx * dx + dy * dy + dz * dz;

			if (dist > far_result.distance)
			{
				far_result = {list[i], list[j], dist};
			}	

			if (dist < near_result.distance)
			{
				near_result = { list[i], list[j], dist };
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
