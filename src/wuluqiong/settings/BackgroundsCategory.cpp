#include "BackgroundsCategory.hpp"
#include "core/frontend/manager/UIManager.hpp"
#include "game/frontend/Menu.hpp"
#include "game/frontend/items/Items.hpp"
#include "wuluqiong/media/Backgrounds.hpp"
#include "wuluqiong/theme/ThemeManager.hpp"

namespace YimMenu::Wuluqiong
{
	namespace
	{
		constexpr int GridColumns = 3;
		constexpr float ThumbnailAspect = 0.62f; // altura / largura da miniatura
		constexpr float LabelPadding = 3.0f;
		constexpr const char* IconPlay = "\xef\x81\x8b"; // Font Awesome: play

		// Rótulos do combo Encaixe, na mesma ordem de EncaixeValores
		constexpr std::array<const char*, 4> EncaixeRotulos{"Preencher (corta as sobras)", "Ajustar (imagem inteira)", "Esticar", "Centralizar"};

		struct State
		{
			bool PendingSave = false;
			std::string Target; // vazio = todas as abas; senão, nome interno do submenu
		};

		State& GetState()
		{
			static State state;
			return state;
		}

		void ApplyLive(const Theme& theme)
		{
			ThemeManager::SetCurrent(theme, false);
			GetState().PendingSave = true;
		}

		void Apply(const Theme& theme)
		{
			ThemeManager::SetCurrent(theme, true);
			GetState().PendingSave = false;
		}

		void FlushPendingSave()
		{
			auto& s = GetState();
			if (s.PendingSave && !ImGui::IsMouseDown(ImGuiMouseButton_Left))
				Apply(ThemeManager::Current());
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

		// Arquivo escolhido para o alvo atual (todas as abas ou um submenu)
		std::string SelectedFor(const Theme& theme, const std::string& target)
		{
			if (target.empty() || !Backgrounds::IsPerTabEnabled())
				return theme.Fundo;
			return Backgrounds::Resolve(theme, target);
		}

		void SetBackground(const std::string& arquivo)
		{
			auto& s = GetState();
			Theme theme = ThemeManager::Current();
			if (s.Target.empty() || !Backgrounds::IsPerTabEnabled())
				theme.Fundo = arquivo;
			else
				theme.FundosPorAba[s.Target] = arquivo;
			Apply(theme);
		}

		void DrawTargetSelector()
		{
			auto& s = GetState();
			if (!Backgrounds::IsPerTabEnabled())
			{
				s.Target.clear();
				return;
			}

			ImGui::TextUnformatted("Aplicar a");
			ImGui::SetNextItemWidth(-FLT_MIN);
			const char* preview = s.Target.empty() ? "Todas as abas" : s.Target.c_str();
			if (ImGui::BeginCombo("##aplicar", preview))
			{
				if (ImGui::Selectable("Todas as abas", s.Target.empty()))
					s.Target.clear();
				for (const auto& submenu : UIManager::GetSubmenus())
					if (submenu && ImGui::Selectable(submenu->m_Name.c_str(), s.Target == submenu->m_Name))
						s.Target = submenu->m_Name;
				ImGui::EndCombo();
			}

			// Aba com fundo próprio: opção de voltar a seguir o fundo geral
			const auto& theme = ThemeManager::Current();
			if (!s.Target.empty() && theme.FundosPorAba.contains(s.Target))
			{
				if (SecondaryButton("Usar o fundo de todas as abas", ImVec2(-FLT_MIN, 0.0f)))
				{
					Theme copy = theme;
					copy.FundosPorAba.erase(s.Target);
					Apply(copy);
				}
			}
		}

		// Uma célula da galeria. Devolve true se clicada.
		bool GalleryCell(const Backgrounds::Entry& entry, bool selected, ImVec2 size)
		{
			ImGui::PushID(entry.Nome.c_str());
			ImVec2 pos = ImGui::GetCursorScreenPos();
			ImVec2 max(pos.x + size.x, pos.y + size.y);
			bool visible = ImGui::IsRectVisible(size);
			bool clicked = ImGui::InvisibleButton("##fundo", size);
			bool hovered = ImGui::IsItemHovered();
			if (hovered)
				ImGui::SetTooltip("%s", entry.Nome.c_str());

			auto* draw = ImGui::GetWindowDrawList();
			const auto& style = ImGui::GetStyle();
			float rounding = style.FrameRounding;
			draw->AddRectFilled(pos, max, ImGui::GetColorU32(hovered ? ImGuiCol_FrameBgHovered : ImGuiCol_FrameBg), rounding);

			// Miniatura só quando a célula aparece na tela
			if (visible)
			{
				auto thumb = Backgrounds::GetThumbnail(entry.Nome);
				if (thumb && thumb->Valid && thumb->Width > 0 && thumb->Height > 0)
				{
					ImVec2 uv0, uv1;
					thumb->GetUV(0, uv0, uv1);
					// Preenche a célula cortando as sobras
					float iw = static_cast<float>(thumb->Width);
					float ih = static_cast<float>(thumb->Height);
					float scale = std::max(size.x / iw, size.y / ih);
					float fracX = std::min(1.0f, size.x / (iw * scale));
					float fracY = std::min(1.0f, size.y / (ih * scale));
					float du = uv1.x - uv0.x;
					float dv = uv1.y - uv0.y;
					ImVec2 c0(uv0.x + du * (1.0f - fracX) * 0.5f, uv0.y + dv * (1.0f - fracY) * 0.5f);
					ImVec2 c1(c0.x + du * fracX, c0.y + dv * fracY);
					draw->AddImageRounded(thumb->Id, pos, max, c0, c1, ImGui::GetColorU32(ImVec4(1.0f, 1.0f, 1.0f, 1.0f)), rounding);
				}
				else if (thumb && thumb->Failed)
				{
					draw->AddText(ImVec2(pos.x + LabelPadding * 2.0f, pos.y + LabelPadding * 2.0f), ImGui::GetColorU32(ImGuiCol_TextDisabled), "erro");
				}
			}

			// Nome (e ▶ nos GIFs) no canto inferior esquerdo
			ImFont* font = ImGui::GetFont();
			float fontSize = ImGui::GetFontSize() * 0.8f;
			ImVec2 textSize = font->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, entry.Nome.c_str());
			float iconWidth = 0.0f;
			if (entry.IsGif && Menu::Font::g_AwesomeFont)
				iconWidth = Menu::Font::g_AwesomeFont->CalcTextSizeA(fontSize * 0.8f, FLT_MAX, 0.0f, IconPlay).x + LabelPadding;

			float labelWidth = std::min(size.x - LabelPadding * 2.0f, textSize.x + iconWidth + LabelPadding * 2.0f);
			ImVec2 labelMin(pos.x + LabelPadding, max.y - textSize.y - LabelPadding * 3.0f);
			ImVec2 labelMax(labelMin.x + labelWidth, max.y - LabelPadding);
			ImVec4 labelBg = ThemeManager::Current().Paineis;
			labelBg.w = 0.85f;
			draw->AddRectFilled(labelMin, labelMax, ImGui::GetColorU32(labelBg), rounding);

			draw->PushClipRect(labelMin, labelMax, true);
			ImVec2 textPos(labelMin.x + LabelPadding, labelMin.y + LabelPadding);
			draw->AddText(font, fontSize, textPos, ImGui::GetColorU32(ImGuiCol_Text), entry.Nome.c_str());
			if (iconWidth > 0.0f)
				draw->AddText(Menu::Font::g_AwesomeFont, fontSize * 0.8f, ImVec2(textPos.x + textSize.x + LabelPadding, textPos.y + fontSize * 0.1f), ImGui::GetColorU32(ImGuiCol_Text), IconPlay);
			draw->PopClipRect();

			if (selected)
				draw->AddRect(pos, max, ImGui::GetColorU32(ImGuiCol_Text), rounding, 0, 2.0f);

			ImGui::PopID();
			return clicked;
		}

		bool OpenFolderCell(ImVec2 size)
		{
			ImVec2 pos = ImGui::GetCursorScreenPos();
			bool clicked = ImGui::InvisibleButton("##abrirpasta", size);
			bool hovered = ImGui::IsItemHovered();

			auto* draw = ImGui::GetWindowDrawList();
			ImVec2 max(pos.x + size.x, pos.y + size.y);
			draw->AddRectFilled(pos, max, ImGui::GetColorU32(hovered ? ImGuiCol_FrameBgHovered : ImGuiCol_FrameBg), ImGui::GetStyle().FrameRounding);

			const char* label = "+ Abrir pasta";
			ImVec2 textSize = ImGui::CalcTextSize(label);
			draw->AddText(ImVec2(pos.x + (size.x - textSize.x) * 0.5f, pos.y + (size.y - textSize.y) * 0.5f), ImGui::GetColorU32(ImGuiCol_Text), label);
			return clicked;
		}

		void DrawGallery()
		{
			auto& s = GetState();
			const auto& theme = ThemeManager::Current();
			const auto& entries = Backgrounds::List();
			const std::string selected = SelectedFor(theme, s.Target);

			float spacing = ImGui::GetStyle().ItemSpacing.x;
			float width = (ImGui::GetContentRegionAvail().x - spacing * (GridColumns - 1)) / GridColumns;
			ImVec2 cell(width, width * ThumbnailAspect);

			int index = 0;
			for (const auto& entry : entries)
			{
				if (index % GridColumns != 0)
					ImGui::SameLine();
				if (GalleryCell(entry, entry.Nome == selected, cell))
					SetBackground(entry.Nome);
				++index;
			}

			if (index % GridColumns != 0)
				ImGui::SameLine();
			if (OpenFolderCell(cell))
				ThemeManager::OpenBackgroundsFolder();

			ImVec2 half((ImGui::GetContentRegionAvail().x - spacing) * 0.5f, 0.0f);
			if (SecondaryButton("Recarregar pasta", half))
				Backgrounds::Reload();
			ImGui::SameLine();
			if (SecondaryButton("Sem fundo", half))
				SetBackground("");

			auto folder = Backgrounds::GetFolder().u8string();
			ImGui::PushTextWrapPos(0.0f);
			ImGui::TextDisabled("%s - PNG, JPG e GIF", reinterpret_cast<const char*>(folder.c_str()));
			ImGui::PopTextWrapPos();
		}

		void DrawAdjustments()
		{
			Theme theme = ThemeManager::Current();

			if (ImGui::Checkbox("Mostrar fundo", &theme.MostrarFundo))
				Apply(theme);

			int opacidade = static_cast<int>(theme.OpacidadeFundo * 100.0f + 0.5f);
			ImGui::TextUnformatted("Opacidade da imagem");
			ImGui::SetNextItemWidth(-FLT_MIN);
			if (ImGui::SliderInt("##opacidadefundo", &opacidade, 0, 100, "%d%%"))
			{
				theme.OpacidadeFundo = static_cast<float>(opacidade) / 100.0f;
				ApplyLive(theme);
			}

			int escurecer = static_cast<int>(theme.Escurecer * 100.0f + 0.5f);
			ImGui::TextUnformatted("Escurecer");
			ImGui::SetNextItemWidth(-FLT_MIN);
			if (ImGui::SliderInt("##escurecer", &escurecer, 0, 100, "%d%%"))
			{
				theme.Escurecer = static_cast<float>(escurecer) / 100.0f;
				ApplyLive(theme);
			}

			ImGui::TextUnformatted("Encaixe");
			int encaixe = 0;
			for (size_t i = 0; i < EncaixeValores.size(); ++i)
				if (theme.Encaixe == EncaixeValores[i])
					encaixe = static_cast<int>(i);
			ImGui::SetNextItemWidth(-FLT_MIN);
			if (ImGui::Combo("##encaixe", &encaixe, EncaixeRotulos.data(), static_cast<int>(EncaixeRotulos.size())))
			{
				theme.Encaixe = std::string(EncaixeValores[static_cast<size_t>(encaixe)]);
				Apply(theme);
			}

			static auto gifAnimate = std::make_shared<BoolCommandItem>("wlqgifanimate"_J);
			static auto gifSpeed = std::make_shared<FloatCommandItem>("wlqgifspeed"_J, "Velocidade");
			static auto gifPause = std::make_shared<BoolCommandItem>("wlqgifpauseclosed"_J);
			static auto perTab = std::make_shared<BoolCommandItem>("wlqbgpertab"_J);

			SectionTitle("GIF");
			gifAnimate->Draw();
			gifSpeed->Draw();
			gifPause->Draw();

			SectionTitle("Por aba");
			perTab->Draw();
		}

		void DrawBackgroundsCategory()
		{
			if (ImGui::BeginTable("##fundos", 2, ImGuiTableFlags_SizingStretchSame))
			{
				ImGui::TableNextRow();

				ImGui::TableNextColumn();
				SectionTitle("Galeria");
				DrawTargetSelector();
				DrawGallery();

				ImGui::TableNextColumn();
				SectionTitle("Ajustes");
				DrawAdjustments();

				ImGui::EndTable();
			}

			FlushPendingSave();
		}
	}

	std::shared_ptr<Category> BuildBackgroundsCategory()
	{
		auto category = std::make_shared<Category>("Backgrounds");
		category->AddItem(std::make_shared<ImGuiItem>(DrawBackgroundsCategory));
		return category;
	}
}
