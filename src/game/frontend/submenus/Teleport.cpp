#include "Teleport.hpp"

#include "core/frontend/Notifications.hpp"
#include "core/backend/FiberPool.hpp"
#include "game/backend/SavedLocations.hpp"
#include "game/backend/Self.hpp"
#include "game/frontend/items/Items.hpp"
#include "wuluqiong/i18n/Translate.hpp" // WULUQIONG: tradução dos textos da tela

namespace YimMenu::Submenus
{
	static float GetDistanceFromLocation(const SavedLocation& t)
	{
		return rage::fvector3(t.x, t.y, t.z).GetDistance(Self::GetPed().GetPosition());
	}

	void RenderCustomTeleport()
	{
		ImGui::BeginGroup();
		static std::string newLocationName{};
		static std::string category = "Default";
		static SavedLocation locationToDelete;

		if (!std::string(locationToDelete.name).empty())
			ImGui::OpenPopup("##deletelocation");

		if (ImGui::BeginPopupModal("##deletelocation", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove))
		{
			ImGui::Text(Wuluqiong::TrC("Are you sure you want to delete %s?"), locationToDelete.name.data()); // WULUQIONG: texto traduzido

			ImGui::Spacing();

			if (ImGui::Button(Wuluqiong::TrLabel("Yes"))) // WULUQIONG: texto traduzido
			{
				SavedLocations::DeleteSavedLocation(category, locationToDelete.name);
				locationToDelete.name = "";
				ImGui::CloseCurrentPopup();
			}
			ImGui::SameLine();
			if (ImGui::Button(Wuluqiong::TrLabel("No"))) // WULUQIONG: texto traduzido
			{
				locationToDelete.name = "";
				ImGui::CloseCurrentPopup();
			}

			ImGui::EndPopup();
		}

		ImGui::PushItemWidth(300);
		InputTextWithHint("Category", Wuluqiong::TrC("Category"), &category).Draw(); // WULUQIONG: texto traduzido

		ImGui::PushItemWidth(200);
		InputTextWithHint("Location Name", Wuluqiong::TrC("New location"), &newLocationName).Draw(); // WULUQIONG: texto traduzido
		ImGui::PopItemWidth();

		if (ImGui::Button(Wuluqiong::TrLabel("Save Current Location"))) // Button widget still crashes (WULUQIONG: texto traduzido)
		{
			FiberPool::Push([=] {
				if (newLocationName.empty())
				{
					Notifications::Show("Custom Teleport", "Please enter a valid name", NotificationType::Warning);
				}
				else if (SavedLocations::GetSavedLocationByName(newLocationName))
				{
					Notifications::Show("Custom Teleport", Wuluqiong::TrFormat("Location with name {} already exists", newLocationName)); // WULUQIONG: texto traduzido
				}
				else
				{
					SavedLocation teleportLocation;
					Entity teleportEntity = Self::GetPed();
					if (auto vehicle = Self::GetVehicle())
						teleportEntity = vehicle;

					auto coords = teleportEntity.GetPosition();
					teleportLocation.name = newLocationName;
					teleportLocation.x = coords.x;
					teleportLocation.y = coords.y;
					teleportLocation.z = coords.z;
					teleportLocation.yaw = teleportEntity.GetHeading();
					teleportLocation.pitch = 0.0f; // why do we need pitch and roll anyway?
					teleportLocation.roll = 0.0f;
					SavedLocations::SaveNewLocation(category, teleportLocation);
				}
			});
		};


		ImGui::Separator();

		ImGui::Text("%s", Wuluqiong::TrC("Double click to teleport\nShift click to delete")); // WULUQIONG: texto traduzido

		ImGui::Spacing();

		static std::string filter{};
		InputTextWithHint("##filter", Wuluqiong::TrC("Search"), &filter).Draw(); // WULUQIONG: texto traduzido

		ImGui::BeginGroup();
		ImGui::Text("%s", Wuluqiong::TrC("Categories")); // WULUQIONG: texto traduzido
		if (ImGui::BeginListBox("##categories", {200, -1}))
		{
			for (auto& l : SavedLocations::GetAllSavedLocations() | std::ranges::views::keys)
			{
				if (ImGui::Selectable(l.data(), l == category))
				{
					category = l;
				}

				if (category.empty())
				{
					category = l;
				}
			}
			ImGui::EndListBox();
		}
		ImGui::EndGroup();
		ImGui::SameLine();
		ImGui::BeginGroup();
		ImGui::Text("%s", Wuluqiong::TrC("Locations")); // WULUQIONG: texto traduzido
		if (ImGui::BeginListBox("##saved_locs", {200, -1})) // Need automatic dimensions instead of hard coded
		{
			if (SavedLocations::GetAllSavedLocations().find(category) != SavedLocations::GetAllSavedLocations().end())
			{
				std::vector<SavedLocation> current_list{};

				if (!filter.empty())
					current_list = SavedLocations::SavedLocationsFilteredList(filter);
				else
					current_list = SavedLocations::GetAllSavedLocations().at(category);

				for (const auto& l : current_list)
				{
					if (ImGui::Selectable(l.name.data(), false, ImGuiSelectableFlags_AllowDoubleClick))
					{
						if (GetAsyncKeyState(VK_SHIFT) & 0x8000)
						{
							locationToDelete = l;
						}
						else
						{
							if (ImGui::IsMouseDoubleClicked(0))
							{
								FiberPool::Push([l] {
									rage::fvector3 l_ = {l.x, l.y, l.z};
									Self::GetPed().TeleportTo(l_);
								});
							}
						}
					}

					if (ImGui::IsItemHovered())
					{
						ImGui::BeginTooltip();
						if (l.name.length() > 27)
							ImGui::Text("%s", l.name.data());
						ImGui::Text(Wuluqiong::TrC("Distance: %f"), GetDistanceFromLocation(l)); // WULUQIONG: texto traduzido
						ImGui::EndTooltip();
					}
				}
			}

			ImGui::EndListBox();
		}

		ImGui::EndGroup();

		ImGui::EndGroup();
	}

	void RenderDirectionalTp()
	{
		FloatCommandItem("directionaltpdistance"_J).Draw();

		ImGui::BeginGroup();
		CommandItem("directionaltpforward"_J).Draw();
		CommandItem("directionaltpbackward"_J).Draw();
		ImGui::EndGroup();

		ImGui::SameLine();

		ImGui::BeginGroup();
		CommandItem("directionaltpright"_J).Draw();
		CommandItem("directionaltpleft"_J).Draw();
		ImGui::EndGroup();

		ImGui::SameLine();

		ImGui::BeginGroup();
		CommandItem("directionaltpup"_J).Draw();
		CommandItem("directionaltpdown"_J).Draw();
		ImGui::EndGroup();
	}

	Teleport::Teleport() :
		#define ICON_FA_TELEPORT "\xef\x8f\x85"
	    Submenu::Submenu("Teleport", ICON_FA_TELEPORT)
	{
		auto main = std::make_shared<Category>("Main");
		auto miscGroup = std::make_shared<Group>("Misc");

		miscGroup->AddItem(std::make_shared<ConditionalItem>("autotptowaypoint"_J, std::make_shared<CommandItem>("tptowaypoint"_J), true));
		miscGroup->AddItem(std::make_shared<BoolCommandItem>("autotptowaypoint"_J));
		miscGroup->AddItem(std::make_shared<CommandItem>("tptoobjective"_J));
		miscGroup->AddItem(std::make_shared<ImGuiItem>([] {
			RenderDirectionalTp();
		}));

		main->AddItem(miscGroup);

		auto customteleport = std::make_shared<Category>("Saved");
		customteleport->AddItem(std::make_shared<ImGuiItem>([] {
			RenderCustomTeleport();
		}));


		AddCategory(std::move(main));
		AddCategory(std::move(customteleport));
	}
}