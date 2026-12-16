#pragma once

// Tradução dos textos do menu (inglês -> português).
// Base embutida: translations/pt_BR.json (gerada no build em EmbeddedPtBR.cpp).
// Por cima dela, se existir: %APPDATA%\Wuluqiong\lang\pt_BR.json (corrigir sem recompilar; lida ao carregar o menu).
namespace YimMenu::Wuluqiong
{
	// Português ligado e com tradução: devolve a tradução; senão, o próprio texto.
	// Sem alocar memória (busca num unordered_map). Pode ser chamada de qualquer thread.
	std::string_view Tr(std::string_view english);

	// Igual ao Tr, mas com '\0' no fim, para APIs que pedem const char*.
	// O ponteiro vale até 16 chamadas seguintes de TrC/TrLabel na mesma thread.
	const char* TrC(std::string_view english);

	// Rótulo que também é ID do ImGui: "traduzido###original". O "###" faz o ID depender só do texto
	// original, então o ID não muda ao trocar de idioma. Um "##"/"###" que já exista no original é respeitado.
	// O ponteiro vale até 16 chamadas seguintes de TrC/TrLabel na mesma thread.
	const char* TrLabel(std::string_view english);

	// Idioma do menu (comando wlqlanguage)
	bool IsPortuguese();
}
