# Wuluqiong — regras do projeto

**PRIORIDADE MÁXIMA: nenhuma funcionalidade do YimMenuV2 pode parar de funcionar ou mudar de comportamento. O Wuluqiong só muda aparência, idioma e organização e acrescenta funções. Nunca remova comandos, nunca renomeie nomes internos de comandos, submenus ou categorias (scripts Lua e teclas de atalho dependem deles) e, na dúvida, pergunte antes de alterar código original.**

## Projeto
- Fork pessoal do YimMenuV2 (menu ImGui em C++23 para GTA V Enhanced, DirectX 12) chamado **Wuluqiong**.
- Manter o código original o mais intacto possível. Código novo vai em `src/wuluqiong/`.
- Quando for obrigatório editar um arquivo original: mudança mínima e um comentário `// WULUQIONG` explicando o motivo.
- Todo texto do menu em português.
- Descartados, não sugerir nem implementar: página Início, favoritos/estrelas nas opções, perfis de configuração e busca de opções.

## Código
- Siga o `CONTRIBUTING.md`.
- Funções novas são Commands (exemplos: `src/game/features/self/Suicide.cpp` e `src/game/features/self/Godmode.cpp`).
- Clang sem warnings novos.
- `std::string_view` para parâmetros de texto.
- `static_cast` em vez de cast estilo C.

## Visual
- Siga os esboços em `docs/esbocos/` (abra os .html e leia o `LEIA-ME.txt`). Reproduza estrutura, proporções e comportamento, não pixel a pixel.
- NENHUMA cor, transparência ou imagem pode ficar fixa no código de layout: tudo vem do tema ativo (motor de temas do bloco 2).
- Os layouts originais (Classic, Modern, Modern Vertical, Modular) devem continuar funcionando.

## Arquivos do usuário
- Arquivos do usuário ficam em `%APPDATA%\Wuluqiong\` (constante `AppDataFolder` em `src/wuluqiong/Branding.hpp`); nunca escrever caminho fixo.

## Fluxo de trabalho
- Uma tarefa por vez: faça só o que o bloco pede.
- Não rode `git commit`; o usuário faz os commits.
- Sempre termine compilando com `.\build.ps1` e corrigindo os erros até compilar.
  - `.\build.ps1 -Limpar` apaga `build\` e reconfigura do zero.
  - A DLL final fica em `saida\Wuluqiong.dll`.
