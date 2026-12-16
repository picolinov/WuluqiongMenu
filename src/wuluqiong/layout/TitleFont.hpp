#pragma once

namespace YimMenu::Wuluqiong::TitleFont
{
	// Carrega %WINDIR%\Fonts\segoeuib.ttf (Segoe UI Bold) para o título do cabeçalho.
	// Chamado no Menu::SetupFonts, sempre que as fontes são refeitas.
	void Load(ImGuiIO& io);

	// Fonte negrita do título, ou nullptr se o arquivo não existir
	ImFont* GetBold();
}
