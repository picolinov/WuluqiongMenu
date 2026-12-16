<#
.SYNOPSIS
    Compila o Wuluqiong (fork do YimMenuV2) e copia a DLL para saida\Wuluqiong.dll.

.PARAMETER Limpar
    Apaga a pasta build\ antes de configurar e compilar.

.EXAMPLE
    .\build.ps1
    .\build.ps1 -Limpar
#>
[CmdletBinding()]
param(
    [switch]$Limpar
)

$ErrorActionPreference = 'Stop'
$Raiz = $PSScriptRoot
$PastaBuild = Join-Path $Raiz 'build'
$PastaSaida = Join-Path $Raiz 'saida'

Set-Location $Raiz

# --- Ambiente do Visual Studio 2022 x64 -------------------------------------
if (-not $env:VSCMD_VER) {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (-not (Test-Path $vswhere)) {
        throw "vswhere.exe nao encontrado em '$vswhere'. Instale o Visual Studio 2022."
    }

    # Prefere o Visual Studio 2022 (versao 17.x)
    $vsPath = & $vswhere -version '[17.0,18.0)' -latest -products * `
        -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 `
        -property installationPath
    if (-not $vsPath) {
        # Sem o 2022: usa a versao mais recente instalada com ferramentas C++ x64
        $vsPath = & $vswhere -latest -products * `
            -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 `
            -property installationPath
        if (-not $vsPath) {
            throw 'Visual Studio com as ferramentas C++ (x64) nao foi encontrado.'
        }
        Write-Warning "Visual Studio 2022 nao encontrado; usando '$vsPath'."
    }

    $devShell = Get-ChildItem -Path $vsPath -Filter 'Launch-VsDevShell.ps1' -Recurse -ErrorAction SilentlyContinue |
        Select-Object -First 1
    if (-not $devShell) {
        throw "Launch-VsDevShell.ps1 nao encontrado em '$vsPath'."
    }

    Write-Host "Ativando ambiente do Visual Studio: $vsPath" -ForegroundColor Cyan
    & $devShell.FullName -Arch amd64 -HostArch amd64 -SkipAutomaticLocation | Out-Null
    Set-Location $Raiz
}

# --- Limpeza opcional --------------------------------------------------------
if ($Limpar -and (Test-Path $PastaBuild)) {
    Write-Host 'Apagando build\ ...' -ForegroundColor Yellow
    Remove-Item -Recurse -Force $PastaBuild
}

# --- Traducoes: translations\pt_BR.json -> src\wuluqiong\i18n\EmbeddedPtBR.cpp ---
# Antes da configuracao: o CMake junta os .cpp por GLOB e o arquivo precisa existir
& (Join-Path $Raiz 'tools\embed_translations.ps1')

# --- Configuracao (apenas se build\ nao existir) -----------------------------
if (-not (Test-Path $PastaBuild)) {
    Write-Host 'Configurando o projeto com CMake...' -ForegroundColor Cyan
    cmake -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=RelWithDebInfo -S . -B build -G Ninja
    if ($LASTEXITCODE -ne 0) {
        # Remove a configuracao incompleta para a proxima tentativa refazer do zero
        Remove-Item -Recurse -Force $PastaBuild -ErrorAction SilentlyContinue
        throw "Falha na configuracao do CMake (codigo $LASTEXITCODE)."
    }
}

# --- Compilacao --------------------------------------------------------------
Write-Host 'Compilando YimMenuV2...' -ForegroundColor Cyan
cmake --build ./build --config RelWithDebInfo --target YimMenuV2
if ($LASTEXITCODE -ne 0) {
    throw "Falha na compilacao (codigo $LASTEXITCODE)."
}

# --- Copia para saida\Wuluqiong.dll -----------------------------------------
$dllOrigem = Join-Path $PastaBuild 'YimMenuV2.dll'
if (-not (Test-Path $dllOrigem)) {
    throw "DLL nao encontrada em '$dllOrigem'."
}

New-Item -ItemType Directory -Force -Path $PastaSaida | Out-Null
$dllDestino = Join-Path $PastaSaida 'Wuluqiong.dll'
Copy-Item -Path $dllOrigem -Destination $dllDestino -Force

Write-Host ''
Write-Host 'Compilacao concluida.' -ForegroundColor Green
Write-Host "DLL: $((Resolve-Path $dllDestino).Path)" -ForegroundColor Green
