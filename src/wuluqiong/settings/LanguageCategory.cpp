#include "LanguageCategory.hpp"
#include "game/frontend/items/Items.hpp"

namespace YimMenu::Wuluqiong
{
	namespace
	{
		void DrawLanguageHint()
		{
			ImGui::Spacing();
			ImGui::TextDisabled("Para corrigir uma tradução sem recompilar, edite lang\\pt_BR.json na pasta do menu.");
			ImGui::TextDisabled("O arquivo é lido quando o menu carrega. Textos sem tradução vão para lang\\faltando.txt.");
		}
	}

	std::shared_ptr<Category> BuildLanguageCategory()
	{
		auto category = std::make_shared<Category>("Language");
		auto group = std::make_shared<Group>("Idioma", 1);
		group->AddItem(std::make_shared<ListCommandItem>("wlqlanguage"_J));
		group->AddItem(std::make_shared<BoolCommandItem>("wlqlogmissing"_J));
		category->AddItem(group);
		category->AddItem(std::make_shared<ImGuiItem>(DrawLanguageHint));
		return category;
	}
}
