#include "Animator.hpp"

namespace YimMenu::Wuluqiong
{
	namespace
	{
		constexpr int MinDelayMs = 10;
	}

	Animator::Animator(std::shared_ptr<const AnimatedImage> image) :
	    m_Image(std::move(image))
	{
	}

	void Animator::SetImage(std::shared_ptr<const AnimatedImage> image)
	{
		m_Image = std::move(image);
		Reset();
	}

	void Animator::Update(float deltaMs, float velocidade)
	{
		if (m_Paused || !m_Image || !m_Image->Valid || m_Image->Frames <= 1 || velocidade <= 0.0f || deltaMs <= 0.0f)
			return;

		const auto& delays = m_Image->DelaysMs;
		const int frames = m_Image->Frames;
		if (m_Frame >= frames)
			m_Frame = 0;

		m_AccumulatedMs += deltaMs * velocidade;

		// Pula de quadro enquanto houver tempo acumulado (limitado a uma volta, se o jogo travou)
		for (int steps = 0; steps < frames; ++steps)
		{
			int delay = m_Frame < static_cast<int>(delays.size()) ? std::max(delays[m_Frame], MinDelayMs) : 100;
			if (m_AccumulatedMs < static_cast<float>(delay))
				return;
			m_AccumulatedMs -= static_cast<float>(delay);
			m_Frame = (m_Frame + 1) % frames;
		}
		m_AccumulatedMs = 0.0f;
	}

	void Animator::Pause()
	{
		m_Paused = true;
	}

	void Animator::Resume()
	{
		m_Paused = false;
	}

	void Animator::Reset()
	{
		m_Frame = 0;
		m_AccumulatedMs = 0.0f;
	}

	void Animator::GetUV(ImVec2& uv0, ImVec2& uv1) const
	{
		if (m_Image)
		{
			m_Image->GetUV(m_Frame, uv0, uv1);
			return;
		}
		uv0 = ImVec2(0.0f, 0.0f);
		uv1 = ImVec2(1.0f, 1.0f);
	}
}
