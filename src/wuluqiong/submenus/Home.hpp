#pragma once
#include "core/frontend/manager/UIManager.hpp"

namespace YimMenu::Wuluqiong
{
	// Página Início (docs/esbocos/06-inicio.html): resumo do jogador, perfil ativo, atalhos e favoritos
	class Home : public Submenu
	{
	public:
		Home();
	};

	// Torna a página Início o submenu ativo (estrela do cabeçalho do layout Wuluqiong)
	void OpenHomePage();
}
