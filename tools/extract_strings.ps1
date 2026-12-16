<#
.SYNOPSIS
    Varre src/ e gera translations/strings_en.txt: os textos em ingles que aparecem no menu,
    um por linha, sem repetir, em ordem (ordinal). Serve de lista para o translations/pt_BR.json.

    O que entra:
      - rotulo e descricao dos comandos (2o e 3o argumento de texto de Command, BoolCommand,
        LoopedCommand, IntCommand, FloatCommand, ListCommand, PlayerCommand, etc.; o 1o, o nome
        interno, fica de fora) e os textos das opcoes dos ListCommand;
      - nomes de Submenu, Category, Group, TabItem e CollapsingHeaderItem;
      - textos de ImGui::Text, TextWrapped, Button, Checkbox, Selectable, SeparatorText,
        RadioButton, BulletText, SetTooltip etc. e rotulos passados aos Items, em src/game/frontend
        e src/core/frontend;
      - textos ja marcados com Tr(), TrC(), TrLabel() e TrFormat() em qualquer lugar;
      - titulo e mensagem de Notifications::Show.

    Ficam de fora textos so com simbolos ou formato (%s, {}), a parte depois de "##" dos rotulos
    do ImGui e o codigo do Wuluqiong (src/wuluqiong, ja em portugues), menos os nomes de categoria.

    Os textos saem como estao no codigo C++ (\n, \" e \\ escritos assim), que e o mesmo jeito de
    escrever a chave no JSON.

.EXAMPLE
    .\tools\extract_strings.ps1
#>
[CmdletBinding()]
param()

$ErrorActionPreference = 'Stop'

$raiz = Split-Path -Parent $PSScriptRoot
$src = Join-Path $raiz 'src'
$saida = Join-Path $raiz 'translations\strings_en.txt'

# Literal de string C++: "..." com escapes; grupo nomeado por quem usa
function Lit([string]$nome) { return '"(?<' + $nome + '>(?:[^"\\\r\n]|\\.)*)"' }

$S1 = Lit 'a'
$S2 = Lit 'b'
$S3 = Lit 'c'

$opcoes = [System.Text.RegularExpressions.RegexOptions]::Singleline

# Comandos: "Tipo nome{"interno", "Rotulo", "Descricao"" ou ": Command("interno", "Rotulo", "Descricao""
$reComandoDecl = [regex]::new('\b\w+(?:<[^<>;{}]*>)?\s+\w+\s*[\{\(]\s*' + $S1 + '\s*,\s*' + $S2 + '\s*,\s*' + $S3, $opcoes)
$reComandoBase = [regex]::new('\b\w*Command\s*\(\s*' + $S1 + '\s*,\s*' + $S2 + '\s*,\s*' + $S3, $opcoes)
# Opcoes de ListCommand: {0, "Texto"}, {Enum::X, "Texto"}, {static_cast<int>(X), "Texto"}
$reOpcao = [regex]::new('\{\s*(?:-?\d+|[\w:]+(?:<[^<>]*>)?(?:\([^()]*\))?)\s*,\s*' + $S1 + '\s*\}', $opcoes)
# Nomes de Submenu, Category, Group, TabItem, CollapsingHeaderItem
$reNome = [regex]::new('\b(?:Submenu|Category|Group|TabItem|CollapsingHeaderItem)>?\s*\(\s*' + $S1, $opcoes)
# Widgets do ImGui com texto literal no 1o argumento (e no 2o, para TextColored)
$reImGui = [regex]::new('ImGui::(?:Text|TextWrapped|TextDisabled|TextUnformatted|Button|SmallButton|Checkbox|Selectable|SeparatorText|RadioButton|BulletText|SetTooltip|InputText|InputTextWithHint|InputInt|InputFloat|InputScalar|SliderInt|SliderFloat|Combo|BeginCombo|BeginTabItem|TreeNode|CollapsingHeader|BeginPopupModal|MenuItem)\s*\(\s*' + $S1, $opcoes)
$reTextColored = [regex]::new('ImGui::TextColored\s*\([^;"]*?,\s*' + $S1, $opcoes)
$reDica = [regex]::new('InputTextWithHint\s*\((?:[^,;()]|\([^()]*\))+,\s*' + $S1, $opcoes)
# Rotulos passados aos Items: XCommandItem>("nome"_J, "Rotulo"), InputTextWithHint("Rotulo", ...), Button("Rotulo", ...)
$reItem = [regex]::new('\b\w*Item>?\s*\(\s*"[^"]*"_J\s*,\s*' + $S1, $opcoes)
$reItemTexto = [regex]::new('(?<![:\w])(?:InputTextWithHint|Button)\s*\(\s*' + $S1, $opcoes)
# Notificacoes: titulo e mensagem literais
$reNotifTitulo = [regex]::new('Notifications::Show\s*\(\s*' + $S1, $opcoes)
$reNotifMsg = [regex]::new('Notifications::Show\s*\(\s*(?:"(?:[^"\\]|\\.)*"|[^,;]+?)\s*,\s*' + $S1, $opcoes)
# Chamadas Tr*(...): todos os literais dentro dos parenteses (pega ternarios como Tr(x ? "Sim" : "Nao"))
$reTr = [regex]::new('\bTr(?:C|Label|Format)?\s*\((?<args>(?:[^()";]|"(?:[^"\\]|\\.)*"|\((?:[^()";]|"(?:[^"\\]|\\.)*")*\))*)\)', $opcoes)
$reTrFormat = [regex]::new('\bTrFormat\s*\(\s*' + $S1, $opcoes)
$reLiteral = [regex]::new((Lit 'a'), $opcoes)

$textos = [System.Collections.Generic.SortedSet[string]]::new([System.StringComparer]::Ordinal)

# Fora da lista: identificadores de depuracao (nomes de variavel do codigo) e texto que ja esta em portugues
$ignorar = @('DoTeleport', 'interiorIndex', 'enterOwnerInterior', 'fm_mission_controller DoTeamSwap', 'Carregado com sucesso!')

# Tem palavra de verdade depois de tirar marcadores de formato?
function Test-Texto([string]$texto) {
    $t = $texto -replace '%%', '' -replace '%[-+ #0-9.]*(?:ll|l|h|z)?[a-zA-Z]', '' -replace '\{[^{}]*\}', '' -replace '\\[nt]', ' '
    return $t -cmatch '[A-Za-z]{2,}'
}

function Add-Texto([string]$texto, [switch]$Rotulo) {
    if ($Rotulo) {
        # O que vem depois de "##" e ID do ImGui, nao aparece
        $i = $texto.IndexOf('##')
        if ($i -ge 0) { $texto = $texto.Substring(0, $i) }
    }
    if ([string]::IsNullOrEmpty($texto)) { return }
    if (-not (Test-Texto $texto)) { return }
    if ($ignorar -ccontains $texto) { return }
    [void]$textos.Add($texto)
}

function Add-Matches([regex]$re, [string]$conteudo, [string[]]$grupos, [switch]$Rotulo) {
    foreach ($m in $re.Matches($conteudo)) {
        foreach ($g in $grupos) {
            if ($m.Groups[$g].Success) { Add-Texto $m.Groups[$g].Value -Rotulo:$Rotulo }
        }
    }
}

$pastaWuluqiong = Join-Path $src 'wuluqiong'
$pastasUI = @((Join-Path $src 'game\frontend'), (Join-Path $src 'core\frontend'))

$arquivos = Get-ChildItem -Path $src -Recurse -File -Include '*.cpp', '*.hpp'
foreach ($arquivo in $arquivos) {
    $conteudo = [System.IO.File]::ReadAllText($arquivo.FullName)

    # Comentarios de linha e caracteres '"' atrapalham a leitura dos literais
    $conteudo = $conteudo -replace "'\\?`"'", "'Q'"
    $conteudo = [regex]::Replace($conteudo, '(?m)^\s*//.*$', '')
    # Literais vizinhos ("abc" "def") viram um so, como o compilador faz
    $conteudo = [regex]::Replace($conteudo, '(?<!\\)"\s*\r?\n\s*"', '')
    $conteudo = [regex]::Replace($conteudo, '(?<!\\)"[ \t]+"', '')

    if ($arquivo.FullName.StartsWith($pastaWuluqiong, [System.StringComparison]::OrdinalIgnoreCase)) {
        # Codigo do Wuluqiong ja esta em portugues; so os nomes de categoria sao em ingles
        foreach ($m in [regex]::Matches($conteudo, '\bCategory>\s*\(\s*' + $S1)) { Add-Texto $m.Groups['a'].Value }
        continue
    }

    Add-Matches $reComandoDecl $conteudo @('b', 'c')
    Add-Matches $reComandoBase $conteudo @('b', 'c')
    if ($conteudo -match 'ListCommand') { Add-Matches $reOpcao $conteudo @('a') }
    Add-Matches $reNome $conteudo @('a')
    Add-Matches $reNotifTitulo $conteudo @('a')
    Add-Matches $reNotifMsg $conteudo @('a')
    Add-Matches $reTrFormat $conteudo @('a')
    foreach ($m in $reTr.Matches($conteudo)) {
        foreach ($l in $reLiteral.Matches($m.Groups['args'].Value)) { Add-Texto $l.Groups['a'].Value -Rotulo }
    }

    $ehUI = $false
    foreach ($p in $pastasUI) { if ($arquivo.FullName.StartsWith($p, [System.StringComparison]::OrdinalIgnoreCase)) { $ehUI = $true } }
    if ($ehUI) {
        Add-Matches $reImGui $conteudo @('a') -Rotulo
        Add-Matches $reTextColored $conteudo @('a')
        Add-Matches $reDica $conteudo @('a')
        Add-Matches $reItem $conteudo @('a') -Rotulo
        Add-Matches $reItemTexto $conteudo @('a') -Rotulo
    }
}

$utf8 = [System.Text.UTF8Encoding]::new($false)
New-Item -ItemType Directory -Force -Path (Split-Path -Parent $saida) | Out-Null
[System.IO.File]::WriteAllText($saida, (($textos -join "`n") + "`n"), $utf8)

Write-Host "Textos: $($textos.Count) gravados em $saida" -ForegroundColor Green
