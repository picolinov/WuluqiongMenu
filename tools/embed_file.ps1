<#
.SYNOPSIS
    Gera um .cpp e um .hpp com arquivos embutidos como arrays de bytes,
    no estilo de src/game/frontend/fonts/MainFont.cpp (um byte por linha).

.PARAMETER Entradas
    Arquivos a embutir.

.PARAMETER Nomes
    Nome do array de cada arquivo (mesma ordem de -Entradas).

.PARAMETER Saida
    Caminho de saída SEM extensão (gera <Saida>.cpp e <Saida>.hpp).

.PARAMETER Namespace
    Namespace C++ dos arrays.

.EXAMPLE
    .\tools\embed_file.ps1 `
        -Entradas docs\esbocos\fundo-ametista.png, docs\esbocos\fundo-brasa.png, docs\esbocos\fundo-oceano.png `
        -Nomes Ametista, Brasa, Oceano `
        -Saida src\wuluqiong\media\DefaultBackgrounds `
        -Namespace 'YimMenu::Wuluqiong::DefaultBackgrounds'
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string[]]$Entradas,
    [Parameter(Mandatory)][string[]]$Nomes,
    [Parameter(Mandatory)][string]$Saida,
    [Parameter(Mandatory)][string]$Namespace
)

$ErrorActionPreference = 'Stop'

if ($Entradas.Count -ne $Nomes.Count) {
    throw "-Entradas e -Nomes precisam ter a mesma quantidade de itens."
}

$raiz = Split-Path -Parent $PSScriptRoot
$saidaCompleta = if ([System.IO.Path]::IsPathRooted($Saida)) { $Saida } else { Join-Path $raiz $Saida }
$nomeHpp = [System.IO.Path]::GetFileName($saidaCompleta) + '.hpp'

$hpp = [System.Text.StringBuilder]::new()
[void]$hpp.AppendLine('#pragma once')
[void]$hpp.AppendLine('// Gerado por tools/embed_file.ps1. Nao edite a mao.')
[void]$hpp.AppendLine('')
[void]$hpp.AppendLine("namespace $Namespace")
[void]$hpp.AppendLine('{')

$cpp = [System.Text.StringBuilder]::new()
[void]$cpp.AppendLine("#include `"$nomeHpp`"")
[void]$cpp.AppendLine('// Gerado por tools/embed_file.ps1. Nao edite a mao.')
[void]$cpp.AppendLine('')
[void]$cpp.AppendLine("namespace $Namespace")
[void]$cpp.AppendLine('{')

for ($i = 0; $i -lt $Entradas.Count; $i++) {
    $entrada = if ([System.IO.Path]::IsPathRooted($Entradas[$i])) { $Entradas[$i] } else { Join-Path $raiz $Entradas[$i] }
    $bytes = [System.IO.File]::ReadAllBytes($entrada)
    $nome = $Nomes[$i]

    [void]$hpp.AppendLine("`textern const uint8_t $nome[$($bytes.Length)];")

    if ($i -gt 0) { [void]$cpp.AppendLine('') }
    [void]$cpp.AppendLine("`tconst uint8_t $nome[] = {")
    foreach ($b in $bytes) {
        [void]$cpp.Append("`t    0x").Append($b.ToString('x2')).AppendLine(',')
    }
    [void]$cpp.AppendLine("`t};")

    Write-Host "$nome <- $entrada ($($bytes.Length) bytes)"
}

[void]$hpp.AppendLine('}')
[void]$cpp.AppendLine('}')

$utf8 = [System.Text.UTF8Encoding]::new($false)
New-Item -ItemType Directory -Force -Path (Split-Path -Parent $saidaCompleta) | Out-Null
[System.IO.File]::WriteAllText("$saidaCompleta.hpp", $hpp.ToString(), $utf8)
[System.IO.File]::WriteAllText("$saidaCompleta.cpp", $cpp.ToString(), $utf8)

Write-Host "Gerado: $saidaCompleta.cpp e $saidaCompleta.hpp" -ForegroundColor Green
