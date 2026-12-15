// TEMPORÁRIO (bloco 4): teste de imagens e GIFs. Remover quando o fundo do bloco 5 estiver pronto.
#include "MediaTest.hpp"
#include "core/filemgr/FileMgr.hpp"
#include "game/frontend/items/Items.hpp"
#include "wuluqiong/media/Animator.hpp"

namespace YimMenu::Wuluqiong
{
	namespace
	{
		constexpr ImVec2 PreviewSize{320.0f, 200.0f};

		struct TestState
		{
			std::shared_ptr<AnimatedImage> Png;
			std::shared_ptr<AnimatedImage> Gif;
			Animator GifAnimator;
			float Speed = 1.0f;
		};

		TestState& GetTestState()
		{
			static TestState state;
			return state;
		}

		void LoadAll()
		{
			auto& s = GetTestState();
			auto folder = FileMgr::GetProjectFolder("./teste").Path();
			s.Png = Textures::Load(folder / "teste.png");
			s.Gif = Textures::Load(folder / "teste.gif");
			s.GifAnimator.SetImage(s.Gif);
		}

		void DrawPreview(const char* label, const std::shared_ptr<AnimatedImage>& image, const Animator* animator)
		{
			ImGui::TextUnformatted(label);
			if (!image || image->Failed)
			{
				ImGui::TextDisabled("imagem não encontrada");
				return;
			}
			if (!image->Valid)
			{
				ImGui::TextDisabled("carregando...");
				return;
			}

			ImVec2 uv0, uv1;
			if (animator)
				animator->GetUV(uv0, uv1);
			else
				image->GetUV(0, uv0, uv1);

			ImGui::Image(image->Id, PreviewSize, uv0, uv1);
			ImGui::TextDisabled("%d quadro(s), %dx%d por quadro", image->Frames, image->Width, image->Height);
		}

		void DrawMediaTest()
		{
			auto& s = GetTestState();
			if (!s.Png)
				LoadAll();

			auto folder = FileMgr::GetProjectFolder("./teste").Path().u8string();
			ImGui::TextDisabled("Arquivos em %s", reinterpret_cast<const char*>(folder.c_str()));
			if (ImGui::Button("Recarregar"))
				LoadAll();
			ImGui::SameLine();
			if (ImGui::Button(s.GifAnimator.IsPaused() ? "Continuar GIF" : "Pausar GIF"))
				s.GifAnimator.IsPaused() ? s.GifAnimator.Resume() : s.GifAnimator.Pause();
			ImGui::SetNextItemWidth(200.0f);
			ImGui::SliderFloat("Velocidade", &s.Speed, 0.25f, 4.0f, "%.2fx");

			s.GifAnimator.Update(ImGui::GetIO().DeltaTime * 1000.0f, s.Speed);

			DrawPreview("teste.png", s.Png, nullptr);
			ImGui::Spacing();
			DrawPreview("teste.gif", s.Gif, &s.GifAnimator);
		}
	}

	std::shared_ptr<Category> BuildMediaTestCategory()
	{
		auto category = std::make_shared<Category>("Teste de mídia");
		category->AddItem(std::make_shared<ImGuiItem>(DrawMediaTest));
		return category;
	}
}
