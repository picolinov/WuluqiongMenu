#include "Backgrounds.hpp"
#include "Animator.hpp"
#include "DefaultBackgrounds.hpp"
#include "core/commands/BoolCommand.hpp"
#include "core/commands/FloatCommand.hpp"
#include "core/filemgr/FileMgr.hpp"
#include "core/frontend/manager/UIManager.hpp"
#include "core/renderer/Renderer.hpp"
#include "game/frontend/GUI.hpp"
#include "wuluqiong/AppData.hpp"
#include "wuluqiong/theme/ThemeManager.hpp"

namespace YimMenu::Wuluqiong
{
	namespace
	{
		namespace fs = std::filesystem;

		constexpr int ThumbnailMaxWidth = 192;
		constexpr int ThumbnailIdleFrames = 3;     // frames sem pedido de miniatura antes de liberar todas
		constexpr uint32_t MaintenancePriority = 100; // prioridade do callback no Renderer (as originais usam -1 a -7)

		BoolCommand g_GifAnimate{"wlqgifanimate", "Animar GIF", "Anima o fundo quando ele for um GIF", true};
		FloatCommand g_GifSpeed{"wlqgifspeed", "Velocidade do GIF", "Velocidade da animação do fundo em GIF", 0.25f, 3.0f, 1.0f};
		BoolCommand g_GifPauseClosed{"wlqgifpauseclosed", "Pausar animação com o menu fechado", "Não avança o GIF de fundo enquanto o menu estiver fechado", true};
		BoolCommand g_BgPerTab{"wlqbgpertab", "Usar fundo diferente por aba", "Permite escolher um fundo para cada aba (submenu)", false};

		struct State
		{
			std::vector<Backgrounds::Entry> Entries;
			bool Listed = false;

			struct Thumbnail
			{
				std::shared_ptr<AnimatedImage> Image;
				int LastUsedFrame = 0;
			};
			std::unordered_map<std::string, Thumbnail> Thumbnails;

			// Fundo mostrado e o que está carregando (o atual só sai quando o novo estiver pronto)
			std::string CurrentName;
			std::shared_ptr<AnimatedImage> Current;
			std::string PendingName;
			std::shared_ptr<AnimatedImage> Pending;
			Animator CurrentAnimator;
		};

		State& GetState()
		{
			static State state;
			return state;
		}

		std::string ToUtf8(const fs::path& path)
		{
			auto u8 = path.u8string();
			return std::string(reinterpret_cast<const char*>(u8.data()), u8.size());
		}

		fs::path FromUtf8(std::string_view text)
		{
			return fs::path(std::u8string(reinterpret_cast<const char8_t*>(text.data()), text.size()));
		}

		bool EqualsIgnoreCase(std::string_view a, std::string_view b)
		{
			return std::ranges::equal(a, b, [](char x, char y) {
				return std::tolower(static_cast<unsigned char>(x)) == std::tolower(static_cast<unsigned char>(y));
			});
		}

		void WriteDefaultBackgrounds(const fs::path& folder)
		{
			struct DefaultFile
			{
				const char* Nome;
				const uint8_t* Data;
				size_t Size;
			};
			const DefaultFile files[] = {
			    {"ametista.png", DefaultBackgrounds::Ametista, sizeof(DefaultBackgrounds::Ametista)},
			    {"brasa.png", DefaultBackgrounds::Brasa, sizeof(DefaultBackgrounds::Brasa)},
			    {"oceano.png", DefaultBackgrounds::Oceano, sizeof(DefaultBackgrounds::Oceano)},
			};

			for (const auto& file : files)
			{
				std::ofstream out(folder / file.Nome, std::ios::binary | std::ios::trunc);
				out.write(reinterpret_cast<const char*>(file.Data), static_cast<std::streamsize>(file.Size));
				if (!out)
					LOG(WARNING) << "Nao foi possivel gravar o fundo padrao " << file.Nome;
			}
			LOG(INFO) << "Fundos padrao gravados em " << ToUtf8(folder);
		}

		void Maintenance()
		{
			auto& s = GetState();

			// Miniaturas fora da tela (ou com a categoria Fundos fechada) são liberadas: economiza descritores
			const int frame = ImGui::GetFrameCount();
			std::erase_if(s.Thumbnails, [frame](const auto& item) {
				return frame - item.second.LastUsedFrame > ThumbnailIdleFrames;
			});

			// Animação do fundo
			if (!g_GifAnimate.GetState())
				return;
			if (g_GifPauseClosed.GetState() && !GUI::IsOpen())
				return;
			s.CurrentAnimator.Update(ImGui::GetIO().DeltaTime * 1000.0f, g_GifSpeed.GetState());
		}

		// Troca o fundo mostrado; o antigo só é liberado quando o novo estiver pronto
		void UpdateTarget(const std::string& desired)
		{
			auto& s = GetState();
			if (desired.empty())
			{
				s.Current.reset();
				s.CurrentName.clear();
				s.Pending.reset();
				s.PendingName.clear();
				s.CurrentAnimator.SetImage(nullptr);
				return;
			}

			if (desired == s.CurrentName)
			{
				s.Pending.reset();
				s.PendingName.clear();
				return;
			}

			if (desired != s.PendingName || !s.Pending)
			{
				s.Pending = Textures::Load(Backgrounds::GetFolder() / FromUtf8(desired));
				s.PendingName = desired;
			}

			if (s.Pending->Valid)
			{
				s.Current = std::move(s.Pending);
				s.CurrentName = desired;
				s.CurrentAnimator.SetImage(s.Current);
				s.PendingName.clear();
			}
			else if (s.Pending->Failed)
			{
				// Arquivo sumiu ou está corrompido: fica sem fundo até o usuário trocar
				s.Current.reset();
				s.CurrentName = desired;
				s.CurrentAnimator.SetImage(nullptr);
				s.Pending.reset();
				s.PendingName.clear();
			}
		}

		// Recorte de UVs dentro do quadro do atlas
		void SubUV(ImVec2 uv0, ImVec2 uv1, float fracX, float fracY, ImVec2& out0, ImVec2& out1)
		{
			float du = uv1.x - uv0.x;
			float dv = uv1.y - uv0.y;
			out0 = ImVec2(uv0.x + du * (1.0f - fracX) * 0.5f, uv0.y + dv * (1.0f - fracY) * 0.5f);
			out1 = ImVec2(out0.x + du * fracX, out0.y + dv * fracY);
		}
	}

	namespace Backgrounds
	{
		fs::path GetFolder()
		{
			// Sem "./" e com barras do Windows (o caminho aparece na tela)
			return FileMgr::GetProjectFolder("./fundos").Path().lexically_normal().make_preferred();
		}

		void Init()
		{
			static bool initialized = false;
			if (initialized)
				return;
			initialized = true;

			std::error_code ec;
			auto folder = GetAppDataRoot() / "fundos";
			if (!fs::exists(folder, ec))
			{
				fs::create_directories(folder, ec);
				WriteDefaultBackgrounds(folder);
			}

			Renderer::AddRendererCallback(Maintenance, MaintenancePriority);
		}

		const std::vector<Entry>& List()
		{
			auto& s = GetState();
			if (s.Listed)
				return s.Entries;

			s.Entries.clear();
			std::error_code ec;
			for (const auto& item : fs::directory_iterator(GetFolder(), ec))
			{
				if (!item.is_regular_file(ec))
					continue;

				auto ext = ToUtf8(item.path().extension());
				bool gif = EqualsIgnoreCase(ext, ".gif");
				if (gif || EqualsIgnoreCase(ext, ".png") || EqualsIgnoreCase(ext, ".jpg") || EqualsIgnoreCase(ext, ".jpeg"))
					s.Entries.push_back({ToUtf8(item.path().filename()), gif});
			}

			std::ranges::sort(s.Entries, [](const Entry& a, const Entry& b) {
				return std::lexicographical_compare(a.Nome.begin(), a.Nome.end(), b.Nome.begin(), b.Nome.end(), [](char x, char y) {
					return std::tolower(static_cast<unsigned char>(x)) < std::tolower(static_cast<unsigned char>(y));
				});
			});
			s.Listed = true;
			return s.Entries;
		}

		void Reload()
		{
			auto& s = GetState();
			s.Listed = false;
			s.Thumbnails.clear();
			// Força recarregar o fundo atual; ele continua na tela até o novo ficar pronto
			s.CurrentName.clear();
			s.PendingName.clear();
			s.Pending.reset();
		}

		std::shared_ptr<AnimatedImage> GetThumbnail(std::string_view nome)
		{
			auto& s = GetState();
			const int frame = ImGui::GetFrameCount();

			std::string key(nome);
			if (auto it = s.Thumbnails.find(key); it != s.Thumbnails.end())
			{
				it->second.LastUsedFrame = frame;
				return it->second.Image;
			}

			auto image = Textures::Load(GetFolder() / FromUtf8(nome), LoadOptions{ThumbnailMaxWidth, true});
			s.Thumbnails.emplace(std::move(key), State::Thumbnail{image, frame});
			return image;
		}

		bool IsPerTabEnabled()
		{
			return g_BgPerTab.GetState();
		}

		std::string Resolve(const Theme& theme, std::string_view submenu)
		{
			if (IsPerTabEnabled() && !submenu.empty())
				if (auto it = theme.FundosPorAba.find(std::string(submenu)); it != theme.FundosPorAba.end())
					return it->second;
			return theme.Fundo;
		}

		void DrawBackground(ImVec2 min, ImVec2 max)
		{
			const Theme& theme = ThemeManager::Current();
			auto submenu = UIManager::GetActiveSubmenu();
			UpdateTarget(theme.MostrarFundo ? Resolve(theme, submenu ? std::string_view(submenu->m_Name) : std::string_view()) : std::string());

			auto& s = GetState();
			if (!s.Current || !s.Current->Valid || s.Current->Width <= 0 || s.Current->Height <= 0)
				return;

			if (max.x <= min.x || max.y <= min.y)
				return;

			auto* draw = ImGui::GetWindowDrawList();
			const ImVec2 p0 = min;
			const ImVec2 p1 = max;
			const ImVec2 size(p1.x - p0.x, p1.y - p0.y);
			// Só os cantos direitos coincidem com os da janela
			const float rounding = ImGui::GetStyle().WindowRounding;
			const ImDrawFlags corners = ImDrawFlags_RoundCornersRight;

			draw->PushClipRect(p0, p1, true);
			const float iw = static_cast<float>(s.Current->Width);
			const float ih = static_cast<float>(s.Current->Height);

			ImVec2 uv0, uv1;
			s.CurrentAnimator.GetUV(uv0, uv1);
			// Branco = imagem sem alteração de cor; só a transparência vem do tema
			const ImU32 tint = ImGui::GetColorU32(ImVec4(1.0f, 1.0f, 1.0f, theme.OpacidadeFundo));

			if (theme.Encaixe == "ajustar")
			{
				// Imagem inteira; a sobra fica na cor Painéis
				ImVec4 sobra = theme.Paineis;
				sobra.w = theme.OpacidadeFundo;
				draw->AddRectFilled(p0, p1, ImGui::GetColorU32(sobra), rounding, corners);

				float scale = std::min(size.x / iw, size.y / ih);
				ImVec2 dim(iw * scale, ih * scale);
				ImVec2 a(p0.x + (size.x - dim.x) * 0.5f, p0.y + (size.y - dim.y) * 0.5f);
				draw->AddImage(s.Current->Id, a, ImVec2(a.x + dim.x, a.y + dim.y), uv0, uv1, tint);
			}
			else if (theme.Encaixe == "esticar")
			{
				draw->AddImageRounded(s.Current->Id, p0, p1, uv0, uv1, tint, rounding, corners);
			}
			else if (theme.Encaixe == "centralizar")
			{
				ImVec2 a(p0.x + (size.x - iw) * 0.5f, p0.y + (size.y - ih) * 0.5f);
				draw->AddImage(s.Current->Id, a, ImVec2(a.x + iw, a.y + ih), uv0, uv1, tint);
			}
			else // preencher: mantém a proporção e corta as sobras pelas UVs
			{
				float scale = std::max(size.x / iw, size.y / ih);
				float fracX = std::min(1.0f, size.x / (iw * scale));
				float fracY = std::min(1.0f, size.y / (ih * scale));
				ImVec2 c0, c1;
				SubUV(uv0, uv1, fracX, fracY, c0, c1);
				draw->AddImageRounded(s.Current->Id, p0, p1, c0, c1, tint, rounding, corners);
			}

			// Escurecer por cima, para o texto continuar legível
			draw->AddRectFilled(p0, p1, ImGui::GetColorU32(ImVec4(0.0f, 0.0f, 0.0f, theme.Escurecer)), rounding, corners);
			draw->PopClipRect();
		}
	}
}
