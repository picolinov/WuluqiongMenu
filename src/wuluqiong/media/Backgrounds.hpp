#pragma once
#include "Texture.hpp"
#include "wuluqiong/theme/Theme.hpp"

namespace YimMenu::Wuluqiong::Backgrounds
{
	// Cria a pasta fundos com os 3 fundos padrão (se ela não existir) e registra a manutenção por frame.
	// Chamado pelo ThemeManager::Init, antes de carregar o tema.
	void Init();

	std::filesystem::path GetFolder();

	struct Entry
	{
		std::string Nome; // nome do arquivo, UTF-8
		bool IsGif = false;
	};

	// Arquivos .png/.jpg/.jpeg/.gif da pasta (sem subpastas), ordenados por nome
	const std::vector<Entry>& List();
	// Relê a pasta e recarrega o fundo atual (sem piscar)
	void Reload();

	// Miniatura (primeiro quadro, até 192 px de largura). Carrega na primeira chamada;
	// todas são liberadas quando ninguém pede miniatura por alguns frames (categoria fechada).
	std::shared_ptr<AnimatedImage> GetThumbnail(std::string_view nome);

	// Fundo por aba ligado (comando wlqbgpertab)
	bool IsPerTabEnabled();
	// Arquivo de fundo que vale para um submenu (vazio = sem fundo)
	std::string Resolve(const Theme& theme, std::string_view submenu);

	// Desenha o fundo do tema ativo no retângulo dado (na janela atual, logo depois do ImGui::Begin).
	// O layout passa a área da borda direita da barra de ícones até a borda direita da janela.
	void DrawBackground(ImVec2 min, ImVec2 max);
}
