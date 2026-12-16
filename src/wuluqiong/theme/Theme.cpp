#include "Theme.hpp"
#include "game/frontend/submenus/Settings/GUISettings.hpp"
#include "wuluqiong/Branding.hpp"
#include <imgui_internal.h>
#include <algorithm>
#include <charconv>
#include <format>

namespace YimMenu::Wuluqiong
{
	namespace
	{
		constexpr ImVec4 Rgb(int r, int g, int b)
		{
			return ImVec4(static_cast<float>(r) / 255.0f, static_cast<float>(g) / 255.0f, static_cast<float>(b) / 255.0f, 1.0f);
		}

		ImVec4 WithAlpha(ImVec4 color, float alpha)
		{
			color.w = alpha;
			return color;
		}

		ImVec4 Mix(const ImVec4& a, const ImVec4& b, float t)
		{
			return ImVec4(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, 1.0f);
		}

		ImVec4 Darken(const ImVec4& color, float factor)
		{
			return ImVec4(color.x * factor, color.y * factor, color.z * factor, color.w);
		}

		Theme MakePreset(std::string_view nome, ImVec4 destaque, ImVec4 hover, ImVec4 controles, ImVec4 paineis, ImVec4 texto, ImVec4 texto2, float opacidade, float arredondamento, std::string_view fundo)
		{
			Theme t;
			t.Nome = nome;
			t.Origem = nome;
			t.Destaque = destaque;
			t.DestaqueHover = hover;
			t.Controles = controles;
			t.Paineis = paineis;
			t.Texto = texto;
			t.TextoSecundario = texto2;
			t.BarraLateral = Rgb(0x00, 0x00, 0x00);
			t.Icones = Rgb(0xFF, 0xFF, 0xFF);
			t.OpacidadePaineis = opacidade;
			t.Arredondamento = arredondamento;
			t.Fundo = fundo;
			return t;
		}

		void ReadColor(const nlohmann::json& json, const char* key, ImVec4& out)
		{
			if (auto it = json.find(key); it != json.end() && it->is_string())
				if (auto color = HexToColor(it->get<std::string>()))
					out = *color;
		}

		template<typename T>
		void ReadValue(const nlohmann::json& json, const char* key, T& out)
		{
			auto it = json.find(key);
			if (it == json.end())
				return;

			if constexpr (std::is_same_v<T, std::string>)
			{
				if (it->is_string())
					out = it->get<std::string>();
			}
			else if constexpr (std::is_same_v<T, bool>)
			{
				if (it->is_boolean())
					out = it->get<bool>();
			}
			else
			{
				if (it->is_number())
					out = it->get<T>();
			}
		}
	}

	Theme::Theme() :
	    Titulo(MenuName)
	{
		// Padrão = Ametista
		Destaque = Rgb(0x8A, 0x2B, 0xE2);
		DestaqueHover = Rgb(0xA0, 0x50, 0xF0);
		Controles = Rgb(0x3A, 0x14, 0x66);
		Paineis = Rgb(0x0E, 0x06, 0x18);
		Texto = Rgb(0xFF, 0xFF, 0xFF);
		TextoSecundario = Rgb(0xB9, 0xA8, 0xD6);
		BarraLateral = Rgb(0x00, 0x00, 0x00);
		Icones = Rgb(0xFF, 0xFF, 0xFF);
		Fundo = "ametista.png";
	}

	ImVec4 Theme::DestaqueAtivo() const
	{
		return Darken(Destaque, 0.77f);
	}

	std::string LimitarTitulo(std::string_view titulo)
	{
		// Conta caracteres (UTF-8), não bytes; nunca corta um caractere no meio
		const char* it = titulo.data();
		const char* end = titulo.data() + titulo.size();
		size_t count = 0;
		while (it < end && count < TituloMaxCaracteres)
		{
			unsigned int codepoint = 0;
			int bytes = ImTextCharFromUtf8(&codepoint, it, end);
			if (bytes <= 0)
				break;
			it += bytes;
			++count;
		}
		return std::string(titulo.data(), static_cast<size_t>(it - titulo.data()));
	}

	std::string ColorToHex(const ImVec4& color)
	{
		auto channel = [](float v) {
			return static_cast<int>(std::clamp(v, 0.0f, 1.0f) * 255.0f + 0.5f);
		};
		return std::format("#{:02X}{:02X}{:02X}", channel(color.x), channel(color.y), channel(color.z));
	}

	std::optional<ImVec4> HexToColor(std::string_view hex)
	{
		if (hex.size() != 7 || hex[0] != '#')
			return std::nullopt;

		unsigned int value = 0;
		auto [ptr, ec] = std::from_chars(hex.data() + 1, hex.data() + hex.size(), value, 16);
		if (ec != std::errc() || ptr != hex.data() + hex.size())
			return std::nullopt;

		return Rgb(static_cast<int>((value >> 16) & 0xFF), static_cast<int>((value >> 8) & 0xFF), static_cast<int>(value & 0xFF));
	}

	nlohmann::json Theme::ToJson() const
	{
		nlohmann::json json;
		json["versao"] = VersaoAtual;
		json["nome"] = Nome;
		json["origem"] = Origem;
		json["cores"] = {
		    {"destaque", ColorToHex(Destaque)},
		    {"destaqueHover", ColorToHex(DestaqueHover)},
		    {"controles", ColorToHex(Controles)},
		    {"paineis", ColorToHex(Paineis)},
		    {"texto", ColorToHex(Texto)},
		    {"textoSecundario", ColorToHex(TextoSecundario)},
		    {"barraLateral", ColorToHex(BarraLateral)},
		    {"icones", ColorToHex(Icones)},
		};
		json["opacidadePaineis"] = OpacidadePaineis;
		json["arredondamento"] = Arredondamento;
		json["tamanhoMenu"] = TamanhoMenu;
		json["titulo"] = Titulo;
		json["tituloItalico"] = TituloItalico;
		json["tamanhoTitulo"] = TamanhoTitulo;
		json["tituloNegrito"] = TituloNegrito;
		json["fonte"] = Fonte;
		json["escalaFonte"] = EscalaFonte;
		json["barraExpandida"] = BarraExpandida;
		json["fundo"] = Fundo;
		json["mostrarFundo"] = MostrarFundo;
		json["opacidadeFundo"] = OpacidadeFundo;
		json["escurecer"] = Escurecer;
		json["encaixe"] = Encaixe;
		json["fundosPorAba"] = FundosPorAba;
		auto enquadramentos = nlohmann::json::object();
		for (const auto& [arquivo, e] : Enquadramentos)
			enquadramentos[arquivo] = {{"centroX", e.CentroX}, {"centroY", e.CentroY}, {"zoom", e.Zoom}};
		json["enquadramentos"] = enquadramentos;
		return json;
	}

	std::optional<Theme> Theme::FromJson(const nlohmann::json& json)
	{
		// Um tema precisa ser um objeto com "versao" numérica
		if (!json.is_object())
			return std::nullopt;
		auto versao = json.find("versao");
		if (versao == json.end() || !versao->is_number_integer())
			return std::nullopt;

		Theme t;
		ReadValue(json, "nome", t.Nome);
		ReadValue(json, "origem", t.Origem);
		if (!FindPreset(t.Origem))
			t.Origem = "Ametista";

		if (auto cores = json.find("cores"); cores != json.end() && cores->is_object())
		{
			ReadColor(*cores, "destaque", t.Destaque);
			ReadColor(*cores, "destaqueHover", t.DestaqueHover);
			ReadColor(*cores, "controles", t.Controles);
			ReadColor(*cores, "paineis", t.Paineis);
			ReadColor(*cores, "texto", t.Texto);
			ReadColor(*cores, "textoSecundario", t.TextoSecundario);
			ReadColor(*cores, "barraLateral", t.BarraLateral);
			ReadColor(*cores, "icones", t.Icones);
		}

		ReadValue(json, "opacidadePaineis", t.OpacidadePaineis);
		ReadValue(json, "arredondamento", t.Arredondamento);
		ReadValue(json, "tamanhoMenu", t.TamanhoMenu);
		if (std::ranges::find(TamanhoMenuValores, t.TamanhoMenu) == TamanhoMenuValores.end())
			t.TamanhoMenu = "normal";
		ReadValue(json, "titulo", t.Titulo);
		ReadValue(json, "tituloItalico", t.TituloItalico);
		ReadValue(json, "tamanhoTitulo", t.TamanhoTitulo);
		ReadValue(json, "tituloNegrito", t.TituloNegrito);
		ReadValue(json, "fonte", t.Fonte);
		ReadValue(json, "escalaFonte", t.EscalaFonte);
		ReadValue(json, "barraExpandida", t.BarraExpandida);
		ReadValue(json, "fundo", t.Fundo);
		ReadValue(json, "mostrarFundo", t.MostrarFundo);
		ReadValue(json, "opacidadeFundo", t.OpacidadeFundo);
		ReadValue(json, "escurecer", t.Escurecer);
		ReadValue(json, "encaixe", t.Encaixe);
		if (std::ranges::find(EncaixeValores, t.Encaixe) == EncaixeValores.end())
			t.Encaixe = "automatico"; // "cobrir", "preencher" e "centralizar" dos temas antigos

		if (auto enquadramentos = json.find("enquadramentos"); enquadramentos != json.end() && enquadramentos->is_object())
		{
			for (const auto& [arquivo, valor] : enquadramentos->items())
			{
				if (!valor.is_object())
					continue;
				Enquadramento e;
				ReadValue(valor, "centroX", e.CentroX);
				ReadValue(valor, "centroY", e.CentroY);
				ReadValue(valor, "zoom", e.Zoom);
				e.CentroX = std::clamp(e.CentroX, 0.0f, 1.0f);
				e.CentroY = std::clamp(e.CentroY, 0.0f, 1.0f);
				e.Zoom = std::clamp(e.Zoom, Enquadramento::ZoomMin, Enquadramento::ZoomMax);
				t.Enquadramentos[arquivo] = e;
			}
		}

		// Nomes antigos dos fundos padrão (bloco 2)
		for (std::string_view antigo : {"fundo-ametista.png", "fundo-brasa.png", "fundo-oceano.png"})
			if (t.Fundo == antigo)
				t.Fundo = std::string(antigo.substr(6));

		if (auto porAba = json.find("fundosPorAba"); porAba != json.end() && porAba->is_object())
			for (const auto& [aba, arquivo] : porAba->items())
				if (arquivo.is_string())
					t.FundosPorAba[aba] = arquivo.get<std::string>();

		t.OpacidadePaineis = std::clamp(t.OpacidadePaineis, 0.0f, 1.0f);
		t.Arredondamento = std::clamp(t.Arredondamento, 0.0f, 20.0f);
		t.TamanhoTitulo = std::clamp(t.TamanhoTitulo, 18.0f, 40.0f);
		t.EscalaFonte = std::clamp(t.EscalaFonte, EscalaFonteMin, EscalaFonteMax);
		t.Titulo = LimitarTitulo(t.Titulo);
		t.OpacidadeFundo = std::clamp(t.OpacidadeFundo, 0.0f, 1.0f);
		t.Escurecer = std::clamp(t.Escurecer, 0.0f, 1.0f);
		return t;
	}

	void ApplyToImGui(const Theme& theme, bool salvar)
	{
		// Os comandos de cor precisam existir antes: na criação eles reaplicam o themes.json no estilo
		InitializeColorCommands();

		const ImVec4 destaque = theme.Destaque;
		const ImVec4 hover = theme.DestaqueHover;
		const ImVec4 ativo = theme.DestaqueAtivo();
		const ImVec4 controles = theme.Controles;
		const ImVec4 paineis = theme.Paineis;
		const ImVec4 texto = theme.Texto;
		const ImVec4 texto2 = theme.TextoSecundario;
		const float opacidade = theme.OpacidadePaineis;

		ImGuiStyle& style = ImGui::GetStyle();
		ImVec4* c = style.Colors;

		// Texto
		c[ImGuiCol_Text] = texto;
		c[ImGuiCol_TextDisabled] = texto2;

		// Fundos
		c[ImGuiCol_WindowBg] = WithAlpha(paineis, opacidade);
		c[ImGuiCol_ChildBg] = WithAlpha(Mix(paineis, controles, 0.15f), opacidade);
		c[ImGuiCol_PopupBg] = WithAlpha(Mix(paineis, controles, 0.10f), opacidade);

		// Bordas
		c[ImGuiCol_Border] = WithAlpha(destaque, 0.35f);
		c[ImGuiCol_BorderShadow] = WithAlpha(paineis, 0.0f);

		// Campos
		c[ImGuiCol_FrameBg] = controles;
		c[ImGuiCol_FrameBgHovered] = Mix(controles, hover, 0.45f);
		c[ImGuiCol_FrameBgActive] = ativo;

		// Barras de título
		c[ImGuiCol_TitleBg] = paineis;
		c[ImGuiCol_TitleBgActive] = Mix(paineis, destaque, 0.25f);
		c[ImGuiCol_TitleBgCollapsed] = WithAlpha(paineis, 0.75f);

		// Menus e abas
		c[ImGuiCol_MenuBarBg] = Mix(paineis, controles, 0.15f);
		c[ImGuiCol_Tab] = controles;
		c[ImGuiCol_TabHovered] = hover;
		c[ImGuiCol_TabActive] = destaque;
		c[ImGuiCol_TabUnfocused] = WithAlpha(controles, 0.70f);
		c[ImGuiCol_TabUnfocusedActive] = ativo;

		// Barra de rolagem
		c[ImGuiCol_ScrollbarBg] = WithAlpha(paineis, 0.50f);
		c[ImGuiCol_ScrollbarGrab] = controles;
		c[ImGuiCol_ScrollbarGrabHovered] = ativo;
		c[ImGuiCol_ScrollbarGrabActive] = destaque;

		// Marcações e sliders
		c[ImGuiCol_CheckMark] = hover;
		c[ImGuiCol_SliderGrab] = destaque;
		c[ImGuiCol_SliderGrabActive] = hover;

		// Botões
		c[ImGuiCol_Button] = destaque;
		c[ImGuiCol_ButtonHovered] = hover;
		c[ImGuiCol_ButtonActive] = ativo;

		// Cabeçalhos
		c[ImGuiCol_Header] = WithAlpha(ativo, 0.80f);
		c[ImGuiCol_HeaderHovered] = WithAlpha(hover, 0.80f);
		c[ImGuiCol_HeaderActive] = destaque;

		// Separadores
		c[ImGuiCol_Separator] = WithAlpha(texto2, 0.35f);
		c[ImGuiCol_SeparatorHovered] = hover;
		c[ImGuiCol_SeparatorActive] = destaque;

		// Alças de redimensionamento
		c[ImGuiCol_ResizeGrip] = WithAlpha(controles, 0.50f);
		c[ImGuiCol_ResizeGripHovered] = WithAlpha(hover, 0.60f);
		c[ImGuiCol_ResizeGripActive] = WithAlpha(destaque, 0.90f);

		// Gráficos
		c[ImGuiCol_PlotLines] = destaque;
		c[ImGuiCol_PlotLinesHovered] = hover;
		c[ImGuiCol_PlotHistogram] = destaque;
		c[ImGuiCol_PlotHistogramHovered] = hover;

		// Arrastar e soltar
		c[ImGuiCol_DragDropTarget] = WithAlpha(hover, 0.90f);

		// Navegação
		c[ImGuiCol_NavHighlight] = hover;
		c[ImGuiCol_NavWindowingHighlight] = WithAlpha(texto, 0.70f);
		c[ImGuiCol_NavWindowingDimBg] = WithAlpha(paineis, 0.20f);

		// Escurecimento de modais
		c[ImGuiCol_ModalWindowDimBg] = WithAlpha(paineis, 0.50f);

		// Arredondamento
		style.WindowRounding = style.ChildRounding = style.FrameRounding = style.GrabRounding = style.PopupRounding = style.TabRounding = theme.Arredondamento;

		// Escala da fonte (a fonte em si é refeita pelo FontManager, fora do frame)
		ImGui::GetIO().FontGlobalScale = theme.EscalaFonte;

		// Sem isso o SyncColorCommandsToStyle desfaria o tema no próximo frame
		CopyStyleToColorCommands(salvar);
	}

	const std::vector<Theme>& GetPresets()
	{
		static const std::vector<Theme> presets = [] {
			std::vector<Theme> list;
			list.push_back(MakePreset("Ametista", Rgb(0x8A, 0x2B, 0xE2), Rgb(0xA0, 0x50, 0xF0), Rgb(0x3A, 0x14, 0x66), Rgb(0x0E, 0x06, 0x18), Rgb(0xFF, 0xFF, 0xFF), Rgb(0xB9, 0xA8, 0xD6), 0.55f, 3.0f, "ametista.png"));
			list.push_back(MakePreset("Brasa", Rgb(0xC0, 0x39, 0x2B), Rgb(0xE0, 0x50, 0x3F), Rgb(0x5A, 0x1A, 0x12), Rgb(0x16, 0x04, 0x04), Rgb(0xFF, 0xE3, 0xA3), Rgb(0xD4, 0xAF, 0x37), 0.55f, 3.0f, "brasa.png"));
			list.push_back(MakePreset("Oceano", Rgb(0x13, 0xA3, 0xB5), Rgb(0x22, 0xC2, 0xD6), Rgb(0x0D, 0x3A, 0x48), Rgb(0x03, 0x12, 0x1C), Rgb(0xEA, 0xFB, 0xFF), Rgb(0x8F, 0xC6, 0xD1), 0.55f, 3.0f, "oceano.png"));
			list.push_back(MakePreset("Grafite", Rgb(0x5A, 0x9E, 0x5A), Rgb(0x6D, 0xB7, 0x6D), Rgb(0x2A, 0x2A, 0x30), Rgb(0x14, 0x14, 0x16), Rgb(0xE6, 0xE6, 0xE6), Rgb(0x8C, 0x8C, 0x8C), 0.92f, 8.0f, ""));
			list.push_back(MakePreset("Sakura", Rgb(0xE8, 0x5A, 0x9A), Rgb(0xF0, 0x7A, 0xB0), Rgb(0x5A, 0x1F, 0x3A), Rgb(0x1A, 0x08, 0x12), Rgb(0xFF, 0xE6, 0xF0), Rgb(0xC9, 0x8F, 0xA8), 0.55f, 3.0f, ""));
			return list;
		}();
		return presets;
	}

	const Theme* FindPreset(std::string_view nome)
	{
		for (const auto& preset : GetPresets())
			if (preset.Nome == nome)
				return &preset;
		return nullptr;
	}
}
