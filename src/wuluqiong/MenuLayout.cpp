#include "MenuLayout.hpp"

#include "core/commands/BoolCommand.hpp"
#include "core/frontend/manager/UIManager.hpp"
#include "core/renderer/Renderer.hpp"
#include "game/frontend/items/Items.hpp"
#include "wuluqiong/submenus/Home.hpp"

namespace YimMenu::Features
{
	// Mostra o submenu Debug na lista. A troca é feita no Renderer (SyncDebugSubmenu), não aqui,
	// para a lista de submenus só mudar na mesma thread que a desenha.
	static BoolCommand _WlqShowDebug{"wlqshowdebug", "Mostrar aba Debug", "Mostra o submenu Debug na lista de abas", false};
}

namespace YimMenu::Wuluqiong
{
	namespace
	{
#define ICON_FA_GUN "\xee\x86\x9b"   // U+E19B
#define ICON_FA_SHIRT "\xef\x95\x93" // U+F553
#define ICON_FA_CODE "\xef\x84\xa1"  // U+F121

		// Antes do callback do menu (-1) e da manutenção dos fundos (100)
		constexpr uint32_t DebugSyncPriority = 101;

		std::shared_ptr<Submenu> g_DebugSubmenu;

		std::shared_ptr<Submenu> FindSubmenu(std::string_view name)
		{
			for (const auto& submenu : UIManager::GetSubmenus())
				if (submenu && submenu->m_Name == name)
					return submenu;
			return nullptr;
		}

		std::shared_ptr<Category> FindCategory(const Submenu& submenu, std::string_view name)
		{
			for (const auto& category : submenu.m_Categories)
				if (category && category->m_Name == name)
					return category;
			return nullptr;
		}

		std::shared_ptr<Group> FindGroup(const Category& category, std::string_view name)
		{
			for (const auto& item : category.GetItems())
				if (auto group = std::dynamic_pointer_cast<Group>(item); group && group->GetName() == name)
					return group;
			return nullptr;
		}

		// Tira a categoria do submenu de origem e a coloca num submenu novo, no fim da lista
		void MoveCategoryToNewSubmenu(Submenu& from, std::string_view category_name, std::string_view submenu_name, std::string_view icon)
		{
			auto category = FindCategory(from, category_name);
			if (!category)
				return;

			from.RemoveCategory(category);
			auto submenu = std::make_shared<Submenu>(std::string(submenu_name), std::string(icon));
			submenu->AddCategory(std::move(category));
			UIManager::AddSubmenu(std::move(submenu));
		}

		// Tira um grupo da categoria e devolve uma categoria nova só com ele
		std::shared_ptr<Category> SplitGroup(Category& from, std::string_view group_name, std::string_view category_name)
		{
			auto group = FindGroup(from, group_name);
			if (!group)
				return nullptr;

			from.RemoveItem(group);
			auto category = std::make_shared<Category>(category_name);
			category->AddItem(std::move(group));
			return category;
		}

		// Reordena as categorias pelos nomes; as que não estão na lista ficam no fim, na ordem atual
		void SetCategoryOrder(Submenu& submenu, const std::vector<std::string_view>& names)
		{
			std::vector<std::shared_ptr<Category>> ordered;
			ordered.reserve(submenu.m_Categories.size());

			for (auto name : names)
				if (auto category = FindCategory(submenu, name); category && std::ranges::find(ordered, category) == ordered.end())
					ordered.push_back(std::move(category));

			for (const auto& category : submenu.m_Categories)
				if (std::ranges::find(ordered, category) == ordered.end())
					ordered.push_back(category);

			submenu.m_Categories = std::move(ordered);
		}

		void ReorganizeSelf(Submenu& self)
		{
			MoveCategoryToNewSubmenu(self, "Weapons", "Weapons", ICON_FA_GUN);

			if (auto outfits = FindCategory(self, "Outfit Editor"))
			{
				outfits->m_Name = "Outfits";
				MoveCategoryToNewSubmenu(self, "Outfits", "Outfits", ICON_FA_SHIRT);
			}

			// Main fica com Globals, Tools e Wanted; Movement e Special Ability viram categorias próprias
			if (auto main = FindCategory(self, "Main"))
			{
				if (auto movement = SplitGroup(*main, "Movement", "Movement"))
					self.AddCategory(std::move(movement));
				if (auto special = SplitGroup(*main, "Special Ability", "Special Ability"))
					self.AddCategory(std::move(special));

				SetCategoryOrder(self, {"Main", "Movement", "Special Ability"});
				self.SetActiveCategory(main);
			}
		}

		void ReorganizeSettings(Submenu& settings)
		{
			MoveCategoryToNewSubmenu(settings, "Lua Scripts", "Lua Scripts", ICON_FA_CODE);

			if (auto gui = FindCategory(settings, "GUI"))
			{
				auto developer = std::make_shared<Group>("Desenvolvedor");
				developer->AddItem(std::make_shared<BoolCommandItem>("wlqshowdebug"_J));
				gui->AddItem(std::move(developer));
			}

			SetCategoryOrder(settings, {"Appearance", "Backgrounds", "Language", "GUI", "Customize", "Hotkeys", "Game"});
			if (!settings.m_Categories.empty())
				settings.SetActiveCategory(settings.m_Categories.front());
		}

		// Tira ou devolve o Debug da lista conforme "wlqshowdebug" (ligado, volta no fim)
		void SyncDebugSubmenu()
		{
			if (!g_DebugSubmenu)
				return;

			const bool show = Features::_WlqShowDebug.GetState();
			const auto& submenus = UIManager::GetSubmenus();
			const bool listed = std::ranges::find(submenus, g_DebugSubmenu) != submenus.end();

			if (show && !listed)
				UIManager::AddSubmenu(std::shared_ptr<Submenu>(g_DebugSubmenu));
			else if (!show && listed)
				UIManager::RemoveSubmenu(g_DebugSubmenu);
		}
	}

	void ApplyWuluqiongLayout()
	{
		if (auto self = FindSubmenu("Self"))
			ReorganizeSelf(*self);

		if (auto settings = FindSubmenu("Settings"))
			ReorganizeSettings(*settings);

		UIManager::AddSubmenu(std::make_shared<Home>());
		UIManager::SetSubmenuOrder({"Home", "Self", "Weapons", "Outfits", "Vehicle", "Teleport", "World", "Network", "Players", "Recovery", "Lua Scripts", "Settings", "Debug"});

		g_DebugSubmenu = FindSubmenu("Debug");
		SyncDebugSubmenu();
		Renderer::AddRendererCallback(SyncDebugSubmenu, DebugSyncPriority);

		OpenHomePage();
	}
}
