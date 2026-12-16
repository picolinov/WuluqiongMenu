#include "Category.hpp"
#include "wuluqiong/i18n/Translate.hpp" // WULUQIONG: tradução dos nomes de categoria

namespace YimMenu
{
	void Category::Draw()
	{
		for (auto& item : m_Items)
			item->Draw();
	}

	int Category::GetLength()
	{
		// WULUQIONG: mede o nome traduzido e sem guardar em cache (o idioma e a fonte podem mudar com o menu aberto)
		m_Length = std::max(ImGui::CalcTextSize(Wuluqiong::TrC(m_Name)).x + 25.0f, 75.0f);
		return m_Length.value();
	}
}