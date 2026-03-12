#include <iostream>
#include <windows.h>

void printStars(int num) {	
	if (num == 0)return;

	printStars(num - 1); 

	for (int i = 0; i <  num; ++i) {
		std::cout << "*";
		Sleep(1000);
	}
	std::cout << std::endl;

}


int main() {
	int command{};

	std::cout << "how many stars?: ";
	std::cin >> command;
	std::cin.ignore();

	printStars(command);
	

}