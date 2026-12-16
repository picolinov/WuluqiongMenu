// Layout Wuluqiong (esboço docs/esbocos/01-principal.html).
// Nenhuma cor fixa: tudo sai do tema ativo (ThemeManager::Current()) ou do ImGuiStyle calculado a partir dele.
#include "core/frontend/manager/UIManager.hpp"
#include "game/frontend/Menu.hpp"
#include "game/frontend/submenus/Settings/GUISettings.hpp"
#include "wuluqiong/i18n/Translate.hpp"
#include "wuluqiong/layout/LayoutState.hpp"
#include "wuluqiong/layout/TitleFont.hpp"
#include "wuluqiong/media/Backgrounds.hpp"
#include "wuluqiong/submenus/Home.hpp"
#include "wuluqiong/theme/ThemeManager.hpp"
#include <imgui_internal.h>

namespace YimMenu
{
	namespace
	{
		using Wuluqiong::Theme;
		using Wuluqiong::TrC;
		using Wuluqiong::TrLabel;

		// Escala pela altura da tela (1080 px = 1,0)
		constexpr float ReferenceHeight = 1080.0f;
		constexpr float MinScale = 0.75f;
		constexpr float MaxScale = 1.6f;

		// Medidas do esboço em 1080 px (multiplicadas pela escala)
		constexpr float HeaderTitlePadding = 16.0f; // altura do cabeçalho = TamanhoTitulo + isto
		constexpr float HeaderLine = 2.0f;
		constexpr float TitleLetterSpacing = 2.0f;
		constexpr float TitleShear = 0.2f; // inclinação do itálico simulado (proporção, não escala)
		constexpr float HeaderIconSize = 18.0f;
		constexpr float HeaderIconGap = 14.0f;
		constexpr float HeaderIconMargin = 12.0f;
		constexpr float SidebarWidth = 52.0f;          // também a largura da coluna dos ícones
		constexpr float SidebarExpandedWidth = 170.0f; // barra com o nome do submenu (Theme::BarraExpandida)
		constexpr float SidebarNamePadding = 10.0f;
		constexpr float SidebarButtonHeight = 40.0f;
		constexpr float SidebarButtonGap = 2.0f;
		constexpr float SidebarTopGap = 6.0f;
		constexpr float SidebarIconSize = 18.0f;
		constexpr float ActiveBarWidth = 3.0f;
		constexpr float ActiveBarInset = 8.0f;
		constexpr ImVec2 TabsPadding{8.0f, 6.0f};
		constexpr ImVec2 TabFramePadding{8.0f, 3.0f};
		constexpr float TabSpacing = 4.0f;
		constexpr ImVec2 ContentPadding{12.0f, 8.0f};
		constexpr float ColumnGap = 14.0f;

		// Medidas que não escalam
		constexpr float MinColumnWidth = 260.0f; // abaixo disso, uma coluna só
		constexpr float LabelReserve = 0.4f;     // parte da coluna reservada para rótulos à direita
		constexpr float IconIdleAlpha = 0.70f;
		constexpr float ActiveBgAlpha = 0.08f;
		constexpr float SidebarBorderAlpha = 0.06f;
		constexpr float FallbackItemHeight = 120.0f;
		constexpr float SidebarAnimRate = 18.0f; // animação da largura da barra (~0,15 s)

		constexpr const char* IconSearch = "\xef\x80\x82"; // magnifying-glass
		constexpr const char* IconStar = "\xef\x80\x85";   // star

		// Medidas do frame atual, já com a escala aplicada
		struct Metrics
		{
			float Scale = 1.0f;
			ImVec2 WindowSize;
			float HeaderHeight = 0.0f;
			float TitleSize = 0.0f;
			float SidebarWidth = 0.0f;

			float operator()(float value) const
			{
				return value * Scale;
			}
			ImVec2 operator()(ImVec2 value) const
			{
				return ImVec2(value.x * Scale, value.y * Scale);
			}
		};

		Metrics ComputeMetrics(const Theme& theme)
		{
			Metrics m;
			const float height = ImGui::GetIO().DisplaySize.y;
			m.Scale = std::clamp(height > 0.0f ? height / ReferenceHeight : 1.0f, MinScale, MaxScale);

			size_t sizeIndex = 1;
			for (size_t i = 0; i < Wuluqiong::TamanhoMenuValores.size(); ++i)
				if (theme.TamanhoMenu == Wuluqiong::TamanhoMenuValores[i])
					sizeIndex = i;
			m.WindowSize = m(Wuluqiong::TamanhoMenuBase[sizeIndex]);

			m.TitleSize = m(theme.TamanhoTitulo);
			m.HeaderHeight = m(theme.TamanhoTitulo + HeaderTitlePadding);
			m.SidebarWidth = m(theme.BarraExpandida ? SidebarExpandedWidth : SidebarWidth); // largura final (sem animação)
			return m;
		}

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
		float DrawSpacedText(ImDrawList* draw, ImFont* font, float size, float spacing, ImVec2 pos, ImU32 color, std::string_view text, bool measureOnly)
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
				x += width + spacing;
				it += bytes;
			}
			return std::max(0.0f, x - pos.x - spacing);
		}

		void DrawHeaderTitle(ImDrawList* draw, const Theme& theme, const Metrics& m, ImVec2 headerMin, ImVec2 headerMax)
		{
			const float size = m.TitleSize;
			const float spacing = m(TitleLetterSpacing);
			ImFont* bold = theme.TituloNegrito ? Wuluqiong::TitleFont::GetBold() : nullptr;
			ImFont* font = bold ? bold : (Menu::Font::g_DefaultFont ? Menu::Font::g_DefaultFont : ImGui::GetFont());
			// Sem a fonte negrita: simula o negrito desenhando duas vezes com 1 px de deslocamento
			const bool fakeBold = theme.TituloNegrito && !bold;

			std::string title = ToUpperAscii(theme.Titulo);
			ImU32 color = ImGui::GetColorU32(theme.Texto);

			float width = DrawSpacedText(draw, font, size, spacing, {}, color, title, true) + (fakeBold ? 1.0f : 0.0f);
			ImVec2 pos(headerMin.x + (headerMax.x - headerMin.x - width) * 0.5f, headerMin.y + (headerMax.y - headerMin.y - m(HeaderLine) - size) * 0.5f);

			int firstVertex = draw->VtxBuffer.Size;
			DrawSpacedText(draw, font, size, spacing, pos, color, title, false);
			if (fakeBold)
				DrawSpacedText(draw, font, size, spacing, ImVec2(pos.x + 1.0f, pos.y), color, title, false);

			if (theme.TituloItalico)
			{
				// Itálico simulado: cisalha os vértices do texto em relação à linha de base
				float baseline = pos.y + size;
				for (int i = firstVertex; i < draw->VtxBuffer.Size; ++i)
					draw->VtxBuffer[i].pos.x += (baseline - draw->VtxBuffer[i].pos.y) * TitleShear;
			}
		}

		// Ícone clicável do cabeçalho; devolve true se clicado
		bool HeaderIcon(const char* id, const char* icon, const char* tooltip, ImVec2 pos, float size, const Theme& theme)
		{
			ImGui::SetCursorScreenPos(pos);
			bool clicked = ImGui::InvisibleButton(id, ImVec2(size, size));
			bool hovered = ImGui::IsItemHovered();
			if (hovered)
				ImGui::SetTooltip("%s", tooltip);

			ImGui::GetWindowDrawList()->AddText(Menu::Font::g_AwesomeFont, size, pos, ToU32(theme.Icones, hovered ? 1.0f : IconIdleAlpha), icon);
			return clicked;
		}

		// Cabeçalho: da borda direita da barra de ícones até a borda direita da janela
		void DrawHeader(const Theme& theme, const Metrics& m, ImVec2 headerMin, ImVec2 headerMax)
		{
			auto* draw = ImGui::GetWindowDrawList();
			const float height = headerMax.y - headerMin.y;
			const float iconSize = m(HeaderIconSize);

			draw->AddRectFilled(headerMin, headerMax, ToU32(theme.Paineis, theme.OpacidadePaineis), ImGui::GetStyle().WindowRounding, ImDrawFlags_RoundCornersTopRight);

			// Área de arrasto: o cabeçalho inteiro (os ícones à direita ficam por cima). A posição vai para o imgui.ini.
			ImGui::SetCursorScreenPos(headerMin);
			ImGui::SetNextItemAllowOverlap();
			ImGui::InvisibleButton("##arrastar", ImVec2(headerMax.x - headerMin.x, height));
			if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left, 0.0f))
				ImGui::SetWindowPos(ImGui::GetWindowPos() + ImGui::GetIO().MouseDelta);

			DrawHeaderTitle(draw, theme, m, headerMin, headerMax);

			float iconY = headerMin.y + (height - m(HeaderLine) - iconSize) * 0.5f;
			float x = headerMax.x - m(HeaderIconMargin) - iconSize;
			if (HeaderIcon("##favoritos", IconStar, TrC("Home"), ImVec2(x, iconY), iconSize, theme))
				Wuluqiong::OpenHomePage();
			x -= iconSize + m(HeaderIconGap);
			if (HeaderIcon("##busca", IconSearch, "Buscar", ImVec2(x, iconY), iconSize, theme))
			{
				// TODO bloco 12: abrir a busca
			}

			draw->AddRectFilled(ImVec2(headerMin.x, headerMax.y - m(HeaderLine)), headerMax, ImGui::GetColorU32(theme.Destaque));
		}

		// Barra de ícones em toda a altura da janela, sólida (sem transparência e sem o fundo por trás).
		// Os botões começam na altura do conteúdo, abaixo do cabeçalho.
		void DrawSidebar(const Theme& theme, const Metrics& m, ImVec2 min, ImVec2 max, float buttonsTop)
		{
			auto* draw = ImGui::GetWindowDrawList();
			draw->AddRectFilled(min, max, ToU32(theme.BarraLateral, 1.0f), ImGui::GetStyle().WindowRounding, ImDrawFlags_RoundCornersLeft);
			draw->AddLine(ImVec2(max.x - 1.0f, min.y), ImVec2(max.x - 1.0f, max.y), ToU32(theme.Icones, SidebarBorderAlpha));

			const float width = max.x - min.x;
			const float iconColumn = std::min(width, m(SidebarWidth));
			// Nome do submenu à direita do ícone, quando a barra está (ou vai ficando) larga
			const float nameLeft = min.x + iconColumn;
			const float nameRight = max.x - m(SidebarNamePadding);
			const bool showNames = nameRight - nameLeft > m(SidebarNamePadding);
			const float buttonHeight = m(SidebarButtonHeight);
			const float iconSize = m(SidebarIconSize);
			const auto& submenus = UIManager::GetSubmenus();
			auto active = UIManager::GetActiveSubmenu();
			ImVec2 pos(min.x, buttonsTop + m(SidebarTopGap));

			for (size_t i = 0; i < submenus.size(); ++i)
			{
				const auto& submenu = submenus[i];
				if (pos.y + buttonHeight > max.y)
					break;

				ImGui::PushID(static_cast<int>(i));
				ImGui::SetCursorScreenPos(pos);
				if (ImGui::InvisibleButton("##submenu", ImVec2(width, buttonHeight)))
				{
					UIManager::SetActiveSubmenu(submenu);
					UIManager::SetShowContentWindow(true);
				}
				bool hovered = ImGui::IsItemHovered();

				// Nome ao lado do ícone (barra expandida); sem espaço para ele, o nome vai para o tooltip
				ImFont* nameFont = ImGui::GetFont();
				const float nameSize = ImGui::GetFontSize();
				const char* displayName = TrC(submenu->m_Name); // nome traduzido (o nome interno não muda)
				const float nameWidth = nameFont->CalcTextSizeA(nameSize, FLT_MAX, 0.0f, displayName).x;
				const bool nameFits = showNames && nameLeft + nameWidth <= nameRight;
				if (hovered && !nameFits)
					ImGui::SetTooltip("%s", displayName);

				bool isActive = submenu == active;
				ImVec2 btnMax(pos.x + width, pos.y + buttonHeight);
				if (isActive)
				{
					draw->AddRectFilled(pos, btnMax, ToU32(theme.Icones, ActiveBgAlpha));
					draw->AddRectFilled(ImVec2(pos.x, pos.y + m(ActiveBarInset)), ImVec2(pos.x + m(ActiveBarWidth), btnMax.y - m(ActiveBarInset)), ImGui::GetColorU32(theme.Destaque));
				}

				ImU32 iconColor = ToU32(theme.Icones, (isActive || hovered) ? 1.0f : IconIdleAlpha);
				if (!submenu->m_Icon.empty() && Menu::Font::g_AwesomeFont)
				{
					ImVec2 size = Menu::Font::g_AwesomeFont->CalcTextSizeA(iconSize, FLT_MAX, 0.0f, submenu->m_Icon.c_str());
					ImVec2 iconPos(pos.x + (iconColumn - size.x) * 0.5f, pos.y + (buttonHeight - size.y) * 0.5f);
					draw->AddText(Menu::Font::g_AwesomeFont, iconSize, iconPos, iconColor, submenu->m_Icon.c_str());
				}
				else
				{
					// Sem ícone: primeira letra do nome traduzido (um caractere UTF-8 inteiro)
					const std::string_view shown(displayName);
					unsigned int codepoint = 0;
					const int firstBytes = shown.empty() ? 0 : ImTextCharFromUtf8(&codepoint, shown.data(), shown.data() + shown.size());
					std::string letter = firstBytes <= 0 ? "?" : ToUpperAscii(shown.substr(0, static_cast<size_t>(firstBytes)));
					ImFont* font = ImGui::GetFont();
					ImVec2 size = font->CalcTextSizeA(iconSize, FLT_MAX, 0.0f, letter.c_str());
					ImVec2 letterPos(pos.x + (iconColumn - size.x) * 0.5f, pos.y + (buttonHeight - size.y) * 0.5f);
					draw->AddText(font, iconSize, letterPos, iconColor, letter.c_str());
				}

				if (showNames)
				{
					// Cortado na borda enquanto a barra anima
					draw->PushClipRect(ImVec2(nameLeft, pos.y), ImVec2(nameRight, btnMax.y), true);
					draw->AddText(nameFont, nameSize, ImVec2(nameLeft, pos.y + (buttonHeight - nameSize) * 0.5f), iconColor, displayName);
					draw->PopClipRect();
				}

				ImGui::PopID();
				pos.y += buttonHeight + m(SidebarButtonGap);
			}
		}

		void DrawTabs(const std::shared_ptr<Submenu>& submenu, const Theme& theme, const Metrics& m)
		{
			ImVec4 transparent = theme.Destaque;
			transparent.w = 0.0f;

			ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, m(TabFramePadding));
			ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(m(TabSpacing), m(TabSpacing)));

			float right = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;
			bool first = true;
			for (const auto& category : submenu->m_Categories)
			{
				if (!category)
					continue;

				float width = ImGui::CalcTextSize(TrC(category->m_Name)).x + ImGui::GetStyle().FramePadding.x * 2.0f;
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
				if (ImGui::Button(TrLabel(category->m_Name))) // nome traduzido, ID fixo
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

		void DrawColumn(const std::vector<std::shared_ptr<UIItem>>& items, float columnWidth)
		{
			auto& heights = MeasuredHeights();
			// Controles sem largura própria reservam espaço para o rótulo à direita
			ImGui::PushItemWidth(-std::floor(columnWidth * LabelReserve));
			for (const auto& item : items)
			{
				ImGui::PushID(item.get());
				float start = ImGui::GetCursorPosY();
				item->Draw();
				heights[item.get()] = ImGui::GetCursorPosY() - start;
				ImGui::PopID();
			}
			ImGui::PopItemWidth();
		}

		void DrawCategoryContent(const std::shared_ptr<Category>& category, const Metrics& m)
		{
			const auto& items = category->GetItems();

			// Uma única peça (ex.: telas desenhadas à mão) ocupa a largura toda
			if (items.size() <= 1)
			{
				category->Draw();
				return;
			}

			std::vector<std::shared_ptr<UIItem>> drawable;
			for (const auto& item : items)
				if (item->CanDraw())
					drawable.push_back(item);

			const float gap = m(ColumnGap);
			const float available = ImGui::GetContentRegionAvail().x;
			const float columnWidth = std::floor((available - gap) * 0.5f);

			// Coluna estreita demais (escala da fonte ou tamanho Compacto): uma coluna só
			if (columnWidth < MinColumnWidth)
			{
				DrawColumn(drawable, available);
				return;
			}

			// Distribui na ordem, sempre na coluna mais baixa até agora
			auto& heights = MeasuredHeights();
			std::array<std::vector<std::shared_ptr<UIItem>>, 2> columns;
			std::array<float, 2> totals{0.0f, 0.0f};
			for (const auto& item : drawable)
			{
				auto it = heights.find(item.get());
				float height = it != heights.end() ? it->second : FallbackItemHeight;
				size_t target = totals[0] <= totals[1] ? 0 : 1;
				columns[target].push_back(item);
				totals[target] += height;
			}

			// Duas colunas de largura fixa e igual; o espaço entre elas é o padding das células
			ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(gap * 0.5f, 0.0f));
			if (ImGui::BeginTable("##colunas", 2, ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_NoPadOuterX))
			{
				ImGui::TableSetupColumn("##esquerda", ImGuiTableColumnFlags_WidthFixed, columnWidth);
				ImGui::TableSetupColumn("##direita", ImGuiTableColumnFlags_WidthFixed, columnWidth);
				ImGui::TableNextRow();
				ImGui::TableNextColumn();
				DrawColumn(columns[0], columnWidth);
				ImGui::TableNextColumn();
				DrawColumn(columns[1], columnWidth);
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
		const Metrics m = ComputeMetrics(theme);

		// Tamanho sempre calculado (sem redimensionar com o mouse); a posição é a salva no imgui.ini
		ImGui::SetNextWindowSize(m.WindowSize, ImGuiCond_Always);
		ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f), ImGuiCond_FirstUseEver, ImVec2(0.5f, 0.5f));

		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
		ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
		// O Menu.cpp original força um WindowBg cinza opaco; aqui vale a cor Painéis com a opacidade do tema
		ImVec4 windowBg = theme.Paineis;
		windowBg.w = theme.OpacidadePaineis;
		ImGui::PushStyleColor(ImGuiCol_WindowBg, windowBg);
		ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize;
		bool open = ImGui::Begin("##Wuluqiong", nullptr, flags);
		ImGui::PopStyleColor();
		ImGui::PopStyleVar(2);

		if (open)
		{
			const ImVec2 winPos = ImGui::GetWindowPos();
			const ImVec2 winSize = ImGui::GetWindowSize();
			const ImVec2 winMax(winPos.x + winSize.x, winPos.y + winSize.y);
			// Largura da barra de ícones com animação curta ao ligar/desligar os nomes
			static float sidebarWidth = -1.0f;
			if (sidebarWidth < 0.0f || std::abs(m.SidebarWidth - sidebarWidth) < 0.5f)
				sidebarWidth = m.SidebarWidth;
			else
				sidebarWidth += (m.SidebarWidth - sidebarWidth) * std::min(1.0f, io.DeltaTime * SidebarAnimRate);
			const float contentLeft = winPos.x + std::round(sidebarWidth);

			// Fundo só à direita da barra de ícones, do topo ao rodapé (cabeçalho + conteúdo)
			Wuluqiong::Backgrounds::DrawBackground(ImVec2(contentLeft, winPos.y), winMax);

			DrawHeader(theme, m, ImVec2(contentLeft, winPos.y), ImVec2(winMax.x, winPos.y + m.HeaderHeight));
			DrawSidebar(theme, m, winPos, ImVec2(contentLeft, winMax.y), winPos.y + m.HeaderHeight);

			const ImVec2 bodyMin(contentLeft, winPos.y + m.HeaderHeight);
			auto submenu = UIManager::GetActiveSubmenu();
			if (submenu)
			{
				// Abas: fixas (não rolam)
				ImGui::SetCursorScreenPos(bodyMin);
				ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, m(TabsPadding));
				if (ImGui::BeginChild("##abas", ImVec2(0.0f, 0.0f), ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AlwaysUseWindowPadding, ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse))
					DrawTabs(submenu, theme, m);
				ImGui::EndChild();
				ImGui::PopStyleVar();

				// Conteúdo: a única área que rola
				ImGui::SetCursorScreenPos(ImVec2(bodyMin.x, ImGui::GetCursorScreenPos().y));
				ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, m(ContentPadding));
				if (ImGui::BeginChild("##conteudo", ImVec2(0.0f, 0.0f), ImGuiChildFlags_AlwaysUseWindowPadding, ImGuiWindowFlags_NoBackground))
				{
					ImFont* optionsFont = UIManager::GetOptionsFont();
					if (optionsFont)
						ImGui::PushFont(optionsFont);
					PushControlStyle(theme);

					if (auto category = submenu->GetActiveCategory())
						DrawCategoryContent(category, m);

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

	ImVec2 Wuluqiong::GetBackgroundAreaSize()
	{
		const Metrics m = ComputeMetrics(Wuluqiong::ThemeManager::Current());
		return ImVec2(std::round(m.WindowSize.x - m.SidebarWidth), std::round(m.WindowSize.y));
	}
}
