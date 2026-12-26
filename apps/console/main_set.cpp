#include "Menu.hpp"
#include "DataStructures/Set.hpp"

using namespace menu;

void print(const Set<int>& set) {
	std::cout << "{";
	bool first = true;
	set.traverse([&](const int& x) {
		if (!first) std::cout << ", ";
		std::cout << x;
		first = false;
		return true;
	});
	std::cout << "}\n";
}

int main() try {
	const int k = arity();
	Set<int> sets[] = {Set<int>(k), Set<int>(k)};
	int active = 0;
	while (true) {
		Set<int>& a = sets[active];
		const Set<int>& b = sets[1 - active];
		std::cout << "\nA = ";
		print(sets[0]);
		std::cout << "B = ";
		print(sets[1]);
		std::cout << "X (активное) = " << "AB"[active] << ", Y = " << "BA"[active]
			<< "\n1. Сменить активное множество"
			   "\n2. Добавить элемент в X"
			   "\n3. Удалить элемент из X"
			   "\n4. Принадлежит ли элемент X?"
			   "\n5. Пересечение X и Y"
			   "\n6. Объединение X и Y"
			   "\n7. Разность X минус Y"
			   "\n8. Является ли X подмножеством Y?"
			   "\n9. Равны ли X и Y?"
			   "\n10. Очистить X"
			   "\n11. Заменить X множеством из 10 случайных чисел (1–100)"
			   "\n0. Выход\n";
		try {
			switch (number("Действие: ")) {
				case 0: return 0;
				case 1: active = 1 - active; break;
				case 2:
					std::cout << (a.insert(number("Значение: ")) ? "Добавлено\n" : "Уже есть\n");
					break;
				case 3:
					std::cout << (a.erase(number("Значение: ")) ? "Удалено\n" : "Не найдено\n");
					break;
				case 4: answer(a.contains(number("Значение: "))); break;
				case 5: print(a.intersection(b)); break;
				case 6: print(a.unite(b)); break;
				case 7: print(a.difference(b)); break;
				case 8: answer(a.is_subset_of(b)); break;
				case 9: answer(a.is_equal(b)); break;
				case 10: a = Set<int>(k); break;
				case 11: {
					Set<int> result(k);
					int inserted = 0;
					while (inserted < 10) {
						if (result.insert(random_number())) ++inserted;
					}
					a = std::move(result);
					break;
				}
				default: std::cout << "Нет такого пункта\n";
			}
		} catch (const std::exception& e) {
			std::cout << "Ошибка: " << e.what() << '\n';
		}
	}
} catch (End&) { return 0; }
