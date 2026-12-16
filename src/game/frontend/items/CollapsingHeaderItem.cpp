#include "Items.hpp"
#include "wuluqiong/i18n/Translate.hpp" // WULUQIONG: tradução do nome do cabeçalho

namespace YimMenu
{
	CollapsingHeaderItem::CollapsingHeaderItem(const std::string& name) :
	    m_Name(name)
	{
	}

	void CollapsingHeaderItem::Draw()
	{
		if (ImGui::CollapsingHeader(Wuluqiong::TrLabel(m_Name))) // WULUQIONG: nome traduzido, ID fixo (o estado aberto/fechado não se perde)
		{
			for (auto& item : m_Items)
			{
				if (item->CanDraw())
					item->Draw();
			}
		}
	}
}