#include "ThemeManager.hpp"
#include "core/filemgr/FileMgr.hpp"
#include "core/frontend/Notifications.hpp"
#include "wuluqiong/media/Backgrounds.hpp"
#include "wuluqiong/theme/FontManager.hpp"
#include <algorithm>
#include <set>
#include <shellapi.h>

namespace YimMenu::Wuluqiong::ThemeManager
{
	namespace fs = std::filesystem;

	namespace
	{
		constexpr std::string_view NotificationTitle = "Temas";
		constexpr std::string_view CurrentFileName = "atual";

		Theme g_Current = *FindPreset("Ametista");

		fs::path FromUtf8(std::string_view text)
		{
			return fs::path(std::u8string(reinterpret_cast<const char8_t*>(text.data()), text.size()));
		}

		std::string ToUtf8(const fs::path& path)
		{
			auto u8 = path.u8string();
			return std::string(reinterpret_cast<const char*>(u8.data()), u8.size());
		}

		fs::path ThemesFolder()
		{
			return FileMgr::GetProjectFolder("./temas").Path();
		}

		fs::path BackgroundsFolder()
		{
			return Backgrounds::GetFolder();
		}

		fs::path ExportFolder()
		{
			return FileMgr::GetProjectFolder("./temas/exportados").Path();
		}

		fs::path ImportFolder()
		{
			return FileMgr::GetProjectFolder("./temas/importar").Path();
		}

		void Notify(std::string_view message, NotificationType type)
		{
			Notifications::Show(std::string(NotificationTitle), std::string(message), type);
		}

		bool EqualsIgnoreCase(std::string_view a, std::string_view b)
		{
			return std::ranges::equal(a, b, [](char x, char y) {
				return std::tolower(static_cast<unsigned char>(x)) == std::tolower(static_cast<unsigned char>(y));
			});
		}

		// Remove o que não pode ir em nome de arquivo no Windows
		std::string SanitizeName(std::string_view nome)
		{
			std::string out;
			for (char ch : nome)
			{
				auto uch = static_cast<unsigned char>(ch);
				if (uch < 32 || std::string_view("<>:\"/\\|?*").find(ch) != std::string_view::npos)
					continue;
				out += ch;
			}

			while (!out.empty() && (out.back() == ' ' || out.back() == '.'))
				out.pop_back();
			while (!out.empty() && out.front() == ' ')
				out.erase(out.begin());

			if (out.size() > 48)
				out.resize(48);
			return out;
		}

		bool IsPresetName(std::string_view nome)
		{
			return std::ranges::any_of(GetPresets(), [&](const Theme& preset) {
				return EqualsIgnoreCase(preset.Nome, nome);
			});
		}

		std::optional<Theme> ReadThemeFile(const fs::path& file)
		{
			std::ifstream stream(file);
			if (!stream)
				return std::nullopt;

			auto json = nlohmann::json::parse(stream, nullptr, false);
			if (json.is_discarded())
				return std::nullopt;

			return Theme::FromJson(json);
		}

		bool WriteThemeFile(const fs::path& file, const Theme& theme)
		{
			std::ofstream stream(file, std::ios::out | std::ios::trunc);
			if (!stream)
				return false;
			stream << theme.ToJson().dump(4);
			return static_cast<bool>(stream);
		}

		fs::path UserThemeFile(std::string_view nome)
		{
			return ThemesFolder() / FromUtf8(std::string(nome) + ".json");
		}

		bool IsImageFile(const fs::path& file)
		{
			auto ext = ToUtf8(file.extension());
			for (std::string_view valid : {".png", ".jpg", ".jpeg", ".gif"})
				if (EqualsIgnoreCase(ext, valid))
					return true;
			return false;
		}

		void OpenInExplorer(const fs::path& folder)
		{
			auto result = ShellExecuteW(nullptr, L"open", folder.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
			if (reinterpret_cast<std::intptr_t>(result) <= 32)
				Notify("Não foi possível abrir a pasta no Explorer.", NotificationType::Error);
		}
	}

	void Init()
	{
		// Fundos padrão na primeira execução, antes de o tema apontar para eles
		Backgrounds::Init();
		FontManager::GetFolder(); // cria %APPDATA%\Wuluqiong\fontes

		auto file = ThemesFolder() / FromUtf8(std::string(CurrentFileName) + ".json");
		if (auto theme = ReadThemeFile(file))
			g_Current = *theme;
		else
			g_Current = *FindPreset("Ametista");

		SetCurrent(g_Current);
	}

	const Theme& Current()
	{
		return g_Current;
	}

	void SetCurrent(const Theme& theme, bool salvar)
	{
		g_Current = theme;
		ApplyToImGui(g_Current, salvar);
		FontManager::OnThemeChanged(g_Current); // troca de fonte fica pendente até o próximo frame

		if (salvar)
			WriteThemeFile(ThemesFolder() / FromUtf8(std::string(CurrentFileName) + ".json"), g_Current);
	}

	std::vector<std::string> List()
	{
		std::vector<std::string> names;
		std::error_code ec;
		for (const auto& entry : fs::directory_iterator(ThemesFolder(), ec))
		{
			if (!entry.is_regular_file(ec) || !EqualsIgnoreCase(ToUtf8(entry.path().extension()), ".json"))
				continue;

			auto stem = ToUtf8(entry.path().stem());
			if (EqualsIgnoreCase(stem, CurrentFileName) || IsPresetName(stem))
				continue;

			if (ReadThemeFile(entry.path()))
				names.push_back(std::move(stem));
		}

		std::ranges::sort(names);
		return names;
	}

	std::optional<Theme> Load(std::string_view nome)
	{
		auto theme = ReadThemeFile(UserThemeFile(nome));
		if (theme)
			theme->Nome = nome;
		return theme;
	}

	bool Apply(std::string_view nome)
	{
		if (auto preset = FindPreset(nome))
		{
			SetCurrent(*preset);
			return true;
		}

		auto theme = Load(nome);
		if (!theme)
		{
			Notify(std::format("O tema \"{}\" não pôde ser carregado.", nome), NotificationType::Error);
			return false;
		}

		SetCurrent(*theme);
		return true;
	}

	bool SaveAs(std::string_view nome)
	{
		auto clean = SanitizeName(nome);
		if (clean.empty() || EqualsIgnoreCase(clean, CurrentFileName))
		{
			Notify("Nome de tema inválido.", NotificationType::Error);
			return false;
		}
		if (IsPresetName(clean))
		{
			Notify("Esse nome pertence a um preset embutido. Escolha outro.", NotificationType::Error);
			return false;
		}

		Theme theme = g_Current;
		theme.Nome = clean;
		if (!WriteThemeFile(UserThemeFile(clean), theme))
		{
			Notify("Não foi possível salvar o tema.", NotificationType::Error);
			return false;
		}

		SetCurrent(theme);
		Notify(std::format("Tema \"{}\" salvo.", clean), NotificationType::Success);
		return true;
	}

	bool Delete(std::string_view nome)
	{
		if (IsPresetName(nome))
			return false;

		std::error_code ec;
		if (!fs::remove(UserThemeFile(nome), ec))
		{
			Notify(std::format("Não foi possível excluir o tema \"{}\".", nome), NotificationType::Error);
			return false;
		}

		Notify(std::format("Tema \"{}\" excluído.", nome), NotificationType::Info);
		return true;
	}

	void Restore()
	{
		auto preset = FindPreset(g_Current.Origem);
		SetCurrent(preset ? *preset : *FindPreset("Ametista"));
	}

	bool Export()
	{
		auto nome = SanitizeName(g_Current.Nome);
		if (nome.empty())
			nome = "tema";

		auto folder = ExportFolder() / FromUtf8(nome);
		std::error_code ec;
		fs::create_directories(folder, ec);

		if (!WriteThemeFile(folder / FromUtf8(nome + ".json"), g_Current))
		{
			Notify("Não foi possível exportar o tema.", NotificationType::Error);
			return false;
		}

		// Imagem de fundo e as do mapa por aba
		std::set<std::string> images;
		if (!g_Current.Fundo.empty())
			images.insert(g_Current.Fundo);
		for (const auto& [aba, arquivo] : g_Current.FundosPorAba)
			if (!arquivo.empty())
				images.insert(arquivo);

		for (const auto& image : images)
		{
			auto background = BackgroundsFolder() / FromUtf8(image);
			if (fs::exists(background, ec))
				fs::copy_file(background, folder / background.filename(), fs::copy_options::overwrite_existing, ec);
		}

		Notify(std::format("Tema \"{}\" exportado.", nome), NotificationType::Success);
		OpenInExplorer(folder);
		return true;
	}

	std::vector<std::string> ListImportable()
	{
		std::vector<std::string> names;
		std::error_code ec;
		for (const auto& entry : fs::directory_iterator(ImportFolder(), ec))
			if (entry.is_directory(ec))
				names.push_back(ToUtf8(entry.path().filename()));

		std::ranges::sort(names);
		return names;
	}

	bool Import(std::string_view pasta)
	{
		auto folder = ImportFolder() / FromUtf8(pasta);
		std::error_code ec;

		std::optional<Theme> theme;
		std::vector<fs::path> images;
		for (const auto& entry : fs::directory_iterator(folder, ec))
		{
			if (!entry.is_regular_file(ec))
				continue;

			if (IsImageFile(entry.path()))
				images.push_back(entry.path());
			else if (!theme && EqualsIgnoreCase(ToUtf8(entry.path().extension()), ".json"))
				theme = ReadThemeFile(entry.path());
		}

		if (!theme)
		{
			Notify(std::format("A pasta \"{}\" não contém um tema válido.", pasta), NotificationType::Error);
			return false;
		}

		auto nome = SanitizeName(theme->Nome);
		if (nome.empty() || EqualsIgnoreCase(nome, CurrentFileName))
			nome = SanitizeName(pasta);
		if (nome.empty())
			nome = "Tema importado";
		if (IsPresetName(nome))
			nome += " (importado)";
		theme->Nome = nome;

		for (const auto& image : images)
			fs::copy_file(image, BackgroundsFolder() / image.filename(), fs::copy_options::overwrite_existing, ec);
		if (!images.empty())
			Backgrounds::Reload(); // as imagens novas aparecem na galeria

		if (!WriteThemeFile(UserThemeFile(nome), *theme))
		{
			Notify("Não foi possível salvar o tema importado.", NotificationType::Error);
			return false;
		}

		SetCurrent(*theme);
		Notify(std::format("Tema \"{}\" importado e aplicado.", nome), NotificationType::Success);
		return true;
	}

	void OpenImportFolder()
	{
		OpenInExplorer(ImportFolder());
	}

	void OpenBackgroundsFolder()
	{
		OpenInExplorer(BackgroundsFolder());
	}
}
