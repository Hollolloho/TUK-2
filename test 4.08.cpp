#include <iostream>
#include <fstream>
#include <string>

using namespace std;

const int maxData = 182;
const int dataSeg = 7;

struct LoLDic {
	string name{};
	int hp{};
	int mp{};
	int speed{};
	int range{};
	string pos{};
	bool check = false;
};

void Search_R(LoLDic lol[], string name, int num, bool& found) {
	if (num > maxData - 1) return;

	if (lol[num].name == name) {
		cout << lol[num].name << ' '
			<< lol[num].hp << ' '
			<< lol[num].mp << ' '
			<< lol[num].speed << ' '
			<< lol[num].range << ' '
			<< lol[num].pos << endl;
		found = true;
		return;
	}
	Search_R(lol, name,  num + 1, found);
}

int Insert_R(LoLDic lol[], int num) {
	if (num >= maxData) return -1;

	if (lol[num].check == false) {
		return num;
	}

	return Insert_R(lol, num + 1);
}

void Delete_R(LoLDic lol[], string name ,int num) {
	if (num >= maxData) return;

	if (lol[num].name == name) {
		lol[num] = LoLDic{};
		lol[num].check = false;
	}
	Delete_R(lol, name, num + 1);
}

void DeleteAll_R(LoLDic lol[], string pos, int num) {
	if (num >= maxData)
	{
		return;
	}
	if (lol[num].pos == pos) {
		lol[num] = LoLDic{};
		lol[num].check = false;
	}
	DeleteAll_R(lol, pos, num + 1);
}

void PrintAll_R(LoLDic lol[], int num) {
	if (num >= maxData) return;
	if (lol[num].check == true) {
		cout << lol[num].name << ' '
			<< lol[num].hp << ' '
			<< lol[num].mp << ' '
			<< lol[num].speed << ' '
			<< lol[num].range << ' '
			<< lol[num].pos << endl;
	}
	PrintAll_R(lol, num + 1);
}

void FindMaxHp_R(LoLDic lol[], int num, int& saveHp) {
	if (num >= maxData) return;

	if (lol[num].hp > saveHp) {
		saveHp = lol[num].hp;
	}
	return FindMaxHp_R(lol, num + 1, saveHp);
}

void bufferClear() {
	cin.clear();
	cin.ignore(1000, '\n');
}

int main() {
	LoLDic lol[maxData]{};
	ifstream file("testdata.txt");
	string token[dataSeg]{};
	string line{};

	char saveStr[20];
	int tokCnt{};
	int arrCnt{};
	int saveCnt{};

	while (getline(file, line)) {
		if (file.is_open()) {
			saveCnt = 0;
			tokCnt = 0;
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
			if (tokCnt < 6) continue;

			lol[arrCnt].pos = token[tokCnt - 1];
			lol[arrCnt].range = stoi(token[tokCnt - 2]);
			lol[arrCnt].speed = stoi(token[tokCnt - 3]);
			lol[arrCnt].mp = stoi(token[tokCnt - 4]);
			lol[arrCnt].hp = stoi(token[tokCnt - 5]);
			lol[arrCnt].name = "";
			for (int i = 0; i < tokCnt - 5; ++i) {
				if (i > 0) {
					lol[arrCnt].name += " ";
				}
				lol[arrCnt].name += token[i];
			}
			lol[arrCnt].check = true;
			++arrCnt;
		}
		else {
			cout << "해당하는 파일이 없습니다." << endl;
			return 0;
		}
	}
	string cmd{};
	while (true) {
		cout << "명령어를 입력하세요: ";
		cin >> cmd;
		cin.ignore();
		if (cmd == "Search") {
			bool found = false;
			string name{};
			getline(cin, name);
			Search_R(lol, name, 0, found);
			if (!found) {
				cout << "해당하는 챔피언의 이름은 없습니다." << endl;
				bufferClear();
				continue;
			}
		}
		else if (cmd == "Insert") {

			int num = Insert_R(lol, 0);
			if (num == -1) {
				cout << "삽입 불가!" << endl;
				continue;
			}

			cout << "name: ";
			getline(cin, lol[num].name);


			cout << endl << "hp: ";
			cin >> lol[num].hp;
			if (cin.fail()) {
				cout << "입력 실패!" << endl;
				bufferClear();
				continue;
			}
			if (cin.get() != '\n') {
				cout << "입력 실패!" << endl;
				bufferClear();
				continue;
			}

			cout << endl << "mp: ";
			cin >> lol[num].mp;
			if (cin.fail()) {
				cout << "입력 실패!" << endl;
				bufferClear();
				continue;
			}
			if (cin.get() != '\n') {
				cout << "입력 실패!" << endl;
				bufferClear();
				continue;
			}

			cout << endl << "speed: ";
			cin >> lol[num].speed;
			if (cin.fail()) {
				cout << "입력 실패!" << endl;
				bufferClear();
				continue;
			}
			if (cin.get() != '\n') {
				cout << "입력 실패!" << endl;
				bufferClear();
				continue;
			}

			cout << endl << "range: ";
			cin >> lol[num].range;
			if (cin.fail()) {
				cout << "입력 실패!" << endl;
				bufferClear();
				continue;
			}
			if (cin.get() != '\n') {
				cout << "입력 실패!" << endl;
				bufferClear();
				continue;
			}

			cout << endl << "position: ";
			cin >> lol[num].pos;
			if (lol[num].pos == "top" ||
				lol[num].pos == "jungle" ||
				lol[num].pos == "mid" ||
				lol[num].pos == "bottom" ||
				lol[num].pos == "support") {
				cout << "삽입 완료!" << endl;

				if (num >= arrCnt) {
					arrCnt = num + 1;
				}
				lol[num].check = true;
			}
			else {
				cout << "실패!" << endl;
			}
		}
		else if (cmd == "Delete") {
			string name{};
			getline(cin, name);
			Delete_R(lol, name, 0);

		
		}
		else if (cmd == "DeleteAll") {
			string pos{};
			cin >> pos;
			DeleteAll_R(lol, pos, 0);

		}
		else if (cmd == "PrintAll") {
			PrintAll_R(lol, 0);
		}
		else if (cmd == "FindMaxHp") {
			int saveHp = lol[0].hp;

			FindMaxHp_R(lol, 0, saveHp);

			for (int i = 0; i < arrCnt; ++i) {
				if (saveHp == lol[i].hp) {
					cout << lol[i].name << ' '
						<< lol[i].hp << ' '
						<< lol[i].mp << ' '
						<< lol[i].speed << ' '
						<< lol[i].range << ' '
						<< lol[i].pos << endl;
				}
			}
		}
		else if (cmd == "SortByHp") {
			LoLDic saveDic{};
			for (int i = 0; i < arrCnt; ++i) {
				for (int k = 0; k < arrCnt - 1; ++k) {
					if (lol[k].hp < lol[k + 1].hp) {
						saveDic = lol[k];
						lol[k] = lol[k + 1];
						lol[k + 1] = saveDic;
					}
				}
			}
			cout << "정렬완료!" << endl;
		}
		else {
			cout << "해당하는 명령어가 없습니다." << endl;
		}
	}
}