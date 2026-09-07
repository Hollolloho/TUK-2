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
	vector<string> result;
	bool use_a;
	bool use_c;
	bool use_d;
	bool use_e;
	bool use_f;
	bool use_g;
	bool use_h;
	string origin_word;
	string change_word;
public:
	Command_Run();
	void Input_Key(char cmd);
	void Input_string(ifstream& fin);
	void Print_str() const;
	void Print_lines(const vector<string>& sentence) const;
	int Print_Uppercase_Words(const string& sentence) const;
	string To_Lower(string text) const;
	void Rebuild_Result();
	void Change_Word();
	void Check_Word();
	void Check_Toupper() const;
	void Reverse_Print();
	void Insert_Star();
	void Reverse_Print_star();
	bool Input_Change_Words();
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
		Rebuild_Result();
		Print_str();
	}
	else if (cmd == 'b')
	{
		Check_Word();
	}
	else if (cmd == 'c')
	{
		use_c = !use_c;
		Print_str();
	}
	else if (cmd == 'd')
	{
		use_d = !use_d;
		Rebuild_Result();
		Print_str();
	}
	else if (cmd == 'e')
	{
		use_e = !use_e;
		Rebuild_Result();
		Print_str();
	}
	else if (cmd == 'f')
	{
		use_f = !use_f;
		Rebuild_Result();
		Print_str();
	}
	else if (cmd == 'g')
	{
		use_g = !use_g;
		if (use_g && !Input_Change_Words())
		{
			use_g = false;
			return;
		}

		Rebuild_Result();
		Print_str();
	}
	else if (cmd == 'h')
	{
		use_h = !use_h;
		Rebuild_Result();
		Print_str();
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

Command_Run::Command_Run()
	: line{}, result{},
	  use_a{ false }, use_c{ false }, use_d{ false }, use_e{ false },
	  use_f{ false }, use_g{ false }, use_h{ false },
	  origin_word{}, change_word{}
{
}

void Command_Run::Input_string(ifstream& fin)
{
	string str;

	while (getline(fin, str))
	{
		line.push_back(str);
	}

	result = line;
}


void Command_Run::Print_str() const
{
	if (use_c)
	{
		Check_Toupper();
	}
	else
	{
		Print_lines(result);
	}
}


void Command_Run::Print_lines(const vector<string>& sentence) const
{
	for (const auto& str : sentence)
	{
		cout << str << endl;
	}
}


int Command_Run::Print_Uppercase_Words(const string& sentence) const
{
	const WORD default_color = 7;
	const WORD highlight_color = 12;
	bool word_start = true;
	bool highlighted = false;
	int count{};

	for (char ch : sentence)
	{
		const unsigned char current = static_cast<unsigned char>(ch);

		if (isspace(current) || ch == '*')
		{
			if (highlighted)
			{
				Set_Color(default_color);
			}

			cout << ch;
			word_start = true;
			highlighted = false;
			continue;
		}

		if (word_start)
		{
			highlighted = isupper(current) != 0;
			word_start = false;

			if (highlighted)
			{
				Set_Color(highlight_color);
				++count;
			}
		}

		cout << ch;
	}

	Set_Color(default_color);
	return count;
}


string Command_Run::To_Lower(string text) const
{
	for (char& ch : text)
	{
		ch = static_cast<char>(tolower(static_cast<unsigned char>(ch)));
	}

	return text;
}


void Command_Run::Rebuild_Result()
{
	result = line;

	if (use_a)
	{
		Change_Word();
	}
	if (use_d)
	{
		Reverse_Print();
	}
	if (use_e)
	{
		Insert_Star();
	}
	if (use_f)
	{
		Reverse_Print_star();
	}
	if (use_g)
	{
		Change_Word_g();
	}
	if (use_h)
	{
		Enter_num();
	}
}


void Command_Run::Change_Word()
{
	for (int i = 0; i < result.size(); ++i)
	{
		string& str = result[i];

		for (int j = 0; j < str.size(); ++j)
		{
			const unsigned char current = static_cast<unsigned char>(str[j]);

			if (islower(current))
			{
				str[j] = static_cast<char>(toupper(current));
			}
			else if (isupper(current))
			{
				str[j] = static_cast<char>(tolower(current));
			}
		}
	}
}

void Command_Run::Check_Word()
{
	for (int i = 0; i < result.size(); ++i)
	{
		const string& str = result[i];
		int cnt{};
		bool in_word = false;
		for (int j = 0; j < str.size(); ++j)
		{
			if (isspace(static_cast<unsigned char>(str[j])) || str[j] == '*')
			{
				in_word = false;
			}
			else if (!in_word)
			{
				++cnt;
				in_word = true;
			}
		}

		if (use_c)
		{
			Print_Uppercase_Words(str);
		}
		else
		{
			cout << str;
		}

		cout << " 단어의 갯수: " << cnt << '\n';
	}
}


void Command_Run::Check_Toupper() const
{
	int cnt{};

	for (const auto& str : result)
	{
		cnt += Print_Uppercase_Words(str);
		cout << '\n';
	}

	cout << "대문자로 시작하는 단어의 갯수: " << cnt << endl;
}


void Command_Run::Reverse_Print()
{
	for (auto& str : result)
	{
		std::reverse(str.begin(), str.end());
	}
}

void Command_Run::Insert_Star()
{
	for (auto& str : result)
	{
		for (int j = 0; j < str.size(); ++j)
		{
			if (isspace(static_cast<unsigned char>(str[j])))
			{
				str[j] = '*';
			}
		}
	}
}


void Command_Run::Reverse_Print_star()
{
	for (auto& str : result)
	{
		int start{};
		for (int j = 0; j < str.size(); ++j)
		{
			if (isspace(static_cast<unsigned char>(str[j])) || str[j] == '*')
			{
				// std::reverse는 iter 를 받음
				std::reverse(str.begin() + start, str.begin() + j);
				start = j + 1;
			}
		}

		std::reverse(str.begin() + start, str.end());
	}
}

bool Command_Run::Input_Change_Words()
{
	cout << "바꾸실 단어를 입력해주세요:  ";
	getline(cin >> ws, origin_word);

	if (cin.fail() || origin_word.empty())
	{
		Clear_Input();
		cout << "잘못된 단어입니다." << endl;
		return false;
	}

	cout << "교체할 단어를 입력하세요: ";
	getline(cin >> ws, change_word);

	if (cin.fail() || change_word.empty())
	{
		Clear_Input();
		cout << "잘못된 단어입니다." << endl;
		return false;
	}

	return true;
}


void Command_Run::Change_Word_g()
{
	const string search_word = To_Lower(origin_word);
	const string replacement_for_search = To_Lower(change_word);

	for (auto& str : result)
	{
		string search_str = To_Lower(str);

		size_t pos{};

		while ((pos = search_str.find(search_word, pos)) != string::npos)
		{
			str.replace(pos, origin_word.size(), change_word);
			search_str.replace(pos, search_word.size(), replacement_for_search);
			pos += change_word.size();
		}
	}
}

void Command_Run::Enter_num()
{
	for (int i = 0; i < result.size(); ++i)
	{
		const string str = result[i];
		string changed{};

		for (int j = 0; j < str.size(); ++j)
		{
			changed += str[j];

			bool is_number = isdigit(static_cast<unsigned char>(str[j]));
			bool is_last_digit = j + 1 == str.size() ||
				!isdigit(static_cast<unsigned char>(str[j + 1]));	// 다음 글자가 끝이거나, str[j+1] 이 숫자가 아니면 true

			if (is_number && is_last_digit && j + 1 < str.size())
			{
				changed += '\n';
			}
		}

		result[i] = changed;
	}
}

void Command_Run::Find_Word()
{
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

	string search_word = To_Lower(word);

	for (int i = 0; i < result.size(); ++i)
	{
		string str = result[i];
		string search_str = To_Lower(str);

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
	if (!line.empty())
	{
		std::rotate(line.begin(), line.end() - 1, line.end());
	}

	Rebuild_Result();
	Print_str();
}

int main()
{
	string file{};

	while (true)
	{
		cout << "찾으실 파일 이름을 입력하세요: ";
		getline(cin >> ws, file);

		if(cin.fail())
		{
			Clear_Input();
			cout << "잘못된 이름 입니다." << endl;
		}

		for (int i = 0; i < file.size(); ++i)
		{
			file[i] = tolower(file[i]);
		}

		ifstream fin(file);
		Command_Run command{};
		char cmd{};

		if (!fin.is_open())
		{
			cout << "해당하는 파일이 없습니다." << endl;
		}
		else
		{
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
	}
}
