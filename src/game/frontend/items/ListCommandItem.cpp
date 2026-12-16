#include "Items.hpp"
#include "core/commands/Command.hpp"
#include "core/commands/Commands.hpp"
#include "core/commands/ListCommand.hpp"
#include "core/frontend/widgets/toggle/imgui_toggle.hpp"
#include "wuluqiong/layout/LayoutWidgets.hpp" // WULUQIONG: alinhamento no layout Wuluqiong
#include "wuluqiong/i18n/Translate.hpp" // WULUQIONG: tradução de rótulos e opções
#include "wuluqiong/Favorites.hpp" // WULUQIONG: estrela de favorito

namespace YimMenu
{
	ListCommandItem::ListCommandItem(joaat_t id, std::optional<std::string> label_override) :
	    m_Command(Commands::GetCommand<ListCommand>(id)),
	    m_LabelOverride(label_override)
	{
	}

	void ListCommandItem::Draw()
	{
		if (!m_Command)
		{
			ImGui::Text("%s", Wuluqiong::TrC("Unknown list!")); // WULUQIONG: texto traduzido
			return;
		}

		int current_val = m_Command->GetState();
		auto& list = m_Command->GetList();
		const char* largest_string = "";
		std::size_t largest_string_len = 0;

		if (!m_SelectedItem.has_value() || !m_ItemWidth.has_value())
		{
			for (auto& item : list)
			{
				if (item.first == current_val)
				{
					m_SelectedItem = item.second;
				}

				int length = strlen(item.second);
				if (length > largest_string_len)
				{
					largest_string = item.second;
					largest_string_len = length;
				}
			}

			if (!m_SelectedItem.has_value())
				m_SelectedItem = "";

			auto size = ImGui::CalcTextSize(Wuluqiong::TrC(largest_string)); // WULUQIONG: largura pela opção traduzida
			m_ItemWidth = size.x + 40.0f;
		}

		auto fittedLabel = Wuluqiong::PrepareLabeledWidget(Wuluqiong::TrLabel(m_LabelOverride.value_or(m_Command->GetLabel())), m_ItemWidth.value(), Wuluqiong::Favorites::StarReserve()); // WULUQIONG: largura/rótulo no layout Wuluqiong; espaço para a estrela; rótulo traduzido, ID fixo
		if (ImGui::BeginCombo(fittedLabel.c_str(), Wuluqiong::TrC(m_SelectedItem.value()))) // WULUQIONG: opção traduzida
		{
			for (auto& el : list)
			{
				if (ImGui::Selectable(Wuluqiong::TrLabel(el.second), el.first == current_val)) // WULUQIONG: opção traduzida, ID fixo
				{
					current_val = el.first;
					m_Command->SetState(el.first);
				}

				if (el.first == current_val)
				{
					m_SelectedItem = el.second; // just in case
					ImGui::SetItemDefaultFocus();
				}
			}
			ImGui::EndCombo();
		}

		Wuluqiong::Favorites::DrawFavoriteStar(m_Command); // WULUQIONG: estrela de favorito
	}
}