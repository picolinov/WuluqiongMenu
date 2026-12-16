#pragma once

namespace YimMenu::Wuluqiong
{
	// true quando o layout selecionado em "UI Style" é o Wuluqiong.
	// Use isto em vez de consultar o styleselector espalhado pelo código.
	bool IsWuluqiongLayoutActive();

	// Tamanho em pixels do retângulo do fundo no layout Wuluqiong (cabeçalho + conteúdo, sem a barra de ícones),
	// com o tamanho do menu e a escala da tela atuais
	ImVec2 GetBackgroundAreaSize();
}
