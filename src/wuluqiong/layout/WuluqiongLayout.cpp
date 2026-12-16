// Layout Wuluqiong (esboço docs/esbocos/01-principal.html).
// Nenhuma cor fixa: tudo sai do tema ativo (ThemeManager::Current()) ou do ImGuiStyle calculado a partir dele.
#include "core/frontend/manager/UIManager.hpp"
#include "game/frontend/Menu.hpp"
#include "game/frontend/submenus/Settings/GUISettings.hpp"
#include "wuluqiong/layout/TitleFont.hpp"
#include "wuluqiong/media/Backgrounds.hpp"
#include "wuluqiong/theme/ThemeManager.hpp"
#include <imgui_internal.h>

namespace YimMenu
{
	namespace
	{
		using Wuluqiong::Theme;

		// Medidas do esboço
		constexpr ImVec2 InitialSize{760.0f, 600.0f};
		constexpr ImVec2 MinSize{520.0f, 360.0f};
		constexpr float HeaderTitlePadding = 16.0f; // altura do cabeçalho = TamanhoTitulo + isto
		constexpr float HeaderLine = 2.0f;
		constexpr float TitleLetterSpacing = 2.0f;
		constexpr float TitleShear = 0.2f; // inclinação do itálico simulado
		constexpr float HeaderIconSize = 18.0f;
		constexpr float HeaderIconGap = 14.0f;
		constexpr float SidebarWidth = 52.0f;
		constexpr float SidebarButtonHeight = 40.0f;
		constexpr float SidebarIconSize = 18.0f;
		constexpr float ActiveBarWidth = 3.0f;
		constexpr float IconIdleAlpha = 0.70f;
		constexpr float ActiveBgAlpha = 0.08f;
		constexpr float SidebarBorderAlpha = 0.06f;
		constexpr float ColumnGap = 14.0f;
		constexpr float FallbackItemHeight = 120.0f;

		constexpr const char* IconSearch = "\xef\x80\x82"; // magnifying-glass
		constexpr const char* IconStar = "\xef\x80\x85";   // star

		ImU32 ToU32(ImVec4 color, float alpha)
		{
			color.w = alpha;
			return ImGui::GetColorU32(color);
		}

		std::string ToUpperAscii(std::string_view text)
		{
			std::string out(text);
			for (auto& ch : out)
				if (ch >= 'a' && ch <= 'z')
					ch = static_cast<char>(ch - 'a' + 'A');
			return out;
		}

		// Desenha texto com espaçamento entre letras; devolve a largura total
		float DrawSpacedText(ImDrawList* draw, ImFont* font, float size, ImVec2 pos, ImU32 color, std::string_view text, bool measureOnly)
		{
			float x = pos.x;
			const char* it = text.data();
			const char* end = text.data() + text.size();
			while (it < end)
			{
				unsigned int codepoint = 0;
				int bytes = ImTextCharFromUtf8(&codepoint, it, end);
				if (bytes <= 0)
					break;

				float width = font->CalcTextSizeA(size, FLT_MAX, 0.0f, it, it + bytes).x;
				if (!measureOnly)
					draw->AddText(font, size, ImVec2(x, pos.y), color, it, it + bytes);
				x += width + TitleLetterSpacing;
				it += bytes;
			}
			return std::max(0.0f, x - pos.x - TitleLetterSpacing);
		}

		float HeaderHeight(const Theme& theme)
		{
			return theme.TamanhoTitulo + HeaderTitlePadding;
		}

		void DrawHeaderTitle(ImDrawList* draw, const Theme& theme, ImVec2 headerMin, ImVec2 headerMax)
		{
			const float size = theme.TamanhoTitulo;
			ImFont* bold = theme.TituloNegrito ? Wuluqiong::TitleFont::GetBold() : nullptr;
			ImFont* font = bold ? bold : (Menu::Font::g_DefaultFont ? Menu::Font::g_DefaultFont : ImGui::GetFont());
			// Sem a fonte negrita: simula o negrito desenhando duas vezes com 1 px de deslocamento
			const bool fakeBold = theme.TituloNegrito && !bold;

			std::string title = ToUpperAscii(theme.Titulo);
			ImU32 color = ImGui::GetColorU32(theme.Texto);

			float width = DrawSpacedText(draw, font, size, {}, color, title, true) + (fakeBold ? 1.0f : 0.0f);
			ImVec2 pos(headerMin.x + (headerMax.x - headerMin.x - width) * 0.5f, headerMin.y + (headerMax.y - headerMin.y - HeaderLine - size) * 0.5f);

			int firstVertex = draw->VtxBuffer.Size;
			DrawSpacedText(draw, font, size, pos, color, title, false);
			if (fakeBold)
				DrawSpacedText(draw, font, size, ImVec2(pos.x + 1.0f, pos.y), color, title, false);

			if (theme.TituloItalico)
			{
				// Itálico simulado: cisalha os vértices do texto em relação à linha de base
				float baseline = pos.y + size;
				for (int i = firstVertex; i < draw->VtxBuffer.Size; ++i)
					draw->VtxBuffer[i].pos.x += (baseline - draw->VtxBuffer[i].pos.y) * TitleShear;
			}
		}

		// Ícone clicável do cabeçalho; devolve true se clicado
		bool HeaderIcon(const char* id, const char* icon, const char* tooltip, ImVec2 pos, const Theme& theme)
		{
			ImGui::SetCursorScreenPos(pos);
			bool clicked = ImGui::InvisibleButton(id, ImVec2(HeaderIconSize, HeaderIconSize));
			bool hovered = ImGui::IsItemHovered();
			if (hovered)
				ImGui::SetTooltip("%s", tooltip);

			ImGui::GetWindowDrawList()->AddText(Menu::Font::g_AwesomeFont, HeaderIconSize, pos, ToU32(theme.Icones, hovered ? 1.0f : IconIdleAlpha), icon);
			return clicked;
		}

		// Cabeçalho: da borda direita da barra de ícones até a borda direita da janela
		void DrawHeader(const Theme& theme, ImVec2 headerMin, ImVec2 headerMax)
		{
			auto* draw = ImGui::GetWindowDrawList();
			const float height = headerMax.y - headerMin.y;

			draw->AddRectFilled(headerMin, headerMax, ToU32(theme.Paineis, theme.OpacidadePaineis), ImGui::GetStyle().WindowRounding, ImDrawFlags_RoundCornersTopRight);

			// Área de arrasto: o cabeçalho inteiro (os ícones à direita ficam por cima)
			ImGui::SetCursorScreenPos(headerMin);
			ImGui::SetNextItemAllowOverlap();
			ImGui::InvisibleButton("##arrastar", ImVec2(headerMax.x - headerMin.x, height));
			if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left, 0.0f))
				ImGui::SetWindowPos(ImGui::GetWindowPos() + ImGui::GetIO().MouseDelta);

			DrawHeaderTitle(draw, theme, headerMin, headerMax);

			float iconY = headerMin.y + (height - HeaderLine - HeaderIconSize) * 0.5f;
			float x = headerMax.x - 12.0f - HeaderIconSize;
			if (HeaderIcon("##favoritos", IconStar, "Início", ImVec2(x, iconY), theme))
			{
				// TODO bloco 10: abrir a página Início
			}
			x -= HeaderIconSize + HeaderIconGap;
			if (HeaderIcon("##busca", IconSearch, "Buscar", ImVec2(x, iconY), theme))
			{
				// TODO bloco 12: abrir a busca
			}

			draw->AddRectFilled(ImVec2(headerMin.x, headerMax.y - HeaderLine), headerMax, ImGui::GetColorU32(theme.Destaque));
		}

		// Barra de ícones em toda a altura da janela, sólida (sem transparência e sem o fundo por trás).
		// Os botões começam na altura do conteúdo, abaixo do cabeçalho.
		void DrawSidebar(const Theme& theme, ImVec2 min, ImVec2 max, float buttonsTop)
		{
			auto* draw = ImGui::GetWindowDrawList();
			draw->AddRectFilled(min, max, ToU32(theme.BarraLateral, 1.0f), ImGui::GetStyle().WindowRounding, ImDrawFlags_RoundCornersLeft);
			draw->AddLine(ImVec2(max.x - 1.0f, min.y), ImVec2(max.x - 1.0f, max.y), ToU32(theme.Icones, SidebarBorderAlpha));

			const auto& submenus = UIManager::GetSubmenus();
			auto active = UIManager::GetActiveSubmenu();
			ImVec2 pos(min.x, buttonsTop + 6.0f);

			for (size_t i = 0; i < submenus.size(); ++i)
			{
				const auto& submenu = submenus[i];
				if (pos.y + SidebarButtonHeight > max.y)
					break;

				ImGui::PushID(static_cast<int>(i));
				ImGui::SetCursorScreenPos(pos);
				if (ImGui::InvisibleButton("##submenu", ImVec2(SidebarWidth, SidebarButtonHeight)))
				{
					UIManager::SetActiveSubmenu(submenu);
					UIManager::SetShowContentWindow(true);
				}
				bool hovered = ImGui::IsItemHovered();
				if (hovered)
					ImGui::SetTooltip("%s", submenu->m_Name.c_str());

				bool isActive = submenu == active;
				ImVec2 btnMax(pos.x + SidebarWidth, pos.y + SidebarButtonHeight);
				if (isActive)
				{
					draw->AddRectFilled(pos, btnMax, ToU32(theme.Icones, ActiveBgAlpha));
					draw->AddRectFilled(ImVec2(pos.x, pos.y + 8.0f), ImVec2(pos.x + ActiveBarWidth, btnMax.y - 8.0f), ImGui::GetColorU32(theme.Destaque));
				}

				ImU32 iconColor = ToU32(theme.Icones, (isActive || hovered) ? 1.0f : IconIdleAlpha);
				if (!submenu->m_Icon.empty() && Menu::Font::g_AwesomeFont)
				{
					ImVec2 size = Menu::Font::g_AwesomeFont->CalcTextSizeA(SidebarIconSize, FLT_MAX, 0.0f, submenu->m_Icon.c_str());
					ImVec2 iconPos(pos.x + (SidebarWidth - size.x) * 0.5f, pos.y + (SidebarButtonHeight - size.y) * 0.5f);
					draw->AddText(Menu::Font::g_AwesomeFont, SidebarIconSize, iconPos, iconColor, submenu->m_Icon.c_str());
				}
				else
				{
					// Sem ícone: primeira letra do nome
					std::string letter = submenu->m_Name.empty() ? "?" : ToUpperAscii(submenu->m_Name.substr(0, 1));
					ImFont* font = ImGui::GetFont();
					ImVec2 size = font->CalcTextSizeA(SidebarIconSize, FLT_MAX, 0.0f, letter.c_str());
					ImVec2 letterPos(pos.x + (SidebarWidth - size.x) * 0.5f, pos.y + (SidebarButtonHeight - size.y) * 0.5f);
					draw->AddText(font, SidebarIconSize, letterPos, iconColor, letter.c_str());
				}

				ImGui::PopID();
				pos.y += SidebarButtonHeight + 2.0f;
			}
		}

		void DrawTabs(const std::shared_ptr<Submenu>& submenu, const Theme& theme)
		{
			ImVec4 transparent = theme.Destaque;
			transparent.w = 0.0f;

			ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8.0f, 3.0f));
			ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(4.0f, 4.0f));

			float right = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;
			bool first = true;
			for (const auto& category : submenu->m_Categories)
			{
				if (!category)
					continue;

				float width = ImGui::CalcTextSize(category->m_Name.c_str()).x + ImGui::GetStyle().FramePadding.x * 2.0f;
				if (!first)
				{
					ImGui::SameLine();
					if (ImGui::GetCursorScreenPos().x + width > right)
						ImGui::NewLine();
				}
				first = false;

				bool isActive = category == submenu->GetActiveCategory();
				if (!isActive)
				{
					ImGui::PushStyleColor(ImGuiCol_Button, transparent);
					ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGui::GetStyleColorVec4(ImGuiCol_FrameBg));
				}
				if (ImGui::Button(category->m_Name.c_str()))
					submenu->SetActiveCategory(category);
				if (!isActive)
					ImGui::PopStyleColor(2);
			}

			ImGui::PopStyleVar(2);
		}

		// Altura de cada item no último frame, para equilibrar as colunas
		std::unordered_map<const UIItem*, float>& MeasuredHeights()
		{
			static std::unordered_map<const UIItem*, float> heights;
			return heights;
		}

		void DrawColumn(const std::vector<std::shared_ptr<UIItem>>& items)
		{
			auto& heights = MeasuredHeights();
			for (const auto& item : items)
			{
				ImGui::PushID(item.get());
				float start = ImGui::GetCursorPosY();
				item->Draw();
				heights[item.get()] = ImGui::GetCursorPosY() - start;
				ImGui::PopID();
			}
		}

		void DrawCategoryContent(const std::shared_ptr<Category>& category)
		{
			const auto& items = category->GetItems();

			// Uma única peça (ex.: telas desenhadas à mão) ocupa a largura toda
			if (items.size() <= 1)
			{
				category->Draw();
				return;
			}

			// Distribui na ordem, sempre na coluna mais baixa até agora
			auto& heights = MeasuredHeights();
			std::array<std::vector<std::shared_ptr<UIItem>>, 2> columns;
			std::array<float, 2> totals{0.0f, 0.0f};
			for (const auto& item : items)
			{
				if (!item->CanDraw())
					continue;
				auto it = heights.find(item.get());
				float height = it != heights.end() ? it->second : FallbackItemHeight;
				size_t target = totals[0] <= totals[1] ? 0 : 1;
				columns[target].push_back(item);
				totals[target] += height;
			}

			ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(ColumnGap * 0.5f, 0.0f));
			if (ImGui::BeginTable("##colunas", 2, ImGuiTableFlags_SizingStretchSame))
			{
				ImGui::TableNextRow();
				ImGui::TableNextColumn();
				DrawColumn(columns[0]);
				ImGui::TableNextColumn();
				DrawColumn(columns[1]);
				ImGui::EndTable();
			}
			ImGui::PopStyleVar();
		}

		// Visual dos controles só neste layout: checkboxes quadradas e sliders finos
		constexpr int PushedVars = 4;
		constexpr int PushedColors = 5;
		void PushControlStyle(const Theme& theme)
		{
			ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(6.0f, 2.0f));
			ImGui::PushStyleVar(ImGuiStyleVar_GrabMinSize, 8.0f);
			ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8.0f, 6.0f));
			ImGui::PushStyleVar(ImGuiStyleVar_ItemInnerSpacing, ImVec2(8.0f, 4.0f));

			ImGui::PushStyleColor(ImGuiCol_FrameBg, theme.Controles);
			ImGui::PushStyleColor(ImGuiCol_CheckMark, theme.Destaque);
			ImGui::PushStyleColor(ImGuiCol_SliderGrab, theme.Destaque);
			ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, theme.DestaqueHover);
			ImGui::PushStyleColor(ImGuiCol_Text, theme.Texto);
		}

		void PopControlStyle()
		{
			ImGui::PopStyleColor(PushedColors);
			ImGui::PopStyleVar(PushedVars);
		}
	}

	void RenderWuluqiongTheme()
	{
		SyncColorCommandsToStyle();
		const Theme& theme = Wuluqiong::ThemeManager::Current();
		const ImGuiIO& io = ImGui::GetIO();

		ImGui::SetNextWindowSize(InitialSize, ImGuiCond_FirstUseEver);
		ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f), ImGuiCond_FirstUseEver, ImVec2(0.5f, 0.5f));
		ImGui::SetNextWindowSizeConstraints(MinSize, ImVec2(FLT_MAX, FLT_MAX));

		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
		ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
		// O Menu.cpp original força um WindowBg cinza opaco; aqui vale a cor Painéis com a opacidade do tema
		ImVec4 windowBg = theme.Paineis;
		windowBg.w = theme.OpacidadePaineis;
		ImGui::PushStyleColor(ImGuiCol_WindowBg, windowBg);
		ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoMove;
		bool open = ImGui::Begin("##Wuluqiong", nullptr, flags);
		ImGui::PopStyleColor();
		ImGui::PopStyleVar(2);

		if (open)
		{
			const ImVec2 winPos = ImGui::GetWindowPos();
			const ImVec2 winSize = ImGui::GetWindowSize();
			const ImVec2 winMax(winPos.x + winSize.x, winPos.y + winSize.y);
			const float sidebarWidth = SidebarWidth; // o bloco 6 (barra expandida) muda esta largura
			const float headerHeight = HeaderHeight(theme);
			const float contentLeft = winPos.x + sidebarWidth;

			// Fundo só à direita da barra de ícones, do topo ao rodapé (cabeçalho + conteúdo)
			Wuluqiong::Backgrounds::DrawBackground(ImVec2(contentLeft, winPos.y), winMax);

			DrawHeader(theme, ImVec2(contentLeft, winPos.y), ImVec2(winMax.x, winPos.y + headerHeight));
			DrawSidebar(theme, winPos, ImVec2(contentLeft, winMax.y), winPos.y + headerHeight);

			const ImVec2 bodyMin(contentLeft, winPos.y + headerHeight);
			auto submenu = UIManager::GetActiveSubmenu();
			if (submenu)
			{
				ImGui::SetCursorScreenPos(bodyMin);
				ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 6.0f));
				if (ImGui::BeginChild("##abas", ImVec2(0.0f, 0.0f), ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AlwaysUseWindowPadding, ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar))
					DrawTabs(submenu, theme);
				ImGui::EndChild();
				ImGui::PopStyleVar();

				ImGui::SetCursorScreenPos(ImVec2(bodyMin.x, ImGui::GetCursorScreenPos().y));
				ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12.0f, 8.0f));
				if (ImGui::BeginChild("##conteudo", ImVec2(0.0f, 0.0f), ImGuiChildFlags_AlwaysUseWindowPadding, ImGuiWindowFlags_NoBackground))
				{
					ImFont* optionsFont = UIManager::GetOptionsFont();
					if (optionsFont)
						ImGui::PushFont(optionsFont);
					PushControlStyle(theme);

					if (auto category = submenu->GetActiveCategory())
						DrawCategoryContent(category);

					PopControlStyle();
					if (optionsFont)
						ImGui::PopFont();
				}
				ImGui::EndChild();
				ImGui::PopStyleVar();
			}
		}
		ImGui::End();
	}
}
