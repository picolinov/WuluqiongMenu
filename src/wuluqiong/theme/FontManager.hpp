#pragma once
#include "Theme.hpp"

// Fonte principal do menu escolhida no tema (Theme::Fonte).
// Não se chama "Fonts" para não confundir com o namespace YimMenu::Fonts das fontes embutidas.
namespace YimMenu::Wuluqiong::FontManager
{
	struct Option
	{
		std::string Valor;  // o que vai em Theme::Fonte ("" = padrão embutida)
		std::string Rotulo; // o que aparece no combo
	};

	// Pasta %APPDATA%\Wuluqiong\fontes (criada se não existir)
	std::filesystem::path GetFolder();
	void OpenFolder();

	// "Padrão", as fontes do Windows que existirem e os .ttf/.otf da pasta fontes
	const std::vector<Option>& List();
	// Relê a pasta fontes na próxima chamada de List
	void Refresh();
	// Rótulo de um valor de Theme::Fonte (o próprio valor se não estiver na lista)
	std::string LabelOf(std::string_view valor);

	// Chamado pelo ThemeManager sempre que o tema muda: se a fonte mudou, agenda refazer as fontes
	void OnThemeChanged(const Theme& theme);

	// Renderer, no começo do frame e antes do ImGui::NewFrame: refaz as fontes se houver troca pendente
	void ProcessPending();

	// Menu::SetupFonts (CreateFontWithCyrillicSupport): adiciona a fonte do tema como fonte principal.
	// nullptr = usar a fonte embutida (tema sem fonte ou fonte inválida).
	ImFont* AddMainFont(ImGuiIO& io, float size);
}
