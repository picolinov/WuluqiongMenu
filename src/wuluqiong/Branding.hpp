#pragma once
#include <string_view>

namespace YimMenu::Wuluqiong
{
	// Identidade visível do menu. A pasta %APPDATA%\YimMenuV2 e o nome do logger NÃO usam estas constantes.
	inline constexpr std::string_view MenuName = "WULUQIONG";
	inline constexpr std::string_view MenuSubtitle = "MENU";
	inline constexpr std::string_view MenuVersion = "v1.0";
	inline constexpr std::string_view BaseCredit = "baseado no YimMenuV2";
}
