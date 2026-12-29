#include "Precomp.h"
#include "HP2HubFiles.h"
#include "KWSafeFile.h"
#include "Utils/Logger.h"
#include <surrealwidgets/switch_startup_log.h>
#include <algorithm>
#include <map>
#include <set>
#include <string>

namespace HP2
{
	namespace fs = std::filesystem;

	namespace
	{
		// Cache files that are the same as the slot's, with their size. They aren't copied again: a save or a reload
		// would otherwise write every hub visited so far, up to 3 MB each.
		std::map<fs::path, uintmax_t> unchanged;
		// Cache files that are missing only because the slot's file couldn't be copied. Saving keeps the slot's file.
		std::set<fs::path> notLoaded;

		std::string Lower(std::string s)
		{
			std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return (char)tolower(c); });
			return s;
		}

		// File name -> size
		std::map<std::string, uintmax_t> HubFiles(const fs::path& folder)
		{
			std::map<std::string, uintmax_t> files;
			std::error_code ec;
			for (const auto& entry : fs::directory_iterator(folder, ec))
			{
				std::string name = entry.path().filename().string();
				if (Lower(name).find("_pa.") == std::string::npos || !entry.is_regular_file(ec))
					continue;
				uintmax_t size = fs::file_size(entry.path(), ec);
				files[name] = ec ? 0 : size;
			}
			return files;
		}

		bool Has(const std::map<std::string, uintmax_t>& files, const fs::path& folder, const std::string& name)
		{
			for (const auto& file : files)
			{
				std::error_code ec;
				if (file.first == name || (Lower(file.first) == Lower(name) && fs::equivalent(folder / file.first, folder / name, ec)))
					return true;
			}
			return false;
		}

		void Remove(const fs::path& file)
		{
			std::error_code ec;
			fs::remove(file, ec);
			if (ec)
			{
				std::string text = "Save file error: could not remove " + file.string() + ": " + ec.message();
				LogMessage(text);
				SwitchStartupLog("%s", text.c_str());
			}
		}

		bool IsUnchanged(const fs::path& cacheFile, uintmax_t cacheSize, const std::map<std::string, uintmax_t>& slotFiles)
		{
			auto known = unchanged.find(cacheFile);
			auto slotFile = slotFiles.find(cacheFile.filename().string());
			return known != unchanged.end() && slotFile != slotFiles.end() && known->second == cacheSize && slotFile->second == cacheSize;
		}
	}

	bool HubFilesToSlot(const fs::path& slot, const fs::path& cache)
	{
		KW::RecoverSaveFiles(slot);
		auto cacheFiles = HubFiles(cache);
		auto slotFiles = HubFiles(slot);
		bool ok = true;
		for (const auto& [name, size] : cacheFiles)
		{
			if (size == 0 || IsUnchanged(cache / name, size, slotFiles))
				continue;
			if (KW::CopySaveFile(cache / name, slot / name))
			{
				unchanged[cache / name] = size;
				notLoaded.erase(cache / name);
			}
			else
				ok = false;
		}
		if (!ok)
			return false;
		for (const auto& [name, size] : slotFiles)
		{
			// An empty cache file says nothing about the slot's: a good one stays
			std::error_code ec;
			bool empty = fs::file_size(slot / name, ec) == 0;
			bool wanted = Has(cacheFiles, slot, name) || notLoaded.count(cache / name);
			if (empty || !wanted)
				Remove(slot / name);
		}
		return true;
	}

	bool HubFilesToCache(const fs::path& slot, const fs::path& cache)
	{
		std::error_code ec;
		fs::create_directories(cache, ec);
		KW::RecoverSaveFiles(slot);
		KW::RecoverSaveFiles(cache);
		auto cacheFiles = HubFiles(cache);
		auto slotFiles = HubFiles(slot);
		std::set<std::string> kept;
		for (const auto& [name, size] : cacheFiles)
		{
			// Whatever isn't the slot's belongs to a later moment than the save
			if (size != 0 && IsUnchanged(cache / name, size, slotFiles))
				kept.insert(name);
			else
			{
				unchanged.erase(cache / name);
				Remove(cache / name);
			}
		}
		bool ok = true;
		for (const auto& [name, size] : slotFiles)
		{
			notLoaded.erase(cache / name);
			if (size == 0 || kept.count(name))
				continue;
			if (KW::CopySaveFile(slot / name, cache / name))
				unchanged[cache / name] = size;
			else
			{
				notLoaded.insert(cache / name);
				ok = false;
			}
		}
		return ok;
	}

	void HubFileChanged(const fs::path& cacheFile)
	{
		// The level's name comes from the script, so its case may differ from the file's on a case-insensitive SD card
		const std::string changed = Lower(cacheFile.string());
		std::erase_if(unchanged, [&](const auto& entry) { return Lower(entry.first.string()) == changed; });
		std::erase_if(notLoaded, [&](const auto& entry) { return Lower(entry.string()) == changed; });
	}
}
