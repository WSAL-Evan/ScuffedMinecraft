#include <wv/files/Files.h>

#include <filesystem>
#include <fstream>
#include <algorithm>
#include <wv/Logger.h>

#if defined(_WIN32)

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#elif defined(__linux__)

#include <unistd.h>
#include <limits.h>

#else
#error "Unsupported operating system!"
#endif

namespace WillowVox::Files
{
#if defined(_WIN32)

	static std::filesystem::path FindRoot()
	{
		wchar_t buffer[MAX_PATH];
		DWORD written = GetModuleFileNameW(NULL, buffer, MAX_PATH);
		if (written == 0 || written == MAX_PATH)
		{
			LOG_WARN("Couldn't find app root path! Fallback to CWD");
			std::error_code ec;
			return std::filesystem::current_path(ec);
		}

		return std::filesystem::path(buffer).parent_path();
	}

#endif

#if defined(__linux__)

	static std::filesystem::path FindRoot()
	{
		char buffer[PATH_MAX];
		ssize_t len = readlink("/proc/self/exe", buffer, sizeof(buffer) - 1);
		if (len != -1)
		{
			buffer[len] = '\0';
			return std::filesystem::path(buffer).parent_path();
		}

		LOG_WARN("Couldn't find app root path! Fallback to CWD");
		std::error_code ec;
		return std::filesystem::current_path(ec);
	}

#endif

	const std::filesystem::path& Root()
	{
		static const std::filesystem::path root = FindRoot();
		return root;
	}

	const std::filesystem::path& Assets()
	{
		static const std::filesystem::path assets = Root() / "assets";
		return assets;
	}

	const std::filesystem::path& Data()
	{
		static const std::filesystem::path data = Root() / "data";
		return data; // Temp, should be AppData/Roaming/{appName} on Windows or ~/.local/share/{appName} on Linux
	}

	template <typename I>
	static std::optional<std::filesystem::path> FindFileIn(const std::filesystem::path& basePath, const std::string& name, const std::vector<std::string>& allowedExtensions)
	{
		std::error_code ec;
		auto options = std::filesystem::directory_options::skip_permission_denied;
		for (I it(basePath, options, ec), end; !ec && it != end; it.increment(ec))
		{
			const auto& path = it->path();
			if (path.stem().string() == name)
			{
				if (std::find(allowedExtensions.begin(), allowedExtensions.end(), path.extension().string()) != allowedExtensions.end())
					return path;
			}
		}

		LOG_WARN("Could not find '%s' in '%s'", name.c_str(), basePath.string().c_str());
		return std::nullopt;
	}

	std::optional<std::filesystem::path> FindFile(const std::filesystem::path& basePath, const std::string& name, const std::vector<std::string>& allowedExtensions, bool recursive)
	{
		std::error_code ec;
		if (!std::filesystem::is_directory(basePath, ec))
		{
			LOG_ERROR("'%s' is not a directory!", basePath.string().c_str());
			return std::nullopt;
		}

		if (recursive)
			return FindFileIn<std::filesystem::recursive_directory_iterator>(basePath, name, allowedExtensions);
		else
			return FindFileIn<std::filesystem::directory_iterator>(basePath, name, allowedExtensions);
	}

	bool Exists(const std::filesystem::path& path)
	{
		std::error_code ec;
		return std::filesystem::is_regular_file(path, ec);
	}

	std::optional<std::vector<char>> Read(const std::filesystem::path& path)
	{
		if (!Exists(path)) return std::nullopt;

		std::ifstream file(path, std::ios::ate | std::ios::binary);

		if (!file.is_open()) return std::nullopt;

		if (file.tellg() == -1) return std::nullopt;

		std::vector<char> buffer(file.tellg());
		file.seekg(0, std::ios::beg);
		file.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
		file.close();

		return buffer;
	}
}