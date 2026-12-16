#include "Items.hpp"
#include "wuluqiong/i18n/Translate.hpp" // WULUQIONG: tradução do nome da aba

namespace YimMenu
{
	TabItem::TabItem(const std::string& name) :
	    m_Name(name)
	{
	}

	void TabItem::Draw()
	{
		if (ImGui::BeginTabItem(Wuluqiong::TrLabel(m_Name))) // WULUQIONG: nome traduzido, ID fixo
		{
			for (auto& item : m_Items)
			{
				if (item->CanDraw())
					item->Draw();
			}
			ImGui::EndTabItem();
		}
	}
}
