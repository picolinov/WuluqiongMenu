#include "AppData.hpp"
#include "Branding.hpp"

namespace YimMenu::Wuluqiong
{
	namespace fs = std::filesystem;

	namespace
	{
		fs::path GetAppDataBase()
		{
			char* value = nullptr;
			size_t length = 0;
			fs::path base;
			if (_dupenv_s(&value, &length, "APPDATA") == 0 && value)
				base = fs::path(value);
			free(value);
			return base;
		}
	}

	fs::path GetAppDataRoot()
	{
		return GetAppDataBase() / AppDataFolder;
	}

	MigrationResult MigrateLegacyAppData()
	{
		MigrationResult result;
		std::error_code ec;

		const fs::path target = GetAppDataRoot();
		const fs::path legacy = GetAppDataBase() / LegacyAppDataFolder;
		if (fs::exists(target, ec) || !fs::is_directory(legacy, ec))
			return result;

		fs::create_directories(target, ec);
		for (auto it = fs::recursive_directory_iterator(legacy, fs::directory_options::skip_permission_denied, ec); !ec && it != fs::recursive_directory_iterator(); it.increment(ec))
		{
			const fs::path relative = fs::relative(it->path(), legacy, ec);
			if (ec)
			{
				ec.clear();
				++result.FailedFiles;
				continue;
			}

			const fs::path destination = target / relative;
			std::error_code entryEc;
			if (it->is_directory(entryEc))
			{
				fs::create_directories(destination, entryEc);
			}
			else if (it->is_regular_file(entryEc))
			{
				fs::create_directories(destination.parent_path(), entryEc);
				if (fs::copy_file(it->path(), destination, fs::copy_options::skip_existing, entryEc) && !entryEc)
					++result.CopiedFiles;
				else
					++result.FailedFiles;
			}
		}

		result.Migrated = true;
		return result;
	}
}
