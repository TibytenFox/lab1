#include "DataStructures/Set.hpp"
#include "Test.hpp"
#include <climits>

using S = Set<int>;

int count(const S& set) {
	int total = 0;
	set.traverse([&](int){
		++total;
		return true;
	});
	return total;
}

TEST(empty_sets) {
	ASSERT_THROWS(S(0), std::invalid_argument);
	S a(1), b(3);
	ASSERT_EQ(a.contains(0), false);
	ASSERT_EQ(a.erase(0), false);
	ASSERT_EQ(a.is_equal(b), true);
	ASSERT_EQ(a.is_subset_of(b), true);
	b.insert(1);
	ASSERT_EQ(a.is_subset_of(b), true);
	ASSERT_EQ(b.is_subset_of(a), false);
	ASSERT_EQ(count(a.intersection(b)), 0);
	ASSERT_EQ(a.unite(b).is_equal(b), true);
	ASSERT_EQ(b.difference(a).is_equal(b), true);
}

TEST(duplicates_and_limits) {
	S a(1);
	ASSERT_EQ(a.insert(INT_MIN), true);
	ASSERT_EQ(a.insert(INT_MIN), false);
	a.insert(INT_MAX);
	a.insert(0);
	ASSERT_EQ(count(a), 3);
	ASSERT_EQ(a.contains(INT_MIN), true);
	ASSERT_EQ(a.contains(INT_MAX), true);
}

TEST(single_element) {
	S a(2);
	a.insert(-1);
	ASSERT_EQ(a.erase(-1), true);
	ASSERT_EQ(a.erase(-1), false);
	ASSERT_EQ(count(a), 0);
	ASSERT_EQ(a.insert(-1), true);
}

TEST(erase_root_middle_and_last) {
	S a(3);
	for (int i = 0; i < 16; ++i) a.insert(i);
	ASSERT_EQ(a.erase(0), true);
	ASSERT_EQ(a.erase(2), true);
	ASSERT_EQ(a.erase(13), true);
	ASSERT_EQ(a.insert(20), true);
	ASSERT_EQ(count(a), 14);
	for (int i = 0; i < 16; ++i) {
		ASSERT_EQ(a.contains(i), i != 0 && i != 2 && i != 13);
	}
	ASSERT_EQ(a.contains(20), true);
}

TEST(partial_overlap) {
	S a(2), b(3);
	a.insert(1);
	a.insert(2);
	b.insert(2);
	b.insert(3);
	S common = a.intersection(b);
	ASSERT_EQ(count(common), 1);
	ASSERT_EQ(common.contains(2), true);
	S combined = a.unite(b);
	ASSERT_EQ(count(combined), 3);
	ASSERT_EQ(a.is_subset_of(combined), true);
	ASSERT_EQ(b.is_subset_of(combined), true);
	S only = a.difference(b);
	ASSERT_EQ(count(only), 1);
	ASSERT_EQ(only.contains(1), true);
	ASSERT_EQ(b.difference(a).contains(3), true);
	ASSERT_EQ(a.is_equal(b), false);
	ASSERT_EQ(count(a), 2);
	ASSERT_EQ(count(b), 2);
}

TEST(disjoint_and_self) {
	S a(2), b(2);
	a.insert(1);
	b.insert(2);
	b.insert(3);
	ASSERT_EQ(count(b.intersection(a)), 0);
	ASSERT_EQ(a.difference(b).is_equal(a), true);
	ASSERT_EQ(count(a.difference(a)), 0);
	ASSERT_EQ(a.intersection(a).is_equal(a), true);
	ASSERT_EQ(a.unite(a).is_equal(a), true);
}

TEST(order_and_arity) {
	S a(1), b(4);
	for (int i = 0; i < 10; ++i) {
		a.insert(i);
		b.insert(9-i);
	}
	ASSERT_EQ(a.is_equal(b), true);
	b.erase(4);
	ASSERT_EQ(b.is_subset_of(a), true);
	ASSERT_EQ(a.is_subset_of(b), false);
	int visits = 0;
	ASSERT_EQ(a.traverse([&](int){ ++visits; return false; }), false);
	ASSERT_EQ(visits, 1);
}

TEST(string_values) {
	Set<std::string> words(2);
	ASSERT_EQ(words.insert(""), true);
	ASSERT_EQ(words.insert("два слова"), true);
	ASSERT_EQ(words.erase(""), true);
	ASSERT_EQ(words.contains("два слова"), true);
}

int main() {
	std::cout << "Passed: " << tests_passed << ", failed: " << tests_failed << '\n';
	return tests_failed != 0;
}
