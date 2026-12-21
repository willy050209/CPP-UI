param(
    [string]$BuildDir = "out/build/clang-coverage",
    [string]$Preset = "clang-coverage",
    [double]$MinLineCoverage = 95.0,
    [double]$MinBranchCoverage = 95.0,
    [string]$ExcludeTestRegex = "PerfBenchmarkTest",
    [switch]$SkipConfigure,
    [switch]$SkipBuild,
    [switch]$NoFail,
    [switch]$GenerateHtml,
    [string]$TopMisses = "40"
)

$ErrorActionPreference = "Stop"
$rootDir = (Resolve-Path "$PSScriptRoot\..").Path
$absBuildDir = if ([System.IO.Path]::IsPathRooted($BuildDir)) { $BuildDir } else { Join-Path $rootDir $BuildDir }

# Inject LLVM bin into PATH if available
$llvmBinCandidates = @(
    "C:\Program Files\LLVM\bin",
    "C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\Llvm\x64\bin",
    "C:\Program Files\Microsoft Visual Studio\18\Insiders\VC\Tools\Llvm\x64\bin"
)
foreach ($cand in $llvmBinCandidates) {
    if (Test-Path "$cand\llvm-cov.exe") {
        $env:PATH = "$cand;$env:PATH"
        break
    }
}

# Ensure MSVC developer environment (for cmake/ninja/link/ucrt libs)
if (-not (Get-Command cmake.exe -ErrorAction SilentlyContinue) -or -not (Get-Command ninja.exe -ErrorAction SilentlyContinue) -or -not $env:LIB) {
    $vsDevCmdCandidates = @(
        "C:\Program Files\Microsoft Visual Studio\18\Insiders\Common7\Tools\VsDevCmd.bat",
        "C:\Program Files\Microsoft Visual Studio\2022\Enterprise\Common7\Tools\VsDevCmd.bat",
        "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat",
        "C:\Program Files\Microsoft Visual Studio\2022\Professional\Common7\Tools\VsDevCmd.bat"
    )
    $vsDevCmd = $vsDevCmdCandidates | Where-Object { Test-Path $_ } | Select-Object -First 1
    if (-not $vsDevCmd) {
        $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
        if (Test-Path $vswhere) {
            $installPath = & $vswhere -latest -property installationPath
            if ($installPath -and (Test-Path "$installPath\Common7\Tools\VsDevCmd.bat")) {
                $vsDevCmd = "$installPath\Common7\Tools\VsDevCmd.bat"
            }
        }
    }
    if ($vsDevCmd) {
        $lines = & cmd.exe /c "`"$vsDevCmd`" -arch=x64 -no_logo >nul && set"
        foreach ($l in $lines) {
            if ($l -match "^(PATH|INCLUDE|LIB|LIBPATH|WindowsSdkDir|WindowsSDKVersion|VCToolsInstallDir)=(.*)$") {
                if ($matches[1] -eq "PATH") {
                    $env:PATH = "C:\Program Files\LLVM\bin;$($matches[2])"
                } else {
                    [Environment]::SetEnvironmentVariable($matches[1], $matches[2], "Process")
                }
            }
        }
    }
}

$llvmProfdata = (Get-Command llvm-profdata.exe -ErrorAction SilentlyContinue).Source
$llvmCov      = (Get-Command llvm-cov.exe -ErrorAction SilentlyContinue).Source
if (-not $llvmProfdata -or -not $llvmCov) {
    Write-Error "llvm-profdata.exe and llvm-cov.exe are required on PATH or in LLVM install directory."
    exit 1
}

Push-Location $rootDir
try {
    if (-not $SkipConfigure) {
        Write-Host "[Coverage] Configuring build directory: $absBuildDir"
        if ($Preset -and (Test-Path "$rootDir\CMakePresets.json") -and ($absBuildDir -eq (Join-Path $rootDir "out/build/$Preset"))) {
            & cmake.exe --preset $Preset
        } else {
            & cmake.exe -B $absBuildDir -G Ninja `
                -DCMAKE_C_COMPILER=clang.exe -DCMAKE_CXX_COMPILER=clang++.exe `
                -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_STANDARD=23 `
                -DCPPUI_ENABLE_COVERAGE=ON -DCPPUI_ENABLE_ASAN=OFF -DCPPUI_ENABLE_LTO=OFF `
                -DCPPUI_BUILD_EXAMPLES=OFF -DCPPUI_BUILD_DESIGNER_TOOL=OFF
        }
        if ($LASTEXITCODE -ne 0) {
            Write-Error "CMake configure failed for coverage build."
            exit 1
        }
    }

    if (-not $SkipBuild) {
        Write-Host "[Coverage] Building all test targets..."
        & cmake.exe --build $absBuildDir
        if ($LASTEXITCODE -ne 0) {
            Write-Error "Build failed for coverage build."
            exit 1
        }
    }

    $covDir     = Join-Path $absBuildDir "coverage"
    $profrawDir = Join-Path $covDir "profraw"
    $profdata   = Join-Path $covDir "merged.profdata"
    $summaryJson = Join-Path $covDir "summary.json"
    $reportTxt  = Join-Path $covDir "report.txt"

    if (Test-Path $profrawDir) {
        Remove-Item -Recurse -Force $profrawDir
    }
    New-Item -ItemType Directory -Path $profrawDir -Force | Out-Null

    $env:LLVM_PROFILE_FILE = (Join-Path $profrawDir "%p_%m.profraw").Replace("\", "/")

    Write-Host "[Coverage] Running CTest suite..."
    if ($ExcludeTestRegex) {
        & ctest.exe --test-dir $absBuildDir --output-on-failure --timeout 30 -E $ExcludeTestRegex
    } else {
        & ctest.exe --test-dir $absBuildDir --output-on-failure --timeout 30
    }
    if ($LASTEXITCODE -ne 0) {
        Write-Error "One or more tests failed during coverage run."
        exit 1
    }

    $profrawFiles = Get-ChildItem -Path $profrawDir -Filter "*.profraw" | ForEach-Object { $_.FullName }
    if (-not $profrawFiles -or $profrawFiles.Count -eq 0) {
        Write-Error "No .profraw files generated in $profrawDir"
        exit 1
    }

    Write-Host "[Coverage] Merging $($profrawFiles.Count) profraw file(s)..."
    & $llvmProfdata merge -sparse @profrawFiles -o $profdata
    if ($LASTEXITCODE -ne 0) {
        Write-Error "llvm-profdata merge failed."
        exit 1
    }

    $binDir = Join-Path $absBuildDir "bin"
    $excludeNorm = $ExcludeTestRegex -replace "_", ""
    $testExes = Get-ChildItem -Path $binDir -Filter "*_test.exe" | Where-Object {
        -not $excludeNorm -or (($_.BaseName -replace "_", "") -notmatch $excludeNorm)
    } | Sort-Object Name | ForEach-Object { $_.FullName }
    if (-not $testExes -or $testExes.Count -eq 0) {
        Write-Error "No test executables (*_test.exe) found in $binDir"
        exit 1
    }

    $objectArgs = @()
    foreach ($exe in $testExes) {
        $objectArgs += "-object"
        $objectArgs += $exe
    }

    $ignoreRegex = "([/\\]tests[/\\]|[/\\]examples[/\\]|[/\\]tools[/\\]|[/\\]_deps[/\\]|CPP-Compat|[/\\]pal[/\\](x11|wayland)[/\\])"

    Write-Host "[Coverage] Generating LLVM coverage report across $($testExes.Count) test binaries..."
    & $llvmCov report "-instr-profile=$profdata" "-ignore-filename-regex=$ignoreRegex" @objectArgs | Out-File -FilePath $reportTxt -Encoding utf8
    if ($LASTEXITCODE -ne 0) {
        Write-Error "llvm-cov report failed."
        exit 1
    }

    & $llvmCov export --summary-only "-instr-profile=$profdata" "-ignore-filename-regex=$ignoreRegex" @objectArgs | Out-File -FilePath $summaryJson -Encoding utf8
    if ($LASTEXITCODE -ne 0) {
        Write-Error "llvm-cov export failed."
        exit 1
    }

    if ($GenerateHtml) {
        $htmlDir = Join-Path $covDir "html"
        Write-Host "[Coverage] Generating HTML report in $htmlDir..."
        & $llvmCov show -format=html "-output-dir=$htmlDir" -show-branches=count "-instr-profile=$profdata" "-ignore-filename-regex=$ignoreRegex" @objectArgs
    }

    $json = Get-Content -Path $summaryJson -Raw | ConvertFrom-Json
    $totals = $json.data[0].totals
    $lineCov   = [Math]::Round([double]$totals.lines.percent, 2)
    $branchCov = [Math]::Round([double]$totals.branches.percent, 2)
    $regionCov = [Math]::Round([double]$totals.regions.percent, 2)
    $funcCov   = [Math]::Round([double]$totals.functions.percent, 2)

    Write-Host "`n=========================================================================="
    Write-Host " CPPUI LLVM Source-Based Coverage Summary"
    Write-Host "=========================================================================="
    Write-Host (" Lines:     {0,6:F2}%  ({1} / {2}, missed: {3})" -f $lineCov, $totals.lines.covered, $totals.lines.count, ($totals.lines.count - $totals.lines.covered))
    Write-Host (" Branches:  {0,6:F2}%  ({1} / {2}, missed: {3})" -f $branchCov, $totals.branches.covered, $totals.branches.count, ($totals.branches.count - $totals.branches.covered))
    Write-Host (" Functions: {0,6:F2}%  ({1} / {2})" -f $funcCov, $totals.functions.covered, $totals.functions.count)
    Write-Host (" Regions:   {0,6:F2}%  ({1} / {2})" -f $regionCov, $totals.regions.covered, $totals.regions.count)
    Write-Host "=========================================================================="

    $maxMisses = [int]$TopMisses
    $fileRows = @()
    foreach ($f in $json.data[0].files) {
        $rel = $f.filename.Replace($rootDir, "").TrimStart("\", "/")
        $lMiss = [int]($f.summary.lines.count - $f.summary.lines.covered)
        $bMiss = [int]($f.summary.branches.count - $f.summary.branches.covered)
        if ($lMiss -gt 0 -or $bMiss -gt 0) {
            $fileRows += [PSCustomObject]@{
                File      = $rel
                LinePct   = [Math]::Round([double]$f.summary.lines.percent, 1)
                LineMiss  = $lMiss
                BranchPct = [Math]::Round([double]$f.summary.branches.percent, 1)
                BranchMiss = $bMiss
                TotalMiss = ($lMiss + $bMiss)
            }
        }
    }

    if ($fileRows.Count -gt 0) {
        Write-Host "`nTop uncovered files (sorted by missed lines + missed branches):"
        $fileRows | Sort-Object -Property TotalMiss -Descending | Select-Object -First $maxMisses | Format-Table -AutoSize
    }

    Write-Host "Full text report: $reportTxt"
    Write-Host "Summary JSON:     $summaryJson"

    $linePass   = ($totals.lines.percent -gt $MinLineCoverage)
    $branchPass = ($totals.branches.percent -gt $MinBranchCoverage)

    if (-not $NoFail -and (-not $linePass -or -not $branchPass)) {
        Write-Error ("Coverage gate FAILED! Required: Lines > {0}% (actual {1}%), Branches > {2}% (actual {3}%)" -f $MinLineCoverage, $lineCov, $MinBranchCoverage, $branchCov)
        exit 1
    }

    if ($linePass -and $branchPass) {
        Write-Host "`n[PASS] Coverage gate satisfied: Lines $lineCov% > $MinLineCoverage%, Branches $branchCov% > $MinBranchCoverage%!" -ForegroundColor Green
    } else {
        Write-Warning ("Coverage below target (Lines: {0}%, Branches: {1}%), continuing due to -NoFail." -f $lineCov, $branchCov)
    }
} finally {
    Pop-Location
}
