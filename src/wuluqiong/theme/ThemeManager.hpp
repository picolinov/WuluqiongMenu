#pragma once
#include "Theme.hpp"

namespace YimMenu::Wuluqiong::ThemeManager
{
	// Carrega temas\atual.json (ou Ametista, se não existir) e aplica. Chamado no SetupStyle().
	void Init();

	const Theme& Current();
	// Troca o tema atual e aplica na hora. Com salvar = true grava atual.json e o themes.json do GUISettings.
	void SetCurrent(const Theme& theme, bool salvar = true);

	// Temas do usuário (um .json por tema em temas\)
	std::vector<std::string> List();
	std::optional<Theme> Load(std::string_view nome); // lê um tema do usuário sem aplicar
	bool Apply(std::string_view nome); // preset embutido ou tema do usuário
	bool SaveAs(std::string_view nome);
	bool Delete(std::string_view nome);
	void Restore(); // volta ao preset de origem do tema atual

	// Compartilhamento
	// Copia o tema atual (e o fundo) para a pasta temas/exportados/<nome> e abre a pasta no Explorer
	bool Export();
	// Pastas em temas/importar (uma por tema, no mesmo formato do exportado)
	std::vector<std::string> ListImportable();
	bool Import(std::string_view pasta);
	void OpenImportFolder();
	void OpenBackgroundsFolder();
}
