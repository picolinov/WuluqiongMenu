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

		size_t Merge(Dictionary& dictionary, const nlohmann::json& json)
		{
			size_t count = 0;
			if (!json.is_object())
				return count;
			for (const auto& [english, portuguese] : json.items())
			{
				if (!portuguese.is_string() || english.empty())
					continue;
				dictionary[english] = portuguese.get<std::string>();
				++count;
			}
			return count;
		}

		// Carregado uma vez; depois disso só é lido (seguro entre threads)
		const Dictionary& GetDictionary()
		{
			static const Dictionary dictionary = [] {
				Dictionary out;
				auto embedded = nlohmann::json::parse(std::string_view(reinterpret_cast<const char*>(EmbeddedPtBR), EmbeddedPtBRSize), nullptr, false);
				if (embedded.is_discarded())
					LOG(WARNING) << "Traducao embutida invalida (translations/pt_BR.json).";
				else
					Merge(out, embedded);

				std::error_code ec;
				const auto user = LangFolder() / "pt_BR.json";
				if (fs::is_regular_file(user, ec))
				{
					std::ifstream stream(user);
					auto json = nlohmann::json::parse(stream, nullptr, false);
					if (json.is_discarded())
						LOG(WARNING) << "lang\\pt_BR.json invalido; usando so a traducao embutida.";
					else
						LOGF(INFO, "lang\\pt_BR.json: {} traducao(oes) aplicada(s) por cima da embutida.", Merge(out, json));
				}
				return out;
			}();
			return dictionary;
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

		const auto& dictionary = GetDictionary();
		if (auto it = dictionary.find(english); it != dictionary.end())
			return it->second;

		if (g_LogMissing.GetState())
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
		buffer.assign(Tr(visible));
		buffer.append("###");
		buffer.append(id);
		return buffer.c_str();
	}
}
