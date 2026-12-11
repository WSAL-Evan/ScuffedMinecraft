#pragma once

#include <wv/pch.h>
#include <filesystem>

namespace WillowVox
{
	namespace Files
	{
		const std::filesystem::path& Root();
		const std::filesystem::path& Assets();
		const std::filesystem::path& Data();

		std::optional<std::filesystem::path> FindFile(const std::filesystem::path& basePath, const std::string& name, const std::vector<std::string>& allowedExtensions, bool recursive = false);
		bool Exists(const std::filesystem::path& path);
		std::optional<std::vector<char>> Read(const std::filesystem::path& path);
	}
}