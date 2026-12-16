#include "BackgroundsCategory.hpp"
#include "core/frontend/manager/UIManager.hpp"
#include "game/frontend/Menu.hpp"
#include "game/frontend/items/Items.hpp"
#include "wuluqiong/i18n/Translate.hpp"
#include "wuluqiong/layout/LayoutState.hpp"
#include "wuluqiong/media/Backgrounds.hpp"
#include <imgui_internal.h>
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
		constexpr std::array<const char*, 3> EncaixeRotulos{"Automático (cobre, com enquadramento)", "Ajustar (imagem inteira)", "Esticar"};
		static_assert(EncaixeRotulos.size() == EncaixeValores.size());

		constexpr const char* SmallPopup = "##imagempequena";
		constexpr const char* FramingPopup = "Enquadrar";

		// Editor Enquadrar
		constexpr ImVec2 FramingPopupSize{640.0f, 480.0f};
		constexpr int FramingPreviewWidth = 640;   // largura da imagem carregada para o editor
		constexpr float FramingDimBrightness = 0.35f; // brilho da imagem fora do recorte (multiplicador, não é cor)
		constexpr float FramingWheelStep = 0.1f;   // zoom por clique da roda
		constexpr float FramingBorder = 2.0f;

		// Ampliação real na tela
		constexpr float QualityGreat = 1.0f;
		constexpr float QualityGood = 2.0f;

		struct State
		{
			bool PendingSave = false;
			std::string Target;     // vazio = todas as abas; senão, nome interno do submenu
			std::string SmallImage; // imagem pequena clicada, esperando confirmação

			// Editor Enquadrar: a imagem sendo enquadrada, numa textura própria de até 640 px
			std::string FramingName;
			std::shared_ptr<AnimatedImage> FramingImage;
		};

		std::string SmallImageWarning()
		{
			return std::format("Imagem muito pequena (mínimo {}x{})", Backgrounds::MinWidth, Backgrounds::MinHeight);
		}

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
			// Com o editor Enquadrar aberto, grava no Concluir (gravar aqui recalcularia as cores do style)
			if (s.PendingSave && !ImGui::IsMouseDown(ImGuiMouseButton_Left) && s.FramingName.empty())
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

		// Imagem já carregada (miniatura) e menor que o mínimo
		bool IsSmallImage(std::string_view nome)
		{
			if (nome.empty())
				return false;
			auto thumb = Backgrounds::GetThumbnail(nome);
			return thumb && Backgrounds::IsTooSmall(*thumb);
		}

		void DrawSmallImagePopup()
		{
			auto& s = GetState();
			if (!ImGui::BeginPopup(SmallPopup))
				return;

			ImGui::TextUnformatted(SmallImageWarning().c_str());
			ImGui::TextDisabled("Ela só pode aparecer centralizada, no tamanho original.");
			ImGui::Spacing();
			if (ImGui::Button("Usar centralizada"))
			{
				SetBackground(s.SmallImage);
				s.SmallImage.clear();
				ImGui::CloseCurrentPopup();
			}
			ImGui::SameLine();
			if (SecondaryButton("Cancelar", ImVec2(0.0f, 0.0f)))
			{
				s.SmallImage.clear();
				ImGui::CloseCurrentPopup();
			}
			ImGui::EndPopup();
		}

		std::filesystem::path FromUtf8(std::string_view text)
		{
			return std::filesystem::path(std::u8string(reinterpret_cast<const char8_t*>(text.data()), text.size()));
		}

		// ---------------------------------------------------------------- editor Enquadrar

		// framing vazio = volta ao enquadramento automático do formato
		void SetFraming(const std::string& nome, const std::optional<Enquadramento>& framing)
		{
			Theme theme = ThemeManager::Current();
			if (framing)
				theme.Enquadramentos[nome] = *framing;
			else
				theme.Enquadramentos.erase(nome);
			ApplyLive(theme); // o fundo do menu atrás do popup mostra na hora; grava ao soltar o mouse
		}

		void OpenFramingEditor(const std::string& nome)
		{
			auto& s = GetState();
			s.FramingName = nome;
			s.FramingImage = Textures::Load(Backgrounds::GetFolder() / FromUtf8(nome), LoadOptions{FramingPreviewWidth, true});
			ImGui::OpenPopup(FramingPopup);
		}

		// Ao lado da janela do menu, para não cobrir a prévia; se não couber, no centro da tela
		void PlaceFramingPopup()
		{
			const ImGuiWindow* root = ImGui::GetCurrentWindow()->RootWindow;
			const ImVec2 display = ImGui::GetIO().DisplaySize;
			const float gap = ImGui::GetStyle().ItemSpacing.x * 2.0f;
			const ImVec2 size = FramingPopupSize;

			ImVec2 pos((display.x - size.x) * 0.5f, (display.y - size.y) * 0.5f);
			if (root)
			{
				const ImVec2 rootMin = root->Pos;
				const ImVec2 rootMax(root->Pos.x + root->Size.x, root->Pos.y + root->Size.y);
				const float y = std::clamp(rootMin.y, 0.0f, std::max(0.0f, display.y - size.y));
				if (rootMax.x + gap + size.x <= display.x)
					pos = ImVec2(rootMax.x + gap, y);
				else if (rootMin.x - gap - size.x >= 0.0f)
					pos = ImVec2(rootMin.x - gap - size.x, y);
			}
			ImGui::SetNextWindowPos(pos, ImGuiCond_Appearing);
			ImGui::SetNextWindowSize(size, ImGuiCond_Appearing);
		}

		void DrawFramingCanvas(const AnimatedImage& image, Enquadramento& framing, bool& changed, ImVec2 area, ImVec2 canvasSize)
		{
			const float iw = static_cast<float>(image.Width);
			const float ih = static_cast<float>(image.Height);
			const float scale = std::min(canvasSize.x / iw, canvasSize.y / ih);
			const ImVec2 dim(iw * scale, ih * scale);
			const ImVec2 cursor = ImGui::GetCursorScreenPos();
			const ImVec2 imgMin(cursor.x + (canvasSize.x - dim.x) * 0.5f, cursor.y + (canvasSize.y - dim.y) * 0.5f);
			const ImVec2 imgMax(imgMin.x + dim.x, imgMin.y + dim.y);

			ImGui::InvisibleButton("##quadro", canvasSize);
			const auto& io = ImGui::GetIO();
			// Arrastar move o recorte; a roda muda o tamanho dele
			if (ImGui::IsItemActive() && (io.MouseDelta.x != 0.0f || io.MouseDelta.y != 0.0f))
			{
				framing.CentroX += io.MouseDelta.x / dim.x;
				framing.CentroY += io.MouseDelta.y / dim.y;
				changed = true;
			}
			if (ImGui::IsItemHovered() && io.MouseWheel != 0.0f)
			{
				framing.Zoom += io.MouseWheel * FramingWheelStep;
				changed = true;
			}
			if (changed)
				framing = Backgrounds::ClampFraming(framing, image.Width, image.Height, area);

			ImVec2 uv0, uv1;
			image.GetUV(0, uv0, uv1);
			ImVec2 r0, r1;
			Backgrounds::CoverRect(image.Width, image.Height, area, framing, r0, r1);
			const ImVec2 cropMin(imgMin.x + dim.x * r0.x, imgMin.y + dim.y * r0.y);
			const ImVec2 cropMax(imgMin.x + dim.x * r1.x, imgMin.y + dim.y * r1.y);
			const ImVec2 du(uv1.x - uv0.x, uv1.y - uv0.y);

			auto* draw = ImGui::GetWindowDrawList();
			// A imagem inteira escurecida e, por cima, o recorte que vai aparecer em brilho normal
			draw->AddImage(image.Id, imgMin, imgMax, uv0, uv1, ImGui::GetColorU32(ImVec4(FramingDimBrightness, FramingDimBrightness, FramingDimBrightness, 1.0f)));
			draw->AddImage(image.Id, cropMin, cropMax, ImVec2(uv0.x + du.x * r0.x, uv0.y + du.y * r0.y), ImVec2(uv0.x + du.x * r1.x, uv0.y + du.y * r1.y));
			draw->AddRect(cropMin, cropMax, ImGui::GetColorU32(ImGuiCol_Text), 0.0f, 0, FramingBorder);
		}

		void DrawFramingEditor()
		{
			auto& s = GetState();
			PlaceFramingPopup();
			if (!ImGui::BeginPopupModal(FramingPopup, nullptr, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoSavedSettings))
				return;

			const Theme& theme = ThemeManager::Current();
			const ImVec2 area = GetBackgroundAreaSize();
			const auto& image = s.FramingImage;
			const float rowHeight = ImGui::GetFrameHeightWithSpacing();

			bool done = false;
			if (!image || !image->Valid)
			{
				ImGui::TextDisabled(image && image->Failed ? "Não foi possível abrir a imagem." : "Carregando...");
				done = ImGui::Button("Concluir");
			}
			else
			{
				Enquadramento framing = Backgrounds::ClampFraming(Backgrounds::GetFraming(theme, s.FramingName, image->Width, image->Height), image->Width, image->Height, area);
				bool changed = false;
				bool restore = false;

				if (theme.Encaixe != "automatico")
					ImGui::TextDisabled("O enquadramento vale no encaixe Automático.");

				ImVec2 canvas = ImGui::GetContentRegionAvail();
				canvas.y = std::max(1.0f, canvas.y - rowHeight * 2.0f);
				DrawFramingCanvas(*image, framing, changed, area, canvas);

				int zoom = static_cast<int>(framing.Zoom * 100.0f + 0.5f);
				ImGui::TextUnformatted("Zoom");
				ImGui::SameLine();
				ImGui::SetNextItemWidth(-FLT_MIN);
				if (ImGui::SliderInt("##zoom", &zoom, 100, 300, "%d%%"))
				{
					framing.Zoom = static_cast<float>(zoom) / 100.0f;
					changed = true;
				}

				if (ImGui::Button("Centralizar"))
				{
					framing.CentroX = 0.5f;
					framing.CentroY = 0.5f;
					changed = true;
				}
				ImGui::SameLine();
				if (ImGui::Button("Topo"))
				{
					framing.CentroY = 0.0f;
					changed = true;
				}
				ImGui::SameLine();
				if (SecondaryButton("Restaurar", ImVec2(0.0f, 0.0f)))
					restore = true;
				ImGui::SameLine();
				done = ImGui::Button("Concluir");

				if (restore)
					SetFraming(s.FramingName, std::nullopt);
				else if (changed)
					SetFraming(s.FramingName, Backgrounds::ClampFraming(framing, image->Width, image->Height, area));
			}

			if (done)
			{
				Apply(ThemeManager::Current());
				s.FramingImage.reset();
				s.FramingName.clear();
				ImGui::CloseCurrentPopup();
			}
			else
			{
				// Sem escurecer a tela atrás do popup: o fundo do menu é a prévia ao vivo. Feito depois de
				// qualquer ApplyLive (que recalcula as cores) e só no style deste frame: não é gravado no tema,
				// e o SyncColorCommandsToStyle devolve a cor do tema no próximo frame.
				ImGui::GetStyle().Colors[ImGuiCol_ModalWindowDimBg].w = 0.0f;
			}
			ImGui::EndPopup();
		}

		// ---------------------------------------------------------------- informações da imagem selecionada

		void DrawImageInfo(const Theme& theme, const std::string& nome)
		{
			if (nome.empty())
				return;
			auto thumb = Backgrounds::GetThumbnail(nome);
			if (!thumb || !thumb->Valid)
				return;

			const ImVec2 area = GetBackgroundAreaSize();
			ImGui::PushTextWrapPos(0.0f);
			ImGui::Text("Formato: %s · %dx%d", Backgrounds::DescribeFormat(thumb->SourceWidth, thumb->SourceHeight).c_str(), thumb->SourceWidth, thumb->SourceHeight);

			const float magnification = Backgrounds::Magnification(theme, nome, *thumb, area);
			if (magnification <= QualityGreat)
				ImGui::TextUnformatted("Qualidade: Ótima");
			else if (magnification <= QualityGood)
				ImGui::TextUnformatted("Qualidade: Boa");
			else
				ImGui::TextUnformatted("Qualidade: Baixa - vai ficar pixelada");

			ImGui::TextDisabled("Tamanho ideal para o seu menu: %dx%d ou maior", static_cast<int>(area.x), static_cast<int>(area.y));
			if (Backgrounds::IsTooSmall(*thumb))
				ImGui::TextDisabled("%s: aparece centralizada no tamanho original.", SmallImageWarning().c_str());
			ImGui::PopTextWrapPos();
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
			const char* preview = s.Target.empty() ? "Todas as abas" : TrC(s.Target); // nome traduzido do submenu
			if (ImGui::BeginCombo("##aplicar", preview))
			{
				if (ImGui::Selectable("Todas as abas", s.Target.empty()))
					s.Target.clear();
				for (const auto& submenu : UIManager::GetSubmenus())
					if (submenu && ImGui::Selectable(TrLabel(submenu->m_Name), s.Target == submenu->m_Name))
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

					// Aviso de imagem pequena, em cima, quebrando na largura da célula
					if (Backgrounds::IsTooSmall(*thumb))
					{
						const std::string warning = SmallImageWarning();
						ImFont* font = ImGui::GetFont();
						const float fontSize = ImGui::GetFontSize() * 0.8f;
						const float wrap = size.x - LabelPadding * 4.0f;
						const ImVec2 textSize = font->CalcTextSizeA(fontSize, FLT_MAX, wrap, warning.c_str());
						ImVec4 warningBg = ThemeManager::Current().Paineis;
						warningBg.w = 0.85f;
						const ImVec2 boxMax(max.x - LabelPadding, pos.y + LabelPadding * 3.0f + textSize.y);
						draw->AddRectFilled(ImVec2(pos.x + LabelPadding, pos.y + LabelPadding), boxMax, ImGui::GetColorU32(warningBg), rounding);
						draw->AddText(font, fontSize, ImVec2(pos.x + LabelPadding * 2.0f, pos.y + LabelPadding * 2.0f), ImGui::GetColorU32(ImGuiCol_Text), warning.c_str(), nullptr, wrap);
					}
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
				{
					// Pequena demais para os encaixes: confirma antes (ela só aparece centralizada)
					if (IsSmallImage(entry.Nome))
					{
						s.SmallImage = entry.Nome;
						ImGui::OpenPopup(SmallPopup);
					}
					else
						SetBackground(entry.Nome);
				}
				++index;
			}
			DrawSmallImagePopup();

			if (index % GridColumns != 0)
				ImGui::SameLine();
			if (OpenFolderCell(cell))
				ThemeManager::OpenBackgroundsFolder();

			ImVec2 half((ImGui::GetContentRegionAvail().x - spacing) * 0.5f, 0.0f);
			if (SecondaryButton("Recarregar pasta", half))
				Backgrounds::Reload();
			ImGui::SameLine();
			// Enquadrar a imagem selecionada (imagem pequena não tem enquadramento: aparece centralizada)
			ImGui::BeginDisabled(selected.empty() || IsSmallImage(selected));
			if (ImGui::Button("Enquadrar", half))
				OpenFramingEditor(selected);
			ImGui::EndDisabled();
			DrawFramingEditor();

			if (SecondaryButton("Sem fundo", ImVec2(-FLT_MIN, 0.0f)))
				SetBackground("");

			DrawImageInfo(theme, selected);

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
