#include "Menu.hpp"
#include "DataStructures/Tree.hpp"
#include <climits>

using namespace menu;
using IntTree = Tree<int>;
using Node = IntTree::Node;

void show(const Node* node) {
	if (!node) {
		std::cout << "Узел не найден\n";
		return;
	}
	std::cout << "Узел " << node->value << ", детей " << node->count;
	for (std::size_t i = 0; i < node->count; ++i)
		std::cout << "  " << node->children[i]->value;
	std::cout << '\n';
}

Node* select_node(IntTree& tree) {
	Node* node = tree.find_by_path(line("Путь от корня по значениям через пробел: "));
	if (!node) throw std::invalid_argument("Узел не найден");
	return node;
}

int checked(long long value) {
	if (value < INT_MIN || value > INT_MAX)
		throw std::overflow_error("Результат выходит за пределы int");
	return static_cast<int>(value);
}

std::string format() {
	return line("Формат с K и всеми номерами детей, например K(1)[2]: ");
}

void run(int command, IntTree& a, IntTree& b, int k) {
	switch (command) {
		case 2: a.set_root(number("Значение корня: ")); break;
		case 3: {
			Node* parent = select_node(a);
			if (!a.add_child(parent, number("Значение ребёнка: ")))
				std::cout << "Нет места для ребёнка\n";
			break;
		}
		case 4: a.remove_subtree(select_node(a)); break;
		case 5: show(a.find(number("Значение: "))); break;
		case 6: show(select_node(a)); break;
		case 7: {
			Node* start = select_node(a);
			show(a.find_by_relative_path(start, line("Путь без начального узла: ")));
			break;
		}
		case 8:
			std::cout << "Размер: " << a.size() << "\nПустое? ";
			answer(a.empty());
			if (a.root()) show(a.root());
			break;
		case 9:
			a.traverse([](const Node* node) {
				std::cout << node->value << ' ';
				return true;
			});
			std::cout << '\n';
			break;
		case 10: {
			int x = number("Значение корня поддерева (первое совпадение): ");
			if (!a.find(x)) throw std::invalid_argument("Узел не найден");
			b = a.extract_subtree(x);
			break;
		}
		case 11: answer(a.contains_subtree(b)); break;
		case 12:
			b = a.map([](const int& x) { return checked(2LL * x); });
			break;
		case 13: {
			int init = number("Начальная сумма: ");
			int sum = a.reduce([](const int& x, const int& y) {
				return checked(0LL + x + y);
			}, init);
			std::cout << "Сумма: " << sum << '\n';
			break;
		}
		case 14: a.save_fixed(std::cout); std::cout << '\n'; break;
		case 15: {
			std::istringstream input(line("Значение и число детей в порядке DFS, например 1 1 2 0: "));
			a = IntTree::load_fixed(input, k);
			break;
		}
		case 16: std::cout << a.save_formatted(format()) << '\n'; break;
		case 17: {
			std::string pattern = format();
			a = IntTree::load_formatted(line("Строка дерева: "), k, pattern);
			break;
		}
		case 18: std::cout << a.save_parent_pairs(); break;
		case 19: a.clear(); break;
		case 20: a.print_tree(); break;
		case 21: {
			IntTree tree(k);
			Node* nodes[10];
			nodes[0] = tree.set_root(random_number());
			for (int i = 1; i < 10; ++i) {
				Node* parent = nodes[(i - 1) / k];
				nodes[i] = tree.add_child(parent, random_number());
			}
			a = std::move(tree);
			a.print_tree();
			break;
		}
		default: std::cout << "Нет такого пункта\n";
	}
}

int main() try {
	const int k = arity();
	IntTree trees[] = {IntTree(k), IntTree(k)};
	int active = 0;
	while (true) {
		std::cout << "\nX (активное) = " << "AB"[active] << ", Y = " << "BA"[active]
			<< " | Размер A: " << trees[0].size() << ", B: " << trees[1].size()
			<< "\n1. Сменить активное дерево"
			   "\n2. Задать корень X"
			   "\n3. Добавить ребёнка"
			   "\n4. Удалить поддерево"
			   "\n5. Найти по значению"
			   "\n6. Найти по абсолютному пути"
			   "\n7. Найти по относительному пути"
			   "\n8. Показать размер, пустоту и корень"
			   "\n9. Обойти X в глубину"
			   "\n10. Извлечь поддерево X с заменой Y"
			   "\n11. Содержит ли X поддерево Y?"
			   "\n12. Map: удвоить значения X и записать результат вместо Y"
			   "\n13. Reduce: сумма значений X"
			   "\n14. Вывести X в фиксированном формате"
			   "\n15. Заменить X из строки фиксированного формата"
			   "\n16. Вывести X в заданном формате"
			   "\n17. Заменить X из строки заданного формата"
			   "\n18. Показать пары (номер узла, номер родителя) и значения"
			   "\n19. Очистить X"
			   "\n20. Показать дерево X графически"
			   "\n21. Заменить X деревом из 10 случайных чисел (1–100)"
			   "\n0. Выход\n";
		int command = number("Действие: ");
		if (command == 0) return 0;
		if (command == 1) {
			active = 1 - active;
			continue;
		}
		try {
			run(command, trees[active], trees[1 - active], k);
		} catch (const std::exception& e) {
			std::cout << "Ошибка: " << e.what() << '\n';
		}
	}
} catch (End&) { return 0; }
