#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <algorithm>
#include <Windows.h>

using namespace std;

class Command_Run
{
	vector<string> line;
	bool use_a{};
	bool use_c{};
	bool use_d{};
	bool use_e{};
	bool use_f{};
	bool use_g{};
	bool use_h{};
public:
	Command_Run();
	void Input_Key(char cmd);
	void Input_string(ifstream& fin);
	void Print_str() const;
	void Print_lines(const vector<string>& sentence) const;
	void Change_Word();
	void Check_Word();
	void Check_Toupper();
	void Reverse_Print();
	void Insert_Star();
	void Reverse_Print_star();
	void Change_Word_g();
	void Enter_num();
	void Find_Word();
	void Rotate_line();
};

void Set_Color(WORD color)
{
	SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), color);
}

void Clear_Input()
{
	cin.clear();
	cin.ignore((numeric_limits<streamsize>::max)(), '\n');
}

void Command_Run::Input_Key(char cmd)
{
	if (cmd == 'a')
	{
		use_a = !use_a;
		if (use_a)
		{
			Change_Word();
		}
		else
		{
			Print_str();
		}
	}
	else if (cmd == 'b')
	{
		Check_Word();
	}
	else if (cmd == 'c')
	{
		use_c = !use_c;
		if (use_c)
		{
			Check_Toupper();
		}
		else
		{
			Print_str();
		}
	}
	else if (cmd == 'd')
	{
		use_d = !use_d;
		if (use_d)
		{
			Reverse_Print();
		}
		else
		{
			Print_str();
		}
	}
	else if (cmd == 'e')
	{
		use_e = !use_e;
		if (use_e)
		{
			Insert_Star();
		}
		else
		{
			Print_str();
		}
	}
	else if (cmd == 'f')
	{
		use_f = !use_f;
		if (use_f)
		{
			Reverse_Print_star();
		}
		else
		{
			Print_str();
		}
	}
	else if (cmd == 'g')
	{
		use_g = !use_g;
		if (use_g)
		{
			Change_Word_g();
		}
		else
		{
			Print_str();
		}
	}
	else if (cmd == 'h')
	{
		use_h = !use_h;
		if (use_h)
		{
			Enter_num();
		}
		else
		{
			Print_str();
		}
	}
	else if (cmd == 'i')
	{
		Find_Word();
	}
	else if (cmd == 'j')
	{
		Rotate_line();
	}
	else if (cmd == 'q')
	{
		exit(0);
	}
	else
	{
		Clear_Input();
		cout << "해당하는 명령어는 없습니다" << endl;
	}
}

Command_Run::Command_Run() : line{} {}

void Command_Run::Input_string(ifstream& fin)
{
	string str;

	while (getline(fin, str))
	{
		line.push_back(str);
	}
}


void Command_Run::Print_str() const
{
	Print_lines(line);
}


void Command_Run::Print_lines(const vector<string>& sentence) const
{
	for (const auto& str : sentence)
	{
		cout << str << endl;
	}
}


void Command_Run::Change_Word()
{
	vector<string> copy = line;

	for (int i = 0; i < copy.size(); ++i)
	{
		string str = copy[i];

		for (int j = 0; j < str.size(); ++j)
		{
			if (islower(str[j]))
			{
				str[j] = toupper(str[j]);
			}
			else if (isupper(str[j]))
			{
				str[j] = tolower(str[j]);
			}
		}

		copy[i] = str;
	}


	Print_lines(copy);
}

void Command_Run::Check_Word()
{
	vector<string> copy = line;

	for (int i = 0; i < copy.size(); ++i)
	{
		string str = copy[i];
		int cnt{};
		bool in_word = false;
		for (int j = 0; j < str.size(); ++j)
		{
			if (isspace(str[j]))
			{
				in_word = false;
			}
			else if (!in_word)
			{
				++cnt;
				in_word = true;
			}
		}
		cout << copy[i] << " 단어의 갯수: " << cnt << '\n';		
	}
}


void Command_Run::Check_Toupper()
{
	vector<string> copy = line;
	const WORD default_color = 7;
	const WORD highlight_color = 12;
	int cnt{};
	for (int i = 0; i < copy.size(); ++i)
	{
		string str = copy[i];

		if (!str.empty() && isupper(str[0]))
		{
			Set_Color(highlight_color);
			++cnt;
		}

		cout << str << '\n';
		Set_Color(default_color);
	}

	cout << "대문자로 시작하는 문장의 갯수: " << cnt << endl;
}


void Command_Run::Reverse_Print()
{
	vector<string> copy = line;

	for (int i = 0; i < copy.size(); ++i)
	{
		string str = copy[i];
		std::reverse(str.begin(), str.end());

		copy[i] = str;
	}

	Print_lines(copy);
}

void Command_Run::Insert_Star()
{
	vector<string> copy = line;

	for (int i = 0; i < copy.size(); ++i)
	{
		string str = copy[i];
		for (int j = 0; j < str.size(); ++j)
		{
			if (isspace(str[j]))
			{
				str[j] = '*';
			}
		}

		copy[i] = str;
	}

	Print_lines(copy);
}


void Command_Run::Reverse_Print_star()
{
	vector<string> copy = line;

	for (int i = 0; i < copy.size(); ++i)
	{
		string str = copy[i];
		int start{};
		for (int j = 0; j < str.size(); ++j)
		{
			if (isspace(str[j]) || str[j] == '*')
			{
				// std::reverse는 iter 를 받음
				std::reverse(str.begin() + start, str.begin() + j);
				start = j+1;
			}
		}

		std::reverse(str.begin() + start, str.end());

		copy[i] = str;
	}
	Print_lines(copy);
}

void Command_Run::Change_Word_g()
{
	vector<string> copy = line;
	char origin{};
	char change{};
	cout << "바꾸실 문자를 입력해주세요:  ";
	cin >> origin;

	if (cin.fail())
	{
		Clear_Input();
		cout << "잘못된 단어입니다." << endl;
	}

	cout << "교체할 문자를 입력하세요: ";
	cin >> change;

	if (cin.fail())
	{
		Clear_Input();
		cout << "잘못된 단어입니다." << endl;
	}

	for (int i = 0; i < copy.size(); ++i)
	{
		string str = copy[i];

		for (int j = 0; j < str.size(); ++j)
		{
			if (str[j] == origin)
			{
				str[j] = change;
			}
		}

		copy[i] = str;
	}

	Print_lines(copy);
}

void Command_Run::Enter_num()
{
	vector<string> copy = line;

	for (int i = 0; i < copy.size(); ++i)
	{
		string str = copy[i];
		string result{};

		for (int j = 0; j < str.size(); ++j)
		{
			result += str[j];

			bool is_number = isdigit((str[j]));
			bool is_last_digit = j + 1 == str.size() ||	!isdigit((str[j + 1]));	// 다음 글자가 끝이거나, str[j+1] 이 숫자가 아니면 true

			if (is_number && is_last_digit && j + 1 < str.size())
			{
				result += '\n';
			}

		}
		copy[i] = result;
	}

	Print_lines(copy);
}

void Command_Run::Find_Word()
{
	vector<string> copy = line;
	string word{};
	const WORD highlight_color = 12;
	const WORD default_color = 7;

	cout << "단어를 입력하세요: ";
	getline(cin >> ws, word);

	if (cin.fail())
	{
		Clear_Input();
		cout << "잘못된 단어입니다." << endl;
	}

	string search_word = word;
	for (int i = 0; i < search_word.size(); ++i)
	{
		search_word[i] = tolower(search_word[i]);
	}

	for (int i = 0; i < copy.size(); ++i)
	{
		string str = copy[i];
		string search_str = str;

		for (int j = 0; j < search_str.size(); ++j)
		{
			search_str[j] = tolower(search_str[j]);
		}

		size_t start = 0;
		size_t pos = search_str.find(search_word, start);

		while (pos != string::npos)
		{
			cout << str.substr(start, pos - start);
			Set_Color(highlight_color);
			cout << str.substr(pos, word.size());
			Set_Color(default_color);

			start = pos + word.size();
			pos = search_str.find(search_word, start);
		}

		cout << str.substr(start) << '\n';
	}
}

void Command_Run::Rotate_line()
{
	std::rotate(line.begin(), line.end() - 1, line.end());
	Print_lines(line);
}

int main()
{
	ifstream fin("data.txt");

	Command_Run command{};
	char cmd{};

	if (!fin.is_open())
	{
		cout << "해당하는 파일이 없습니다." << endl;
	}

	command.Input_string(fin);
	command.Print_str();

	while (true)
	{
		cout << "명령어를 입력하세요:  ";
		cin >> cmd;


		if (cin.fail())
		{
			Clear_Input();
			cout << "잘못된 명령어 입니다." << endl;
		}

		command.Input_Key(cmd);
	}
}
