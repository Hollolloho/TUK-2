#include <iostream>
#include <windows.h>

void printAstars() {
	std::cout << "*";
}

int main() {
	
	int cnt{};
	int command{};

	std::cout << "How many stars?: ";
	std::cin >> command;
	std::cin.ignore();

	while (cnt < command+1) {
		for (int i = 0; i < cnt; ++i) {
			printAstars();
			Sleep(1000);
		}
		std::cout << std::endl;
		++cnt;
	}


}