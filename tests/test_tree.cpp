#include "DataStructures/Tree.hpp"
#include "Test.hpp"

using T = Tree<int>;

T load(const std::string& data) {
	std::istringstream input(data);
	return T::load_fixed(input, 2);
}

std::string save(const T& tree) {
	std::ostringstream out;
	tree.save_fixed(out);
	return out.str();
}

TEST(empty_tree) {
	ASSERT_THROWS(T(0), std::invalid_argument);
	T tree(2);
	ASSERT_EQ(tree.empty(), true);
	ASSERT_EQ(tree.root(), nullptr);
	ASSERT_EQ(tree.find(1), nullptr);
	ASSERT_EQ(tree.contains_subtree(tree), true);
	ASSERT_EQ(load("").empty(), true);
	ASSERT_EQ(tree.reduce([](const int& x, const int& y){ return x+y; }, 7), 7);
	ASSERT_NO_THROW(tree.clear());
}

TEST(capacity_and_root_replacement) {
	T tree(1);
	tree.set_root(1);
	T::Node* child = tree.add_child(tree.root(), 2);
	ASSERT_EQ(child != nullptr, true);
	ASSERT_EQ(tree.add_child(tree.root(), 3), nullptr);
	tree.set_root(4);
	ASSERT_EQ(child->parent, tree.root());
	ASSERT_EQ(save(tree), "4 1 2 0");
	ASSERT_EQ(tree.size(), 2u);
}

TEST(foreign_and_null_nodes) {
	T a(1, 2), b(2, 2);
	T::Node* child = b.add_child(b.root(), 3);
	ASSERT_EQ(a.add_child(child, 4), nullptr);
	ASSERT_EQ(a.add_child(nullptr, 4), nullptr);
	a.remove_subtree(child);
	a.remove_subtree(nullptr);
	ASSERT_EQ(a.size(), 1u);
	ASSERT_EQ(b.size(), 2u);
	ASSERT_EQ(save(b), "2 1 3 0");
}

TEST(paths_and_duplicates) {
	const T tree = load("1 2 2 1 4 0 4 0");
	ASSERT_EQ(tree.find(4), tree.find_by_path("1 2 4"));
	ASSERT_EQ(tree.find_by_relative_path(tree.root(), "4"), tree.find_by_path("1 4"));
	ASSERT_EQ(tree.find_by_path("1 3"), nullptr);
	ASSERT_THROWS(tree.find_by_path(""), std::invalid_argument);
	ASSERT_THROWS(tree.find_by_path("1 x"), std::invalid_argument);
}

TEST(remove_and_reuse) {
	T tree = load("1 2 2 1 4 0 3 0");
	tree.remove_subtree(tree.find(2));
	ASSERT_EQ(tree.size(), 2u);
	ASSERT_EQ(save(tree), "1 1 3 0");
	tree.remove_subtree(tree.root());
	ASSERT_EQ(tree.empty(), true);
	tree.set_root(8);
	ASSERT_EQ(tree.size(), 1u);
}

TEST(independent_subtree) {
	T tree = load("1 1 2 1 3 0");
	T sub = tree.extract_subtree(2);
	ASSERT_EQ(save(sub), "2 1 3 0");
	ASSERT_EQ(tree.contains_subtree(sub), true);
	sub.remove_subtree(sub.find(3));
	ASSERT_EQ(tree.contains_subtree(sub), false);
	ASSERT_EQ(tree.extract_subtree(99).empty(), true);
	ASSERT_EQ(tree.contains_subtree(T(2)), true);
}

TEST(map_reduce_and_early_stop) {
	T tree = load("1 2 2 0 3 0");
	T mapped = tree.map([](const int& x){ return -x; });
	ASSERT_EQ(save(mapped), "-1 2 -2 0 -3 0");
	ASSERT_EQ(tree.reduce([](const int& x, const int& y){ return x+y; }, 10), 16);
	int visits = 0;
	ASSERT_EQ(tree.traverse([&](const T::Node* node) {
		ASSERT_EQ(node, visits == 0 ? tree.root() : tree.root()->children[0].get());
		return ++visits < 2;
	}), false);
	ASSERT_EQ(visits, 2);
}

TEST(serialization) {
	const std::string data = "-1 2 2 1 4 0 3 0";
	T tree = load(data);
	ASSERT_EQ(save(tree), data);
	const std::string format = "(2)К[1]";
	ASSERT_EQ(save(T::load_formatted(tree.save_formatted(format), 2, format)), data);
}

TEST(invalid_input) {
	ASSERT_THROWS(load("1 3"), std::invalid_argument);
	ASSERT_THROWS(load("1 1"), std::invalid_argument);
	ASSERT_THROWS(load("1 0 extra"), std::invalid_argument);
	ASSERT_THROWS(T(2).save_formatted("K(1)(1)"), std::invalid_argument);
	ASSERT_THROWS(T::load_formatted("bad", 2, "K(1)(2)"), std::invalid_argument);
}

TEST(output) {
	T tree = load("1 2 2 1 4 0 3 0");
	std::ostringstream out;
	tree.print_tree(out);
	ASSERT_EQ(out.str(), "1\n├── 2\n│   └── 4\n└── 3\n");
	ASSERT_EQ(tree.save_parent_pairs(), "(1, 0) \"1\"\n(2, 1) \"2\"\n(3, 2) \"4\"\n(4, 1) \"3\"\n");
}

TEST(deep_chain_and_move) {
	std::ostringstream data;
	for (int i = 0; i < 10000; ++i) data << i << " 1 ";
	data << "10000 0";
	T source = load(data.str());
	T target(7, 2);
	target = std::move(source);
	ASSERT_EQ(source.empty(), true);
	ASSERT_EQ(target.size(), 10001u);
	ASSERT_EQ(save(target), data.str());
	target.clear();
	ASSERT_EQ(target.empty(), true);
}

int main() {
	std::cout << "Passed: " << tests_passed << ", failed: " << tests_failed << '\n';
	return tests_failed != 0;
}
