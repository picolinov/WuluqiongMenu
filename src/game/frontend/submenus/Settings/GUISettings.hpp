#pragma once

#include "core/frontend/manager/Category.hpp"
#include "game/frontend/items/Items.hpp"

namespace YimMenu
{
	std::shared_ptr<Category> DrawGUISettingsMenu();
	void InitializeColorCommands();
	void SyncColorCommandsToStyle();
	void LoadSettings();
	void SaveSettings();
	void ApplyThemeToImGui();
	// WULUQIONG: o motor de temas escreve no ImGuiStyle e precisa copiar o resultado para os comandos de cor
	// (senão o SyncColorCommandsToStyle desfaz o tema no frame seguinte)
	void CopyStyleToColorCommands(bool save);
	static void DrawStyleVec2(const char* label, float& x, float& y, float min, float max);
	static void DrawStyleFloat(const char* label, float& v, float min, float max);
}
