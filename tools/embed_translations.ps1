<#
.SYNOPSIS
    Gera src/wuluqiong/i18n/EmbeddedPtBR.cpp com o conteudo de translations/pt_BR.json,
    no estilo de tools/embed_file.ps1 (um byte por linha), terminado em 0 para ser uma string C.
    O cabecalho src/wuluqiong/i18n/EmbeddedPtBR.hpp e fixo (escrito a mao).

    O build.ps1 roda este script antes de compilar. So reescreve o .cpp quando o JSON mudou,
    para nao recompilar a toa. Um JSON invalido aparece no log do menu ao carregar.

.PARAMETER Forcar
    Gera de novo mesmo sem mudanca no JSON.

.EXAMPLE
    .\tools\embed_translations.ps1
#>
[CmdletBinding()]
param(
    [switch]$Forcar
)

$ErrorActionPreference = 'Stop'

$raiz = Split-Path -Parent $PSScriptRoot
$entrada = Join-Path $raiz 'translations\pt_BR.json'
$saida = Join-Path $raiz 'src\wuluqiong\i18n\EmbeddedPtBR.cpp'

if (-not (Test-Path $entrada)) {
    throw "Arquivo de traducao nao encontrado: $entrada"
}

if (-not $Forcar -and (Test-Path $saida) -and ((Get-Item $saida).LastWriteTimeUtc -ge (Get-Item $entrada).LastWriteTimeUtc)) {
    Write-Host 'Traducoes: EmbeddedPtBR.cpp ja esta atualizado.'
    return
}

$bytes = [System.IO.File]::ReadAllBytes($entrada)

# Sem o BOM do UTF-8, se houver
$inicio = 0
if ($bytes.Length -ge 3 -and $bytes[0] -eq 0xEF -and $bytes[1] -eq 0xBB -and $bytes[2] -eq 0xBF) {
    $inicio = 3
}
$tamanho = $bytes.Length - $inicio

$cpp = [System.Text.StringBuilder]::new()
[void]$cpp.AppendLine('#include "EmbeddedPtBR.hpp"')
[void]$cpp.AppendLine('// Gerado por tools/embed_translations.ps1 a partir de translations/pt_BR.json. Nao edite a mao.')
[void]$cpp.AppendLine('')
[void]$cpp.AppendLine('namespace YimMenu::Wuluqiong')
[void]$cpp.AppendLine('{')
[void]$cpp.AppendLine("`tconst uint8_t EmbeddedPtBR[] = {")
for ($i = $inicio; $i -lt $bytes.Length; $i++) {
    [void]$cpp.Append("`t    0x").Append($bytes[$i].ToString('x2')).AppendLine(',')
}
[void]$cpp.AppendLine("`t    0x00,")
[void]$cpp.AppendLine("`t};")
[void]$cpp.AppendLine('')
[void]$cpp.AppendLine("`tconst size_t EmbeddedPtBRSize = $tamanho;")
[void]$cpp.AppendLine('}')

$utf8 = [System.Text.UTF8Encoding]::new($false)
New-Item -ItemType Directory -Force -Path (Split-Path -Parent $saida) | Out-Null
[System.IO.File]::WriteAllText($saida, $cpp.ToString(), $utf8)

Write-Host "Traducoes: gerado $saida ($tamanho bytes)" -ForegroundColor Green
