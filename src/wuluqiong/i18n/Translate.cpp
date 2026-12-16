#include "Translate.hpp"
#include "EmbeddedPtBR.hpp"
#include "core/commands/BoolCommand.hpp"
#include "core/commands/ListCommand.hpp"
#include "wuluqiong/AppData.hpp"
#include <mutex>
#include <unordered_set>

namespace YimMenu::Wuluqiong
{
	namespace
	{
		namespace fs = std::filesystem;

		constexpr int LanguageEnglish = 0;
		constexpr int LanguagePortuguese = 1;
		constexpr size_t RingSize = 16;

		ListCommand g_Language{"wlqlanguage", "Idioma do menu", "Idioma dos textos do menu", {{LanguageEnglish, "English"}, {LanguagePortuguese, "Português (Brasil)"}}, LanguagePortuguese};
		BoolCommand g_LogMissing{"wlqlogmissing", "Registrar textos sem tradução", "Grava em lang\\faltando.txt, uma vez cada, os textos que aparecem sem tradução", false};

		// Busca por string_view sem criar std::string
		struct StringHash
		{
			using is_transparent = void;
			size_t operator()(std::string_view text) const noexcept
			{
				return std::hash<std::string_view>{}(text);
			}
		};
		using Dictionary = std::unordered_map<std::string, std::string, StringHash, std::equal_to<>>;
		using StringSet = std::unordered_set<std::string, StringHash, std::equal_to<>>;

		fs::path LangFolder()
		{
			return GetAppDataRoot() / "lang";
		}

		// Marcadores de formato na ordem: %d, %.2f, %s... (printf do ImGui) e {}, {:.2f}... (std::format).
		// "%%", "{{" e "}}" são texto, não marcadores.
		std::vector<std::string_view> FormatMarkers(std::string_view text)
		{
			std::vector<std::string_view> markers;
			for (size_t i = 0; i < text.size(); ++i)
			{
				const char c = text[i];
				const bool doubled = i + 1 < text.size() && text[i + 1] == c;
				if ((c == '%' || c == '{' || c == '}') && doubled)
				{
					++i;
					continue;
				}
				if (c == '%')
				{
					size_t end = i + 1;
					while (end < text.size() && std::string_view("-+ #0123456789.lhzjt").find(text[end]) != std::string_view::npos)
						++end;
					if (end < text.size())
						++end; // conversão (d, s, f, X...)
					markers.push_back(text.substr(i, end - i));
					i = end - 1;
				}
				else if (c == '{')
				{
					const auto close = text.find('}', i);
					if (close == std::string_view::npos)
						break;
					markers.push_back(text.substr(i, close - i + 1));
					i = close;
				}
			}
			return markers;
		}

		struct Translations
		{
			Dictionary Map;
			StringSet Values; // textos já em português: não contam como "sem tradução"
		};

		size_t Merge(Translations& translations, const nlohmann::json& json, std::string_view source)
		{
			size_t count = 0;
			if (!json.is_object())
				return count;
			for (const auto& [english, portuguese] : json.items())
			{
				if (!portuguese.is_string() || english.empty())
					continue;
				auto text = portuguese.get<std::string>();
				if (text.empty())
					continue;
				// Marcador trocado ou faltando quebraria o printf/std::format (pode fechar o jogo)
				if (FormatMarkers(english) != FormatMarkers(text))
				{
					LOGF(WARNING, "{}: traducao ignorada, marcadores diferentes do original: {}", source, english);
					continue;
				}
				translations.Values.emplace(text);
				translations.Map[english] = std::move(text);
				++count;
			}
			return count;
		}

		// Carregado uma vez; depois disso só é lido (seguro entre threads)
		const Translations& GetTranslations()
		{
			static const Translations translations = [] {
				Translations out;
				auto embedded = nlohmann::json::parse(std::string_view(reinterpret_cast<const char*>(EmbeddedPtBR), EmbeddedPtBRSize), nullptr, false);
				if (embedded.is_discarded())
					LOG(WARNING) << "Traducao embutida invalida (translations/pt_BR.json).";
				else
					Merge(out, embedded, "translations/pt_BR.json");

				std::error_code ec;
				const auto user = LangFolder() / "pt_BR.json";
				if (fs::is_regular_file(user, ec))
				{
					std::ifstream stream(user);
					auto json = nlohmann::json::parse(stream, nullptr, false);
					if (json.is_discarded())
						LOG(WARNING) << "lang\\pt_BR.json invalido; usando so a traducao embutida.";
					else
						LOGF(INFO, "lang\\pt_BR.json: {} traducao(oes) aplicada(s) por cima da embutida.", Merge(out, json, "lang\\pt_BR.json"));
				}
				return out;
			}();
			return translations;
		}

		// Texto sem tradução: grava uma vez em lang\faltando.txt
		void LogMissing(std::string_view english)
		{
			static std::mutex mutex;
			static StringSet logged;

			std::lock_guard lock(mutex);
			if (logged.contains(english))
				return;
			logged.emplace(english);

			std::error_code ec;
			fs::create_directories(LangFolder(), ec);
			std::ofstream out(LangFolder() / "faltando.txt", std::ios::app | std::ios::binary);
			out.write(english.data(), static_cast<std::streamsize>(english.size()));
			out.put('\n');
		}

		// Buffers reaproveitados (só alocam quando um texto maior aparece)
		std::string& NextBuffer()
		{
			thread_local std::array<std::string, RingSize> ring;
			thread_local size_t next = 0;
			auto& buffer = ring[next];
			next = (next + 1) % RingSize;
			return buffer;
		}
	}

	bool IsPortuguese()
	{
		return g_Language.GetState() == LanguagePortuguese;
	}

	std::string_view Tr(std::string_view english)
	{
		if (english.empty() || !IsPortuguese())
			return english;

		const auto& translations = GetTranslations();
		if (auto it = translations.Map.find(english); it != translations.Map.end())
			return it->second;

		// Texto já traduzido antes (ex.: notificação montada com TrFormat) não é "sem tradução"
		if (g_LogMissing.GetState() && !translations.Values.contains(english))
			LogMissing(english);
		return english;
	}

	const char* TrC(std::string_view english)
	{
		auto text = Tr(english);
		// As traduções do dicionário são std::string (terminam em '\0'); o texto original pode não terminar
		if (IsPortuguese() && text.data() != english.data())
			return text.data();

		auto& buffer = NextBuffer();
		buffer.assign(text);
		return buffer.c_str();
	}

	const char* TrLabel(std::string_view english)
	{
		// O que vem antes do primeiro "##" é o texto visível; o ID fixo é o original inteiro
		// (ou só a parte depois do "###", se o original já tiver um ID fixo)
		const auto hidden = english.find("##");
		const auto visible = english.substr(0, hidden);
		const auto fixedId = english.find("###");
		const auto id = fixedId == std::string_view::npos ? english : english.substr(fixedId + 3);

		auto& buffer = NextBuffer();
		if (visible.empty())
		{
			// Sem texto visível ("##filtro"): o ID não depende do idioma, fica como está
			buffer.assign(english);
			return buffer.c_str();
		}
		buffer.assign(Tr(visible));
		buffer.append("###");
		buffer.append(id);
		return buffer.c_str();
	}
}
