#include "Favorites.hpp"

#include "core/commands/Command.hpp"
#include "core/commands/Commands.hpp"
#include "core/filemgr/FileMgr.hpp"
#include "game/frontend/Menu.hpp"
#include "wuluqiong/i18n/Translate.hpp"
#include "wuluqiong/layout/LayoutState.hpp"
#include "wuluqiong/theme/ThemeManager.hpp"

#include <fstream>

namespace YimMenu::Wuluqiong::Favorites
{
	namespace
	{
		constexpr ImWchar FilledStarCodepoint = 0x2605; // ★
		constexpr ImWchar EmptyStarCodepoint = 0x2606;  // ☆
		constexpr const char* FilledStarText = "\xE2\x98\x85";
		constexpr const char* EmptyStarText = "\xE2\x98\x86";
		constexpr const char* IconStar = "\xef\x80\x85"; // Font Awesome star (U+F005)
		constexpr float IconFontScale = 0.85f;           // ícone um pouco menor que o texto
		constexpr float ButtonPaddingX = 2.0f;

		std::vector<std::string> g_Names; // todos os nomes salvos, na ordem em que foram adicionados
		bool g_Loaded = false;
		int g_HideStars = 0;

		std::filesystem::path FavoritesFile()
		{
			return FileMgr::GetProjectFolder("./wuluqiong").Path() / "favoritos.json";
		}

		bool CommandExists(std::string_view name)
		{
			return Commands::GetCommand(Joaat(name)) != nullptr;
		}

		void Save()
		{
			std::ofstream stream(FavoritesFile(), std::ios::out | std::ios::trunc);
			if (stream)
				stream << nlohmann::json(g_Names).dump(4);
		}

		// Carrega na primeira consulta (os comandos já estão todos registrados)
		void EnsureLoaded()
		{
			if (g_Loaded)
				return;
			g_Loaded = true;

			std::ifstream stream(FavoritesFile());
			if (!stream)
				return;

			auto json = nlohmann::json::parse(stream, nullptr, false);
			if (!json.is_array())
				return;

			for (const auto& entry : json)
				if (entry.is_string() && std::ranges::find(g_Names, entry.get<std::string>()) == g_Names.end())
					g_Names.push_back(entry.get<std::string>());
		}

		// ★/☆ da fonte do texto, se ela tiver os dois; senão, a estrela do Font Awesome
		bool TextFontHasStars()
		{
			ImFont* font = ImGui::GetFont();
			return font && font->IsGlyphInFont(FilledStarCodepoint) && font->IsGlyphInFont(EmptyStarCodepoint);
		}

		ImFont* IconFont()
		{
			return Menu::Font::g_AwesomeFont;
		}

		float ButtonWidth(std::string_view text, bool icon_font)
		{
			float width = 0.0f;
			if (icon_font && IconFont())
			{
				const float size = ImGui::GetFontSize() * IconFontScale;
				width = IconFont()->CalcTextSizeA(size, FLT_MAX, 0.0f, text.data(), text.data() + text.size()).x;
			}
			else
			{
				width = ImGui::CalcTextSize(text.data(), text.data() + text.size()).x;
			}
			return width + ButtonPaddingX * 2.0f;
		}

		// Texto da estrela e se ele usa a fonte de ícones
		std::pair<const char*, bool> StarGlyph(bool favorite)
		{
			if (TextFontHasStars() || !IconFont())
				return {favorite ? FilledStarText : EmptyStarText, false};
			return {IconStar, true};
		}
	}

	bool IsFavorite(std::string_view command)
	{
		EnsureLoaded();
		return std::ranges::find(g_Names, command) != g_Names.end();
	}

	void Toggle(std::string_view command)
	{
		EnsureLoaded();
		if (auto it = std::ranges::find(g_Names, command); it != g_Names.end())
			g_Names.erase(it);
		else
			g_Names.emplace_back(command);
		Save();
	}

	std::vector<std::string> GetAll()
	{
		EnsureLoaded();
		std::vector<std::string> names;
		for (const auto& name : g_Names)
			if (CommandExists(name))
				names.push_back(name);
		return names;
	}

	float StarReserve()
	{
		if (!IsWuluqiongLayoutActive())
			return 0.0f;
		auto [text, iconFont] = StarGlyph(false);
		return ButtonWidth(text, iconFont) + ImGui::GetStyle().ItemSpacing.x;
	}

	bool DrawTrailingButton(std::string_view id, std::string_view text, bool icon_font, bool secondary_color, std::string_view tooltip, bool align_right)
	{
		const auto& theme = ThemeManager::Current();
		const float width = ButtonWidth(text, icon_font);

		ImGui::SameLine();
		if (align_right && IsWuluqiongLayoutActive())
		{
			const float right = ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - width;
			ImGui::SetCursorPosX(std::max(ImGui::GetCursorPosX(), right));
		}

		ImGui::PushID(id.data(), id.data() + id.size());
		ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(ButtonPaddingX, ImGui::GetStyle().FramePadding.y));
		ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
		ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
		ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
		ImGui::PushStyleColor(ImGuiCol_Text, secondary_color ? theme.TextoSecundario : theme.Texto);

		const bool useIconFont = icon_font && IconFont();
		const float buttonHeight = ImGui::GetFrameHeight();
		if (useIconFont)
			ImGui::PushFont(IconFont(), ImGui::GetFontSize() * IconFontScale);

		const std::string label = std::string(text) + "##estrela";
		// Mesma altura de linha que os controles, mesmo com o ícone menor
		const bool clicked = ImGui::Button(label.c_str(), ImVec2(width, buttonHeight));

		if (useIconFont)
			ImGui::PopFont();
		ImGui::PopStyleColor(4);
		ImGui::PopStyleVar();
		ImGui::PopID();

		if (ImGui::IsItemHovered())
			ImGui::SetTooltip("%s", TrC(tooltip));
		return clicked;
	}

	void DrawFavoriteStar(Command* command, bool align_right)
	{
		if (!command || g_HideStars > 0)
			return;

		const bool favorite = IsFavorite(command->GetName());
		auto [text, iconFont] = StarGlyph(favorite);
		if (DrawTrailingButton(command->GetName(), text, iconFont, !favorite, favorite ? "Remove from favorites" : "Add to favorites", align_right))
			Toggle(command->GetName());
	}

	ScopedHideStars::ScopedHideStars()
	{
		++g_HideStars;
	}

	ScopedHideStars::~ScopedHideStars()
	{
		--g_HideStars;
	}
}
