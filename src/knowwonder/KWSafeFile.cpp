#include "Precomp.h"
#include "KWSafeFile.h"
#include "Utils/Logger.h"
#include <surrealwidgets/switch_startup_log.h>
#include <fstream>
#include <set>
#include <string>

namespace KW
{
	namespace fs = std::filesystem;

	namespace
	{
		const char* const NewSuffix = "-new";
		const char* const OldSuffix = "-old";

		// Between the stem and the extension, so that Entryhall_hub_pa-new.usa isn't taken for a "*_pa.*" hub file
		fs::path WithSuffix(const fs::path& path, const char* suffix)
		{
			fs::path name = path.stem();
			name += suffix;
			name += path.extension();
			return path.parent_path() / name;
		}

		int64_t FileSize(const fs::path& path)
		{
			std::error_code ec;
			auto size = fs::file_size(path, ec);
			return ec ? -1 : (int64_t)size;
		}

		bool Fail(const char* step, const fs::path& path, const std::string& reason)
		{
			std::string text = std::string("Save file error: ") + step + " " + path.string() + ": " + reason;
			LogMessage(text);
			SwitchStartupLog("%s", text.c_str());
			return false;
		}

		bool Move(const fs::path& from, const fs::path& to)
		{
			std::error_code ec;
			fs::rename(from, to, ec);
			return ec ? Fail("could not move to", to, ec.message()) : true;
		}

		void Remove(const fs::path& path)
		{
			if (FileSize(path) < 0)
				return;
			std::error_code ec;
			fs::remove(path, ec);
			if (ec)
				Fail("could not remove", path, ec.message());
		}
	}

	bool ReadSaveFile(const fs::path& path, std::vector<uint8_t>& data)
	{
		data.clear();
		int64_t size = FileSize(path);
		if (size <= 0)
			return false;
		data.resize((size_t)size);
		std::ifstream file(path, std::ios::binary);
		if (!file || !file.read((char*)data.data(), (std::streamsize)size))
		{
			data.clear();
			return Fail("could not read", path, "read error");
		}
		return true;
	}

	bool WriteSaveFile(const fs::path& path, const void* data, size_t size)
	{
		if (size == 0)
			return Fail("not writing", path, "no data");
		RecoverSaveFile(path);

		const fs::path newPath = WithSuffix(path, NewSuffix);
		const fs::path oldPath = WithSuffix(path, OldSuffix);
		{
			std::ofstream file(newPath, std::ios::binary | std::ios::trunc);
			if (file)
				file.write((const char*)data, (std::streamsize)size);
			file.close();
			if (!file || FileSize(newPath) != (int64_t)size)
			{
				Remove(newPath);
				return Fail("could not write", path, "write error, the old file is kept");
			}
		}

		// Renaming onto an existing file fails on the Switch SD card, so the old one is moved out of the way first
		bool hadOld = FileSize(path) >= 0;
		if (hadOld && !Move(path, oldPath))
		{
			Remove(newPath);
			return false;
		}
		if (!Move(newPath, path))
		{
			if (hadOld)
				Move(oldPath, path);
			Remove(newPath);
			return false;
		}
		Remove(oldPath);
		return true;
	}

	bool CopySaveFile(const fs::path& from, const fs::path& to)
	{
		std::vector<uint8_t> data;
		if (!ReadSaveFile(from, data))
			return Fail("not copying", from, "missing, empty or unreadable");
		return WriteSaveFile(to, data.data(), data.size());
	}

	void RecoverSaveFile(const fs::path& path)
	{
		const fs::path newPath = WithSuffix(path, NewSuffix);
		const fs::path oldPath = WithSuffix(path, OldSuffix);
		// The old file is only moved away once the new one is complete, so with both present the new one is good.
		// A new file alone may be cut short.
		if (FileSize(path) < 0 && FileSize(oldPath) >= 0)
		{
			if (FileSize(newPath) <= 0 || !Move(newPath, path))
				Move(oldPath, path);
		}
		if (FileSize(path) >= 0)
			Remove(oldPath);
		Remove(newPath);
	}

	void RecoverSaveFiles(const fs::path& folder)
	{
		std::set<fs::path> files;
		std::error_code ec;
		for (const auto& entry : fs::directory_iterator(folder, ec))
		{
			fs::path name = entry.path().filename();
			std::string stem = name.stem().string();
			for (const std::string suffix : { NewSuffix, OldSuffix })
			{
				if (stem.size() > suffix.size() && stem.compare(stem.size() - suffix.size(), suffix.size(), suffix) == 0)
					files.insert(folder / (stem.substr(0, stem.size() - suffix.size()) + name.extension().string()));
			}
		}
		for (const fs::path& file : files)
			RecoverSaveFile(file);
	}
}
