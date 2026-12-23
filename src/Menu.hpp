#pragma once
#include <iostream>
#include <random>
#include <sstream>
#include <string>

namespace menu {
struct End {};

inline int random_number() {
	static std::mt19937 generator(std::random_device{}());
	return std::uniform_int_distribution<int>(1, 100)(generator);
}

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
