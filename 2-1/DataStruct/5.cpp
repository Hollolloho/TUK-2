#include <iostream>
#include<windows.h>

void printStars(int num) {
	for (int i = 0; i < num; ++i) {
		std::cout << "*";
		Sleep(1000);
	}
}

int main() {
	int cnt{};
	int command{};

	std::cout << "How mane stars?: ";
	std::cin >> command;
	std::cin.ignore();

	while (cnt < command + 1) {
		printStars(cnt);
		std::cout << std::endl;
		++cnt;
	}
}