#include "FontManager.hpp"
#include "ThemeManager.hpp"
#include "core/filemgr/FileMgr.hpp"
#include "core/frontend/Notifications.hpp"
#include "game/frontend/Menu.hpp"
#include <shellapi.h>

namespace YimMenu::Wuluqiong::FontManager
{
	namespace
	{
		namespace fs = std::filesystem;

		constexpr std::string_view PrefixWindows = "windows/";
		constexpr std::string_view PrefixUser = "fontes/";
		constexpr size_t MinFontBytes = 100; // menos que isso nem é fonte (o ImGui exige mais de 100 bytes)

		struct WindowsFont
		{
			const char* Arquivo;
			const char* Rotulo;
		};
		constexpr std::array<WindowsFont, 5> WindowsFonts{{
		    {"segoeui.ttf", "Segoe UI"},
		    {"bahnschrift.ttf", "Bahnschrift"},
		    {"arial.ttf", "Arial"},
		    {"verdana.ttf", "Verdana"},
		    {"consola.ttf", "Consolas"},
		}};

		struct State
		{
			std::vector<Option> Options;
			bool Listed = false;

			std::string Requested; // fonte que o tema pede
			std::string Built;     // fonte usada no atlas atual ("" = embutida)
			bool Pending = false;

			// Dados do arquivo da fonte: o atlas lê daqui sob demanda (FontDataOwnedByAtlas = false),
			// então só são trocados depois do Fonts->Clear() do SetupFonts
			std::string DataKey;
			std::vector<uint8_t> Data;
			bool LoadFailed = false;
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

		fs::path WindowsFontsFolder()
		{
			char* value = nullptr;
			size_t length = 0;
			fs::path folder;
			if (_dupenv_s(&value, &length, "WINDIR") == 0 && value)
				folder = fs::path(value) / "Fonts";
			free(value);
			return folder;
		}

		// Caminho do arquivo de um valor de Theme::Fonte; vazio se o valor não for válido
		fs::path ResolvePath(std::string_view valor)
		{
			auto nameOnly = [](std::string_view nome) {
				// Só um nome de arquivo, sem subpastas nem ".."
				return !nome.empty() && nome.find_first_of("/\\:") == std::string_view::npos && nome != "." && nome != "..";
			};

			if (valor.starts_with(PrefixWindows))
			{
				auto nome = valor.substr(PrefixWindows.size());
				if (nameOnly(nome))
					return WindowsFontsFolder() / FromUtf8(nome);
			}
			else if (valor.starts_with(PrefixUser))
			{
				auto nome = valor.substr(PrefixUser.size());
				if (nameOnly(nome))
					return GetFolder() / FromUtf8(nome);
			}
			return {};
		}

		// Lê o arquivo e confere a assinatura de TrueType/OpenType
		bool LoadFontFile(const fs::path& file, std::vector<uint8_t>& out)
		{
			out.clear();
			std::error_code ec;
			if (file.empty() || !fs::is_regular_file(file, ec))
				return false;

			std::ifstream stream(file, std::ios::binary);
			if (!stream)
				return false;
			out.assign(std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>());
			if (out.size() <= MinFontBytes)
				return false;

			const std::string_view tag(reinterpret_cast<const char*>(out.data()), 4);
			const bool trueType = out[0] == 0x00 && out[1] == 0x01 && out[2] == 0x00 && out[3] == 0x00;
			return trueType || tag == "OTTO" || tag == "true" || tag == "ttcf";
		}

		void Notify(std::string_view message)
		{
			Notifications::Show("Fontes", std::string(message), NotificationType::Error);
		}
	}

	fs::path GetFolder()
	{
		auto folder = FileMgr::GetProjectFolder("./fontes").Path().lexically_normal().make_preferred();
		std::error_code ec;
		fs::create_directories(folder, ec);
		return folder;
	}

	void OpenFolder()
	{
		auto folder = GetFolder();
		auto result = ShellExecuteW(nullptr, L"open", folder.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
		if (reinterpret_cast<std::intptr_t>(result) <= 32)
			Notify("Não foi possível abrir a pasta de fontes no Explorer.");
	}

	const std::vector<Option>& List()
	{
		auto& s = GetState();
		if (s.Listed)
			return s.Options;

		s.Options.clear();
		s.Options.push_back({"", "Padrão"});

		std::error_code ec;
		const auto windows = WindowsFontsFolder();
		for (const auto& font : WindowsFonts)
			if (!windows.empty() && fs::is_regular_file(windows / font.Arquivo, ec))
				s.Options.push_back({std::string(PrefixWindows) + font.Arquivo, font.Rotulo});

		std::vector<Option> user;
		for (const auto& item : fs::directory_iterator(GetFolder(), ec))
		{
			if (!item.is_regular_file(ec))
				continue;
			auto ext = ToUtf8(item.path().extension());
			if (!EqualsIgnoreCase(ext, ".ttf") && !EqualsIgnoreCase(ext, ".otf"))
				continue;
			auto nome = ToUtf8(item.path().filename());
			user.push_back({std::string(PrefixUser) + nome, ToUtf8(item.path().stem()) + " (pasta fontes)"});
		}
		std::ranges::sort(user, {}, &Option::Rotulo);
		s.Options.insert(s.Options.end(), user.begin(), user.end());

		s.Listed = true;
		return s.Options;
	}

	void Refresh()
	{
		GetState().Listed = false;
	}

	std::string LabelOf(std::string_view valor)
	{
		for (const auto& option : List())
			if (option.Valor == valor)
				return option.Rotulo;
		return std::string(valor);
	}

	void OnThemeChanged(const Theme& theme)
	{
		auto& s = GetState();
		s.Requested = theme.Fonte;
		s.Pending = s.Requested != s.Built;
	}

	void ProcessPending()
	{
		auto& s = GetState();
		if (!s.Pending)
			return;
		s.Pending = false;

		// Relê o arquivo a cada troca (ele pode ter sido substituído na pasta)
		s.DataKey.clear();
		s.LoadFailed = false;
		Menu::SetupFonts(); // chama AddMainFont e marca o Renderer para recriar a textura das fontes

		if (s.LoadFailed && !s.Requested.empty())
		{
			LOG(WARNING) << "Fonte invalida: " << s.Requested << "; usando a fonte padrao.";
			Notify(std::format("Não foi possível carregar a fonte \"{}\". Voltando para a Padrão.", LabelOf(s.Requested)));
			// O tema volta para a fonte padrão. Built fica com o valor que falhou para o próximo frame refazer
			// as fontes do zero com a padrão (se só alguns tamanhos falharam, o atlas ficou misturado).
			s.Built = s.Requested;
			Theme theme = ThemeManager::Current();
			if (theme.Fonte == s.Requested)
			{
				theme.Fonte.clear();
				ThemeManager::SetCurrent(theme, true);
			}
			return;
		}
		s.Built = s.Requested;
	}

	ImFont* AddMainFont(ImGuiIO& io, float size)
	{
		auto& s = GetState();
		if (s.Requested.empty())
			return nullptr;

		// Uma leitura por SetupFonts (ele cria a fonte em vários tamanhos)
		if (s.DataKey != s.Requested)
		{
			s.DataKey = s.Requested;
			s.LoadFailed = !LoadFontFile(ResolvePath(s.Requested), s.Data);
		}
		if (s.LoadFailed)
			return nullptr;

		ImFontConfig config{};
		config.FontDataOwnedByAtlas = false;
		ImFont* font = io.Fonts->AddFontFromMemoryTTF(s.Data.data(), static_cast<int>(s.Data.size()), size, &config, io.Fonts->GetGlyphRangesDefault());
		if (!font)
			s.LoadFailed = true;
		return font;
	}
}
