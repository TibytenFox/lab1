#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

#include "src/FileSystem/VirtualFileSystem.hpp"

namespace {
std::string current_path(const VirtualFileSystem& fs) {
	std::string path;
	for (const VirtualFileSystem::Node* node = fs.current_directory();
	     node->parent; node = node->parent) {
		path = "/" + node->value.name + path;
	}
	return path.empty() ? "/" : path;
}

std::string absolute_path(const std::string& path, const std::string& cwd) {
	if (path.empty()) return {};

	std::string result = path.front() == '/' ? "/" : cwd;
	std::istringstream parts(path);
	std::string name;
	while (std::getline(parts, name, '/')) {
		if (name.empty() || name == ".") continue;

		if (name == "..") {
			const std::size_t slash = result.find_last_of('/');
			result.resize(slash == 0 ? 1 : slash);
		} else {
			if (result != "/") result += '/';
			result += name;
		}
	}
	return result;
}

void print_help() {
	std::cout
		<< "pwd                            показать текущий каталог\n"
		<< "ls [путь]                      показать содержимое каталога\n"
		<< "cd [путь]                      сменить каталог, без пути перейти в /\n"
		<< "mkdir <путь>                   создать каталог\n"
		<< "attach <физический> <вирт.>     подключить существующий файл\n"
		<< "rm <путь>                      удалить виртуальную запись с потомками\n"
		<< "rename <путь> <новое имя>       переименовать виртуальную запись\n"
		<< "mv <откуда> <каталог>          перенести запись в каталог\n"
		<< "find <имя>                     найти файлы по точному имени во всей VFS\n"
		<< "stat <путь>                    показать тип записи и путь к исходному файлу\n"
		<< "help                           показать команды\n"
		<< "exit                           выйти\n"
		<< "Пути и имена с пробелами заключай в двойные кавычки.\n";
}

void print_listing(VirtualFileSystem& fs, const std::string& path) {
	const auto listing = fs.list_directory(path);
	if (!listing) {
		std::cerr << "ls: каталог недоступен\n";
		return;
	}

	for (std::size_t i = 0; i < listing->count; ++i) {
		const FileSystemEntry& entry = listing->entries[i];
		std::cout << entry.name;
		if (entry.type == EntryType::Directory) std::cout << '/';
		std::cout << '\n';
	}
}

void print_entry(VirtualFileSystem& fs, const std::string& path) {
	const VirtualFileSystem::Node* node = fs.find_by_path(path);
	if (!node) {
		std::cerr << "stat: запись не найдена\n";
		return;
	}

	std::cout << path;
	if (node->value.type == EntryType::Directory) {
		std::cout << " — каталог\n";
	} else {
		std::cout << " — файл, источник " << std::quoted(node->value.physical_path) << '\n';
	}
}

void print_matches(const VirtualFileSystem& fs, const std::string& name) {
	const auto matches = fs.find_all(name);
	if (matches.count == 0) {
		std::cout << "Файлы не найдены\n";
		return;
	}

	for (std::size_t i = 0; i < matches.count; ++i) {
		std::cout << matches.entries[i].name << '\n';
	}
}
}

int main() {
	VirtualFileSystem fs(64);
	std::cout << "Виртуальная файловая система. Введи help для списка команд.\n";

	std::string line;
	while (true) {
		const std::string cwd = current_path(fs);
		std::cout << "vfs:" << cwd << "$ " << std::flush;
		if (!std::getline(std::cin, line)) break;

		std::istringstream input(line);
		std::string command;
		if (!(input >> command)) continue;

		std::string arguments[2];
		std::size_t count = 0;
		while (count < 2 && !input.eof() && (input >> std::ws) && !input.eof()) {
			if (!(input >> std::quoted(arguments[count]))) break;
			++count;
		}
		if (!input.eof() && !input.fail()) input >> std::ws;
		if (input.fail() || !input.eof()) {
			std::cerr << "Некорректные аргументы. Введи help для списка команд.\n";
			continue;
		}

		if (command == "exit" && count == 0) break;
		if (command == "help" && count == 0) {
			print_help();
			continue;
		}
		if (command == "pwd" && count == 0) {
			std::cout << cwd << '\n';
			continue;
		}
		if (command == "find" && count == 1) {
			print_matches(fs, arguments[0]);
			continue;
		}

		const std::string path = absolute_path(arguments[0], cwd);
		bool success;
		if (command == "ls" && count <= 1) {
			print_listing(fs, count == 0 ? cwd : path);
			continue;
		} else if (command == "stat" && count == 1) {
			print_entry(fs, path);
			continue;
		} else if (command == "cd" && count <= 1) {
			success = fs.change_directory(count == 0 ? "/" : path);
		} else if (command == "mkdir" && count == 1) {
			success = fs.create_directory(path) != nullptr;
		} else if (command == "attach" && count == 2) {
			success = fs.attach_file(arguments[0], absolute_path(arguments[1], cwd)) != nullptr;
		} else if (command == "rm" && count == 1) {
			success = fs.remove(path);
		} else if (command == "rename" && count == 2) {
			success = fs.rename(path, arguments[1]);
		} else if (command == "mv" && count == 2) {
			success = fs.move(path, absolute_path(arguments[1], cwd));
		} else {
			std::cerr << "Неизвестная команда или неверное число аргументов. Введи help.\n";
			continue;
		}

		if (!success) std::cerr << command << ": операция не выполнена\n";
	}
}
