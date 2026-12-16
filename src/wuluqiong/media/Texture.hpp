#pragma once
#include <d3d12.h>
#include <wrl/client.h>

namespace YimMenu::Wuluqiong
{
	struct LoadOptions
	{
		int MaxWidth = 0;            // 0 = sem limite extra (além do limite de 1920 px por quadro)
		bool FirstFrameOnly = false; // GIF: só o primeiro quadro (miniaturas)
	};

	// Imagem (PNG/JPG = 1 quadro) ou GIF animado, com todos os quadros num atlas em grade numa textura só.
	// Todos os campos são escritos apenas na thread de renderização.
	struct AnimatedImage
	{
		ImTextureID Id{};
		int Width = 0;  // largura de um quadro no atlas (px)
		int Height = 0; // altura de um quadro no atlas (px)
		int Frames = 0;
		int Cols = 1;
		std::vector<int> DelaysMs;
		bool Valid = false;

		// Tamanho original do arquivo (do GIF: a tela lógica), antes de qualquer redução
		int SourceWidth = 0;
		int SourceHeight = 0;

		bool Failed = false; // arquivo inexistente ou corrompido (Valid continua false)
		std::filesystem::path Path;
		LoadOptions Options;

		AnimatedImage() = default;
		AnimatedImage(const AnimatedImage&) = delete;
		AnimatedImage& operator=(const AnimatedImage&) = delete;
		~AnimatedImage();

		// Coordenadas do quadro dentro do atlas
		void GetUV(int frameIndex, ImVec2& uv0, ImVec2& uv1) const;
		// Libera a textura e o descritor (com atraso de alguns frames, a GPU ainda pode estar usando)
		void Release();

		// Uso interno do carregador
		int AtlasWidth = 0;
		int AtlasHeight = 0;
		Microsoft::WRL::ComPtr<ID3D12Resource> Resource;
		D3D12_CPU_DESCRIPTOR_HANDLE CpuHandle{};
		D3D12_GPU_DESCRIPTOR_HANDLE GpuHandle{};
		bool NeedsReload = false;
	};

	namespace Textures
	{
		// Começa a carregar em segundo plano; a imagem fica Valid quando a textura for criada (próximo frame)
		std::shared_ptr<AnimatedImage> Load(const std::filesystem::path& path, LoadOptions options = {});

		// Thread de renderização, uma vez por frame: cria as texturas que terminaram de decodificar
		void ProcessUploads();

		// Chamado no ReleaseDeviceObjects do Renderer (GPU já parada): libera tudo e marca como inválido.
		// As imagens são recarregadas sozinhas quando o dispositivo voltar.
		void ReleaseAll();
	}
}
