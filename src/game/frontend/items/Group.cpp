#include "Items.hpp"
#include "core/commands/Command.hpp"
#include "core/commands/Commands.hpp"
#include "core/backend/FiberPool.hpp"
#include "game/frontend/Menu.hpp"
#include "wuluqiong/layout/LayoutState.hpp" // WULUQIONG: título de grupo do layout Wuluqiong
#include "wuluqiong/layout/LayoutWidgets.hpp" // WULUQIONG: botões em fluxo no layout Wuluqiong
#include "wuluqiong/i18n/Translate.hpp" // WULUQIONG: tradução dos títulos de grupo

namespace YimMenu
{
	Group::Group(const std::string& name, int items_per_column) :
	    m_Name(name),
	    m_ItemsPerColumn(items_per_column)
	{
	}

	void Group::Draw()
	{
		// WULUQIONG: no layout Wuluqiong o título é centralizado, um pouco maior e sem separador
		if (!m_Name.empty() && Wuluqiong::IsWuluqiongLayoutActive())
		{
			ImGui::PushFont(Menu::Font::g_ChildTitleFont, ImGui::GetFontSize() + 3.0f);
			const char* title = Wuluqiong::TrC(m_Name); // WULUQIONG: título traduzido
			float textWidth = ImGui::CalcTextSize(title).x;
			ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, (ImGui::GetContentRegionAvail().x - textWidth) * 0.5f));
			ImGui::TextUnformatted(title);
			ImGui::PopFont();
			ImGui::Spacing();
		}
		else if (!m_Name.empty())
		{
			ImGui::PushFont(Menu::Font::g_ChildTitleFont);
			ImGui::Text("%s", Wuluqiong::TrC(m_Name)); // WULUQIONG: título traduzido
			ImGui::PopFont();
			ImGui::Separator();
			ImGui::Spacing();
		}

		// WULUQIONG: no layout Wuluqiong os botões fluem e quebram linha; sem as subcolunas (que estouravam a coluna)
		if (Wuluqiong::IsWuluqiongLayoutActive())
		{
			Wuluqiong::DrawGroupItems(m_Items);
			return;
		}

		int item_count = 0;

		ImGui::BeginGroup();
		for (auto& item : m_Items)
		{
			if (!item->CanDraw())
				continue;

			item->Draw();
			item_count++;

			if (m_ItemsPerColumn != -1 && item_count % m_ItemsPerColumn == 0)
			{
				ImGui::EndGroup();
				ImGui::SameLine();
				ImGui::BeginGroup();
			}
		}
		ImGui::EndGroup();
	}
}