<#
.SYNOPSIS
    Traz as novidades do YimMenuV2 original (upstream/enhanced) para o Wuluqiong.

    Passos:
      1. confere se nao ha mudancas pendentes (commit ou descarte antes);
      2. git fetch upstream e mostra os commits novos do original;
      3. git merge upstream/enhanced;
      4. com conflito: para e lista os arquivos para resolver com o Claude Code;
         sem conflito: compila com .\build.ps1 e roda tools\extract_strings.ps1,
         avisando se surgiram textos novos para traduzir.

    O remoto "upstream" precisa existir:
      git remote add upstream https://github.com/YimMenu/YimMenuV2.git

.EXAMPLE
    .\tools\atualizar-do-original.ps1
#>
[CmdletBinding()]
param()

$ErrorActionPreference = 'Stop'

$raiz = Split-Path -Parent $PSScriptRoot
$ramoOriginal = 'upstream/enhanced'
$listaTextos = Join-Path $raiz 'translations\strings_en.txt'
$traducoes = Join-Path $raiz 'translations\pt_BR.json'
$pedidoConflito = 'resolva os conflitos mantendo as mudancas // WULUQIONG e as atualizacoes do original'

Set-Location $raiz

function Stop-Script([string]$mensagem) {
    Write-Host ''
    Write-Host $mensagem -ForegroundColor Red
    exit 1
}

# Chave de cada linha do pt_BR.json ("texto em ingles": ...), escrita como no C++
function Get-ChavesTraducao {
    $chaves = [System.Collections.Generic.HashSet[string]]::new([System.StringComparer]::Ordinal)
    foreach ($linha in [System.IO.File]::ReadAllLines($traducoes, [System.Text.Encoding]::UTF8)) {
        $m = [regex]::Match($linha, '^\s*"((?:[^"\\]|\\.)*)"\s*:')
        if ($m.Success) { [void]$chaves.Add($m.Groups[1].Value) }
    }
    return , $chaves
}

function Get-Textos {
    if (-not (Test-Path $listaTextos)) { return @() }
    return [System.IO.File]::ReadAllLines($listaTextos, [System.Text.Encoding]::UTF8) | Where-Object { $_ -ne '' }
}

# --- 1. Nada pendente -------------------------------------------------------
$pendentes = git status --porcelain
if ($LASTEXITCODE -ne 0) { Stop-Script 'Nao foi possivel ler o estado do git.' }
if ($pendentes) {
    Write-Host 'Ha mudancas pendentes:' -ForegroundColor Yellow
    $pendentes | ForEach-Object { Write-Host "  $_" }
    Stop-Script 'Faca o commit (ou descarte as mudancas) antes de atualizar.'
}

$ramoAtual = git rev-parse --abbrev-ref HEAD
Write-Host "Branch atual: $ramoAtual" -ForegroundColor Cyan

# --- 2. Buscar o original ---------------------------------------------------
$remotos = @(git remote)
if ($remotos -notcontains 'upstream') {
    Stop-Script 'O remoto "upstream" nao existe. Crie com: git remote add upstream https://github.com/YimMenu/YimMenuV2.git'
}

Write-Host 'Buscando o original (git fetch upstream)...' -ForegroundColor Cyan
git fetch upstream
if ($LASTEXITCODE -ne 0) { Stop-Script 'Falha no git fetch upstream.' }

$novos = git log --oneline --no-merges "HEAD..$ramoOriginal"
if ($LASTEXITCODE -ne 0) { Stop-Script "Nao foi possivel ler os commits de $ramoOriginal." }
if (-not $novos) {
    Write-Host ''
    Write-Host 'Nada novo: o Wuluqiong ja tem tudo do original.' -ForegroundColor Green
    exit 0
}

$novos = @($novos)
Write-Host ''
Write-Host "Commits novos do original ($($novos.Count)):" -ForegroundColor Cyan
$novos | ForEach-Object { Write-Host "  $_" }

# Textos de antes do merge, para comparar depois
$textosAntes = [System.Collections.Generic.HashSet[string]]::new([string[]]@(Get-Textos), [System.StringComparer]::Ordinal)

# --- 3. Merge ---------------------------------------------------------------
Write-Host ''
Write-Host "Juntando $ramoOriginal..." -ForegroundColor Cyan
git merge --no-edit $ramoOriginal
$resultadoMerge = $LASTEXITCODE

$conflitos = @(git diff --name-only --diff-filter=U)
if ($conflitos.Count -gt 0) {
    Write-Host ''
    Write-Host "Conflitos em $($conflitos.Count) arquivo(s):" -ForegroundColor Red
    $conflitos | ForEach-Object { Write-Host "  $_" -ForegroundColor Red }
    Write-Host ''
    Write-Host 'O merge parou no meio. Abra o Claude Code nesta pasta e peca:' -ForegroundColor Yellow
    Write-Host "  `"$pedidoConflito`"" -ForegroundColor Yellow
    Write-Host ''
    Write-Host 'Depois de resolver: compile com .\build.ps1, confira e faca o commit do merge.' -ForegroundColor Yellow
    Write-Host 'Para desistir e voltar ao estado de antes: git merge --abort' -ForegroundColor Yellow
    exit 1
}
if ($resultadoMerge -ne 0) { Stop-Script 'O git merge falhou (sem conflitos listados). Veja a mensagem acima.' }

Write-Host 'Merge feito sem conflitos.' -ForegroundColor Green

# --- 4. Compilar e procurar textos novos -----------------------------------
Write-Host ''
try {
    & (Join-Path $raiz 'build.ps1')
}
catch {
    Write-Host ''
    Write-Host "A compilacao falhou: $($_.Exception.Message)" -ForegroundColor Red
    Write-Host 'O merge ja foi feito. Abra o Claude Code e peca para corrigir os erros de compilacao' -ForegroundColor Yellow
    Write-Host 'mantendo as mudancas // WULUQIONG e as atualizacoes do original.' -ForegroundColor Yellow
    exit 1
}
Set-Location $raiz

Write-Host ''
& (Join-Path $raiz 'tools\extract_strings.ps1')

$chaves = Get-ChavesTraducao
$surgiram = @(Get-Textos | Where-Object { -not $textosAntes.Contains($_) })
$semTraducao = @($surgiram | Where-Object { -not $chaves.Contains($_) })

Write-Host ''
if ($semTraducao.Count -gt 0) {
    Write-Host "Textos novos para traduzir ($($semTraducao.Count)):" -ForegroundColor Yellow
    $semTraducao | ForEach-Object { Write-Host "  $_" }
    Write-Host ''
    Write-Host 'Acrescente as traducoes em translations\pt_BR.json e compile de novo.' -ForegroundColor Yellow
}
else {
    Write-Host 'Nenhum texto novo para traduzir.' -ForegroundColor Green
}

Write-Host ''
Write-Host 'Atualizacao concluida. Confira o menu e faca o commit (o merge ja esta registrado;' -ForegroundColor Green
Write-Host 'translations\strings_en.txt pode ter mudado).' -ForegroundColor Green
