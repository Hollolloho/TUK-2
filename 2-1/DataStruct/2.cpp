#include <iostream>
#include <windows.h>


int main() {

	int command{};
	int cnt{};
	std::cout << "몇줄을 만드시겠습니까? ";
	std::cin >> command;
	std::cout << std::endl;

	while (cnt < command + 1) {
		for (int i = 0; i < cnt; ++i) {
			std::cout << "*";
			Sleep(1000);
		}
		std::cout << std::endl;
		++cnt;
	}
}