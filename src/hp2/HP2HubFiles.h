#pragma once

#include <filesystem>

// The *_pa.* hub files of a save folder and its cache folder (src/hp2/HP2Persist.cpp). An empty file, as older
// versions left on the Switch, counts as a missing one.
namespace HP2
{
	// Saving: afterwards the slot holds the cache's hubs and no others. After an error it keeps what it had.
	bool HubFilesToSlot(const std::filesystem::path& slot, const std::filesystem::path& cache);
	// Starting and loading: afterwards the cache holds the slot's hubs and no others.
	bool HubFilesToCache(const std::filesystem::path& slot, const std::filesystem::path& cache);
	// The cache file was written by the level: the slot's copy is out of date.
	void HubFileChanged(const std::filesystem::path& cacheFile);
}
