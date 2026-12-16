#include "Items.hpp"
#include "core/backend/FiberPool.hpp"
#include "wuluqiong/i18n/Translate.hpp" // WULUQIONG: tradução dos textos da tela

namespace YimMenu
{
	Button::Button(const std::string_view& name, std::function<void()> onClick, const ImVec2 size, const std::string_view& information) :
	    m_Name(name),
	    m_Information(information),
	    m_OnClick(onClick),
	    m_Size(size)
	{
	}

	void Button::Draw()
	{
		if (ImGui::Button(Wuluqiong::TrLabel(m_Name), m_Size)) // WULUQIONG: texto traduzido
		{
			if (m_OnClick != nullptr)
			{
				FiberPool::Push([&] {
					m_OnClick();
				});
			}
		}
	}
}