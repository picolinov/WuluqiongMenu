#include "TitleFont.hpp"
#include "wuluqiong/theme/ThemeManager.hpp"

namespace YimMenu::Wuluqiong::TitleFont
{
	namespace
	{
		ImFont* g_Bold = nullptr;

		std::filesystem::path WindowsFontsFolder()
		{
			char* value = nullptr;
			size_t length = 0;
			std::filesystem::path folder;
			if (_dupenv_s(&value, &length, "WINDIR") == 0 && value)
				folder = std::filesystem::path(value) / "Fonts";
			free(value);
			return folder;
		}
	}

	void Load(ImGuiIO& io)
	{
		g_Bold = nullptr;

		std::error_code ec;
		auto file = WindowsFontsFolder() / "segoeuib.ttf";
		if (!std::filesystem::exists(file, ec))
		{
			LOG(WARNING) << "segoeuib.ttf nao encontrada; o titulo usa a fonte principal com negrito simulado.";
			return;
		}

		// O ImGui 1.92 desenha a fonte em qualquer tamanho; o tamanho aqui é só o de referência
		ImFontConfig config{};
		g_Bold = io.Fonts->AddFontFromFileTTF(file.string().c_str(), ThemeManager::Current().TamanhoTitulo, &config, io.Fonts->GetGlyphRangesDefault());
	}

	ImFont* GetBold()
	{
		return g_Bold;
	}
}
