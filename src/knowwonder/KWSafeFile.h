#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <vector>

// Small save files written so that a failed or interrupted write never costs the file that was there before.
// std::filesystem::copy_file can't be used: libstdc++ empties the target, then calls fchmod, which the Switch SD card
// driver always refuses, and returns that error before any data is copied. Every call left an empty file.
namespace KW
{
	// The whole file. False if it is missing, empty or can't be read completely.
	bool ReadSaveFile(const std::filesystem::path& path, std::vector<uint8_t>& data);
	// Writes <name>-new.<ext>, checks its size, moves the old file to <name>-old.<ext> and the new one into place.
	// On an error the old file stays or is put back.
	bool WriteSaveFile(const std::filesystem::path& path, const void* data, size_t size);
	bool CopySaveFile(const std::filesystem::path& from, const std::filesystem::path& to);
	// Finishes or undoes a WriteSaveFile that a crash or power loss cut short, and removes its leftovers.
	void RecoverSaveFile(const std::filesystem::path& path);
	void RecoverSaveFiles(const std::filesystem::path& folder);
}
