#include "Home.hpp"

#include "core/backend/FiberPool.hpp"
#include "core/commands/BoolCommand.hpp"
#include "core/commands/ColorCommand.hpp"
#include "core/commands/Commands.hpp"
#include "core/commands/FloatCommand.hpp"
#include "core/commands/IntCommand.hpp"
#include "core/commands/ListCommand.hpp"
#include "core/commands/StringCommand.hpp"
#include "core/commands/Vector3Command.hpp"
#include "game/backend/Self.hpp"
#include "game/commands/PlayerCommand.hpp"
#include "game/frontend/Menu.hpp"
#include "game/frontend/items/Items.hpp"
#include "game/gta/Natives.hpp"
#include "game/pointers/Pointers.hpp"
#include "wuluqiong/Favorites.hpp"
#include "wuluqiong/i18n/Translate.hpp"
#include "wuluqiong/layout/LayoutWidgets.hpp"
#include "wuluqiong/theme/ThemeManager.hpp"

namespace YimMenu::Wuluqiong
{
	namespace
	{
#define ICON_FA_HOUSE "\xef\x80\x95" // U+F015
		constexpr const char* IconRemove = "\xef\x80\x8d"; // Font Awesome xmark (U+F00D)
		constexpr const char* IconStar = "\xef\x80\x85";   // Font Awesome star (U+F005)
		constexpr const char* EmptyStarText = "\xE2\x98\x86";
		constexpr ImWchar EmptyStarCodepoint = 0x2606;

		constexpr int CardCount = 3;
		constexpr int CardLines = 4;          // título + 3 linhas de conteúdo
		constexpr float CardGap = 8.0f;
		constexpr ImVec2 CardPadding{8.0f, 6.0f};
		constexpr float CardBorder = 1.0f;
		constexpr float MinColumnWidth = 260.0f; // abaixo disso, favoritos numa coluna só
		constexpr float ColumnGap = 14.0f;
		constexpr auto PlayerRefresh = std::chrono::milliseconds(500);

		// ---------- Dados do jogador (lidos na thread de script, mostrados no Renderer) ----------

		struct PlayerSnapshot
		{
			bool Valid = false;
			std::string Name;
			bool Online = false;
			int HealthPercent = 0;
			int ArmorPercent = 0;
		};

		std::mutex g_PlayerMutex;
		PlayerSnapshot g_Player;
		std::atomic<bool> g_PlayerPending = false;
		std::chrono::steady_clock::time_point g_PlayerLastRequest{};

		int Percent(int value, int max)
		{
			if (max <= 0)
				return 0;
			return std::clamp(static_cast<int>(std::lround(100.0 * value / max)), 0, 100);
		}

		void ReadPlayer()
		{
			PlayerSnapshot snapshot;
			snapshot.Online = *Pointers.IsSessionStarted;

			if (auto ped = Self::GetPed())
			{
				const int player = PLAYER::PLAYER_ID();
				if (const char* name = PLAYER::GET_PLAYER_NAME(player))
					snapshot.Name = name;

				// Vida do jogador: 100 = morto (0%), máximo = 100%
				const int health = ped.GetHealth();
				const int maxHealth = ped.GetMaxHealth();
				snapshot.HealthPercent = maxHealth > 100 ? Percent(health - 100, maxHealth - 100) : Percent(health, maxHealth);
				snapshot.ArmorPercent = Percent(ped.GetArmour(), PLAYER::GET_PLAYER_MAX_ARMOUR(player));
				snapshot.Valid = true;
			}

			std::lock_guard lock(g_PlayerMutex);
			g_Player = std::move(snapshot);
		}

		// Pede uma leitura nova a cada PlayerRefresh, só enquanto a página está aberta
		PlayerSnapshot GetPlayer()
		{
			const auto now = std::chrono::steady_clock::now();
			if (!g_PlayerPending && now - g_PlayerLastRequest >= PlayerRefresh)
			{
				g_PlayerPending = true;
				g_PlayerLastRequest = now;
				FiberPool::Push([] {
					ReadPlayer();
					g_PlayerPending = false;
				});
			}

			std::lock_guard lock(g_PlayerMutex);
			return g_Player;
		}

		// ---------- Cartões ----------

		float CardHeight()
		{
			const float line = std::max(ImGui::GetTextLineHeightWithSpacing(), ImGui::GetFrameHeightWithSpacing());
			return CardPadding.y * 2.0f + line * CardLines;
		}

		template<typename Body>
		void DrawCard(const char* id, std::string_view title, float width, Body&& body)
		{
			const auto& theme = ThemeManager::Current();
			ImGui::PushStyleColor(ImGuiCol_ChildBg, theme.Controles);
			ImGui::PushStyleColor(ImGuiCol_Border, theme.Destaque);
			ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, CardBorder);
			ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, theme.Arredondamento);
			ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, CardPadding);

			if (ImGui::BeginChild(id, ImVec2(width, CardHeight()), ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding, ImGuiWindowFlags_NoScrollbar))
			{
				ImGui::PushStyleColor(ImGuiCol_Text, theme.Destaque);
				ImGui::TextUnformatted(TrC(title));
				ImGui::PopStyleColor();
				body();
			}
			ImGui::EndChild();

			ImGui::PopStyleVar(3);
			ImGui::PopStyleColor(2);
		}

		void DrawPlayerCard()
		{
			const auto player = GetPlayer();
			if (!player.Valid)
			{
				ImGui::TextDisabled("%s", TrC("Not available"));
				return;
			}

			ImGui::TextUnformatted(player.Name.c_str());
			ImGui::TextUnformatted(TrC(player.Online ? "Online" : "Story mode"));
			ImGui::TextUnformatted(TrFormat("Health {}% · Armor {}%", player.HealthPercent, player.ArmorPercent).c_str());
		}

		void DrawProfileCard()
		{
			// O bloco 11 (perfis) preenche este cartão
			ImGui::TextUnformatted(TrC("None"));
		}

		void DrawShortcutsCard()
		{
			static const std::vector<std::shared_ptr<UIItem>> shortcuts = {
			    std::make_shared<CommandItem>("heal"_J),
			    std::make_shared<CommandItem>("tptowaypoint"_J),
			};
			DrawGroupItems(shortcuts);
		}

		void DrawCards()
		{
			const float gap = CardGap;
			const float width = std::floor((ImGui::GetContentRegionAvail().x - gap * (CardCount - 1)) / CardCount);

			DrawCard("##jogador", "Player", width, DrawPlayerCard);
			ImGui::SameLine(0.0f, gap);
			DrawCard("##perfil", "Active profile", width, DrawProfileCard);
			ImGui::SameLine(0.0f, gap);
			DrawCard("##atalhos", "Shortcuts", width, DrawShortcutsCard);
		}

		// ---------- Favoritos ----------

		// Item certo para o tipo do comando; nullptr para tipos que não têm estrela
		std::shared_ptr<UIItem> MakeItem(Command* command)
		{
			const joaat_t hash = command->GetHash();
			if (dynamic_cast<BoolCommand*>(command))
				return std::make_shared<BoolCommandItem>(hash);
			if (dynamic_cast<IntCommand*>(command))
				return std::make_shared<IntCommandItem>(hash);
			if (dynamic_cast<FloatCommand*>(command))
				return std::make_shared<FloatCommandItem>(hash);
			if (dynamic_cast<ListCommand*>(command))
				return std::make_shared<ListCommandItem>(hash);
			if (dynamic_cast<PlayerCommand*>(command) || dynamic_cast<PlayerAllCommand*>(command) || dynamic_cast<Vector3Command*>(command)
			    || dynamic_cast<ColorCommand*>(command) || dynamic_cast<StringCommand*>(command))
				return nullptr;
			return std::make_shared<CommandItem>(hash);
		}

		// Item de cada favorito, refeito se o comando mudar (ex.: script Lua recarregado)
		std::shared_ptr<UIItem> GetItem(const std::string& name)
		{
			struct Entry
			{
				Command* Cmd = nullptr;
				std::shared_ptr<UIItem> Item;
			};
			static std::unordered_map<std::string, Entry> cache;

			Command* command = Commands::GetCommand(Joaat(name));
			if (!command)
				return nullptr;

			auto& entry = cache[name];
			if (entry.Cmd != command)
			{
				entry.Cmd = command;
				entry.Item = MakeItem(command);
			}
			return entry.Item;
		}

		void DrawFavorite(const std::string& name)
		{
			auto item = GetItem(name);
			if (!item)
				return;

			ImGui::PushID(name.c_str());
			ImGui::BeginGroup();
			item->Draw();
			if (Favorites::DrawTrailingButton("remover", IconRemove, true, true, "Remove from favorites"))
				Favorites::Toggle(name);
			ImGui::EndGroup();
			ImGui::PopID();
		}

		void DrawFavoritesColumn(const std::vector<std::string>& names, size_t first, size_t step, float width)
		{
			// Controles sem largura própria: mesma reserva de rótulo do layout
			ImGui::PushItemWidth(-std::floor(width * 0.4f));
			for (size_t i = first; i < names.size(); i += step)
				DrawFavorite(names[i]);
			ImGui::PopItemWidth();
		}

		void DrawEmptyHint()
		{
			const char* text = TrC("Click the ☆ next to any option to make it appear here.");
			ImFont* font = ImGui::GetFont();
			const std::string_view full(text);
			const auto star = full.find(EmptyStarText);

			// A fonte do texto não tem ☆: usa a estrela do Font Awesome no lugar
			if (star == std::string_view::npos || (font && font->IsGlyphInFont(EmptyStarCodepoint)) || !Menu::Font::g_AwesomeFont)
			{
				ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
				ImGui::TextWrapped("%s", text);
				ImGui::PopStyleColor();
				return;
			}

			const std::string before(full.substr(0, star));
			const std::string after(full.substr(star + std::string_view(EmptyStarText).size()));
			ImGui::TextDisabled("%s", before.c_str());
			ImGui::SameLine(0.0f, 0.0f);
			ImGui::PushFont(Menu::Font::g_AwesomeFont, ImGui::GetFontSize() * 0.85f);
			ImGui::TextDisabled("%s", IconStar);
			ImGui::PopFont();
			ImGui::SameLine(0.0f, 0.0f);
			ImGui::TextDisabled("%s", after.c_str());
		}

		void DrawFavorites()
		{
			const auto names = Favorites::GetAll();
			if (names.empty())
			{
				DrawEmptyHint();
				return;
			}

			const float available = ImGui::GetContentRegionAvail().x;
			const float columnWidth = std::floor((available - ColumnGap) * 0.5f);
			if (columnWidth < MinColumnWidth)
			{
				DrawFavoritesColumn(names, 0, 1, available);
				return;
			}

			ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(ColumnGap * 0.5f, 0.0f));
			if (ImGui::BeginTable("##favoritos", 2, ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_NoPadOuterX))
			{
				ImGui::TableSetupColumn("##esquerda", ImGuiTableColumnFlags_WidthFixed, columnWidth);
				ImGui::TableSetupColumn("##direita", ImGuiTableColumnFlags_WidthFixed, columnWidth);
				ImGui::TableNextRow();
				ImGui::TableNextColumn();
				DrawFavoritesColumn(names, 0, 2, columnWidth);
				ImGui::TableNextColumn();
				DrawFavoritesColumn(names, 1, 2, columnWidth);
				ImGui::EndTable();
			}
			ImGui::PopStyleVar();
		}

		void DrawDashboard()
		{
			// Itens desenhados aqui dentro não ganham estrela (os favoritos têm o botão de remover)
			Favorites::ScopedHideStars hideStars;

			DrawCards();
			ImGui::Spacing();

			// Título no mesmo estilo dos grupos
			Group("Favorites").Draw();
			DrawFavorites();
		}
	}

	Home::Home() :
	    Submenu::Submenu("Home", ICON_FA_HOUSE)
	{
		auto dashboard = std::make_shared<Category>("Dashboard");
		dashboard->AddItem(std::make_shared<ImGuiItem>(DrawDashboard));
		AddCategory(std::move(dashboard));
	}

	void OpenHomePage()
	{
		for (const auto& submenu : UIManager::GetSubmenus())
		{
			if (submenu && submenu->m_Name == "Home")
			{
				UIManager::SetActiveSubmenu(submenu);
				UIManager::SetShowContentWindow(true);
				return;
			}
		}
	}
}
