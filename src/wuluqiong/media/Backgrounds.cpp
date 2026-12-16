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

		// Formatos conhecidos, para o enquadramento automático e a informação da galeria
		constexpr float FormatTolerance = 0.08f;
		struct KnownFormat
		{
			const char* Nome;
			float Aspect;
		};
		constexpr std::array<KnownFormat, 5> KnownFormats{{
		    {"16:9", 16.0f / 9.0f},
		    {"21:9", 21.0f / 9.0f},
		    {"4:3", 4.0f / 3.0f},
		    {"1:1", 1.0f},
		    {"9:16", 9.0f / 16.0f},
		}};

		// Formato conhecido mais próximo dentro da tolerância
		const KnownFormat* FindFormat(int width, int height)
		{
			if (width <= 0 || height <= 0)
				return nullptr;
			const float aspect = static_cast<float>(width) / static_cast<float>(height);
			const KnownFormat* best = nullptr;
			float bestDiff = FormatTolerance;
			for (const auto& format : KnownFormats)
			{
				float diff = std::abs(aspect / format.Aspect - 1.0f);
				if (diff <= bestDiff)
				{
					best = &format;
					bestDiff = diff;
				}
			}
			return best;
		}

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

		bool IsTooSmall(const AnimatedImage& image)
		{
			return image.Valid && (image.SourceWidth < MinWidth || image.SourceHeight < MinHeight);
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

		std::string DescribeFormat(int width, int height)
		{
			if (const auto* format = FindFormat(width, height))
				return format->Nome;
			if (width <= 0 || height <= 0)
				return "?";
			return std::format("{:.2f}:1", static_cast<float>(width) / static_cast<float>(height));
		}

		Enquadramento DefaultFraming(int width, int height)
		{
			Enquadramento framing;
			const auto* format = FindFormat(width, height);
			const std::string_view nome = format ? format->Nome : "";
			if (nome == "1:1")
				framing.CentroY = 0.35f;
			else if (nome == "9:16" || (!format && height > width)) // em pé
				framing.CentroY = 0.30f;
			return framing;
		}

		Enquadramento GetFraming(const Theme& theme, std::string_view nome, int width, int height)
		{
			if (auto it = theme.Enquadramentos.find(std::string(nome)); it != theme.Enquadramentos.end())
				return it->second;
			return DefaultFraming(width, height);
		}

		void CoverRect(int width, int height, ImVec2 area, const Enquadramento& framing, ImVec2& min, ImVec2& max)
		{
			min = ImVec2(0.0f, 0.0f);
			max = ImVec2(1.0f, 1.0f);
			if (width <= 0 || height <= 0 || area.x <= 0.0f || area.y <= 0.0f)
				return;

			const float iw = static_cast<float>(width);
			const float ih = static_cast<float>(height);
			const float zoom = std::clamp(framing.Zoom, Enquadramento::ZoomMin, Enquadramento::ZoomMax);
			const float scale = std::max(area.x / iw, area.y / ih) * zoom; // tela px por px da imagem
			const float fw = std::min(1.0f, area.x / (iw * scale));
			const float fh = std::min(1.0f, area.y / (ih * scale));

			// O centro pedido, limitado para o recorte nunca sair da imagem
			min.x = std::clamp(framing.CentroX - fw * 0.5f, 0.0f, 1.0f - fw);
			min.y = std::clamp(framing.CentroY - fh * 0.5f, 0.0f, 1.0f - fh);
			max = ImVec2(min.x + fw, min.y + fh);
		}

		Enquadramento ClampFraming(Enquadramento framing, int width, int height, ImVec2 area)
		{
			framing.Zoom = std::clamp(framing.Zoom, Enquadramento::ZoomMin, Enquadramento::ZoomMax);
			ImVec2 r0, r1;
			CoverRect(width, height, area, framing, r0, r1);
			framing.CentroX = (r0.x + r1.x) * 0.5f;
			framing.CentroY = (r0.y + r1.y) * 0.5f;
			return framing;
		}

		float Magnification(const Theme& theme, std::string_view nome, const AnimatedImage& image, ImVec2 area)
		{
			if (!image.Valid || image.SourceWidth <= 0 || image.SourceHeight <= 0 || IsTooSmall(image))
				return 1.0f; // imagem pequena aparece no tamanho original
			const float sx = area.x / static_cast<float>(image.SourceWidth);
			const float sy = area.y / static_cast<float>(image.SourceHeight);
			if (theme.Encaixe == "ajustar")
				return std::min(sx, sy);
			if (theme.Encaixe == "esticar")
				return std::max(sx, sy);
			return std::max(sx, sy) * GetFraming(theme, nome, image.SourceWidth, image.SourceHeight).Zoom;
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

			if (IsTooSmall(*s.Current))
			{
				// Menor que o mínimo: no tamanho original, centralizada, seja qual for o encaixe
				ImVec2 a(p0.x + (size.x - iw) * 0.5f, p0.y + (size.y - ih) * 0.5f);
				draw->AddImage(s.Current->Id, a, ImVec2(a.x + iw, a.y + ih), uv0, uv1, tint);
			}
			else if (theme.Encaixe == "ajustar")
			{
				// Imagem inteira; a sobra fica na cor sólida Painéis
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
			else // automatico: cobre a área mantendo a proporção, no enquadramento da imagem
			{
				const auto framing = GetFraming(theme, s.CurrentName, s.Current->Width, s.Current->Height);
				ImVec2 r0, r1;
				CoverRect(s.Current->Width, s.Current->Height, size, framing, r0, r1);
				const ImVec2 du(uv1.x - uv0.x, uv1.y - uv0.y);
				const ImVec2 c0(uv0.x + du.x * r0.x, uv0.y + du.y * r0.y);
				const ImVec2 c1(uv0.x + du.x * r1.x, uv0.y + du.y * r1.y);
				draw->AddImageRounded(s.Current->Id, p0, p1, c0, c1, tint, rounding, corners);
			}

			// Escurecer por cima, para o texto continuar legível
			draw->AddRectFilled(p0, p1, ImGui::GetColorU32(ImVec4(0.0f, 0.0f, 0.0f, theme.Escurecer)), rounding, corners);
			draw->PopClipRect();
		}
	}
}
