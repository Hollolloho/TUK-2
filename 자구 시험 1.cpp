#include <iostream>
#include <windows.h>


int main() {

	int cnt = 1;

	while (cnt < 5) {
		for (int i = 0; i < cnt; ++i) {
			std::cout << "*";
			Sleep(1000);
		}
		std::cout << std::endl;
		++cnt;
	}
}