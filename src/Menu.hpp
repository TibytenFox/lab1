#pragma once
#include <iostream>
#include <sstream>
#include <string>

namespace menu {
struct End {};

inline std::string line(const char* prompt) {
	std::cout << prompt;
	std::string s;
	if (!std::getline(std::cin, s)) throw End{};
	return s;
}

inline int number(const char* prompt) {
	while (true) {
		std::istringstream input(line(prompt));
		int value;
		char extra;
		if ((input >> value) && !(input >> extra)) return value;
		std::cout << "Введите одно целое число.\n";
	}
}

inline int arity() {
	while (true) {
		int k = number("Максимальное число детей узла: ");
		if (k > 0) return k;
		std::cout << "Нужно положительное число.\n";
	}
}

inline void answer(bool value) {
	std::cout << (value ? "Да\n" : "Нет\n");
}
}
