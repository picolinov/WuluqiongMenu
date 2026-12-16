#include "LayoutWidgets.hpp"
#include "LayoutState.hpp"
#include "game/frontend/items/Items.hpp"
#include <imgui_internal.h>

namespace YimMenu::Wuluqiong
{
	namespace
	{
		constexpr ImWchar EllipsisCodepoint = 0x2026;
		bool g_LastLabelTruncated = false;
		std::string g_LastLabel;

		// Texto visível de um rótulo ImGui (sem o "##id")
		std::string_view VisiblePart(std::string_view label)
		{
			auto pos = label.find("##");
			return pos == std::string_view::npos ? label : label.substr(0, pos);
		}

		float TextWidth(std::string_view text)
		{
			return ImGui::CalcTextSize(text.data(), text.data() + text.size()).x;
		}

		std::string_view TrimLeft(std::string_view text)
		{
			while (!text.empty() && (text.front() == ' ' || text.front() == '\n'))
				text.remove_prefix(1);
			return text;
		}

		std::string_view TrimRight(std::string_view text)
		{
			while (!text.empty() && (text.back() == ' ' || text.back() == '\n'))
				text.remove_suffix(1);
			return text;
		}

		// Avança um caractere UTF-8
		const char* NextChar(const char* it, const char* end)
		{
			unsigned int codepoint = 0;
			int bytes = ImTextCharFromUtf8(&codepoint, it, end);
			return it + std::max(1, bytes);
		}

		// Maior prefixo de text que cabe em maxWidth junto com o sufixo
		std::string FitWithSuffix(std::string_view text, std::string_view suffix, float maxWidth)
		{
			float limit = maxWidth - TextWidth(suffix);
			const char* begin = text.data();
			const char* end = begin + text.size();
			const char* cut = begin;
			while (cut < end)
			{
				const char* next = NextChar(cut, end);
				if (ImGui::CalcTextSize(begin, next).x > limit)
					break;
				cut = next;
			}
			return std::string(TrimRight(std::string_view(begin, static_cast<size_t>(cut - begin)))) + std::string(suffix);
		}

		bool IsButtonLike(const UIItem* item)
		{
			return dynamic_cast<const CommandItem*>(item) || dynamic_cast<const PlayerCommandItem*>(item) || dynamic_cast<const Button*>(item);
		}
	}

	bool DrawFittedLabel(std::string_view text, float maxWidth)
	{
		std::string_view visible = VisiblePart(text);
		maxWidth = std::max(maxWidth, 1.0f);

		if (TextWidth(visible) <= maxWidth)
		{
			ImGui::TextUnformatted(visible.data(), visible.data() + visible.size());
			return false;
		}

		ImFont* font = ImGui::GetFont();
		const char* begin = visible.data();
		const char* end = begin + visible.size();

		// Primeira linha: quebra na última palavra que cabe (ou no meio da palavra, se ela sozinha não couber)
		const char* wrap = font->CalcWordWrapPosition(ImGui::GetFontSize(), begin, end, maxWidth);
		if (wrap <= begin)
			wrap = NextChar(begin, end);
		std::string_view line1 = TrimRight(std::string_view(begin, static_cast<size_t>(wrap - begin)));
		std::string_view rest = TrimLeft(std::string_view(wrap, static_cast<size_t>(end - wrap)));

		bool truncated = false;
		std::string line2(rest);
		if (TextWidth(line2) > maxWidth)
		{
			const char* ellipsis = font->IsGlyphInFont(EllipsisCodepoint) ? "\xE2\x80\xA6" : "...";
			line2 = FitWithSuffix(rest, ellipsis, maxWidth);
			truncated = true;
		}

		ImGui::BeginGroup();
		ImGui::TextUnformatted(line1.data(), line1.data() + line1.size());
		if (!line2.empty())
			ImGui::TextUnformatted(line2.c_str());
		ImGui::EndGroup();

		if (truncated && ImGui::IsItemHovered())
			ImGui::SetTooltip("%.*s", static_cast<int>(visible.size()), visible.data());
		return truncated;
	}

	std::string PrepareLabeledWidget(std::string_view label, float originalWidth, float rightReserve)
	{
		if (!IsWuluqiongLayoutActive())
		{
			ImGui::SetNextItemWidth(originalWidth);
			return std::string(label);
		}

		DrawFittedLabel(label, ImGui::GetContentRegionAvail().x - rightReserve);
		ImGui::SetNextItemWidth(rightReserve > 0.0f ? -rightReserve : -FLT_MIN);
		return "##" + std::string(label);
	}

	void BeginInlineLabeled()
	{
		g_LastLabelTruncated = false;
		if (IsWuluqiongLayoutActive())
			ImGui::BeginGroup();
	}

	std::string WidgetLabel(std::string_view label)
	{
		if (!IsWuluqiongLayoutActive())
			return std::string(label);
		return "##" + std::string(label);
	}

	void EndInlineLabeled(std::string_view label, float rightReserve)
	{
		if (!IsWuluqiongLayoutActive())
			return;

		ImGui::SameLine();
		g_LastLabelTruncated = DrawFittedLabel(label, ImGui::GetContentRegionAvail().x - rightReserve);
		g_LastLabel = std::string(VisiblePart(label));
		ImGui::EndGroup();
	}

	std::string DecorateTooltip(std::string_view description)
	{
		if (!IsWuluqiongLayoutActive() || !g_LastLabelTruncated)
			return std::string(description);
		if (description.empty())
			return g_LastLabel;
		return g_LastLabel + "\n\n" + std::string(description);
	}

	void DrawGroupItems(const std::vector<std::shared_ptr<UIItem>>& items)
	{
		// Largura de cada botão no último frame (para decidir se cabe na linha)
		static std::unordered_map<const UIItem*, float> widths;
		const float spacing = ImGui::GetStyle().ItemSpacing.x;

		bool previousWasButton = false;
		for (const auto& item : items)
		{
			if (!item->CanDraw())
				continue;

			const bool button = IsButtonLike(item.get());
			if (button && previousWasButton)
			{
				auto it = widths.find(item.get());
				ImGui::SameLine(0.0f, spacing);
				// Não cabe (ou ainda não sabemos a largura): vai para a linha de baixo
				if (it == widths.end() || ImGui::GetContentRegionAvail().x < it->second)
					ImGui::NewLine();
			}

			ImGui::BeginGroup();
			item->Draw();
			ImGui::EndGroup();
			if (button)
				widths[item.get()] = ImGui::GetItemRectSize().x;

			previousWasButton = button;
		}
	}
}
