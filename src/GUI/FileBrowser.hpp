#pragma once
#include "../FileSystem/VirtualFileSystem.hpp"

// Состояние одного окна. Пути в результатах поиска и в списке всегда абсолютные.
class FileBrowser {
public:
	using Listing = VirtualFileSystem::DirectoryListing;
	using Node = VirtualFileSystem::Node;

	std::string path() const {
		return VirtualFileSystem::get_path(fs_.current_directory());
	}

	static std::string parent(const std::string& path) {
		const auto slash = path.rfind('/');
		return slash == 0 ? "/" : path.substr(0, slash);
	}

	static std::string name(const std::string& path) {
		return path.substr(path.rfind('/') + 1);
	}

	static std::string join(const std::string& directory, const std::string& name) {
		return directory == "/" ? "/" + name : directory + "/" + name;
	}

	bool can_back() const { return !back_.empty(); }
	bool can_forward() const { return !forward_.empty(); }
	bool back() { return step(back_, forward_); }
	bool forward() { return step(forward_, back_); }
	bool up() { return navigate(parent(path())); }

	bool navigate(const std::string& destination) {
		const Node* old = fs_.current_directory();
		if (!fs_.change_directory(destination)) return false;
		if (old != fs_.current_directory()) {
			back_.push(old);
			while (!forward_.empty()) forward_.pop();
		}
		return true;
	}

	Listing contents() {
		const auto directory = path();
		auto listing = fs_.list_directory(directory).value();
		for (std::size_t i = 0; i < listing.count; ++i) {
			auto& entry = listing.entries[i];
			entry.name = join(directory, entry.name);
		}
		return listing;
	}

	template<class Predicate>
	Listing search(Predicate matches) const {
		return fs_.find_files(matches);
	}

	template<class Visitor>
	void folders(Visitor visit) const {
		fs_.for_each_directory(visit);
	}

	// Пустая строка означает успех. Все изменения касаются только VFS.
	std::string create(const std::string& title) {
		if (auto error = check_name(path(), title); !error.empty()) return error;
		return fs_.create_directory(join(path(), title)) ? "" : full_;
	}

	std::string attach(const std::string& source, const std::string& title) {
		if (auto error = check_name(path(), title); !error.empty()) return error;
		if (fs_.current_directory()->count >= capacity_) return full_;
		std::error_code error;
		auto absolute = std::filesystem::absolute(source, error);
		if (source.empty() || error || !fs_.attach_file(absolute.string(), join(path(), title)))
			return "Укажите путь к существующему файлу, доступному для привязки.";
		return {};
	}

	std::string rename(const std::string& item, const std::string& title) {
		if (name(item) != title) {
			if (auto error = check_name(parent(item), title); !error.empty()) return error;
		}
		return fs_.rename(item, title) ? "" : "Не удалось переименовать объект.";
	}

	std::string move(const std::string& item, const std::string& directory) {
		if (directory == parent(item)) return {};
		if (auto error = check_name(directory, name(item)); !error.empty()) return error;
		if (const auto* dest = fs_.find_by_path(directory); dest && dest->count >= capacity_)
			return full_;
		if (!fs_.move(item, directory)) return "Выберите папку вне перемещаемого поддерева.";
		return {};
	}

	bool remove(const std::string& item) {
		const Node* node = fs_.find_by_path(item);
		if (!node || !node->parent) return false;
		if (node->value.type == EntryType::Directory) {
			forget(back_, node);
			forget(forward_, node);
		}
		return fs_.remove(item);
	}

private:
	static constexpr std::size_t capacity_ = 64;
	static constexpr auto full_ = "В папке уже 64 объекта. Выберите другую папку.";
	VirtualFileSystem fs_{capacity_};

	// Перемещение и переименование сохраняют адрес узла. Перед удалением
	// поддерева убираем из обеих историй ссылки на него и его потомков.
	using History = Stack<const Node*>;
	History back_, forward_;

	bool step(History& from, History& to) {
		if (from.empty()) return false;
		const Node* old = fs_.current_directory();
		if (!fs_.change_directory(VirtualFileSystem::get_path(from.top()))) return false;
		to.push(old);
		from.pop();
		return true;
	}

	void forget(History& history, const Node* removed) {
		const Node* previous = fs_.current_directory();
		History kept;
		while (!history.empty()) {
			const auto* ancestor = history.top();
			while (ancestor && ancestor != removed) ancestor = ancestor->parent;
			if (!ancestor && history.top() != previous) {
				previous = history.top();
				kept.push(previous);
			}
			history.pop();
		}
		while (!kept.empty()) {
			history.push(kept.top());
			kept.pop();
		}
	}

	std::string check_name(const std::string& directory, const std::string& title) {
		if (title == "." || title == ".." || title.find_first_not_of(" \t\r\n") == std::string::npos
		    || title.find_first_of("/\r\n") != std::string::npos)
			return "Введите имя без знака «/». Имена «.» и «..» зарезервированы.";
		if (fs_.find_by_path(join(directory, title))) return "Такое имя в этой папке уже занято.";
		return {};
	}
};
