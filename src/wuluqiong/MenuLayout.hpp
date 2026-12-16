#pragma once

namespace YimMenu::Wuluqiong
{
	// Reorganiza os submenus criados em Menu::Init() na estrutura do Wuluqiong (docs/esbocos/05-estrutura.html).
	// Só move categorias e grupos já existentes: nenhum comando muda e os nomes internos continuam em inglês.
	void ApplyWuluqiongLayout();
}
