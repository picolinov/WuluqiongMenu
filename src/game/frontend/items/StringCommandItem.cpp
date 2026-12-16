#include "Items.hpp"
#include "core/commands/Commands.hpp"
#include "core/commands/StringCommand.hpp"
#include "imgui.h"
#include "wuluqiong/layout/LayoutWidgets.hpp" // WULUQIONG: alinhamento no layout Wuluqiong
#include "wuluqiong/i18n/Translate.hpp" // WULUQIONG: tradução de rótulos

namespace YimMenu
{
	StringCommandItem::StringCommandItem(joaat_t id, std::optional<std::string> label_override) :
	    m_Command(Commands::GetCommand<StringCommand>(id)),
	    m_LabelOverride(label_override)
	{
	}

	void StringCommandItem::Draw()
	{
		if (!m_Command)
		{
			ImGui::Text("%s", Wuluqiong::TrC("Unknown string command!")); // WULUQIONG: texto traduzido
			return;
		}

		std::string current_value = m_Command->GetString();
		char buffer[256];
		memset(buffer, 0, sizeof(buffer));
		memcpy(buffer, current_value.c_str(), current_value.size());

		auto fittedLabel = Wuluqiong::PrepareLabeledWidget(Wuluqiong::TrLabel(m_LabelOverride.value_or(m_Command->GetLabel())), 300.0f); // WULUQIONG: largura/rótulo no layout Wuluqiong; rótulo traduzido, ID fixo
		if (ImGui::InputText(fittedLabel.c_str(), buffer, sizeof(buffer)))
		{
			m_Command->SetStringValue(buffer);
		}
	}
}
