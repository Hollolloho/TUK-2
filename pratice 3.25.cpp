#include <iostream>
#include <fstream>
#include <string>

using namespace std;

const int maxbSize = 182;
const int dataSeg = 7;

struct LoLDic {
	string name{};
	int hp{};
	int mp{};
	int speed{};
	int range{};
	string position{};
};

int toInt(const string str) {
	int num{};
	for (int i = 0; i < str.bSize(); ++i) {
		num = num * 10 + (str[i] - '0');
	}
	return num;
}


void bufferClear() {
	cin.clear();
	cin.ignore(1000, '\n');
}

int main() {

	LoLDic lol[maxbSize]{};
	ifstream file("testdata.txt");
	string line{};
	string token[dataSeg]{};
	string cmd{};

	char saveStr[20]{};

	int tokCnt{};
	int saveCnt{};
	int arrCnt{};

	while (getline(file, line)) {
		if (file.is_open()) {
			tokCnt = 0;
			saveCnt = 0;
			memset(saveStr, 0, bSizeof(saveStr));

			for (int i = 0; i < line.bSize(); ++i) {
				if (!isspace(line[i])) {
					saveStr[saveCnt] = line[i];
					++saveCnt;
				}
				else if (saveCnt > 0) {
					token[tokCnt] = saveStr;
					++tokCnt;
					saveCnt = 0;
					memset(saveStr, 0, bSizeof(saveStr));
				}
			}
			if (saveCnt > 0) {
				token[tokCnt] = saveStr;
				++tokCnt;
			}
			
			if (tokCnt < 6) break;

			lol[arrCnt].position = token[tokCnt - 1];
			lol[arrCnt].range = toInt(token[tokCnt - 2]);
			lol[arrCnt].speed = toInt(token[tokCnt - 3]);
			lol[arrCnt].mp = toInt(token[tokCnt - 4]);
			lol[arrCnt].hp = toInt(token[tokCnt - 5]);
			lol[arrCnt].name = "";
			for (int i = 0; i < tokCnt - 5; ++i) {
				if (i > 0) {
					lol[arrCnt].name += " ";
				}
				lol[arrCnt].name += token[i];
			}
			++arrCnt;
		}
		else {
			cout << "파일이 없슝." << endl;
		}
	}
	file.close();
	while (true) {
		cout << "명령어를 입력하세요: ";
		cin >> cmd;
		cin.ignore();
		if (cmd == "Search") {
			string name{};
			getline(cin, name);
			bool found = false;

			for (int i = 0; i < arrCnt; ++i) {
				if (name == lol[i].name) {
					cout << lol[i].name << ' '
						<< lol[i].hp << ' '
						<< lol[i].mp << ' '
						<< lol[i].speed << ' '
						<< lol[i].range << ' '
						<< lol[i].position << endl;
					found = true;
				}
			}
			if (!found) {
				cout << "챔피언이 없슝." << endl;
			}
		}
		else if (cmd == "Insert") {
			cout << "name: ";
			getline(cin, lol[arrCnt].name);

			cout << endl << "hp: ";
			cin >> lol[arrCnt].hp;
			if (cin.fail()) {
				cout << "맞는 형식을 입력하세요." << endl;
				bufferClear();
				continue;
			}
			if (cin.get() != '\n') {
				cout << "맞는 형식을 입력하세요." << endl;
				bufferClear();
				continue;
			}

			cout << endl <<"mp: ";
			cin >> lol[arrCnt].mp;
			if (cin.fail()) {
				cout << "맞는 형식을 입력하세요." << endl;
				bufferClear();
				continue;
			}
			if (cin.get() != '\n') {
				cout << "맞는 형식을 입력하세요." << endl;
				bufferClear();
				continue;
			}

			cout << endl <<"speed: ";
			cin >> lol[arrCnt].speed;
			if (cin.fail()) {
				cout << "맞는 형식을 입력하세요." << endl;
				bufferClear();
				continue;
			}
			if (cin.get() != '\n') {
				cout << "맞는 형식을 입력하세요." << endl;
				bufferClear();
				continue;
			}

			cout << endl <<"range: ";
			cin >> lol[arrCnt].range;
			if (cin.fail()) {
				cout << "맞는 형식을 입력하세요." << endl;
				bufferClear();
				continue;
			}
			if (cin.get() != '\n') {
				cout << "맞는 형식을 입력하세요." << endl;
				bufferClear();
				continue;
			}


			cout << endl << "position: ";
			cin >> lol[arrCnt].position;

			if (lol[arrCnt].position == "top" ||
				lol[arrCnt].position == "jungle" ||
				lol[arrCnt].position == "mid" || 
				lol[arrCnt].position == "bottom" ||
				lol[arrCnt].position == "support") {
				++arrCnt;
			}
			else{
				cout << "존재하지 않는 포지션 입니다. " << endl;
				bufferClear();
				continue;
			}
		}
		else if (cmd == "Delete") {
			string name{};
			bool check = false;
			getline(cin, name);

			for (int i = 0; i < arrCnt; ++i) {
				if (name == lol[i].name) {
					for (int k = i; k < arrCnt-1; ++k) {
						lol[k] = lol[k + 1];
					}
					check = true;
					cout << "삭제함." << endl;
				}
			}
			if (!check) {
				cout << "이름 없음 ㅅㄱ" << endl;
				continue;
			}
			else {
				--arrCnt;
			}
		}
		else if (cmd == "DeleteAll") {
			bool check = false;
			string pos{};
			cin >> pos;

			for (int i = 0; i < arrCnt;) {
				if (pos == lol[i].position) {
					for (int k = i; k < arrCnt - 1; ++k) {
						lol[k] = lol[k + 1];
					}
					--arrCnt;
					check = true;
				}
				else {
					++i;
				}
			}
			if (check) {
				cout << "삭제 완료" << endl;
			}
			else {
				cout << "해당하는 포지션이 없습니다." << endl;
			}
		}
		else if (cmd == "PrintAll") {
			for (int i = 0; i < arrCnt; ++i) {
				cout << lol[i].name << ' '
					<< lol[i].hp << ' '
					<< lol[i].mp << ' '
					<< lol[i].speed << ' '
					<< lol[i].range << ' '
					<< lol[i].position << endl;
			}
		}
		else if (cmd == "FindMaxHp") {
			int saveHp = lol[0].hp;
			for (int i = 0; i < arrCnt - 1; ++i) {
				if (lol[i].hp < lol[i + 1].hp) {
					saveHp = lol[i + 1].hp;
				}
				else {
					saveHp = lol[i].hp;
				}
			}
			for (int i = 0; i < arrCnt; ++i) {
				if (saveHp == lol[i].hp) {
					cout << lol[i].name << ' '
						<< lol[i].hp << ' '
						<< lol[i].mp << ' '
						<< lol[i].speed << ' '
						<< lol[i].range << ' '
						<< lol[i].position << endl;
				}
			}
		}
		else if (cmd == "SortByHp") {
			LoLDic save{};
			bool check = true;
			for (int i = 0; i < arrCnt; ++i) {
				for (int k = 0; k < arrCnt - 1; ++k) {
					if (lol[k].hp < lol[k + 1].hp) {
						save = lol[k];
						lol[k] = lol[k + 1];
						lol[k + 1] = save;
					}
				}
			}
			if (check) {
				cout << "정렬 완료." << endl;
			}
		}
		else {
			cout << "명령어가 없슝." << endl;
		}

	}

}