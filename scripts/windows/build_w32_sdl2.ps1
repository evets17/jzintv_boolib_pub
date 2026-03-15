param(
    [string]$WorkDir = "src",
    [string]$Makefile = "Makefile.w32_sdl2",
    [string[]]$Targets = @("jzIntvDLL"),
    [string[]]$ExtraArgs = @(),
    [switch]$SkipRuntimeCopy
)

$ErrorActionPreference = "Stop"

$repoRoot = Resolve-Path (Join-Path $PSScriptRoot "..\..")

# Allow override first (single path or ';' separated list)
$candidateBins = @()
if ($env:JZINTV_MINGW_BIN) {
    $candidateBins += ($env:JZINTV_MINGW_BIN -split ';' | ForEach-Object { $_.Trim() } | Where-Object { $_ })
}

$candidateBins += @(
    "C:\msys64\usr\bin",
    "C:\msys64\mingw64\bin",
    "C:\msys64\ucrt64\bin",
    "C:\msys64\clang64\bin",
    "C:\msys64\mingw32\bin"
)

$existingPathEntries = $env:PATH -split ';'
$prependBins = @()
foreach ($bin in $candidateBins) {
    if ((Test-Path $bin) -and -not ($existingPathEntries -contains $bin) -and -not ($prependBins -contains $bin)) {
        $prependBins += $bin
    }
}

if ($prependBins.Count -gt 0) {
    $env:PATH = (($prependBins -join ';') + ';' + $env:PATH)
    Write-Host "Prepended PATH entries:" -ForegroundColor Cyan
    foreach ($bin in $prependBins) {
        Write-Host "  $bin"
    }
}

$candidateBins = $candidateBins | Where-Object { Test-Path $_ }

$makeCmd = Get-Command mingw32-make -ErrorAction SilentlyContinue
if (-not $makeCmd) {
    throw "mingw32-make not found. Set JZINTV_MINGW_BIN or install MSYS2/MinGW and retry."
}

Write-Host "Using mingw32-make: $($makeCmd.Source)" -ForegroundColor Green
Write-Host "Repo root: $repoRoot" -ForegroundColor Green

$resolvedWorkDir = Resolve-Path (Join-Path $repoRoot $WorkDir)
Write-Host "Working directory: $resolvedWorkDir" -ForegroundColor Green

Push-Location $resolvedWorkDir
try {
    $invokeArgs = @("-f", $Makefile) + $Targets + $ExtraArgs
    Write-Host ("Running: mingw32-make " + ($invokeArgs -join ' ')) -ForegroundColor Yellow
    & mingw32-make @invokeArgs
    if ($LASTEXITCODE -ne 0) {
        exit $LASTEXITCODE
    }
}
finally {
    Pop-Location
}

if (-not $SkipRuntimeCopy) {
    $targetSet = @{}
    foreach ($target in $Targets) {
        $targetSet[$target] = $true
    }

    if ($targetSet.ContainsKey("jzIntvDLL") -or $targetSet.ContainsKey("build")) {
        $dllPath = Join-Path $repoRoot "bin\windows\jzintv.dll"
        if (-not (Test-Path $dllPath)) {
            throw "Expected DLL not found after build: $dllPath"
        }

        $objdumpCmd = Get-Command objdump -ErrorAction SilentlyContinue
        if (-not $objdumpCmd) {
            Write-Warning "objdump not found; skipping runtime dependency copy stage."
            exit 0
        }

        $systemDlls = @{
            "advapi32.dll" = $true
            "gdi32.dll" = $true
            "imm32.dll" = $true
            "kernel32.dll" = $true
            "msvcrt.dll" = $true
            "ole32.dll" = $true
            "oleaut32.dll" = $true
            "setupapi.dll" = $true
            "shell32.dll" = $true
            "user32.dll" = $true
            "version.dll" = $true
            "winmm.dll" = $true
            "ws2_32.dll" = $true
            "comdlg32.dll" = $true
            "comctl32.dll" = $true
        }

        $imports = & objdump -p $dllPath |
            Select-String "DLL Name:" |
            ForEach-Object {
                ($_ -replace ".*DLL Name:\s*", "").Trim()
            } |
            Where-Object { $_ -and -not $systemDlls.ContainsKey($_.ToLowerInvariant()) } |
            Sort-Object -Unique

        $dllDir = Split-Path -Parent $dllPath
        foreach ($import in $imports) {
            $source = $null
            foreach ($bin in $candidateBins) {
                $candidate = Join-Path $bin $import
                if (Test-Path $candidate) {
                    $source = $candidate
                    break
                }
            }

            if ($source) {
                $dest = Join-Path $dllDir $import
                Copy-Item $source $dest -Force
                Write-Host "Copied runtime dependency: $import" -ForegroundColor Cyan
            } else {
                Write-Warning "Imported DLL not found in candidate bins: $import"
            }
        }
    }
}
