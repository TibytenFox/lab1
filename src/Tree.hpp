#pragma once
#include <iostream>
#include <iomanip>
#include <limits>
#include <memory>
#include <type_traits>
#include <stdexcept>
#include <utility>
#include <sstream>
#include <string>

#include "Stack.hpp"


template <class T>
class Tree {
public:
	struct Node {
			T value;
			std::unique_ptr<std::unique_ptr<Node>[]> children;
			Node* parent;
			std::size_t count;

			Node(const T& val, std::size_t arity, Node* parent_node = nullptr) 
				: value(val)
				, children(std::make_unique<std::unique_ptr<Node>[]>(arity))
				, parent(parent_node)
				, count(0) {}
		};

public:
	explicit Tree(std::size_t arity) : arity_(arity), root_(nullptr), size_(0) {
		if (arity == 0) throw std::invalid_argument("Arity must be greater than 0");
	}

	Tree(const T& val, std::size_t arity) : arity_(arity), root_(std::make_unique<Node>(val, arity)), size_(1) {
		if (arity == 0) throw std::invalid_argument("Arity must be greater than 0");
	}

	~Tree() {
		clear();
	}

	Tree(Tree&&other) noexcept 
		: arity_(other.arity_)
		, root_(std::move(other.root_))
		, size_(other.size_) {
		other.size_ = 0;
	}

	Tree& operator=(Tree&&other) noexcept {
		if (this != &other) {
			clear();
			arity_ = other.arity_;
			root_ = std::move(other.root_);
			size_ = other.size_;
			other.size_ = 0;
		}
		return *this;
	}

	Node* set_root(const T& val) {
		std::unique_ptr<Node> new_root = std::make_unique<Node>(val, arity_);
		if (root_) {
			for (std::size_t ind = 0; ind < root_->count; ++ind) {
				root_->children[ind]->parent = new_root.get();
				new_root->children[ind] = std::move(root_->children[ind]);
			}
			new_root->count = root_->count;
		} else {
			++size_;
		}
		root_ = std::move(new_root);
		return root_.get();
	}

	Node* add_child(Node* parent, const T& val) {
		if (!is_belong(parent)) return nullptr;
		return add_child_impl(parent, val);
	}

	Node* find(const T& val) {
		return find_impl<Node>(root_.get(), val);
	}
	const Node* find(const T& val) const {
		return find_impl<const Node>(root_.get(), val);
	}

	// Значения узлов разделяются пробельными символами
	// Абсолютные пути начинаются от корневого значения
	// TODO: спросить, какое поведение должно быть у программы, если одинаковые узлы есть
	Node* find_by_path(const std::string& path) {
		return walk_path_impl<Node>(root_.get(), path, true);
	}

	const Node* find_by_path(const std::string& path) const {
		return walk_path_impl<const Node>(root_.get(), path, true);
	}

	Node* find_by_relative_path(Node* start_node, const std::string& path) {
		return walk_path_impl<Node>(start_node, path, false);
	}

	const Node* find_by_relative_path(const Node* start_node, const std::string& path) const {
		return walk_path_impl<const Node>(start_node, path, false);
	}

	bool contains_subtree(const Tree& sub) const {
		if (sub.empty()) return true;
		if (empty() || size_ < sub.size_) return false;

		bool found = false;
		traverse_dfs(root_.get(), [&](const Node* curr) {
			if (curr->value == sub.root()->value && is_same_subtree(curr, sub.root())) {
				found = true;
				return false; // поиск завершён
			}
			return true; // поиск продолжается
		});
		return found;
	}

	void remove_subtree(Node* node) {
		if (node == nullptr) return;
		if (node == root_.get()) {
			clear();
			return;
		}
		if (!is_belong(node)) return; 
		if (node->parent) {
			size_ -= count_subtree(node);
			Node* parent = node->parent;
			std::unique_ptr<Node> to_delete;

			for (std::size_t i = 0; i < parent->count; ++i) {
				if (parent->children[i].get() == node) {
					to_delete = std::move(parent->children[i]);
					for (std::size_t j = i; j < parent->count - 1; ++j) {
						parent->children[j] = std::move(parent->children[j + 1]);
					}
					--parent->count;
					break;
				}
			}
			destroy_subtree(std::move(to_delete));
		}
	}

	bool move_subtree(Node* node, Node* new_parent) {
		if (node == nullptr) return false;
		if (!is_belong(node) || !is_belong(new_parent)) return false;
		if (node == root_.get()) return false;
		for (Node* current = new_parent; current != nullptr; current = current->parent) {
			if (current == node) return false;
		}
		if (node->parent == new_parent) return true;
		if (new_parent->count == arity_) return false;

		Node* parent = node->parent;
		std::unique_ptr<Node> ptr;
		for (std::size_t i = 0; i < parent->count; ++i) {
			if (parent->children[i].get() == node) {
				ptr = std::move(parent->children[i]);
				for (std::size_t j = i; j < parent->count - 1; ++j) {
					parent->children[j] = std::move(parent->children[j + 1]);
				}
				--parent->count;
				break;
			}
		}
		if (!ptr) return false;
		new_parent->children[new_parent->count++] = std::move(ptr);
		node->parent = new_parent;
		return true;
	}

	using ReduceFunc = T (*)(const T&, const T&);
	T reduce(ReduceFunc f, T init) const {
		T res = init;
		traverse_dfs(root_.get(), [&](const Node* curr) {
			res = f(curr->value, res);
			return true;
		});
		return res;	
	}

	void save_fixed(std::ostream& out) const {
		if (!root_) return;
		bool first = true;

		traverse_dfs(root_.get(), [&](const Node* curr) {
			if (!first) out << ' ';
			first = false;
			out << curr->value << ' ' << curr->count;
			return true;
		});
	}

	static Tree load_fixed(std::istream& in, std::size_t arity) {
		Tree res(arity);
		T val{};
		std::size_t cnt = 0;

		if (!in.eof()) in >> std::ws;
		if (in.fail()) throw std::invalid_argument("Invalid input stream");
		if (in.eof()) return res;

		if (!(in >> val)) {
			throw std::invalid_argument("Invalid root value in stream");
		}
		if (!(in >> cnt) || cnt > arity) {
			throw std::invalid_argument("Invalid root children count in stream");
		}

		res.set_root(val);
		Stack<Pair<Node*, std::size_t>> st;
		if (cnt > 0) {
			st.push(Pair(res.root(), cnt));
		}

		while (!st.empty()) {
			if (!(in >> val)) {
				throw std::invalid_argument("Expected a valid child value in input stream");
			}
			if (!(in >> cnt) || cnt > arity) {
				throw std::invalid_argument("Invalid children count in input stream");
			}

			Node* parent = st.top().first;
			Node* child = res.add_child_impl(parent, val);
			--st.top().second;

			if (st.top().second == 0) {
				st.pop();
			}
			if (cnt > 0) {
				st.push(Pair(child, cnt));
			}
		}

		if (!in.eof()) in >> std::ws;
		if (in.fail() || !in.eof()) {
			throw std::invalid_argument("Extra data or invalid input stream");
		}

		return res;
	}

	std::string save_formatted(const std::string& format) const {
		const std::unique_ptr<FormatPart[]> parts = parse_format(format, arity_);
		std::ostringstream out;
		Stack<FormatFrame<const Node>> frames;
		if (root_) frames.push({root_.get(), 0, 0});

		while (!frames.empty()) {
			FormatFrame<const Node>& frame = frames.top();
			if (frame.next > arity_) {
				if (frame.close) out.put(frame.close);
				frames.pop();
				continue;
			}

			const FormatPart& part = parts[frame.next++];
			if (part.slot == arity_) {
				const std::string payload = encode_value(frame.node->value);
				out << payload.size() << ':' << payload;
				continue;
			}

			out.put(part.open);
			if (part.slot < frame.node->count) {
				out.put('1');
				frames.push({
					frame.node->children[part.slot].get(), 0, part.close
				});
			} else {
				out.put(part.close);
			}
		}

		return out.str();
	}

	static Tree load_formatted(const std::string& data, std::size_t arity, const std::string& format) {
		Tree tree(arity);
		const std::unique_ptr<FormatPart[]> parts = parse_format(format, arity);
		if (data.empty()) return tree;

		std::istringstream in(data);
		Stack<FormatFrame<Node>> frames;
		frames.push({tree.set_root(T{}), 0, 0});

		while (!frames.empty()) {
			FormatFrame<Node>& frame = frames.top();
			if (frame.next > arity) {
				for (std::size_t i = 0; i < frame.node->count; ++i) {
					if (!frame.node->children[i]) {
						throw std::invalid_argument("Child slots must be contiguous");
					}
				}

				if (frame.close) expect(in, frame.close);
				frames.pop();
				continue;
			}

			const FormatPart& part = parts[frame.next++];
			if (part.slot == arity) {
				decode_value(in, frame.node->value, data.size());
				continue;
			}

			expect(in, part.open);
			if (in.peek() == part.close) {
				in.get();
				continue;
			}

			expect(in, '1');
			std::unique_ptr<Node>& child = frame.node->children[part.slot];
			child = std::make_unique<Node>(T{}, arity, frame.node);
			if (frame.node->count <= part.slot) {
				frame.node->count = part.slot + 1;
			}
			++tree.size_;
			frames.push({child.get(), 0, part.close});
		}

		if (in.peek() != std::char_traits<char>::eof()) {
			throw std::invalid_argument("Extra data after tree");
		}
		return tree;
	}

	void print_tree(std::ostream& out = std::cout) const {
		if (!root_) {
			out << "(пустое дерево)\n";
			return;
		}

		struct Frame {
			const Node* node;
			std::size_t next_child;
			std::size_t indent;
		};

		Stack<Frame> stack;
		std::string prefix;
		out << root_->value << '\n';
		stack.push({root_.get(), 0, 0});

		while (!stack.empty()) {
			Frame frame = stack.top();
			stack.pop();
			prefix.resize(frame.indent);
			if (frame.next_child == frame.node->count) continue;

			const Node* child = frame.node->children[frame.next_child].get();
			++frame.next_child;
			const bool last = frame.next_child == frame.node->count;
			out << prefix << (last ? "└── " : "├── ") << child->value << '\n';

			stack.push(frame);
			if (child->count > 0) {
				prefix += last ? "    " : "│   ";
				stack.push({child, 0, prefix.size()});
			}
		}
	}

	std::string save_parent_pairs() const {
		std::ostringstream out;
		Stack<Pair<const Node*, std::size_t>> pending;
		if (root_) pending.push({root_.get(), 0});

		std::size_t id = 0;
		while (!pending.empty()) {
			auto [node, parent_id] = pending.top();
			pending.pop();

			out << '(' << ++id << ", " << parent_id << ") "
				<< std::quoted(encode_value(node->value)) << '\n';

			for (std::size_t i = node->count; i > 0; --i) {
				pending.push({node->children[i - 1].get(), id});
			}
		}

		return out.str();
	}

	template <class Func>
	bool traverse(Func visitor) const {
		return traverse_dfs(root(), std::move(visitor));
	}

	using MapFunc = T (*)(const T&);
	Tree map(MapFunc f) const {
		return clone_subtree(root_.get(), arity_, f);
	}

	Tree extract_subtree(const T& val) const {
		return clone_subtree(find(val), arity_, [](const T& x) { return x; });
	}

	bool empty() const {
		return size_ == 0;
	}

	std::size_t size() const {
		return size_;
	}

	Node* root() {
		return root_.get();
	}

	const Node* root() const {
		return root_.get();
	}

	void clear() noexcept {
		destroy_subtree(std::move(root_));
		size_ = 0;
	}
private:	
	std::size_t arity_;
	std::unique_ptr<Node> root_;
	std::size_t size_;

	struct FormatPart {
		std::size_t slot = 0;
		char open = 0;
		char close = 0;
	};

	template <class NodeType>
	struct FormatFrame {
		NodeType* node;
		std::size_t next;
		char close;
	};

	static bool is_digit(int ch) {
		return ch >= '0' && ch <= '9';
	}

	static bool is_delimiter(unsigned char ch) {
		return ch >= 33 && ch <= 126 && !is_digit(ch) && ch != 'K';
	}

	static std::unique_ptr<FormatPart[]> parse_format(const std::string& format, std::size_t arity) {
		if (arity >= format.size()) throw std::invalid_argument("Incomplete tree format");

		std::unique_ptr<FormatPart[]> parts = std::make_unique<FormatPart[]>(arity + 1);
		std::unique_ptr<bool[]> seen = std::make_unique<bool[]>(arity + 1);
		std::size_t pos = 0;

		for (std::size_t i = 0; i <= arity; ++i) {
			if (pos == format.size()) {
				throw std::invalid_argument("Incomplete tree format");
			}
			FormatPart& part = parts[i];

			if (format.compare(pos, 2, "К") == 0) {
				part.slot = arity;
				pos += 2;
			} else if (format[pos] == 'K') {
				part.slot = arity;
				++pos;
			} else {
				part.open = format[pos++];
				if (!is_delimiter(part.open) || pos == format.size() || !is_digit(format[pos])) {
					throw std::invalid_argument("Expected a delimiter and child number");
				}

				std::size_t child = 0;
				while (pos < format.size() && is_digit(format[pos])) {
					const std::size_t digit = format[pos++] - '0';
					if (digit > arity || child > (arity - digit) / 10) {
						throw std::invalid_argument("Child number exceeds arity");
					}
					child = child * 10 + digit;
				}

				if (child == 0 || pos == format.size() || !is_delimiter(format[pos])) {
					throw std::invalid_argument("Expected a valid child number and closing delimiter");
				}

				part.slot = child - 1;
				part.close = format[pos++];
			}

			if (seen[part.slot]) throw std::invalid_argument("Duplicate position in tree format");
			seen[part.slot] = true;
		}
		
		if (pos != format.size()) {
			throw std::invalid_argument("Extra characters in tree format");
		}

		return parts;
	}

	static void expect(std::istream& in, char ch) {
		if (in.get() != ch) throw std::invalid_argument("Unexpected tree delimiter");
	}

	static std::string encode_value(const T& value) {
		if constexpr (std::is_same_v<T, std::string>) {
			return value;
		} else {
			std::ostringstream out;
			out << std::setprecision(std::numeric_limits<long double>::max_digits10)
				<< value;
			if (!out) {
				throw std::invalid_argument("Cannot serialize node value");
			}
			return out.str();
		}
	}

	static void decode_value(std::istream& in, T& value, std::size_t limit) {
		if (!is_digit(in.peek())) {
			throw std::invalid_argument("Expected value length");
		}

		std::size_t length = 0;
		while (is_digit(in.peek())) {
			const auto digit = static_cast<std::size_t>(in.get() - '0');
			if (digit > limit || length > (limit - digit) / 10) {
				throw std::invalid_argument("Node value length exceeds input size");
			}
			length = length * 10 + digit;
		}

		expect(in, ':');
		std::string payload(length, '\0');
		if (!in.read(payload.data(), static_cast<std::streamsize>(length))) {
			throw std::invalid_argument("Truncated node value");
		}

		if constexpr (std::is_same_v<T, std::string>) {
			value = std::move(payload);
		} else {
			std::istringstream item(payload);
			if constexpr (std::is_same_v<T, char> || std::is_same_v<T, signed char>
						|| std::is_same_v<T, unsigned char>) {
				item >> std::noskipws;
			}

			if (!(item >> value)) {
				throw std::invalid_argument("Invalid node value");
			}
			if (!item.eof()) item >> std::ws;
			if (!item.eof()) {
				throw std::invalid_argument("Extra characters in node value");
			}
		}
	}

	bool is_belong(Node* node) const {
		if (!node) return false;
		Node* current = node;
		while (current != root_.get() && current->parent != nullptr) {
			current = current->parent;
		}
		return current != nullptr && current == root_.get();
	}

	Node* add_child_impl(Node* parent, const T& val) {
		if (parent == nullptr || parent->count == arity_) return nullptr; 
		parent->children[parent->count++] = std::make_unique<Node>(val, arity_, parent); 
		++size_;
		return parent->children[parent->count - 1].get();
	}

	template <class NodeType>
	static NodeType* find_impl(NodeType* start_node, const T& val) {
		NodeType* found = nullptr;
		traverse_dfs(start_node, [&](NodeType* curr) {
			if (curr->value == val) {
				found = curr;
				return false; // нашли - останавливаем обход
			}
			return true;
		});
		return found;
	}

	static std::size_t count_subtree(const Node* start_node) {
		std::size_t res = 0;
		traverse_dfs(start_node, [&](const Node*) {
			++res;
			return true;
		});
		return res;
	}

	static void destroy_subtree(std::unique_ptr<Node> subroot) noexcept {
		if (!subroot) return;
		Node* current = subroot.get();

		while (current) {
			if (current->count > 0) {
				const std::unique_ptr<Node>& last = current->children[current->count - 1];
				if (last) {
					current = last.get();
				} else {
					--current->count;
				}
				continue;
			}

			if (current == subroot.get()) {
				break; // subroot удалится сам 
			}

			Node* parent = current->parent;
			parent->children[--parent->count].reset();
			current = parent;
		}
	} 

	template <class Func>
	static Tree clone_subtree(const Node* start_node, std::size_t arity, Func transform) {
		if (!start_node) return Tree(arity);
		Tree res(transform(start_node->value), arity);

		Stack<Pair<const Node*, Node*>> st;
		st.push({start_node, res.root_.get()});

		while (!st.empty()) {
			auto [src, dst] = st.top();
			st.pop();
			for (std::size_t i = 0; i < src->count; ++i) {
				if (src->children[i]) {
					Node* child = res.add_child_impl(dst, transform(src->children[i]->value));
					st.push({src->children[i].get(), child});
				}
			}
		}
		return res;
	}

	template <class NodeType, class Func>
	static bool traverse_dfs(NodeType* start_node, Func visitor) {
		if (!start_node) return true;
		Stack<NodeType*> st;
		st.push(start_node);

		while (!st.empty()) {
			NodeType* curr = st.top();
			st.pop();
			if (!curr) continue;
			if (!visitor(curr)) return false; // досрочный выход (для find / contains_subtree)

			for (std::size_t i = curr->count; i > 0; --i) {
				if (curr->children[i - 1]) {
					st.push(curr->children[i - 1].get());
				}
			}
		}
		return true;
	}

	static bool is_same_subtree(const Node* a, const Node* b) {
		Stack<Pair<const Node*, const Node*>> st;
		st.push({a, b});

		while (!st.empty()) {
			auto [curr_a, curr_b] = st.top();
			st.pop();

			if (!curr_a && !curr_b) continue;
			if (!curr_a || !curr_b) return false;
			if (curr_a->value != curr_b->value || curr_a->count != curr_b->count) {
				return false;
			}

			for (std::size_t i = 0; i < curr_a->count; ++i) {
				st.push({curr_a->children[i].get(), curr_b->children[i].get()});
			}
		}
		return true;
	}

	template <class NodeType>
	static NodeType* walk_path_impl(NodeType* current, const std::string& path, bool includes_root) {
		std::istringstream input(path);
		input >> std::ws;
		if (input.eof()) throw std::invalid_argument("Path cannot be empty");
		if (!current) {
			if (includes_root) return nullptr;
			throw std::invalid_argument("Start node cannot be null");
		}

		T value{};
		while (true) {
			if (!(input >> value)) throw std::invalid_argument("Invalid value in path");

			if (includes_root) {
				if (!(current->value == value)) return nullptr;
				includes_root = false;
			} else {
				NodeType* next = nullptr;
				for (std::size_t i = 0; i < current->count; ++i) {
					const auto& child = current->children[i];
					if (child && child->value == value) {
						next = child.get();
						break;
					}
				}
				if (!next) return nullptr;
				current = next;
			}

			if (!input.eof()) input >> std::ws;
			if (input.eof()) return current;
		}
	}
};
