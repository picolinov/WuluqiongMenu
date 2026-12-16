#include "UIManager.hpp"
#include "game/pointers/Pointers.hpp"
#include "game/frontend/Menu.hpp"
#include "core/commands/ListCommand.hpp"

namespace YimMenu::Features
{
	static const std::vector<std::pair<int, const char*>> g_StyleOptions = {
		{0, "Classic"},
		{1, "Modern"},
		{2, "Modern (Vertical)"},
	    {3, "Modern (Modular)"},
	    {4, "Wuluqiong"}, // WULUQIONG: layout novo
	};

	// Expose as global reference so other code can use it
	static ListCommand _StyleSelector{
		"styleselector",
		"UI Style",
		"Choose the UI style",
		g_StyleOptions,
		4}; // WULUQIONG: o layout Wuluqiong é o padrão
}

namespace YimMenu
{
	void UIManager::AddSubmenuImpl(const std::shared_ptr<Submenu>&& submenu)
	{
		if (!m_ActiveSubmenu)
			m_ActiveSubmenu = submenu;

		m_Submenus.push_back(std::move(submenu));
	}

	void UIManager::RemoveSubmenuImpl(const std::shared_ptr<Submenu>& submenu)
	{
		std::erase(m_Submenus, submenu);

		if (m_ActiveSubmenu == submenu)
			m_ActiveSubmenu = m_Submenus.empty() ? nullptr : m_Submenus.front();
	}

	// WULUQIONG: ordem dos submenus (src/wuluqiong/MenuLayout.cpp)
	void UIManager::SetSubmenuOrderImpl(const std::vector<std::string_view>& names)
	{
		std::vector<std::shared_ptr<Submenu>> ordered;
		ordered.reserve(m_Submenus.size());

		for (auto name : names)
			for (const auto& submenu : m_Submenus)
				if (submenu && submenu->m_Name == name && std::ranges::find(ordered, submenu) == ordered.end())
					ordered.push_back(submenu);

		for (const auto& submenu : m_Submenus)
			if (std::ranges::find(ordered, submenu) == ordered.end())
				ordered.push_back(submenu);

		m_Submenus = std::move(ordered);
	}

	void UIManager::SetActiveSubmenuImpl(const std::shared_ptr<Submenu> submenu)
	{
		m_ActiveSubmenu = submenu;
	}

	void UIManager::DrawImpl()
	{
		int selectedIndex = Features::_StyleSelector.GetState();

		// Render the selected theme based on the index, append when adding new themes
		switch (static_cast<UITheme>(selectedIndex))
		{
		case UITheme::Classic:
			RenderClassicTheme();
			break;
		case UITheme::Modern:
			RenderModernTheme();
			break;
		case UITheme::ModernV:
			RenderModernVTheme();
			break;
		case UITheme::Modular:
			RenderModularTheme();
			break;
		case UITheme::Wuluqiong: // WULUQIONG: layout novo
			RenderWuluqiongTheme();
			break;
		default:
			RenderClassicTheme(); // Default theme
			break;
		}
	}

	std::shared_ptr<Submenu> UIManager::GetActiveSubmenuImpl()
	{
		return m_ActiveSubmenu;
	}

	std::shared_ptr<Category> UIManager::GetActiveCategoryImpl()
	{
		if (m_ActiveSubmenu)
		{
			return m_ActiveSubmenu->GetActiveCategory();
		}

		return nullptr;
	}
}