#include "Onboarding.hpp"
#include "GUI.hpp"
#include "core/commands/Commands.hpp"
#include "core/commands/BoolCommand.hpp"
#include "game/backend/AnticheatBypass.hpp"
#include "game/pointers/Pointers.hpp"
#include <shellapi.h>
#include "wuluqiong/i18n/Translate.hpp" // WULUQIONG: tradução dos textos da tela

namespace YimMenu
{
	static BoolCommand _OnboardingComplete{"$onboardingcomplete", "", ""};

	void ProcessOnboarding()
	{
		if (_OnboardingComplete.GetState())
			return;

		static bool ensure_popup_open = [] {
			ImGui::OpenPopup(Wuluqiong::TrLabel("IMPORTANT! PLEASE READ!")); // WULUQIONG: texto traduzido
			GUI::SetOnboarding(true);
			return true;
		}();

		const auto window_size = ImVec2{700, 500};
		const auto window_position = ImVec2{(*Pointers.ScreenResX - window_size.x) / 2, (*Pointers.ScreenResY - window_size.y) / 2};

		ImGui::SetNextWindowSize(window_size, ImGuiCond_Once);
		ImGui::SetNextWindowPos(window_position, ImGuiCond_Once);

		if (ImGui::BeginPopupModal(Wuluqiong::TrLabel("IMPORTANT! PLEASE READ!"), nullptr, ImGuiWindowFlags_NoSavedSettings)) // WULUQIONG: texto traduzido
		{
			ImGui::TextWrapped("%s", Wuluqiong::TrC( // WULUQIONG: texto traduzido
			    "Welcome to YimMenuV2! You can press INSERT or Ctrl+\\ to open the menu. With the introduction of BattlEye, the ability to join and stay in public sessions has been severely limited. "
			    "You have an option to play only with other YimMenu users, or you can choose to connect to regular BattlEye-protected sessions. "
			    "You will automatically be kicked out of regular sessions in under three minutes, and you may be temporarily blacklisted from "
			    "joining for up to two days, even after re-enabling BattlEye"));
			static int value = 0;
			ImGui::RadioButton(Wuluqiong::TrLabel("Play with YimMenu users"), &value, 0); // WULUQIONG: texto traduzido
			ImGui::SameLine();
			ImGui::RadioButton(Wuluqiong::TrLabel("Play with everyone (Broken!)"), &value, 1); // WULUQIONG: texto traduzido
			ImGui::TextWrapped("%s", Wuluqiong::TrC( // WULUQIONG: texto traduzido
			    "You can always change your choice by toggling Network > Spoofing > Join YimMenu-only Sessions. Our official repository is at "
			    "https://github.com/YimMenu/YimMenuV2. Make sure to only download the menu from GitHub to avoid malware. "
			    "You can use the repository to report bugs, suggest features, and contribute by making pull requests. We also have a "
			    "Matrix server that can be found at https://matrix.to/#/#yimmenu:matrix.org for faster communication with developers "
			    "and other users. Matrix is a free and open source alternative to Discord, and creating an account is safe and easy"));
			if (ImGui::Button(Wuluqiong::TrLabel("Open GitHub"))) // WULUQIONG: texto traduzido
			{
				ShellExecuteA(NULL, "open", "https://github.com/YimMenu/YimMenuV2", NULL, NULL, SW_SHOWNORMAL);
			}
			ImGui::SameLine();
			if (ImGui::Button(Wuluqiong::TrLabel("Open Matrix server"))) // WULUQIONG: texto traduzido
			{
				ShellExecuteA(NULL, "open", "https://matrix.to/#/#yimmenu:matrix.org", NULL, NULL, SW_SHOWNORMAL);
			}
			ImGui::TextWrapped("%s", Wuluqiong::TrC( // WULUQIONG: texto traduzido
			    "Check for updates reguarly; we publish new builds every night. But most importantly, mess around and have fun with YimMenu!"));
			if (ImGui::Button(Wuluqiong::TrLabel("Close"))) // WULUQIONG: texto traduzido
			{
				Commands::GetCommand<BoolCommand>("cheaterpool"_J)->SetState(!value);
				_OnboardingComplete.SetState(true);
				GUI::SetOnboarding(false);
				ImGui::CloseCurrentPopup();
			}
			ImGui::EndPopup();
		}
	}
}