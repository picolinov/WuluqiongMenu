#include "LayoutState.hpp"
#include "core/commands/Commands.hpp"
#include "core/commands/ListCommand.hpp"
#include "core/frontend/manager/UIManager.hpp"

namespace YimMenu::Wuluqiong
{
	bool IsWuluqiongLayoutActive()
	{
		auto selector = Commands::GetCommand<ListCommand>("styleselector"_J);
		return selector && selector->GetState() == static_cast<int>(UITheme::Wuluqiong);
	}
}
