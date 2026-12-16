#include "AppearanceCategory.hpp"
#include "core/frontend/manager/UIManager.hpp"
#include "game/frontend/items/Items.hpp"
#include "wuluqiong/theme/FontManager.hpp"
#include "wuluqiong/theme/ThemeManager.hpp"

namespace YimMenu::Wuluqiong
{
	namespace
	{
		constexpr std::string_view AdvancedEditorCategory = "Customize"; // categoria original do GUISettings
		constexpr const char* SavePopup = "Salvar como preset";
		constexpr const char* ImportPopup = "Importar tema";
		constexpr int GridColumns = 3;
		constexpr float SwatchHeight = 44.0f;

		struct UserThemeEntry
		{
			std::string Nome;
			Theme Dados;
		};

		struct State
		{
			std::vector<UserThemeEntry> UserThemes;
			double NextRefresh = 0.0;
			bool PendingSave = false;
			bool OpenSave = false;
			bool OpenImport = false;
			char SaveName[64]{};
			std::vector<std::string> Importable;
			int SelectedImport = -1;
		};

		State& GetState()
		{
			static State state;
			return state;
		}

		void RefreshUserThemes(bool force = false)
		{
			auto& s = GetState();
			// Relê a pasta de vez em quando para aparecerem temas copiados à mão
			if (!force && ImGui::GetTime() < s.NextRefresh)
				return;

			s.UserThemes.clear();
			for (auto& nome : ThemeManager::List())
				if (auto theme = ThemeManager::Load(nome))
					s.UserThemes.push_back({nome, std::move(*theme)});
			s.NextRefresh = ImGui::GetTime() + 2.0;
		}

		// Aplica na hora; grava em disco quando o mouse é solto (evita escrever arquivo a cada frame do arrasto)
		void ApplyLive(const Theme& theme)
		{
			ThemeManager::SetCurrent(theme, false);
			GetState().PendingSave = true;
		}

		void FlushPendingSave()
		{
			auto& s = GetState();
			if (s.PendingSave && !ImGui::IsMouseDown(ImGuiMouseButton_Left))
			{
				ThemeManager::SetCurrent(ThemeManager::Current(), true);
				s.PendingSave = false;
			}
		}

		void SectionTitle(const char* text)
		{
			ImGui::Spacing();
			float width = ImGui::GetContentRegionAvail().x;
			float textWidth = ImGui::CalcTextSize(text).x;
			ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, (width - textWidth) * 0.5f));
			ImGui::TextUnformatted(text);
			ImGui::Spacing();
		}

		// Quadrado de tema: 4 faixas de cor + nome. Devolve true se clicado.
		bool Swatch(const char* id, std::string_view nome, const std::array<ImVec4, 4>& cores, bool ativo, float width)
		{
			ImGui::PushID(id);
			ImVec2 pos = ImGui::GetCursorScreenPos();
			bool clicked = ImGui::InvisibleButton("##swatch", ImVec2(width, SwatchHeight));
			bool hovered = ImGui::IsItemHovered();

			const auto& style = ImGui::GetStyle();
			auto* draw = ImGui::GetWindowDrawList();
			ImVec2 max(pos.x + width, pos.y + SwatchHeight);
			float rounding = style.FrameRounding;

			draw->AddRectFilled(pos, max, ImGui::GetColorU32(hovered ? ImGuiCol_FrameBgHovered : ImGuiCol_FrameBg), rounding);

			// Faixas de cor
			constexpr float padding = 4.0f;
			constexpr float stripHeight = 16.0f;
			float stripWidth = (width - padding * 2.0f) / static_cast<float>(cores.size());
			for (size_t i = 0; i < cores.size(); ++i)
			{
				ImVec2 a(pos.x + padding + stripWidth * static_cast<float>(i), pos.y + padding);
				ImVec2 b(a.x + stripWidth, a.y + stripHeight);
				draw->AddRectFilled(a, b, ImGui::GetColorU32(cores[i]));
			}

			// Nome
			std::string label(nome);
			ImVec2 textSize = ImGui::CalcTextSize(label.c_str());
			ImVec2 textPos(pos.x + std::max(padding, (width - textSize.x) * 0.5f), pos.y + padding + stripHeight + (SwatchHeight - padding - stripHeight - textSize.y) * 0.5f);
			draw->PushClipRect(pos, max, true);
			draw->AddText(textPos, ImGui::GetColorU32(ImGuiCol_Text), label.c_str());
			draw->PopClipRect();

			if (ativo)
				draw->AddRect(pos, max, ImGui::GetColorU32(ImGuiCol_Text), rounding, 0, 2.0f);

			ImGui::PopID();
			return clicked;
		}

		std::array<ImVec4, 4> SwatchColors(const Theme& t)
		{
			return {t.Destaque, t.Controles, t.Paineis, t.Texto};
		}

		void DrawPresetGrid()
		{
			auto& s = GetState();
			RefreshUserThemes();

			const auto& current = ThemeManager::Current();
			float spacing = ImGui::GetStyle().ItemSpacing.x;
			float width = (ImGui::GetContentRegionAvail().x - spacing * (GridColumns - 1)) / GridColumns;
			int index = 0;

			auto nextCell = [&] {
				if (++index % GridColumns != 0)
					ImGui::SameLine();
			};

			for (const auto& preset : GetPresets())
			{
				if (Swatch(preset.Nome.c_str(), preset.Nome, SwatchColors(preset), current.Nome == preset.Nome, width))
					ThemeManager::Apply(preset.Nome);
				nextCell();
			}

			std::optional<std::string> toDelete;
			for (const auto& entry : s.UserThemes)
			{
				std::string id = "usuario/" + entry.Nome;
				if (Swatch(id.c_str(), entry.Nome, SwatchColors(entry.Dados), current.Nome == entry.Nome, width))
					ThemeManager::Apply(entry.Nome);

				if (ImGui::IsItemHovered())
					ImGui::SetTooltip("Botão direito para excluir");
				if (ImGui::BeginPopupContextItem(id.c_str()))
				{
					if (ImGui::MenuItem("Excluir tema"))
						toDelete = entry.Nome;
					ImGui::EndPopup();
				}
				nextCell();
			}

			// "+ Meu tema": cores neutras tiradas do tema ativo
			const auto& c = ImGui::GetStyle().Colors;
			std::array<ImVec4, 4> neutral{c[ImGuiCol_TextDisabled], c[ImGuiCol_FrameBg], c[ImGuiCol_WindowBg], c[ImGuiCol_Text]};
			for (auto& color : neutral)
				color.w *= 0.5f;
			if (Swatch("novo", "+ Meu tema", neutral, false, width))
				s.OpenSave = true;

			if (toDelete && ThemeManager::Delete(*toDelete))
				RefreshUserThemes(true);
		}

		void DrawBaseColors()
		{
			struct ColorField
			{
				const char* Label;
				ImVec4 Theme::*Member;
			};
			static constexpr std::array<ColorField, 8> fields{{
			    {"Destaque", &Theme::Destaque},
			    {"Destaque (hover)", &Theme::DestaqueHover},
			    {"Controles", &Theme::Controles},
			    {"Painéis", &Theme::Paineis},
			    {"Texto", &Theme::Texto},
			    {"Texto secundário", &Theme::TextoSecundario},
			    {"Barra lateral", &Theme::BarraLateral},
			    {"Ícones", &Theme::Icones},
			}};

			for (const auto& field : fields)
			{
				Theme theme = ThemeManager::Current();
				ImVec4& color = theme.*field.Member;
				float rgb[3] = {color.x, color.y, color.z};

				ImGui::PushID(field.Label);
				float rowStart = ImGui::GetCursorPosX();
				float rowWidth = ImGui::GetContentRegionAvail().x;
				if (ImGui::ColorEdit3("##cor", rgb, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel))
				{
					color = ImVec4(rgb[0], rgb[1], rgb[2], 1.0f);
					ApplyLive(theme);
				}
				ImGui::SameLine();
				ImGui::TextUnformatted(field.Label);

				auto hex = ColorToHex(color);
				ImGui::SameLine(rowStart + rowWidth - ImGui::CalcTextSize(hex.c_str()).x);
				ImGui::TextDisabled("%s", hex.c_str());
				ImGui::PopID();
			}

			ImGui::Spacing();
			if (ImGui::Button("Editor avançado (todas as cores)", ImVec2(-FLT_MIN, 0)))
			{
				if (auto submenu = UIManager::GetActiveSubmenu())
					for (auto& category : submenu->m_Categories)
						if (category && category->m_Name == AdvancedEditorCategory)
							submenu->SetActiveCategory(category);
			}
		}

		bool SecondaryButton(const char* label, ImVec2 size);

		// Título com no máximo TituloMaxCaracteres caracteres (corta o que passar, contando UTF-8)
		int LimitTitleCallback(ImGuiInputTextCallbackData* data)
		{
			if (data->EventFlag == ImGuiInputTextFlags_CallbackEdit)
			{
				const auto limited = LimitarTitulo(std::string_view(data->Buf, static_cast<size_t>(data->BufTextLen)));
				const int keep = static_cast<int>(limited.size());
				if (keep < data->BufTextLen)
					data->DeleteChars(keep, data->BufTextLen - keep);
			}
			return 0;
		}

		void DrawFontSettings(Theme& theme)
		{
			ImGui::TextUnformatted("Fonte");
			ImGui::SetNextItemWidth(-FLT_MIN);
			const std::string preview = FontManager::LabelOf(theme.Fonte);
			if (ImGui::BeginCombo("##fonte", preview.c_str()))
			{
				// Relê a pasta fontes sempre que o combo abre
				if (ImGui::IsWindowAppearing())
					FontManager::Refresh();
				for (const auto& option : FontManager::List())
				{
					if (ImGui::Selectable(option.Rotulo.c_str(), option.Valor == theme.Fonte) && option.Valor != theme.Fonte)
					{
						theme.Fonte = option.Valor;
						ApplyLive(theme); // a fonte é refeita no começo do próximo frame
					}
				}
				ImGui::EndCombo();
			}
			if (SecondaryButton("Abrir pasta de fontes", ImVec2(-FLT_MIN, 0.0f)))
				FontManager::OpenFolder();
			if (ImGui::IsItemHovered())
				ImGui::SetTooltip("Coloque arquivos .ttf ou .otf na pasta e abra o combo de novo.");
		}

		void DrawWindowSettings()
		{
			Theme theme = ThemeManager::Current();

			int percent = static_cast<int>(theme.OpacidadePaineis * 100.0f + 0.5f);
			ImGui::TextUnformatted("Opacidade dos painéis");
			ImGui::SetNextItemWidth(-FLT_MIN);
			if (ImGui::SliderInt("##opacidade", &percent, 0, 100, "%d%%"))
			{
				theme.OpacidadePaineis = static_cast<float>(percent) / 100.0f;
				ApplyLive(theme);
			}

			ImGui::TextUnformatted("Arredondamento");
			ImGui::SetNextItemWidth(-FLT_MIN);
			if (ImGui::SliderFloat("##arredondamento", &theme.Arredondamento, 0.0f, 12.0f, "%.0f px"))
				ApplyLive(theme);

			ImGui::TextUnformatted("Escala da fonte");
			ImGui::SetNextItemWidth(-FLT_MIN);
			if (ImGui::SliderFloat("##escalafonte", &theme.EscalaFonte, EscalaFonteMin, EscalaFonteMax, "%.2f"))
				ApplyLive(theme);

			// Tamanho fixo da janela do layout Wuluqiong (multiplicado pela escala da tela)
			static constexpr std::array<const char*, 3> sizeLabels{"Compacto", "Normal", "Grande"};
			static_assert(sizeLabels.size() == Wuluqiong::TamanhoMenuValores.size());
			size_t sizeIndex = 1;
			for (size_t i = 0; i < Wuluqiong::TamanhoMenuValores.size(); ++i)
				if (theme.TamanhoMenu == Wuluqiong::TamanhoMenuValores[i])
					sizeIndex = i;
			ImGui::TextUnformatted("Tamanho do menu");
			ImGui::SetNextItemWidth(-FLT_MIN);
			if (ImGui::BeginCombo("##tamanhomenu", sizeLabels[sizeIndex]))
			{
				for (size_t i = 0; i < sizeLabels.size(); ++i)
				{
					if (ImGui::Selectable(sizeLabels[i], i == sizeIndex) && i != sizeIndex)
					{
						theme.TamanhoMenu = Wuluqiong::TamanhoMenuValores[i];
						ApplyLive(theme);
					}
				}
				ImGui::EndCombo();
			}

			// Título do cabeçalho
			static char titleBuffer[TituloMaxCaracteres * 4 + 1]{}; // até 4 bytes por caractere UTF-8
			static bool editingTitle = false;
			// Fora da edição, o campo acompanha o tema (ex.: trocou de preset)
			if (!editingTitle && std::string_view(titleBuffer) != theme.Titulo)
				std::snprintf(titleBuffer, sizeof(titleBuffer), "%s", LimitarTitulo(theme.Titulo).c_str());
			ImGui::TextUnformatted("Título do cabeçalho");
			ImGui::SetNextItemWidth(-FLT_MIN);
			if (ImGui::InputText("##titulo", titleBuffer, sizeof(titleBuffer), ImGuiInputTextFlags_CallbackEdit, LimitTitleCallback))
			{
				theme.Titulo = LimitarTitulo(titleBuffer);
				ApplyLive(theme);
			}
			editingTitle = ImGui::IsItemActive();

			ImGui::TextUnformatted("Tamanho do título");
			ImGui::SetNextItemWidth(-FLT_MIN);
			if (ImGui::SliderFloat("##tamanhotitulo", &theme.TamanhoTitulo, 18.0f, 40.0f, "%.0f px"))
				ApplyLive(theme);

			if (ImGui::Checkbox("Título em negrito", &theme.TituloNegrito))
				ApplyLive(theme);
			if (ImGui::Checkbox("Título em itálico", &theme.TituloItalico))
				ApplyLive(theme);

			DrawFontSettings(theme);

			if (ImGui::Checkbox("Barra lateral com nomes", &theme.BarraExpandida))
				ApplyLive(theme);
		}

		// Botão com a cor de Controles (secundário no esboço)
		bool SecondaryButton(const char* label, ImVec2 size)
		{
			const auto& c = ImGui::GetStyle().Colors;
			ImGui::PushStyleColor(ImGuiCol_Button, c[ImGuiCol_FrameBg]);
			ImGui::PushStyleColor(ImGuiCol_ButtonHovered, c[ImGuiCol_FrameBgHovered]);
			ImGui::PushStyleColor(ImGuiCol_ButtonActive, c[ImGuiCol_FrameBgActive]);
			bool pressed = ImGui::Button(label, size);
			ImGui::PopStyleColor(3);
			return pressed;
		}

		void DrawShareButtons()
		{
			auto& s = GetState();
			float spacing = ImGui::GetStyle().ItemSpacing.x;
			ImVec2 half((ImGui::GetContentRegionAvail().x - spacing) * 0.5f, 0.0f);

			if (ImGui::Button("Salvar como preset", half))
				s.OpenSave = true;
			ImGui::SameLine();
			if (SecondaryButton("Restaurar", half))
				ThemeManager::Restore();

			if (SecondaryButton("Exportar tema", half))
				ThemeManager::Export();
			ImGui::SameLine();
			if (SecondaryButton("Importar tema", half))
				s.OpenImport = true;
		}

		void DrawSavePopup()
		{
			auto& s = GetState();
			if (s.OpenSave)
			{
				s.OpenSave = false;
				std::snprintf(s.SaveName, sizeof(s.SaveName), "%s", ThemeManager::Current().Nome.c_str());
				ImGui::OpenPopup(SavePopup);
			}

			if (ImGui::BeginPopupModal(SavePopup, nullptr, ImGuiWindowFlags_AlwaysAutoResize))
			{
				ImGui::TextUnformatted("Nome do tema:");
				if (ImGui::IsWindowAppearing())
					ImGui::SetKeyboardFocusHere();
				ImGui::SetNextItemWidth(260.0f);
				bool enter = ImGui::InputText("##nome", s.SaveName, sizeof(s.SaveName), ImGuiInputTextFlags_EnterReturnsTrue);

				if (ImGui::Button("Salvar", ImVec2(125.0f, 0.0f)) || enter)
				{
					if (ThemeManager::SaveAs(s.SaveName))
					{
						RefreshUserThemes(true);
						ImGui::CloseCurrentPopup();
					}
				}
				ImGui::SameLine();
				if (SecondaryButton("Cancelar", ImVec2(125.0f, 0.0f)))
					ImGui::CloseCurrentPopup();
				ImGui::EndPopup();
			}
		}

		void DrawImportPopup()
		{
			auto& s = GetState();
			if (s.OpenImport)
			{
				s.OpenImport = false;
				s.Importable = ThemeManager::ListImportable();
				s.SelectedImport = s.Importable.empty() ? -1 : 0;
				ImGui::OpenPopup(ImportPopup);
			}

			if (ImGui::BeginPopupModal(ImportPopup, nullptr, ImGuiWindowFlags_AlwaysAutoResize))
			{
				if (s.Importable.empty())
				{
					ImGui::TextUnformatted("Nenhum tema para importar.");
					ImGui::TextDisabled("Coloque a pasta do tema (como foi exportada) em temas\\importar.");
				}
				else
				{
					ImGui::TextUnformatted("Escolha o tema:");
					if (ImGui::BeginListBox("##importaveis", ImVec2(320.0f, 0.0f)))
					{
						for (int i = 0; i < static_cast<int>(s.Importable.size()); ++i)
							if (ImGui::Selectable(s.Importable[i].c_str(), s.SelectedImport == i))
								s.SelectedImport = i;
						ImGui::EndListBox();
					}
				}

				ImVec2 third(104.0f, 0.0f);
				ImGui::BeginDisabled(s.SelectedImport < 0);
				if (ImGui::Button("Importar", third) && s.SelectedImport >= 0)
				{
					if (ThemeManager::Import(s.Importable[s.SelectedImport]))
					{
						RefreshUserThemes(true);
						ImGui::CloseCurrentPopup();
					}
				}
				ImGui::EndDisabled();
				ImGui::SameLine();
				if (SecondaryButton("Abrir pasta", third))
					ThemeManager::OpenImportFolder();
				ImGui::SameLine();
				if (SecondaryButton("Atualizar", third))
				{
					s.Importable = ThemeManager::ListImportable();
					s.SelectedImport = s.Importable.empty() ? -1 : 0;
				}

				if (SecondaryButton("Fechar", ImVec2(-FLT_MIN, 0.0f)))
					ImGui::CloseCurrentPopup();
				ImGui::EndPopup();
			}
		}

		void DrawAppearance()
		{
			if (ImGui::BeginTable("##aparencia", 2, ImGuiTableFlags_SizingStretchSame))
			{
				ImGui::TableNextRow();

				ImGui::TableNextColumn();
				SectionTitle("Presets");
				DrawPresetGrid();
				SectionTitle("Cores");
				DrawBaseColors();

				ImGui::TableNextColumn();
				SectionTitle("Janela");
				DrawWindowSettings();
				SectionTitle("Salvar e compartilhar");
				DrawShareButtons();

				ImGui::EndTable();
			}

			DrawSavePopup();
			DrawImportPopup();
			FlushPendingSave();
		}
	}

	std::shared_ptr<Category> BuildAppearanceCategory()
	{
		auto category = std::make_shared<Category>("Appearance");
		category->AddItem(std::make_shared<ImGuiItem>(DrawAppearance));
		return category;
	}
}
