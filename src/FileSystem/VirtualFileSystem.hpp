#pragma once
#include <string>
#include <filesystem>
#include <system_error>
#include <optional>
#include <memory>
#include "DataStructures/Tree.hpp"
#include "DataStructures/Stack.hpp"
#include "FileSystemEntry.hpp"

// TODO: команда demo для автоматизации ручного ввода
// TODO: cat
// TODO: надо отказаться от сырых указателей ВООБЩЕ


class VirtualFileSystem {
public:
	using Node = Tree<FileSystemEntry>::Node;

	explicit VirtualFileSystem(std::size_t arity) : tree_(arity) {
		current_directory_ = tree_.set_root(FileSystemEntry{"", EntryType::Directory, ""});
	}

	Node* find_by_path(const std::string& path) {
		if (path.empty() || path.front() != '/') return nullptr;
		if (path == "/") return tree_.root();
		Node* res = tree_.root();
		std::size_t curr_pos = 0;
		std::size_t next_pos = path.find("/", curr_pos + 1);
		while (next_pos != std::string::npos) {
			std::string name = path.substr(curr_pos + 1, next_pos - curr_pos - 1);
			res = find_child(res, name);
			if (!res) return nullptr;
			curr_pos = next_pos;
			next_pos = path.find("/", curr_pos + 1);
		}

		std::string name = path.substr(curr_pos + 1);
		res = find_child(res, name);
		return res;
	}

	Node* create_directory(const std::string& path) {
		if (path.empty() || path.front() != '/') return nullptr;
		const std::size_t slash = path.find_last_of('/');
		const std::string child_name = path.substr(slash + 1);
		const std::string parent_path = slash == 0 ? "/" : path.substr(0, slash);
		Node* parent = find_by_path(parent_path);
		if (!parent || parent->value.type != EntryType::Directory) return nullptr;
		if (child_name.empty() || find_child(parent, child_name)) return nullptr;
		return tree_.add_child(parent, FileSystemEntry{child_name, EntryType::Directory, ""});
	}

	Node* attach_file(const std::string& physical_path, const std::string& virtual_path) {
		if (virtual_path.empty() || virtual_path.front() != '/') return nullptr;
		const std::size_t slash = virtual_path.find_last_of('/');
		const std::string child_name = virtual_path.substr(slash + 1);
		const std::string parent_path = slash == 0 ? "/" : virtual_path.substr(0, slash);
		Node* parent = find_by_path(parent_path);
		if (!parent || parent->value.type != EntryType::Directory) return nullptr;
		if (child_name.empty() || find_child(parent, child_name)) return nullptr;
		std::error_code error_code;
		if (!std::filesystem::is_regular_file(physical_path, error_code) || error_code) return nullptr;
		return tree_.add_child(parent, FileSystemEntry{child_name, EntryType::File, physical_path});
	}

	bool remove(const std::string& path) {
		Node* node = find_by_path(path);
		if (!node || node == tree_.root()) return false;
		for (Node* current = current_directory_; current != tree_.root(); current = current->parent) {
			if (current == node) {
				current_directory_ = tree_.root();
				break;
			}
		}
		tree_.remove_subtree(node);
		return true;
	}

	bool rename(const std::string& path, const std::string& new_name) {
		if (new_name.empty() || new_name.find("/") != std::string::npos) return false;
		if (path == "/") return false;
		Node* child = find_by_path(path);
		if (!child) return false;
		Node* parent = child->parent;
		if (find_child(parent, new_name) && child->value.name != new_name) return false;
		child->value.name = new_name;
		return true;
	}

	bool move(const std::string& source_path, const std::string& destination_directory) {
		Node* src = find_by_path(source_path);
		Node* dest = find_by_path(destination_directory);
		if (!src || !dest || dest->value.type == EntryType::File) return false;
		Node* existing = find_child(dest, src->value.name);
		if (existing && existing != src) return false;
		return tree_.move_subtree(src, dest);
	}

	struct DirectoryListing {
		std::unique_ptr<FileSystemEntry[]> entries;
		std::size_t count = 0;
	};

	std::optional<DirectoryListing> list_directory(const std::string& path) {
		Node* node = find_by_path(path);
		if (!node || node->value.type == EntryType::File) return std::nullopt;
		DirectoryListing res(std::make_unique<FileSystemEntry[]>(node->count), node->count);
		for (std::size_t i = 0; i < node->count; ++i) {
			res.entries[i] = node->children[i]->value;
		}
		return std::optional<DirectoryListing>{std::move(res)};
	}

	const Node* current_directory() const {
		return current_directory_;
	}

	bool change_directory(const std::string& path) {
		Node* node = find_by_path(path);
		if (!node || node->value.type != EntryType::Directory) return false;
		current_directory_ = node;
		return true;
	}

	DirectoryListing find_all(const std::string& name) const {
		return find_files([&](const std::string& file) { return file == name; });
	}

	template<class Predicate>
	DirectoryListing find_files(Predicate matches) const {
		Stack<const Node*> st;
		std::size_t cnt = 0;
		tree_.traverse([&](const Node* node) {
			if (node->value.type == EntryType::File && matches(node->value.name)) {
				st.push(node);
				++cnt;
			}
			return true;
		});

		DirectoryListing res(std::make_unique<FileSystemEntry[]>(cnt), cnt);
		for (std::size_t i = 0; i < cnt; ++i) {
			res.entries[i] = st.top()->value;
			res.entries[i].name = get_path(st.top());
			st.pop();
		}

		return res;
	}

	template<class Visitor>
	void for_each_directory(Visitor visit) const {
		tree_.traverse([&](const Node* node) {
			if (node->value.type == EntryType::Directory) visit(get_path(node));
			return true;
		});
	}

	static std::string get_path(const Node* node) {
		std::string path;
		for (const Node* curr = node; curr->parent; curr = curr->parent) {
			path = "/" + curr->value.name + path;
		}
		return path.empty() ? "/" : path;
	}

private:
	Tree<FileSystemEntry> tree_;
	Node* current_directory_;

	static Node* find_child(Node* parent, const std::string& name) {
		if (!parent) return nullptr;
		for (std::size_t i = 0; i < parent->count; ++i) {
			Node* child = parent->children[i].get();
			if (child->value.name == name) return child;
		}
		return nullptr;
	}
};
