#pragma once
#include "core/frontend/manager/UIItem.hpp"

// Ajustes de alinhamento dos itens originais, aplicados SÓ quando o layout Wuluqiong está ativo.
// Nos outros layouts todas as funções se comportam exatamente como o código original.
namespace YimMenu::Wuluqiong
{
	// Rótulo que não cabe: quebra em até 2 linhas; se ainda não couber, corta com reticências
	// e mostra o texto inteiro no tooltip. Devolve true se cortou.
	bool DrawFittedLabel(std::string_view text, float maxWidth);

	// Slider/combo/campo com rótulo: no layout Wuluqiong desenha o rótulo acima (ajustado à coluna),
	// faz o controle ocupar a largura toda e devolve o rótulo escondido ("##...").
	// Nos outros layouts só aplica originalWidth e devolve o rótulo original.
	// rightReserve: espaço deixado livre à direita (estrela de favorito), só no layout Wuluqiong.
	std::string PrepareLabeledWidget(std::string_view label, float originalWidth, float rightReserve = 0.0f);

	// Toggle com rótulo à direita: no layout Wuluqiong o rótulo é desenhado por nós (ajustado ao espaço
	// que sobra) e o toggle recebe o rótulo escondido. Use: Begin, Toggle(WidgetLabel(...)), End.
	void BeginInlineLabeled();
	std::string WidgetLabel(std::string_view label);
	void EndInlineLabeled(std::string_view label, float rightReserve = 0.0f);
	// Tooltip do item: inclui o rótulo inteiro quando ele foi cortado
	std::string DecorateTooltip(std::string_view description);

	// Itens de um Group no layout Wuluqiong: botões seguidos ficam lado a lado e
	// vão para a linha de baixo quando não cabem; sem as subcolunas do original.
	void DrawGroupItems(const std::vector<std::shared_ptr<UIItem>>& items);
}
