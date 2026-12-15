#pragma once
#include <string_view>

namespace YimMenu::Wuluqiong
{
	// Identidade visível do menu. O nome do logger NÃO usa estas constantes.
	inline constexpr std::string_view MenuName = "WULUQIONG";
	inline constexpr std::string_view MenuSubtitle = "MENU";
	inline constexpr std::string_view MenuVersion = "v1.0";
	inline constexpr std::string_view BaseCredit = "baseado no YimMenuV2";

	// Pasta dos arquivos do usuário em %APPDATA%. Nunca escreva o caminho fixo: use AppData.hpp / FileMgr.
	inline constexpr std::string_view AppDataFolder = "Wuluqiong";
	// Pasta do YimMenuV2 original, só para a migração na primeira execução
	inline constexpr std::string_view LegacyAppDataFolder = "YimMenuV2";
}
