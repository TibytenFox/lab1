#pragma once
#include <cmath>

#include "Tree.hpp"
#include "Stack.hpp"

template <class T>
class Set {
public:
	using Node = typename Tree<T>::Node;

	explicit Set(std::size_t arity) : arity_(arity), tree_(arity) {}

	template <class Func>
	bool traverse(Func visitor) const {
		return tree_.traverse([&](const Node* node) {
			return visitor(node->value);
		});
	}

	bool contains(const T& value) const {
		return tree_.find(value) != nullptr;
	}

	bool insert(const T& value) {
		if (tree_.empty()) {
			tree_.set_root(value);
			return true;
		}
		if (contains(value)) return false;

		const std::size_t new_index = tree_.size();
		const std::size_t parent_index = (new_index - 1) / arity_;
		Node* parent = node_at(parent_index);

		if (tree_.add_child(parent, value)) return true;
		return false;
	}

	bool erase(const T& val) {
		Node* node = tree_.find(val);
		if (!node) return false;

		Node* repl = node_at(tree_.size() - 1);
		if (node != repl) {
			node->value = repl->value;
		} 
		tree_.remove_subtree(repl);
		return true;
	}

	Set intersection(const Set& other) const {
		Set result(arity_);
		const Set* source = this;
		const Set* lookup = &other;

		if (tree_.size() > other.tree_.size()) {
			source = &other;
			lookup = this;
		}

		source->traverse([&](const T& value) {
			if (lookup->contains(value)) result.insert(value);
			return true;
		});

		return result;
	}

	Set unite(const Set& other) const {
		Set result(arity_);

		auto add = [&](const T& value) {
			result.insert(value);
			return true;
		};

		traverse(add);
		other.traverse(add);

		return result;
	}

	Set difference(const Set& other) const {
		Set result(arity_);

		traverse([&](const T& value) {
			if (!other.contains(value)) result.insert(value);
			return true;
		});

		return result;
	}

	bool is_subset_of(const Set& other) const {
		if (tree_.size() > other.tree_.size()) return false;

		return traverse([&](const T& value) {
			return other.contains(value);
		});
	}

	bool is_equal(const Set& other) const {
		return tree_.size() == other.tree_.size() && is_subset_of(other);
	}
private:
	std::size_t arity_;
	Tree<T> tree_;

	
	Node* node_at(std::size_t index) {
		if (index >= tree_.size()) return nullptr;
		Stack<std::size_t> stack;
		std::size_t parent_index;
		std::size_t child_index;

		while (index != 0) {
			parent_index = (index - 1) / arity_;
			child_index  = (index - 1) % arity_;
			stack.push(child_index);
			index = parent_index;
		}

		Node* current = tree_.root();
		while (!stack.empty()) {
			current = current->children[stack.top()].get();
			stack.pop();
		}

		return current;
	}
};
