#include <iostream>
#include <windows.h>


int main() {

	int cnt{};
	int command{};

	std::cout << "몇 줄을 출력하시겠습니까?: ";
	std::cin >> command;
	

	while (cnt < command + 1) {
		for (int i = 0; i < cnt; ++i) {
			std::cout << i+1;
			Sleep(1000);
		}
		std::cout << std::endl;
		++cnt;
	}
}