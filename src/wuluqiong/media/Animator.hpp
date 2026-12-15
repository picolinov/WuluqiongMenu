#pragma once
#include "Texture.hpp"

namespace YimMenu::Wuluqiong
{
	// Avança os quadros de um AnimatedImage seguindo os atrasos do GIF
	class Animator
	{
	public:
		Animator() = default;
		explicit Animator(std::shared_ptr<const AnimatedImage> image);

		void SetImage(std::shared_ptr<const AnimatedImage> image);
		const std::shared_ptr<const AnimatedImage>& GetImage() const
		{
			return m_Image;
		}

		// deltaMs: tempo desde o último frame; velocidade: 1 = normal, 2 = dobro
		void Update(float deltaMs, float velocidade = 1.0f);
		void Pause();
		void Resume();
		void Reset();

		bool IsPaused() const
		{
			return m_Paused;
		}
		int GetFrame() const
		{
			return m_Frame;
		}
		// UVs do quadro atual dentro do atlas
		void GetUV(ImVec2& uv0, ImVec2& uv1) const;

	private:
		std::shared_ptr<const AnimatedImage> m_Image;
		int m_Frame = 0;
		float m_AccumulatedMs = 0.0f;
		bool m_Paused = false;
	};
}
