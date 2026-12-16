#include "Items.hpp"
#include "game/commands/PlayerCommand.hpp"
#include "core/commands/Commands.hpp"
#include "core/backend/FiberPool.hpp"
#include "game/backend/Players.hpp"
#include "wuluqiong/i18n/Translate.hpp" // WULUQIONG: tradução de rótulos e descrições

namespace YimMenu
{
	PlayerCommandItem::PlayerCommandItem(joaat_t id, std::optional<std::string> label_override) :
	    m_Command(Commands::GetCommand<PlayerCommand>(id)),
	    m_LabelOverride(label_override)
	{
	}

	void PlayerCommandItem::Draw()
	{
		if (!m_Command)
		{
			ImGui::Text("%s", Wuluqiong::TrC("Unknown!")); // WULUQIONG: texto traduzido
			return;
		}

		if (ImGui::Button(Wuluqiong::TrLabel(m_LabelOverride.has_value() ? m_LabelOverride.value() : m_Command->GetLabel()))) // WULUQIONG: rótulo traduzido, ID fixo
		{
			FiberPool::Push([this] {
				if (Players::GetSelected().IsValid())
					m_Command->Call(Players::GetSelected());
			});
		}

		if (ImGui::IsItemHovered())
		{
			ImGui::SetTooltip("%s", Wuluqiong::TrC(m_Command->GetDescription())); // WULUQIONG: descrição traduzida
		}
	}
}