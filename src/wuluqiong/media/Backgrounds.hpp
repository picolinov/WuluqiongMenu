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

	// Tamanho mínimo para os encaixes; imagem menor aparece sempre centralizada, no tamanho original
	inline constexpr int MinWidth = 480;
	inline constexpr int MinHeight = 270;
	// Usa o tamanho original do arquivo (vale também para miniaturas, que guardam o tamanho original)
	bool IsTooSmall(const AnimatedImage& image);

	// Formato pela proporção, com tolerância de 8%: "16:9", "21:9", "4:3", "1:1", "9:16" ou a proporção ("1.85:1")
	std::string DescribeFormat(int width, int height);
	// Enquadramento inicial pelo formato: 1:1 em (0.5, 0.35), em pé em (0.5, 0.30), o resto no centro; zoom 1
	Enquadramento DefaultFraming(int width, int height);
	// O salvo no tema para o arquivo ou, sem ele, o inicial pelo formato
	Enquadramento GetFraming(const Theme& theme, std::string_view nome, int width, int height);
	// Recorte (0 a 1 dentro do quadro) que cobre uma área do tamanho dado; nunca sai da imagem
	void CoverRect(int width, int height, ImVec2 area, const Enquadramento& framing, ImVec2& min, ImVec2& max);
	// Zoom no intervalo e centro movido para o recorte ficar dentro da imagem
	Enquadramento ClampFraming(Enquadramento framing, int width, int height, ImVec2 area);
	// Ampliação real na tela (px da tela por px do arquivo) no encaixe atual
	float Magnification(const Theme& theme, std::string_view nome, const AnimatedImage& image, ImVec2 area);

	// Fundo por aba ligado (comando wlqbgpertab)
	bool IsPerTabEnabled();
	// Arquivo de fundo que vale para um submenu (vazio = sem fundo)
	std::string Resolve(const Theme& theme, std::string_view submenu);

	// Desenha o fundo do tema ativo no retângulo dado (na janela atual, logo depois do ImGui::Begin).
	// O layout passa a área da borda direita da barra de ícones até a borda direita da janela.
	void DrawBackground(ImVec2 min, ImVec2 max);
}
