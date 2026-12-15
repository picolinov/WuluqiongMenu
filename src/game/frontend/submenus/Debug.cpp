#include "Debug.hpp"

#include "Debug/Misc.hpp"
#include "Debug/Globals.hpp"
#include "Debug/Locals.hpp"
#include "Debug/Scripts.hpp"
#include "game/frontend/items/Items.hpp"
#include "wuluqiong/debug/MediaTest.hpp" // WULUQIONG: teste temporário (bloco 4)

namespace YimMenu::Submenus
{
	Debug::Debug() :
		#define ICON_FA_ARROW_RIGHT "\xef\x84\xa0"
	    Submenu::Submenu("Debug", ICON_FA_ARROW_RIGHT)
	{
		AddCategory(BuildMiscMenu());
		AddCategory(BuildGlobalsMenu());
		AddCategory(BuildLocalsMenu());
		AddCategory(BuildScriptsMenu());
		AddCategory(Wuluqiong::BuildMediaTestCategory()); // WULUQIONG: teste temporário de imagens/GIFs (bloco 4)
	}
}