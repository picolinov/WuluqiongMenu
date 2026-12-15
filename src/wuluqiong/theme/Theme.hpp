#pragma once
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace YimMenu::Wuluqiong
{
	// Tema do menu: 8 cores base + ajustes de janela. Todas as cores do ImGuiStyle saem daqui.
	struct Theme
	{
		static constexpr int VersaoAtual = 1;

		std::string Nome = "Ametista";
		std::string Origem = "Ametista"; // preset de onde o tema saiu (usado por Restaurar)

		// Cores base
		ImVec4 Destaque{};
		ImVec4 DestaqueHover{};
		ImVec4 Controles{};
		ImVec4 Paineis{};
		ImVec4 Texto{};
		ImVec4 TextoSecundario{};
		ImVec4 BarraLateral{};
		ImVec4 Icones{};

		// Janela
		float OpacidadePaineis = 0.55f; // 0 a 1
		float Arredondamento = 3.0f;    // px
		std::string Titulo; // padrão: MenuName (Branding.hpp)
		bool TituloItalico = true;

		// Fundo (bloco 5)
		std::string Fundo; // nome do arquivo em fundos\, vazio = sem fundo
		float OpacidadeFundo = 0.9f;
		float Escurecer = 0.35f;
		std::string Encaixe = "cobrir";

		Theme();

		// Destaque escurecido, usado em itens pressionados/ativos
		ImVec4 DestaqueAtivo() const;

		nlohmann::json ToJson() const;
		// Campos faltando usam o padrão; devolve nullopt se o JSON não for um tema
		static std::optional<Theme> FromJson(const nlohmann::json& json);
	};

	std::string ColorToHex(const ImVec4& color);
	std::optional<ImVec4> HexToColor(std::string_view hex);

	// Calcula todo o ImGuiStyle a partir do tema e sincroniza com os comandos de cor do GUISettings.
	// Com salvar = false só aplica em memória (usado enquanto um controle está sendo arrastado).
	void ApplyToImGui(const Theme& theme, bool salvar = true);

	const std::vector<Theme>& GetPresets();
	const Theme* FindPreset(std::string_view nome);
}
