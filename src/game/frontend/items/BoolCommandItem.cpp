#include "Items.hpp"
#include "core/commands/Commands.hpp"
#include "core/commands/Command.hpp"
#include "core/commands/LoopedCommand.hpp"
#include "core/frontend/widgets/toggle/imgui_toggle.hpp"
#include "wuluqiong/layout/LayoutWidgets.hpp" // WULUQIONG: alinhamento no layout Wuluqiong
#include "wuluqiong/i18n/Translate.hpp" // WULUQIONG: tradução de rótulos e descrições
#include "wuluqiong/Favorites.hpp" // WULUQIONG: estrela de favorito

namespace YimMenu
{
	BoolCommandItem::BoolCommandItem(joaat_t id, std::optional<std::string> label_override) :
	    m_Command(Commands::GetCommand<BoolCommand>(id)),
	    m_LabelOverride(label_override)
	{
	}

	void BoolCommandItem::Draw()
	{
		if (!m_Command)
		{
			ImGui::Text("%s", Wuluqiong::TrC("Unknown!")); // WULUQIONG: texto traduzido
			return;
		}

		bool enabled = m_Command->GetState();
		// WULUQIONG: no layout Wuluqiong o rótulo é ajustado à coluna (quebra/corta); nos outros, igual ao original
		std::string_view label = Wuluqiong::TrLabel(m_LabelOverride.has_value() ? m_LabelOverride.value() : m_Command->GetLabel()); // WULUQIONG: rótulo traduzido, ID fixo
		Wuluqiong::BeginInlineLabeled();
		if (ImGui::Toggle(Wuluqiong::WidgetLabel(label).c_str(), &enabled))
			m_Command->SetState(enabled);
		Wuluqiong::EndInlineLabeled(label, Wuluqiong::Favorites::StarReserve()); // WULUQIONG: espaço para a estrela de favorito

		// TODO: refactor this

		auto windowLabel = std::format("{} Hotkey", m_Command->GetLabel());

		if (ImGui::IsItemHovered())
		{
			ImGui::SetTooltip("%s", Wuluqiong::DecorateTooltip(Wuluqiong::Tr(m_Command->GetDescription())).c_str()); // WULUQIONG: descrição traduzida; rótulo cortado vai para o tooltip
			if (GetAsyncKeyState(VK_OEM_3) & 0x8000)
				ImGui::OpenPopup(std::format("{} Hotkey", m_Command->GetLabel()).data());
		}

		ImGui::SetNextWindowSize(ImVec2(500, 120));
		if (ImGui::BeginPopupModal(windowLabel.data(), nullptr, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar))
		{
			ImGui::BulletText("%s", Wuluqiong::TrC("Hover over the command name to change its hotkey")); // WULUQIONG: texto traduzido
			ImGui::BulletText("%s", Wuluqiong::TrC("Press any registered key to remove")); // WULUQIONG: texto traduzido
			ImGui::Separator();


			ImGui::Spacing();
			if (ImGui::Button(Wuluqiong::TrLabel("Close")) || ((!ImGui::IsWindowHovered() && !ImGui::IsAnyItemHovered()) && ImGui::IsMouseClicked(ImGuiMouseButton_Left))) // WULUQIONG: texto traduzido
				ImGui::CloseCurrentPopup();

			ImGui::EndPopup();
		}

		Wuluqiong::Favorites::DrawFavoriteStar(m_Command); // WULUQIONG: estrela de favorito
	}
}