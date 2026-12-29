#include <iostream>
#include <string>
#include <fstream>
#include <sstream>

const int maxSize = 182;
const int dataSeg = 7;

struct LoLDic {
    std::string name;
    int hp;
    int mp;
    int speed;
    int range;
    std::string position;
};

int toInt(const std::string& str) {
    int num{};
    for (int i = 0; i < str.size(); ++i) {
        num = num * 10 + (str[i] - '0');
    }
    return num;
}



void inputData(LoLDic lol[], int& arrCnt) {
    std::ifstream file("testdata.txt");
    std::string line;
    std::string token[dataSeg];

    int saveCnt{};
    int currentCnt{};
    int tokCnt{};
    char saveStr[20]{};

    if (file.is_open()) {
        while (std::getline(file, line)) {
            tokCnt = 0;
            saveCnt = 0;
            memset(saveStr, 0, sizeof(saveStr));
            for (int i = 0; i < line.size(); ++i) {
                if (!isspace(line[i])) {
                    saveStr[saveCnt] = line[i];
                    ++saveCnt;
                }
                else if (saveCnt > 0)
                {
                    token[tokCnt] = saveStr;
                    ++tokCnt;
                    memset(saveStr, 0, sizeof(saveStr));
                    saveCnt = 0;
                }
            }
            if (saveCnt > 0) {
                token[tokCnt] = saveStr;
                ++tokCnt;
            }
            if (tokCnt < 6) continue;
            lol[arrCnt].position = token[tokCnt - 1];
            lol[arrCnt].range = toInt(token[tokCnt - 2]);
            lol[arrCnt].speed = toInt(token[tokCnt - 3]);
            lol[arrCnt].mp = toInt(token[tokCnt - 4]);
            lol[arrCnt].hp = toInt(token[tokCnt - 5]);
            lol[arrCnt].name = "";
            for (int i = 0; i < tokCnt - 5; ++i) {
                if (i > 0)
                    lol[arrCnt].name += ' ';
                lol[arrCnt].name += token[i];
            }
            ++arrCnt;
        }
    }
    else {
        std::cout << "실패하였습니다.";
    }
}

void searchChmp(LoLDic lol[], std::string chmpName) {
    for (int i = 0; i < dataSeg; ++i) {
        if (chmpName == lol[i].name) {
            std::cout << lol[i].name << ' '
                << lol[i].hp << ' '
                << lol[i].mp << ' '
                << lol[i].speed << ' '
                << lol[i].range << ' '
                << lol[i].position << '\n';
        }
    }
}

void insertChmp(LoLDic lol[]) {

}


void printAll(LoLDic lol[], int num) {
    for (int i = 0; i < num; ++i) {
        std::cout << lol[i].name << ' '
            << lol[i].hp << ' '
            << lol[i].mp << ' '
            << lol[i].speed << ' '
            << lol[i].range << ' '
            << lol[i].position << '\n';
    }
}




int main() {
    LoLDic lol[maxSize];
    std::string cmd{};
    std::string chmpName{};
    int arrCnt{};
    int currentCnt{};
    inputData(lol, arrCnt);
    
    currentCnt = arrCnt;

    std::cout << "명령어를 입력하세요: ";
    std::getline(std::cin, cmd);

    if (cmd == "search") {
        std::cout << std::endl << "챔피언의 이름을 입력하세요: ";
        std::getline(std::cin, chmpName);
        searchChmp(lol, chmpName);
    }
    else if (cmd == "insert") {
        std::string name{};
        int hp = 0, mp = 0;
        int speed = 0;
        int range = 0;
        std::string position;
        std::cout << std::endl << "이름: ";
        std::getline(std::cin, name);
        std::cout << std::endl << "hp: ";
        std::cin >> hp;
        std::cout << std::endl << "mp: ";
        std::cin >> mp;
        std::cout << std::endl << "speed: ";
        std::cin >> speed;
        std::cout << std::endl << "range: ";
        std::cin >> range;
        std::cout << std::endl << "position: ";
        std::getline(std::cin, position);

        lol[arrCnt + 1].name = name;
        lol[arrCnt + 1].hp = hp;
        lol[arrCnt + 1].mp = mp;


    }
    else if (cmd == "printAll") {
         printAll(lol, arrCnt);
    }


}