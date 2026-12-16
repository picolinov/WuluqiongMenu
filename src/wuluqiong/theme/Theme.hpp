#pragma once
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace YimMenu::Wuluqiong
{
	// Enquadramento de uma imagem de fundo no encaixe Automático
	struct Enquadramento
	{
		float CentroX = 0.5f; // 0 a 1: ponto da imagem que fica no centro da área
		float CentroY = 0.5f;
		float Zoom = 1.0f;    // 1 a 3; 1 = o mínimo que cobre a área

		static constexpr float ZoomMin = 1.0f;
		static constexpr float ZoomMax = 3.0f;
	};

	// Tema do menu: 8 cores base + ajustes de janela. Todas as cores do ImGuiStyle saem daqui.
	struct Theme
	{
		static constexpr int VersaoAtual = 3; // 3: encaixes automatico/ajustar/esticar e enquadramentos (bloco 5.3)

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
		std::string TamanhoMenu = "normal"; // compacto, normal, grande (layout Wuluqiong)
		std::string Titulo; // padrão: MenuName (Branding.hpp)
		bool TituloItalico = true;
		float TamanhoTitulo = 28.0f; // px, 18 a 40
		bool TituloNegrito = true;
		std::string Fonte;          // "" = fonte embutida; "windows/arquivo.ttf" ou "fontes/arquivo.ttf" (pasta fontes)
		float EscalaFonte = 1.0f;   // 0.75 a 1.5 (ImGuiIO::FontGlobalScale)
		bool BarraExpandida = false; // barra de ícones com o nome do submenu (layout Wuluqiong)

		// Fundo
		std::string Fundo; // nome do arquivo na pasta fundos, vazio = sem fundo
		bool MostrarFundo = true;
		float OpacidadeFundo = 0.9f;
		float Escurecer = 0.35f;
		std::string Encaixe = "automatico"; // automatico, ajustar, esticar
		// Fundo por aba (comando wlqbgpertab): nome interno do submenu -> arquivo ("" = sem fundo)
		std::map<std::string, std::string> FundosPorAba;
		// Enquadramento salvo por imagem (nome do arquivo); sem entrada = automático pelo formato
		std::map<std::string, Enquadramento> Enquadramentos;

		Theme();

		// Destaque escurecido, usado em itens pressionados/ativos
		ImVec4 DestaqueAtivo() const;

		nlohmann::json ToJson() const;
		// Campos faltando usam o padrão; devolve nullopt se o JSON não for um tema
		static std::optional<Theme> FromJson(const nlohmann::json& json);
	};

	// Modos de encaixe do fundo (valores gravados no JSON)
	inline constexpr std::array<std::string_view, 3> EncaixeValores{"automatico", "ajustar", "esticar"};
	// Tamanhos do menu (valores gravados no JSON) e o tamanho em tela de 1080 px de altura
	inline constexpr size_t TituloMaxCaracteres = 24;
	inline constexpr float EscalaFonteMin = 0.75f;
	inline constexpr float EscalaFonteMax = 1.5f;
	inline constexpr std::array<std::string_view, 3> TamanhoMenuValores{"compacto", "normal", "grande"};
	inline constexpr std::array<ImVec2, 3> TamanhoMenuBase{ImVec2(720.0f, 500.0f), ImVec2(820.0f, 560.0f), ImVec2(960.0f, 660.0f)};

	// Título cortado em TituloMaxCaracteres caracteres
	std::string LimitarTitulo(std::string_view titulo);
	std::string ColorToHex(const ImVec4& color);
	std::optional<ImVec4> HexToColor(std::string_view hex);

	// Calcula todo o ImGuiStyle a partir do tema e sincroniza com os comandos de cor do GUISettings.
	// Com salvar = false só aplica em memória (usado enquanto um controle está sendo arrastado).
	void ApplyToImGui(const Theme& theme, bool salvar = true);

	const std::vector<Theme>& GetPresets();
	const Theme* FindPreset(std::string_view nome);
}
