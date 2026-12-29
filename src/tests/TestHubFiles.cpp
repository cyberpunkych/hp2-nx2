#include "Precomp.h"
#include "Test.h"
#include "HP2HubFiles.h"
#include "KWSafeFile.h"
#include <filesystem>
#include <fstream>
#include <iterator>

namespace fs = std::filesystem;

namespace
{
	struct Folders
	{
		fs::path slot, cache;
		explicit Folders(const std::string& name)
		{
			slot = fs::temp_directory_path() / ("flipendo-hub-files-" + name);
			cache = slot / "cache";
			fs::remove_all(slot);
			fs::create_directories(cache);
		}
		~Folders() { fs::remove_all(slot); }
	};

	void Put(const fs::path& path, const std::string& text)
	{
		std::ofstream(path, std::ios::binary) << text;
	}

	std::string Get(const fs::path& path)
	{
		std::ifstream file(path, std::ios::binary);
		return file ? std::string(std::istreambuf_iterator<char>(file), {}) : "(missing)";
	}

	int Count(const fs::path& folder)
	{
		int count = 0;
		for (const auto& entry : fs::directory_iterator(folder))
			count += entry.is_regular_file();
		return count;
	}
}

TEST(HubFiles_SaveAndLoad)
{
	Folders f("save-and-load");
	Put(f.cache / "Grounds_hub_pa.usa", "grounds 1");
	Put(f.cache / "Entryhall_hub_pa.usa", "hall 1");
	Put(f.slot / "Ch2Skurge_pa.usa", "left by another game");
	Put(f.slot / "Save0.usa", "save");
	CHECK(HP2::HubFilesToSlot(f.slot, f.cache));
	CHECK(Get(f.slot / "Grounds_hub_pa.usa") == "grounds 1");
	CHECK(Get(f.slot / "Entryhall_hub_pa.usa") == "hall 1");
	CHECK_EQ(Count(f.slot), 3);

	// Progress after the save is dropped by a load, whether or not the size changed
	Put(f.cache / "Grounds_hub_pa.usa", "grounds 2");
	HP2::HubFileChanged(f.cache / "GROUNDS_hub_pa.usa");
	Put(f.cache / "Ch7Gryffindor_pa.usa", "new");
	CHECK(HP2::HubFilesToCache(f.slot, f.cache));
	CHECK(Get(f.cache / "Grounds_hub_pa.usa") == "grounds 1");
	CHECK(Get(f.cache / "Entryhall_hub_pa.usa") == "hall 1");
	CHECK_EQ(Count(f.cache), 2);

	// and kept by a second save
	Put(f.cache / "Grounds_hub_pa.usa", "grounds 3");
	HP2::HubFileChanged(f.cache / "Grounds_hub_pa.usa");
	CHECK(HP2::HubFilesToSlot(f.slot, f.cache));
	CHECK(Get(f.slot / "Grounds_hub_pa.usa") == "grounds 3");
	CHECK_EQ(Count(f.slot), 3);
}

TEST(HubFiles_EmptyFilesCountAsMissing)
{
	Folders f("empty");
	Put(f.slot / "Grounds_hub_pa.usa", "good");
	Put(f.slot / "Entryhall_hub_pa.usa", "");
	Put(f.cache / "Grounds_hub_pa.usa", "");
	Put(f.cache / "Entryhall_hub_pa.usa", "");
	CHECK(HP2::HubFilesToSlot(f.slot, f.cache));
	CHECK(Get(f.slot / "Grounds_hub_pa.usa") == "good");
	CHECK(Get(f.slot / "Entryhall_hub_pa.usa") == "(missing)");
	CHECK(HP2::HubFilesToCache(f.slot, f.cache));
	CHECK(Get(f.cache / "Grounds_hub_pa.usa") == "good");
	CHECK(Get(f.cache / "Entryhall_hub_pa.usa") == "(missing)");
}

TEST(HubFiles_FailedCopyKeepsTheGoodFile)
{
	Folders f("failed-copy");
	Put(f.slot / "Grounds_hub_pa.usa", "old");
	Put(f.slot / "Ch2Skurge_pa.usa", "other");
	Put(f.cache / "Grounds_hub_pa.usa", "new");
	fs::create_directories(f.slot / "Grounds_hub_pa-new.usa" / "blocked"); // the new file can't be created
	CHECK(!HP2::HubFilesToSlot(f.slot, f.cache));
	CHECK(Get(f.slot / "Grounds_hub_pa.usa") == "old");
	CHECK(Get(f.slot / "Ch2Skurge_pa.usa") == "other");

	// Not loaded because of an error: the next save must not take it for a hub the game doesn't have
	fs::create_directories(f.cache / "Grounds_hub_pa-new.usa" / "blocked");
	CHECK(!HP2::HubFilesToCache(f.slot, f.cache));
	CHECK(Get(f.cache / "Grounds_hub_pa.usa") == "(missing)");
	CHECK(HP2::HubFilesToSlot(f.slot, f.cache));
	CHECK(Get(f.slot / "Grounds_hub_pa.usa") == "old");
}

TEST(SaveFile_RecoverAfterPowerLoss)
{
	Folders f("recover");
	fs::path file = f.slot / "Grounds_hub_pa.usa", newFile = f.slot / "Grounds_hub_pa-new.usa", oldFile = f.slot / "Grounds_hub_pa-old.usa";
	// While the new file was being written
	Put(file, "old");
	Put(newFile, "ne");
	KW::RecoverSaveFiles(f.slot);
	CHECK(Get(file) == "old");
	CHECK_EQ(Count(f.slot), 1);
	// Between the two moves
	fs::rename(file, oldFile);
	Put(newFile, "new");
	KW::RecoverSaveFiles(f.slot);
	CHECK(Get(file) == "new");
	CHECK_EQ(Count(f.slot), 1);
	// Before the old file was removed
	Put(oldFile, "old");
	KW::RecoverSaveFiles(f.slot);
	CHECK(Get(file) == "new");
	CHECK_EQ(Count(f.slot), 1);
	// The very first write of a file, cut short
	fs::remove(file);
	Put(newFile, "ne");
	KW::RecoverSaveFiles(f.slot);
	CHECK_EQ(Count(f.slot), 0);
}
