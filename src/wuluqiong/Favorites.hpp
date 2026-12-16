#pragma once
#include <string>
#include <string_view>
#include <vector>

namespace YimMenu
{
	class Command;
}

// Favoritos: comandos marcados com a estrela, guardados pelo nome interno (ex.: "godmode")
// em %APPDATA%\Wuluqiong\wuluqiong\favoritos.json, na ordem em que foram adicionados.
namespace YimMenu::Wuluqiong::Favorites
{
	bool IsFavorite(std::string_view command);
	void Toggle(std::string_view command);
	// Favoritos cujo comando existe agora. Nomes salvos de comandos que não existem (ex.: de um script Lua
	// que não está carregado) ficam fora desta lista, mas continuam no arquivo.
	std::vector<std::string> GetAll();

	// Estrela na mesma linha do item que acabou de ser desenhado. align_right: encosta na borda direita da
	// coluna (layout Wuluqiong); false: logo depois do item (botões que fluem lado a lado).
	void DrawFavoriteStar(Command* command, bool align_right = true);

	// Espaço que os itens com estrela deixam livre à direita no layout Wuluqiong (0 nos outros layouts)
	float StarReserve();

	// Botão pequeno sem fundo na posição da estrela (a página Início usa para o botão de remover).
	// icon_font: true desenha o texto com a fonte de ícones. Devolve true se clicado.
	bool DrawTrailingButton(std::string_view id, std::string_view text, bool icon_font, bool secondary_color, std::string_view tooltip, bool align_right = true);

	// Enquanto existir, DrawFavoriteStar não desenha nada (itens da própria página Início)
	class ScopedHideStars
	{
	public:
		ScopedHideStars();
		~ScopedHideStars();
		ScopedHideStars(const ScopedHideStars&) = delete;
		ScopedHideStars& operator=(const ScopedHideStars&) = delete;
	};
}
