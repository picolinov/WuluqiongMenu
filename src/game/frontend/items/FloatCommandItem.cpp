#include "Items.hpp"
#include "core/commands/Command.hpp"
#include "core/commands/Commands.hpp"
#include "core/commands/FloatCommand.hpp"
#include "core/frontend/widgets/toggle/imgui_toggle.hpp"
#include "wuluqiong/layout/LayoutWidgets.hpp" // WULUQIONG: alinhamento no layout Wuluqiong
#include "wuluqiong/i18n/Translate.hpp" // WULUQIONG: tradução de rótulos
#include "wuluqiong/Favorites.hpp" // WULUQIONG: estrela de favorito

namespace YimMenu
{
	FloatCommandItem::FloatCommandItem(joaat_t id, std::optional<std::string> label_override, bool use_slider) :
	    m_useSlider(use_slider),
	    m_Command(Commands::GetCommand<FloatCommand>(id)),
	    m_LabelOverride(label_override)
	{
	}

	void FloatCommandItem::Draw()
	{
		if (!m_Command)
		{
			ImGui::Text("%s", Wuluqiong::TrC("Unknown!")); // WULUQIONG: texto traduzido
			return;
		}

		auto value = m_Command->GetState();
		auto label = Wuluqiong::TrLabel(m_LabelOverride.has_value() ? m_LabelOverride.value() : m_Command->GetLabel()); // WULUQIONG: rótulo traduzido, ID fixo
		if (!m_Command->GetMinimum().has_value() || !m_Command->GetMaximum().has_value() || !m_useSlider)
		{
			auto fittedLabel = Wuluqiong::PrepareLabeledWidget(label, 150, Wuluqiong::Favorites::StarReserve()); // WULUQIONG: largura/rótulo no layout Wuluqiong; espaço para a estrela
			if (ImGui::InputFloat(fittedLabel.c_str(), &value))
			{
				m_Command->SetState(value);
			}
		}
		else
		{
			auto fittedLabel = Wuluqiong::PrepareLabeledWidget(label, 150, Wuluqiong::Favorites::StarReserve()); // WULUQIONG: largura/rótulo no layout Wuluqiong; espaço para a estrela
			if (ImGui::SliderFloat(fittedLabel.c_str(), &value, m_Command->GetMinimum().value(), m_Command->GetMaximum().value()))
			{
				m_Command->SetState(value);
			}
		}

		Wuluqiong::Favorites::DrawFavoriteStar(m_Command); // WULUQIONG: estrela de favorito
	}
}