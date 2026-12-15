#pragma once
#include <filesystem>

namespace YimMenu::Wuluqiong
{
	// %APPDATA%\<AppDataFolder>. Seguro de chamar antes do FileMgr::Init (só lê a variável de ambiente).
	std::filesystem::path GetAppDataRoot();

	struct MigrationResult
	{
		bool Migrated = false; // a cópia foi feita nesta execução
		int CopiedFiles = 0;
		int FailedFiles = 0;
	};

	// Se %APPDATA%\Wuluqiong não existir e %APPDATA%\YimMenuV2 existir, copia a pasta inteira (sem apagar a antiga).
	// Roda antes do logger existir: quem chama registra o resultado no log.
	MigrationResult MigrateLegacyAppData();
}
