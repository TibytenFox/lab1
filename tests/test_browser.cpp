#include "GUI/FileBrowser.hpp"
#include "Test.hpp"

TEST(navigate_and_branch) {
	FileBrowser b;
	ASSERT_EQ(b.path(), "/");
	ASSERT_EQ(b.create("Учёба").empty(), true);
	ASSERT_EQ(b.navigate("/Учёба"), true);
	ASSERT_EQ(b.create("ЛР 2").empty(), true);
	ASSERT_EQ(b.navigate("/Учёба/ЛР 2"), true);
	ASSERT_EQ(b.navigate("/нет"), false);
	ASSERT_EQ(b.back(), true);
	ASSERT_EQ(b.path(), "/Учёба");
	ASSERT_EQ(b.forward(), true);
	ASSERT_EQ(b.path(), "/Учёба/ЛР 2");
	ASSERT_EQ(b.back(), true);
	ASSERT_EQ(b.up(), true);
	ASSERT_EQ(b.can_forward(), false);
	ASSERT_EQ(b.path(), "/");
}

TEST(history_tracks_subtrees) {
	FileBrowser b;
	b.create("a");
	b.create("ab");
	b.navigate("/ab");
	b.navigate("/a");
	b.create("sub");
	b.navigate("/a/sub");
	b.navigate("/");
	ASSERT_EQ(b.rename("/a", "new").empty(), true);
	ASSERT_EQ(b.move("/new", "/ab").empty(), true);
	ASSERT_EQ(b.move("/ab", "/ab/new/sub").empty(), false);
	ASSERT_EQ(b.back(), true);
	ASSERT_EQ(b.path(), "/ab/new/sub");
	ASSERT_EQ(b.forward(), true);
	ASSERT_EQ(b.remove("/ab/new"), true);
	ASSERT_EQ(b.back(), true);
	ASSERT_EQ(b.path(), "/ab");
	ASSERT_EQ(b.forward(), true);
	ASSERT_EQ(b.remove("/"), false);
	b.navigate("/ab");
	b.back();
	ASSERT_EQ(b.remove("/ab"), true);
	ASSERT_EQ(b.can_forward(), false);
	ASSERT_EQ(b.can_back(), false);
}

TEST(links_and_search) {
	FileBrowser b;
	const auto file = std::filesystem::absolute(__FILE__).string();
	ASSERT_EQ(b.attach("", "bad").empty(), false);
	ASSERT_EQ(b.attach("/", "bad").empty(), false);
	ASSERT_EQ(b.attach(file, "код.cpp").empty(), true);
	ASSERT_EQ(b.navigate("/код.cpp"), false);
	b.create("src");
	b.navigate("/src");
	ASSERT_EQ(b.attach(file, "код.cpp").empty(), true);
	auto list = b.contents();
	ASSERT_EQ(list.count, 1u);
	ASSERT_EQ(list.entries[0].name, "/src/код.cpp");
	auto matches = [](const std::string& n) { return n.find("код") != std::string::npos; };
	ASSERT_EQ(b.search(matches).count, 2u);
	ASSERT_EQ(b.move("/src/код.cpp", "/").empty(), false);
	ASSERT_EQ(b.remove("/src/код.cpp"), true);
	ASSERT_EQ(b.search(matches).count, 1u);
	ASSERT_EQ(std::filesystem::is_regular_file(file), true);
	VirtualFileSystem fs(2);
	fs.attach_file(file, "/код.cpp");
	ASSERT_EQ(fs.find_all("код").count, 0u);
	ASSERT_EQ(fs.find_all("код.cpp").count, 1u);
}

TEST(move_file_into_child_folder) {
	FileBrowser b;
	const auto source = std::filesystem::absolute(__FILE__).string();
	b.create("Учёба");
	b.navigate("/Учёба");
	b.create("ЛР 2");
	b.attach(source, "отчёт.cpp");
	ASSERT_EQ(b.move("/Учёба/отчёт.cpp", "/Учёба/ЛР 2").empty(), true);
	ASSERT_EQ(b.path(), "/Учёба");
	ASSERT_EQ(b.contents().count, 1u);
	ASSERT_EQ(b.contents().entries[0].name, "/Учёба/ЛР 2");
	ASSERT_EQ(b.attach(source, "отчёт.cpp").empty(), true);
	ASSERT_EQ(b.move("/Учёба/отчёт.cpp", "/Учёба/ЛР 2").empty(), false);
	ASSERT_EQ(b.contents().count, 2u);
	b.navigate("/Учёба/ЛР 2");
	auto files = b.contents();
	ASSERT_EQ(files.count, 1u);
	ASSERT_EQ(files.entries[0].name, "/Учёба/ЛР 2/отчёт.cpp");
	ASSERT_EQ(files.entries[0].physical_path, source);
	ASSERT_EQ(std::filesystem::is_regular_file(source), true);
}

TEST(move_folder_with_contents) {
	FileBrowser b;
	const auto source = std::filesystem::absolute(__FILE__).string();
	ASSERT_EQ(b.create("a").empty(), true);
	ASSERT_EQ(b.create("b").empty(), true);
	ASSERT_EQ(b.navigate("/a"), true);
	ASSERT_EQ(b.create("sub").empty(), true);
	ASSERT_EQ(b.navigate("/a/sub"), true);
	ASSERT_EQ(b.attach(source, "отчёт.cpp").empty(), true);
	ASSERT_EQ(b.navigate("/"), true);
	ASSERT_EQ(b.move("/a", "/a").empty(), false);
	ASSERT_EQ(b.move("/a", "/a/sub").empty(), false);
	ASSERT_EQ(b.move("/a", "/b").empty(), true);
	ASSERT_EQ(b.contents().count, 1u);
	ASSERT_EQ(b.navigate("/a"), false);
	ASSERT_EQ(b.back(), true);
	ASSERT_EQ(b.path(), "/b/a/sub");
	auto files = b.contents();
	ASSERT_EQ(files.count, 1u);
	ASSERT_EQ(files.entries[0].name, "/b/a/sub/отчёт.cpp");
	ASSERT_EQ(files.entries[0].physical_path, source);
	ASSERT_EQ(b.forward(), true);
	ASSERT_EQ(b.path(), "/");
	ASSERT_EQ(b.create("a").empty(), true);
	ASSERT_EQ(b.move("/a", "/b").empty(), false);
	ASSERT_EQ(b.contents().count, 2u);
}

TEST(folder_validation_and_capacity) {
	FileBrowser b;
	for (const auto* invalid : {"", " ", ".", "..", "a/b", "/absolute"})
		ASSERT_EQ(b.create(invalid).empty(), false);
	for (int i = 0; i < 64; ++i)
		ASSERT_EQ(b.create(std::to_string(i)).empty(), true);
	ASSERT_EQ(b.create("65").empty(), false);
	ASSERT_EQ(b.rename("/1", "2").empty(), false);
	ASSERT_EQ(b.rename("/1", "3/4").empty(), false);
	ASSERT_EQ(b.contents().count, 64u);
}

int main() {
	std::cout << "Passed: " << tests_passed << ", failed: " << tests_failed << '\n';
	return tests_failed != 0;
}
