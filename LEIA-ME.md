# Wuluqiong

Menu para o **GTA V Enhanced**, em português, com visual personalizável: temas de cores, fundos em imagem ou GIF animado, fontes e um layout próprio com barra de ícones e duas colunas.

O Wuluqiong é um fork do [YimMenuV2](https://github.com/YimMenu/YimMenuV2). Todas as funções do original continuam lá, com os mesmos nomes internos: scripts Lua e teclas de atalho feitos para o YimMenuV2 continuam funcionando. O Wuluqiong muda a aparência, o idioma e a organização das abas.

## Prints

<!-- Coloque as imagens em docs/prints/ e troque os marcadores abaixo. -->

![Tela principal](docs/prints/principal.png)
<!-- PRINT: tela principal, layout Wuluqiong com fundo -->

![Aparência](docs/prints/aparencia.png)
<!-- PRINT: Configurações > Aparência (cores e presets) -->

![Fundos](docs/prints/fundos.png)
<!-- PRINT: Configurações > Fundos (galeria) -->

## Como instalar

1. Baixe a DLL mais recente (`Wuluqiong-vX.Y.Z.dll`) na página [Releases](../../releases) do repositório.
2. Recomendado: instale o FSL (coloque o `WINMM.dll` na pasta do GTA V) para proteger sua conta, como no YimMenuV2 original.
3. No Rockstar Launcher, abra as configurações do Grand Theft Auto V Enhanced e desative o BattlEye. Na Steam ou na Epic, pode ser preciso usar também o parâmetro `-nobattleye`.
4. Abra o GTA V e, na tela inicial, injete a DLL com um injetor (por exemplo, o Xenos).
5. Abra o menu com `INSERT` ou `Ctrl+\`.

Na primeira execução, se existir a pasta do YimMenuV2 (`%APPDATA%\YimMenuV2`), ela é copiada para a pasta do Wuluqiong. A pasta antiga não é apagada.

## Onde ficam os arquivos

Tudo fica em `%APPDATA%\Wuluqiong\`. Para abrir: aperte `Win+R`, digite `%APPDATA%\Wuluqiong` e dê Enter.

| Caminho | O que é |
| --- | --- |
| `temas\` | Seus presets de tema (`.json`), salvos com "Salvar como preset" |
| `temas\atual.json` | O tema em uso |
| `temas\exportados\` | Temas exportados, prontos para compartilhar |
| `temas\importar\` | Coloque aqui os temas recebidos para importar |
| `fundos\` | Imagens e GIFs de fundo |
| `fontes\` | Fontes extras (`.ttf` e `.otf`) |
| `lang\pt_BR.json` | Correções de tradução (opcional, você cria) |
| `lang\faltando.txt` | Textos sem tradução, quando o registro está ligado |
| `settings.json` | Estado das opções e teclas de atalho (o mesmo do original) |

## Fundos e GIFs

1. Abra **Configurações > Fundos** e clique em **+ Abrir pasta** (ou abra `%APPDATA%\Wuluqiong\fundos\`).
2. Copie para lá imagens **PNG**, **JPG** ou **GIF**.
3. Volte ao menu: as imagens aparecem na galeria. Clique em uma para usá-la.

Dicas:
- A própria tela mostra o tamanho ideal de imagem para o tamanho de menu escolhido. Imagens menores aparecem centralizadas, no tamanho original.
- Ajuste a opacidade, o escurecimento e o encaixe. No encaixe Automático dá para escolher o enquadramento (posição e zoom).
- GIFs animam sozinhos. Dá para mudar a velocidade e pausar a animação com o menu fechado.
- Também dá para usar um fundo diferente em cada aba.

## Temas

**Criar:** em **Configurações > Aparência**, escolha um preset como ponto de partida, ajuste as cores, a janela e a fonte e clique em **Salvar como preset**. O tema vai para `temas\<nome>.json` e aparece na lista de presets.

**Exportar:** clique em **Exportar tema**. O tema atual e o fundo dele são copiados para `temas\exportados\<nome>\`, e a pasta abre no Explorer. Compartilhe essa pasta inteira (por exemplo, compactada em .zip).

**Importar:** coloque a pasta recebida (a mesma que foi exportada, descompactada) dentro de `temas\importar\`. No menu, clique em **Importar tema**, escolha o tema na lista e confirme. Se a pasta não aparecer, use **Atualizar**.

## Corrigir uma tradução sem recompilar

1. Crie o arquivo `%APPDATA%\Wuluqiong\lang\pt_BR.json`.
2. Escreva só as traduções que quer trocar, com o texto original em inglês à esquerda:

   ```json
   {
       "God Mode": "Modo Deus",
       "Never Wanted": "Nunca procurado"
   }
   ```

3. Salve em UTF-8 e recarregue o menu. Essas traduções valem por cima das que vêm embutidas.

Para descobrir o texto original de algo que ficou em inglês, ligue **Configurações > Idioma > Registrar textos sem tradução**. Os textos sem tradução vão para `lang\faltando.txt`.

Se o arquivo tiver um erro de JSON, ele é ignorado (o motivo aparece no log do menu) e a tradução embutida continua valendo.

## Créditos

- [YimMenuV2](https://github.com/YimMenu/YimMenuV2), da equipe YimMenu e colaboradores: toda a base e as funções do menu.
- [Dear ImGui](https://github.com/ocornut/imgui) e as demais bibliotecas usadas pelo YimMenuV2.
- Ícones: [Font Awesome](https://fontawesome.com/).

## Licença

O Wuluqiong é distribuído sob a **GNU General Public License v3.0 (GPLv3)**, a mesma licença do YimMenuV2. O texto completo está em [LICENSE](LICENSE). O código-fonte de cada versão publicada fica no link da página de Releases.
