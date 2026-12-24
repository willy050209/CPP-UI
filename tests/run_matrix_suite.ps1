param(
    [string]$CompilerFilter = "",
    [string]$StandardFilter = "",
    [int]$MaxConcurrency = [Math]::Min(14, [Environment]::ProcessorCount)
)

$swTotal = [System.Diagnostics.Stopwatch]::StartNew()

# =============================================================================
# 0. 環境與編譯器偵測 (MSVC 環境單次快取注入)
# =============================================================================
$rootDir = (Resolve-Path "$PSScriptRoot\..").Path
$outDir  = "$rootDir\build\matrix_test"
$objBase = "$outDir\obj"
$binBase = "$outDir\bin"
$logBase = "$outDir\logs"

foreach ($dir in @($outDir, $objBase, $binBase, $logBase)) {
    if (-not (Test-Path $dir)) {
        New-Item -ItemType Directory -Path $dir -Force | Out-Null
    }
}

# 0.5 動態解析 CPP-Compat 標頭檔路徑
$compatIncludeCandidates = @(
    $env:CPP_COMPAT_INCLUDE,
    "$rootDir\..\CPP-Compat\include",
    "$rootDir\build\_deps\compat-src\include",
    "$rootDir\out\build\msvc-release\_deps\compat-src\include",
    "$rootDir\out\build\clang-asan\_deps\compat-src\include",
    "$outDir\_deps\compat-src\include"
) | Where-Object { $_ -and (Test-Path "$_\compat\Compat.hpp") }

$compatIncludeDir = $compatIncludeCandidates | Select-Object -First 1
if (-not $compatIncludeDir) {
    $compatCloneDir = "$outDir\_deps\compat-src"
    Write-Host "CPP-Compat not found locally; cloning into $compatCloneDir..."
    & git clone --depth 1 https://github.com/willy050209/CPP-Compat.git $compatCloneDir
    if ($LASTEXITCODE -ne 0 -or -not (Test-Path "$compatCloneDir\include\compat\Compat.hpp")) {
        Write-Error "Failed to resolve CPP-Compat include directory!"
        exit 1
    }
    $compatIncludeDir = "$compatCloneDir\include"
}
Write-Host "CPP-Compat Include Dir: $compatIncludeDir"

# 1. 動態查找 Clang++
$clangPath = if (Get-Command clang++.exe -ErrorAction SilentlyContinue) { (Get-Command clang++.exe).Source }
             elseif (Test-Path "C:\Program Files\LLVM\bin\clang++.exe") { "C:\Program Files\LLVM\bin\clang++.exe" }
             else { "clang++.exe" }
$hasClang = $false
try {
    & $clangPath --version *>$null
    if ($LASTEXITCODE -eq 0) { $hasClang = $true }
} catch { $hasClang = $false }

# 2. 動態查找 G++
$gccPath = if (Get-Command g++.exe -ErrorAction SilentlyContinue) { (Get-Command g++.exe).Source }
           elseif (Test-Path "C:\msys64\ucrt64\bin\g++.exe") { "C:\msys64\ucrt64\bin\g++.exe" }
           else { "g++.exe" }
$hasGcc = $false
try {
    & $gccPath --version *>$null
    if ($LASTEXITCODE -eq 0) { $hasGcc = $true }
} catch { $hasGcc = $false }

# 3. 動態查找 VsDevCmd.bat 並單次捕捉 MSVC 環境變數
$vsDevCmdCandidates = @(
    "C:\Program Files\Microsoft Visual Studio\18\Insiders\Common7\Tools\VsDevCmd.bat",
    "C:\Program Files\Microsoft Visual Studio\2022\Enterprise\Common7\Tools\VsDevCmd.bat",
    "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat",
    "C:\Program Files\Microsoft Visual Studio\2022\Professional\Common7\Tools\VsDevCmd.bat",
    "C:\Program Files (x86)\Microsoft Visual Studio\2019\Enterprise\Common7\Tools\VsDevCmd.bat",
    "C:\Program Files (x86)\Microsoft Visual Studio\2019\Community\Common7\Tools\VsDevCmd.bat"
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

$hasMsvc = $false
if ($vsDevCmd -and (Test-Path $vsDevCmd)) {
    $lines = & cmd.exe /c "`"$vsDevCmd`" -arch=x64 >nul && set"
    foreach ($l in $lines) {
        if ($l -match "^(PATH|INCLUDE|LIB|LIBPATH)=(.*)$") {
            [Environment]::SetEnvironmentVariable($matches[1], $matches[2], "Process")
        }
    }
    try {
        & cl.exe /nologo /? *>$null
        if ($LASTEXITCODE -eq 0) { $hasMsvc = $true }
    } catch { $hasMsvc = $false }
}

Write-Host "=========================================================================="
Write-Host " CPPUI Multi-Compiler Matrix Runner (Parallel RunspacePool Optimized)"
Write-Host "=========================================================================="
Write-Host "Compilers Detected: Clang++=$hasClang, G++=$hasGcc, MSVC=$hasMsvc"
Write-Host "Parallel Concurrency: $MaxConcurrency threads"
if ($CompilerFilter) { Write-Host "Compiler Filter: $CompilerFilter" }
if ($StandardFilter) { Write-Host "Standard Filter: $StandardFilter" }

# =============================================================================
# 1. 矩陣賽道 (Lanes) 定義
# =============================================================================
$allLanes = @()

if ($hasClang) {
    foreach ($s in @("c++20", "c++23")) {
        $allLanes += [PSCustomObject]@{
            Compiler     = "Clang++"
            CompilerType = "clang"
            CompilerPath = $clangPath
            Standard     = $s
            LaneId       = "clang_$s"
            ObjExt       = ".o"
        }
    }
}

if ($hasGcc) {
    foreach ($s in @("c++20", "c++23")) {
        $allLanes += [PSCustomObject]@{
            Compiler     = "G++"
            CompilerType = "gcc"
            CompilerPath = $gccPath
            Standard     = $s
            LaneId       = "gcc_$s"
            ObjExt       = ".o"
        }
    }
}

if ($hasMsvc) {
    foreach ($s in @("c++20", "c++latest")) {
        $allLanes += [PSCustomObject]@{
            Compiler     = "MSVC"
            CompilerType = "msvc"
            CompilerPath = "cl.exe"
            Standard     = $s
            LaneId       = "msvc_$s"
            ObjExt       = ".obj"
        }
    }
}

if ($CompilerFilter) {
    if ($CompilerFilter -match "[*?]") {
        $allLanes = $allLanes | Where-Object { $_.Compiler -like $CompilerFilter -or $_.CompilerType -like $CompilerFilter }
    } else {
        $allLanes = $allLanes | Where-Object { $_.Compiler -eq $CompilerFilter -or $_.CompilerType -eq $CompilerFilter }
    }
}
if ($StandardFilter) {
    if ($StandardFilter -match "[*?]") {
        $allLanes = $allLanes | Where-Object { $_.Standard -like $StandardFilter }
    } else {
        $allLanes = $allLanes | Where-Object { $_.Standard -eq $StandardFilter }
    }
}

if (@($allLanes).Count -eq 0) {
    Write-Warning "No compiler lanes matched current filters."
    exit 0
}

Write-Host "Active Matrix Lanes: $(@($allLanes).Count) lane(s)"

# =============================================================================
# 2. 框架共用原始碼清單 (21 個 TU) 與 測試目標定義
# =============================================================================
$frameworkSources = @(
    "src\core\Visual.cpp",
    "src\core\UIElement.cpp",
    "src\layout\Panel.cpp",
    "src\layout\StackPanel.cpp",
    "src\layout\Border.cpp",
    "src\layout\Canvas.cpp",
    "src\layout\Grid.cpp",
    "src\layout\LayoutManager.cpp",
    "src\controls\TextBlock.cpp",
    "src\controls\Control.cpp",
    "src\controls\ContentControl.cpp",
    "src\controls\Button.cpp",
    "src\controls\CheckBox.cpp",
    "src\controls\TextBox.cpp",
    "src\controls\ScrollViewer.cpp",
    "src\text\FontManager.cpp",
    "src\text\TextShaper.cpp",
    "src\text\BiDiAnalyzer.cpp",
    "src\text\LineBreaker.cpp",
    "src\text\TextLayout.cpp",
    "src\text\TextLayoutEngine.cpp",
    "src\text\DirectWriteTextEngine.cpp",
    "src\rendering\DisplayListRenderer.cpp",
    "src\rendering\backend\SoftwareRenderContext.cpp",
    "src\rendering\backend\SkiaRenderContext.cpp",
    "src\pal\PlatformWindowFactory.cpp",
    "src\pal\generic\PlatformWindowGeneric.cpp",
    "src\pal\win32\PlatformWindowWin32.cpp",
    "src\input\RoutedEvent.cpp",
    "src\input\EventRoute.cpp",
    "src\input\FocusManager.cpp",
    "src\input\InputManager.cpp",
    "src\ioc\ServiceCollection.cpp",
    "src\mvvm\ViewModelBase.cpp",
    "src\mvvm\RelayCommand.cpp",
    "src\app\Form.cpp",
    "src\app\Page.cpp",
    "src\app\PageHostForm.cpp",
    "src\app\Navigator.cpp",
    "src\app\Application.cpp",
    "src\app\AppBuilder.cpp",
    "src\app\Dispatcher.cpp",
    "src\app\Timer.cpp",
    "src\controls\PictureBox.cpp",
    "src\controls\RadioButton.cpp",
    "src\controls\ProgressBar.cpp",
    "src\controls\Slider.cpp",
    "src\controls\ListBox.cpp",
    "src\controls\Separator.cpp",
    "src\controls\Label.cpp",
    "src\controls\OverlayLayer.cpp",
    "src\controls\Popup.cpp",
    "src\controls\ToolTip.cpp",
    "src\controls\MenuItem.cpp",
    "src\controls\ContextMenu.cpp",
    "src\controls\ComboBox.cpp",
    "src\graphics\Pen.cpp",
    "src\graphics\Pens.cpp",
    "src\graphics\Brush.cpp",
    "src\graphics\Brushes.cpp",
    "src\graphics\GraphicsPath.cpp",
    "src\graphics\GraphicsResourcePool.cpp",
    "src\graphics\Bitmap.cpp",
    "src\graphics\Graphics.cpp",
    "src\graphics\Convolution.cpp",
    "src\graphics\ImageFilters.cpp",
    "src\graphics\SkiaImageBridge.cpp",
    "src\theme\Theme.cpp",
    "src\theme\ThemeManager.cpp",
    "src\dialogs\DialogCommon.cpp",
    "src\dialogs\MessageBox.cpp",
    "src\dialogs\MessageBoxForm.cpp",
    "src\dialogs\FileDialog.cpp",
    "src\dialogs\OpenFileDialog.cpp",
    "src\dialogs\SaveFileDialog.cpp",
    "src\dialogs\FolderBrowserDialog.cpp",
    "src\dialogs\FileDialogForm.cpp",
    "src\dialogs\Win32DialogService.cpp",
    "src\io\IoTypes.cpp",
    "src\io\SerialPort.cpp",
    "src\io\BluetoothPort.cpp",
    "src\io\win32\SerialTransportWin32.cpp",
    "src\io\win32\BluetoothTransportWin32.cpp",
    "src\layout\VirtualizingStackPanel.cpp",
    "src\controls\TreeView.cpp",
    "src\controls\DataGrid.cpp",
    "src\pal\Clipboard.cpp",
    "src\pal\generic\ClipboardGeneric.cpp",
    "src\pal\win32\ClipboardWin32.cpp",
    "src\diagnostics\DirtyRectTracker.cpp",
    "src\diagnostics\VisualTreeInspector.cpp"
)

$testTargets = @(
    @{
        Name           = "SmokeTest"
        Source         = "tests\smoke_test.cpp"
        IsSmoke        = $true
        NeedObjs       = @()
        MsvcLibs       = @()
        GnuLibs        = @()
        HasBench       = $false
        BenchRegex     = ""
    },
    @{
        Name           = "DisplayList"
        Source         = "tests\display_list_test.cpp"
        IsSmoke        = $false
        NeedObjs       = @("DisplayListRenderer", "SoftwareRenderContext", "Bitmap")
        MsvcLibs       = @("gdi32.lib", "user32.lib")
        GnuLibs        = @("-lgdi32", "-luser32")
        HasBench       = $true
        BenchRegex     = "50,000 Ops recorded in ([0-9.]+) ms"
    },
    @{
        Name           = "PAL_Backend"
        Source         = "tests\pal_test.cpp"
        IsSmoke        = $false
        NeedObjs       = @("SoftwareRenderContext")
        MsvcLibs       = @("gdi32.lib", "user32.lib")
        GnuLibs        = @("-lgdi32", "-luser32")
        HasBench       = $false
        BenchRegex     = ""
    },
    @{
        Name           = "TextPipeline"
        Source         = "tests\text_pipeline_test.cpp"
        IsSmoke        = $false
        NeedObjs       = @(
            "FontManager", "TextShaper", "BiDiAnalyzer", "LineBreaker",
            "TextLayout", "TextLayoutEngine", "DirectWriteTextEngine",
            "DisplayListRenderer", "SoftwareRenderContext", "Bitmap"
        )
        MsvcLibs       = @("dwrite.lib", "gdi32.lib", "user32.lib", "ole32.lib")
        GnuLibs        = @("-ldwrite", "-lgdi32", "-luser32", "-lole32")
        HasBench       = $false
        BenchRegex     = ""
    },
    @{
        Name           = "LayoutEngine"
        Source         = "tests\layout_engine_test.cpp"
        IsSmoke        = $false
        NeedObjs       = @(
            "Visual", "UIElement", "Panel", "StackPanel", "Border", "Canvas",
            "LayoutManager", "TextBlock", "FontManager", "TextShaper", "BiDiAnalyzer",
            "LineBreaker", "TextLayout", "TextLayoutEngine", "DirectWriteTextEngine",
            "DisplayListRenderer", "SoftwareRenderContext", "RoutedEvent", "EventRoute",
            "FocusManager", "InputManager", "Bitmap", "Theme", "ThemeManager"
        )
        MsvcLibs       = @("dwrite.lib", "gdi32.lib", "user32.lib", "ole32.lib")
        GnuLibs        = @("-ldwrite", "-lgdi32", "-luser32", "-lole32")
        HasBench       = $true
        BenchRegex     = "10,000 Elements Initial Layout: ([0-9.]+) ms"
    },
    @{
        Name           = "InputEvents"
        Source         = "tests\input_events_test.cpp"
        IsSmoke        = $false
        NeedObjs       = @(
            "Visual", "UIElement", "Panel", "StackPanel", "Border", "Canvas",
            "LayoutManager", "TextBlock", "FontManager", "TextShaper", "BiDiAnalyzer",
            "LineBreaker", "TextLayout", "TextLayoutEngine", "DirectWriteTextEngine",
            "DisplayListRenderer", "SoftwareRenderContext", "RoutedEvent", "EventRoute",
            "FocusManager", "InputManager", "Bitmap", "Theme", "ThemeManager"
        )
        MsvcLibs       = @("dwrite.lib", "gdi32.lib", "user32.lib", "ole32.lib")
        GnuLibs        = @("-ldwrite", "-lgdi32", "-luser32", "-lole32")
        HasBench       = $false
        BenchRegex     = ""
    },
    @{
        Name           = "CoordinateTransform"
        Source         = "tests\coordinate_transform_test.cpp"
        IsSmoke        = $true
        NeedObjs       = @()
        MsvcLibs       = @()
        GnuLibs        = @()
        HasBench       = $false
        BenchRegex     = ""
    },
    @{
        Name           = "Controls"
        Source         = "tests\controls_test.cpp"
        IsSmoke        = $false
        NeedObjs       = @(
            "Visual", "UIElement", "Panel", "StackPanel", "Border", "Canvas", "Grid",
            "LayoutManager", "TextBlock", "Control", "ContentControl", "Button", "CheckBox", "TextBox", "ScrollViewer",
            "PictureBox", "RadioButton", "ProgressBar", "Slider", "ListBox", "Separator", "Label",
            "FontManager", "TextShaper", "BiDiAnalyzer", "LineBreaker", "TextLayout", "TextLayoutEngine",
            "DirectWriteTextEngine", "DisplayListRenderer", "SoftwareRenderContext",
            "RoutedEvent", "EventRoute", "FocusManager", "InputManager",
            "Bitmap", "Graphics", "Pen", "Pens", "Brush", "Brushes", "GraphicsPath",
            "Theme", "ThemeManager", "OverlayLayer", "ContextMenu", "MenuItem",
            "Clipboard", "ClipboardGeneric", "ClipboardWin32"
        )
        MsvcLibs       = @("dwrite.lib", "gdi32.lib", "user32.lib", "ole32.lib", "shell32.lib")
        GnuLibs        = @("-ldwrite", "-lgdi32", "-luser32", "-lole32", "-lshell32")
        HasBench       = $false
        BenchRegex     = ""
    },
    @{
        Name           = "FluentDSL"
        Source         = "tests\fluent_dsl_test.cpp"
        IsSmoke        = $false
        NeedObjs       = @(
            "Visual", "UIElement", "Panel", "StackPanel", "Border", "Canvas", "Grid",
            "LayoutManager", "TextBlock", "Control", "ContentControl", "Button", "CheckBox", "TextBox",
            "PictureBox", "RadioButton", "ProgressBar", "Slider", "ListBox", "Separator", "Label",
            "FontManager", "TextShaper", "BiDiAnalyzer", "LineBreaker", "TextLayout", "TextLayoutEngine",
            "DirectWriteTextEngine", "DisplayListRenderer", "SoftwareRenderContext",
            "RoutedEvent", "EventRoute", "FocusManager", "InputManager",
            "Bitmap", "Graphics", "Pen", "Pens", "Brush", "Brushes", "GraphicsPath",
            "Theme", "ThemeManager", "OverlayLayer", "ContextMenu", "MenuItem",
            "Clipboard", "ClipboardGeneric", "ClipboardWin32"
        )
        MsvcLibs       = @("dwrite.lib", "gdi32.lib", "user32.lib", "ole32.lib", "shell32.lib")
        GnuLibs        = @("-ldwrite", "-lgdi32", "-luser32", "-lole32", "-lshell32")
        HasBench       = $false
        BenchRegex     = ""
    },
    @{
        Name           = "CrossPlatformPAL"
        Source         = "tests\pal_crossplatform_test.cpp"
        IsSmoke        = $false
        NeedObjs       = @(
            "PlatformWindowFactory", "PlatformWindowGeneric", "PlatformWindowWin32",
            "SoftwareRenderContext", "FontManager", "TextShaper", "BiDiAnalyzer",
            "LineBreaker", "TextLayout", "TextLayoutEngine", "DirectWriteTextEngine"
        )
        MsvcLibs       = @("dwrite.lib", "gdi32.lib", "user32.lib", "ole32.lib", "imm32.lib")
        GnuLibs        = @("-ldwrite", "-lgdi32", "-luser32", "-lole32", "-limm32")
        HasBench       = $false
        BenchRegex     = ""
    },
    @{
        Name           = "SkiaBackend"
        Source         = "tests\skia_backend_test.cpp"
        IsSmoke        = $false
        NeedObjs       = @("SkiaRenderContext", "SoftwareRenderContext", "DisplayListRenderer", "Bitmap")
        MsvcLibs       = @("gdi32.lib", "user32.lib")
        GnuLibs        = @("-lgdi32", "-luser32")
        HasBench       = $false
        BenchRegex     = ""
    },
    @{
        Name           = "IoCContainer"
        Source         = "tests\ioc_container_test.cpp"
        IsSmoke        = $false
        NeedObjs       = @("ServiceCollection")
        MsvcLibs       = @()
        GnuLibs        = @()
        HasBench       = $false
        BenchRegex     = ""
    },
    @{
        Name           = "MVVM"
        Source         = "tests\mvvm_test.cpp"
        IsSmoke        = $false
        NeedObjs       = @(
            "ViewModelBase", "RelayCommand", "Application", "Dispatcher", "Form", "AppBuilder",
            "PlatformWindowFactory", "PlatformWindowGeneric", "PlatformWindowWin32", "SkiaRenderContext",
            "ServiceCollection", "Button", "Control", "ContentControl", "OverlayLayer",
            "UIElement", "Visual", "StackPanel", "Panel", "Border", "TextBlock",
            "DisplayListRenderer", "SoftwareRenderContext", "FontManager", "TextShaper",
            "BiDiAnalyzer", "LineBreaker", "TextLayout", "TextLayoutEngine",
            "DirectWriteTextEngine", "RoutedEvent", "EventRoute", "FocusManager", "InputManager", "LayoutManager",
            "Bitmap", "Graphics", "Pen", "Pens", "Brush", "Brushes", "GraphicsPath",
            "Theme", "ThemeManager", "DirtyRectTracker"
        )
        MsvcLibs       = @("dwrite.lib", "gdi32.lib", "user32.lib", "ole32.lib", "imm32.lib")
        GnuLibs        = @("-ldwrite", "-lgdi32", "-luser32", "-lole32", "-limm32")
        HasBench       = $false
        BenchRegex     = ""
    },
    @{
        Name           = "AppForm"
        Source         = "tests\app_form_test.cpp"
        IsSmoke        = $false
        NeedObjs       = @(
            "Form", "Application", "AppBuilder", "Dispatcher", "SkiaRenderContext",
            "ServiceCollection", "PlatformWindowFactory",
            "PlatformWindowGeneric", "PlatformWindowWin32", "Button", "Control", "ContentControl", "OverlayLayer",
            "UIElement", "Visual", "StackPanel", "Panel", "Border", "TextBlock",
            "DisplayListRenderer", "SoftwareRenderContext", "FontManager", "TextShaper",
            "BiDiAnalyzer", "LineBreaker", "TextLayout", "TextLayoutEngine",
            "DirectWriteTextEngine", "RoutedEvent", "EventRoute", "FocusManager", "InputManager", "LayoutManager",
            "Bitmap", "Graphics", "Pen", "Pens", "Brush", "Brushes", "GraphicsPath",
            "Theme", "ThemeManager", "DirtyRectTracker"
        )
        MsvcLibs       = @("dwrite.lib", "gdi32.lib", "user32.lib", "ole32.lib", "imm32.lib")
        GnuLibs        = @("-ldwrite", "-lgdi32", "-luser32", "-lole32", "-limm32")
        HasBench       = $false
        BenchRegex     = ""
    },
    @{
        Name           = "GraphicsGdi"
        Source         = "tests\graphics_gdi_test.cpp"
        IsSmoke        = $false
        NeedObjs       = @(
            "Bitmap", "Graphics", "Pen", "Pens", "Brush", "Brushes", "GraphicsPath", "PictureBox",
            "Control", "UIElement", "Visual", "SoftwareRenderContext", "DisplayListRenderer",
            "FontManager", "TextShaper", "BiDiAnalyzer", "LineBreaker", "TextLayout", "TextLayoutEngine", "DirectWriteTextEngine",
            "RoutedEvent", "EventRoute", "FocusManager", "InputManager", "Theme", "ThemeManager"
        )
        MsvcLibs       = @("gdi32.lib", "user32.lib", "dwrite.lib", "ole32.lib")
        GnuLibs        = @("-lgdi32", "-luser32", "-ldwrite", "-lole32")
        HasBench       = $false
        BenchRegex     = ""
    },
    @{
        Name           = "ExampleFeatures"
        Source         = "tests\example_features_test.cpp"
        IsSmoke        = $false
        NeedObjs       = @(
            "Form", "Application", "AppBuilder", "Dispatcher", "SkiaRenderContext",
            "ServiceCollection", "PlatformWindowFactory",
            "PlatformWindowGeneric", "PlatformWindowWin32", "Button", "Control", "ContentControl", "OverlayLayer",
            "UIElement", "Visual", "StackPanel", "Panel", "Border", "TextBlock",
            "DisplayListRenderer", "SoftwareRenderContext", "FontManager", "TextShaper",
            "BiDiAnalyzer", "LineBreaker", "TextLayout", "TextLayoutEngine",
            "DirectWriteTextEngine", "RoutedEvent", "EventRoute", "FocusManager", "InputManager", "LayoutManager",
            "Bitmap", "Graphics", "Pen", "Pens", "Brush", "Brushes", "GraphicsPath", "PictureBox",
            "Theme", "ThemeManager", "DirtyRectTracker"
        )
        MsvcLibs       = @("dwrite.lib", "gdi32.lib", "user32.lib", "ole32.lib", "imm32.lib")
        GnuLibs        = @("-ldwrite", "-lgdi32", "-luser32", "-lole32", "-limm32")
        HasBench       = $false
        BenchRegex     = ""
    },
    @{
        Name           = "ControlClass"
        Source         = "tests\control_class_test.cpp"
        IsSmoke        = $false
        NeedObjs       = @(
            "Control", "ContentControl", "Button", "TextBox", "TextBlock", "Form", "Application", "Dispatcher",
            "AppBuilder", "ServiceCollection", "SkiaRenderContext", "OverlayLayer",
            "UIElement", "Visual", "StackPanel", "Panel", "Border", "LayoutManager",
            "DisplayListRenderer", "SoftwareRenderContext", "FontManager", "TextShaper",
            "BiDiAnalyzer", "LineBreaker", "TextLayout", "TextLayoutEngine", "DirectWriteTextEngine",
            "PlatformWindowFactory", "PlatformWindowGeneric", "PlatformWindowWin32",
            "Bitmap", "Graphics", "Pen", "Pens", "Brush", "Brushes", "GraphicsPath",
            "RoutedEvent", "EventRoute", "FocusManager", "InputManager",
            "Theme", "ThemeManager", "ContextMenu", "MenuItem",
            "Clipboard", "ClipboardGeneric", "ClipboardWin32", "DirtyRectTracker"
        )
        MsvcLibs       = @("dwrite.lib", "gdi32.lib", "user32.lib", "ole32.lib", "imm32.lib", "shell32.lib")
        GnuLibs        = @("-ldwrite", "-lgdi32", "-luser32", "-lole32", "-limm32", "-lshell32")
        HasBench       = $false
        BenchRegex     = ""
    },
    @{
        Name           = "Theme"
        Source         = "tests\theme_test.cpp"
        IsSmoke        = $false
        NeedObjs       = @(
            "Theme", "ThemeManager", "Control", "ContentControl", "Button", "TextBox", "CheckBox", "TextBlock",
            "UIElement", "Visual", "FontManager", "DirectWriteTextEngine",
            "RoutedEvent", "EventRoute", "FocusManager", "InputManager",
            "DisplayListRenderer", "SoftwareRenderContext", "TextLayout", "TextLayoutEngine",
            "TextShaper", "BiDiAnalyzer", "LineBreaker", "Bitmap",
            "Graphics", "Pen", "Pens", "Brush", "Brushes", "GraphicsPath",
            "OverlayLayer", "ContextMenu", "MenuItem",
            "Clipboard", "ClipboardGeneric", "ClipboardWin32"
        )
        MsvcLibs       = @("dwrite.lib", "gdi32.lib", "user32.lib", "ole32.lib", "shell32.lib")
        GnuLibs        = @("-ldwrite", "-lgdi32", "-luser32", "-lole32", "-lshell32")
        HasBench       = $false
        BenchRegex     = ""
    },
    @{
        Name           = "Dialogs"
        Source         = "tests\dialogs_test.cpp"
        IsSmoke        = $false
        NeedObjs       = @(
            "DialogCommon", "MessageBox", "MessageBoxForm", "FileDialog",
            "OpenFileDialog", "SaveFileDialog", "FileDialogForm", "Win32DialogService",
            "Visual", "UIElement", "Panel", "StackPanel", "Border", "Canvas", "Grid",
            "LayoutManager", "TextBlock", "Control", "ContentControl", "Button", "CheckBox", "TextBox",
            "ScrollViewer", "Form", "Application", "AppBuilder", "Dispatcher", "OverlayLayer",
            "FontManager", "TextShaper", "BiDiAnalyzer", "LineBreaker", "TextLayout", "TextLayoutEngine",
            "DirectWriteTextEngine", "DisplayListRenderer", "SoftwareRenderContext", "SkiaRenderContext",
            "PlatformWindowFactory", "PlatformWindowGeneric", "PlatformWindowWin32",
            "RoutedEvent", "EventRoute", "FocusManager", "InputManager", "ServiceCollection",
            "Bitmap", "Graphics", "Pen", "Pens", "Brush", "Brushes", "GraphicsPath", "PictureBox",
            "Theme", "ThemeManager", "ContextMenu", "MenuItem",
            "Clipboard", "ClipboardGeneric", "ClipboardWin32", "DirtyRectTracker"
        )
        MsvcLibs       = @("dwrite.lib", "gdi32.lib", "user32.lib", "ole32.lib", "comdlg32.lib", "shell32.lib", "uuid.lib", "imm32.lib")
        GnuLibs        = @("-ldwrite", "-lgdi32", "-luser32", "-lole32", "-lcomdlg32", "-lshell32", "-luuid", "-limm32")
        HasBench       = $false
        BenchRegex     = ""
    },
    @{
        Name           = "Timer"
        Source         = "tests\timer_test.cpp"
        IsSmoke        = $false
        NeedObjs       = @(
            "Timer", "Form", "Application", "AppBuilder", "Dispatcher", "SkiaRenderContext",
            "ServiceCollection", "PlatformWindowFactory",
            "PlatformWindowGeneric", "PlatformWindowWin32", "Button", "Control", "ContentControl", "OverlayLayer",
            "UIElement", "Visual", "StackPanel", "Panel", "Border", "TextBlock",
            "DisplayListRenderer", "SoftwareRenderContext", "FontManager", "TextShaper",
            "BiDiAnalyzer", "LineBreaker", "TextLayout", "TextLayoutEngine",
            "DirectWriteTextEngine", "RoutedEvent", "EventRoute", "FocusManager", "InputManager", "LayoutManager",
            "Bitmap", "Graphics", "Pen", "Pens", "Brush", "Brushes", "GraphicsPath",
            "Theme", "ThemeManager", "DirtyRectTracker"
        )
        MsvcLibs       = @("dwrite.lib", "gdi32.lib", "user32.lib", "ole32.lib", "imm32.lib")
        GnuLibs        = @("-ldwrite", "-lgdi32", "-luser32", "-lole32", "-limm32")
        HasBench       = $false
        BenchRegex     = ""
    },
    @{
        Name           = "Ime"
        Source         = "tests\ime_test.cpp"
        IsSmoke        = $false
        NeedObjs       = @(
            "TextBox", "Control", "ContentControl", "UIElement", "Visual",
            "StackPanel", "Panel", "Border", "TextBlock", "Form", "Application",
            "AppBuilder", "Dispatcher", "ServiceCollection", "PlatformWindowFactory",
            "PlatformWindowGeneric", "PlatformWindowWin32", "SkiaRenderContext", "DisplayListRenderer",
            "SoftwareRenderContext", "FontManager", "TextShaper", "BiDiAnalyzer", "OverlayLayer",
            "LineBreaker", "TextLayout", "TextLayoutEngine", "DirectWriteTextEngine",
            "RoutedEvent", "EventRoute", "FocusManager", "InputManager", "LayoutManager",
            "Bitmap", "Graphics", "Pen", "Pens", "Brush", "Brushes", "GraphicsPath",
            "Theme", "ThemeManager", "ContextMenu", "MenuItem",
            "Clipboard", "ClipboardGeneric", "ClipboardWin32", "DirtyRectTracker"
        )
        MsvcLibs       = @("dwrite.lib", "gdi32.lib", "user32.lib", "ole32.lib", "imm32.lib", "shell32.lib")
        GnuLibs        = @("-ldwrite", "-lgdi32", "-luser32", "-lole32", "-limm32", "-lshell32")
        HasBench       = $false
        BenchRegex     = ""
    },
    @{
        Name           = "Popup"
        Source         = "tests\popup_test.cpp"
        IsSmoke        = $false
        NeedObjs       = @(
            "OverlayLayer", "Popup", "ToolTip", "MenuItem", "ContextMenu", "ComboBox",
            "Button", "Control", "ContentControl", "UIElement", "Visual",
            "StackPanel", "Panel", "Border", "TextBlock", "Form", "Application",
            "AppBuilder", "Dispatcher", "ServiceCollection", "PlatformWindowFactory",
            "PlatformWindowGeneric", "PlatformWindowWin32", "SkiaRenderContext", "DisplayListRenderer",
            "SoftwareRenderContext", "FontManager", "TextShaper", "BiDiAnalyzer",
            "LineBreaker", "TextLayout", "TextLayoutEngine", "DirectWriteTextEngine",
            "RoutedEvent", "EventRoute", "FocusManager", "InputManager", "LayoutManager",
            "Bitmap", "Graphics", "Pen", "Pens", "Brush", "Brushes", "GraphicsPath",
            "Theme", "ThemeManager", "DirtyRectTracker"
        )
        MsvcLibs       = @("dwrite.lib", "gdi32.lib", "user32.lib", "ole32.lib", "imm32.lib")
        GnuLibs        = @("-ldwrite", "-lgdi32", "-luser32", "-lole32", "-limm32")
        HasBench       = $false
        BenchRegex     = ""
    },
    @{
        Name           = "Clipboard"
        Source         = "tests\clipboard_test.cpp"
        IsSmoke        = $false
        NeedObjs       = @(
            "Clipboard", "ClipboardGeneric", "ClipboardWin32", "TextBox", "Control",
            "ContentControl", "UIElement", "Visual", "StackPanel", "Panel", "Border",
            "TextBlock", "Form", "Application", "AppBuilder", "Dispatcher",
            "ServiceCollection", "PlatformWindowFactory", "PlatformWindowGeneric",
            "PlatformWindowWin32", "SkiaRenderContext", "DisplayListRenderer",
            "SoftwareRenderContext", "FontManager", "TextShaper", "BiDiAnalyzer",
            "LineBreaker", "TextLayout", "TextLayoutEngine", "DirectWriteTextEngine",
            "RoutedEvent", "EventRoute", "FocusManager", "InputManager", "LayoutManager",
            "Bitmap", "Graphics", "Pen", "Pens", "Brush", "Brushes", "GraphicsPath",
            "Theme", "ThemeManager", "OverlayLayer", "ContextMenu", "MenuItem", "DirtyRectTracker"
        )
        MsvcLibs       = @("dwrite.lib", "gdi32.lib", "user32.lib", "ole32.lib", "imm32.lib", "shell32.lib")
        GnuLibs        = @("-ldwrite", "-lgdi32", "-luser32", "-lole32", "-limm32", "-lshell32")
        HasBench       = $false
        BenchRegex     = ""
    },
    @{
        Name           = "Virtualization"
        Source         = "tests\virtualization_test.cpp"
        IsSmoke        = $false
        NeedObjs       = @(
            "VirtualizingStackPanel", "ListBox", "TextBlock", "Control", "ContentControl",
            "UIElement", "Visual", "Panel", "StackPanel", "Border", "DisplayListRenderer",
            "SoftwareRenderContext", "FontManager", "TextShaper", "BiDiAnalyzer", "LineBreaker",
            "TextLayout", "TextLayoutEngine", "DirectWriteTextEngine", "RoutedEvent", "EventRoute",
            "FocusManager", "InputManager", "LayoutManager", "Bitmap", "Theme", "ThemeManager"
        )
        MsvcLibs       = @("dwrite.lib", "gdi32.lib", "user32.lib", "ole32.lib")
        GnuLibs        = @("-ldwrite", "-lgdi32", "-luser32", "-lole32")
        HasBench       = $false
        BenchRegex     = ""
    },
    @{
        Name           = "TreeView"
        Source         = "tests\treeview_test.cpp"
        IsSmoke        = $false
        NeedObjs       = @(
            "TreeView", "Control", "ContentControl", "UIElement", "Visual", "Panel",
            "StackPanel", "Border", "TextBlock", "DisplayListRenderer", "SoftwareRenderContext",
            "FontManager", "TextShaper", "BiDiAnalyzer", "LineBreaker", "TextLayout",
            "TextLayoutEngine", "DirectWriteTextEngine", "RoutedEvent", "EventRoute",
            "FocusManager", "InputManager", "LayoutManager", "Bitmap", "Theme", "ThemeManager"
        )
        MsvcLibs       = @("dwrite.lib", "gdi32.lib", "user32.lib", "ole32.lib")
        GnuLibs        = @("-ldwrite", "-lgdi32", "-luser32", "-lole32")
        HasBench       = $false
        BenchRegex     = ""
    },
    @{
        Name           = "DataGrid"
        Source         = "tests\datagrid_test.cpp"
        IsSmoke        = $false
        NeedObjs       = @(
            "DataGrid", "Control", "ContentControl", "UIElement", "Visual", "Panel",
            "StackPanel", "Border", "TextBlock", "DisplayListRenderer", "SoftwareRenderContext",
            "FontManager", "TextShaper", "BiDiAnalyzer", "LineBreaker", "TextLayout",
            "TextLayoutEngine", "DirectWriteTextEngine", "RoutedEvent", "EventRoute",
            "FocusManager", "InputManager", "LayoutManager", "Bitmap", "Theme", "ThemeManager"
        )
        MsvcLibs       = @("dwrite.lib", "gdi32.lib", "user32.lib", "ole32.lib")
        GnuLibs        = @("-ldwrite", "-lgdi32", "-luser32", "-lole32")
        HasBench       = $false
        BenchRegex     = ""
    },
    @{
        Name           = "Diagnostics"
        Source         = "tests\diagnostics_test.cpp"
        IsSmoke        = $false
        NeedObjs       = @(
            "DirtyRectTracker", "VisualTreeInspector", "Button", "Control", "ContentControl",
            "UIElement", "Visual", "StackPanel", "Panel", "Border", "TextBlock",
            "DisplayListRenderer", "SoftwareRenderContext", "FontManager", "TextShaper",
            "BiDiAnalyzer", "LineBreaker", "TextLayout", "TextLayoutEngine",
            "DirectWriteTextEngine", "RoutedEvent", "EventRoute", "FocusManager", "InputManager",
            "LayoutManager", "Bitmap", "Graphics", "Pen", "Pens", "Brush", "Brushes",
            "GraphicsPath", "Theme", "ThemeManager"
        )
        MsvcLibs       = @("dwrite.lib", "gdi32.lib", "user32.lib", "ole32.lib")
        GnuLibs        = @("-ldwrite", "-lgdi32", "-luser32", "-lole32")
        HasBench       = $false
        BenchRegex     = ""
    },
    @{
        Name           = "Key"
        Source         = "tests\key_test.cpp"
        IsSmoke        = $true
        NeedObjs       = @()
        MsvcLibs       = @()
        GnuLibs        = @()
        HasBench       = $false
        BenchRegex     = ""
    },
    @{
        Name           = "AutoSize"
        Source         = "tests\autosize_test.cpp"
        IsSmoke        = $false
        NeedObjs       = @(
            "Form", "Application", "AppBuilder", "Dispatcher", "SkiaRenderContext",
            "ServiceCollection", "PlatformWindowFactory",
            "PlatformWindowGeneric", "PlatformWindowWin32", "Button", "Control", "ContentControl", "OverlayLayer",
            "UIElement", "Visual", "StackPanel", "Panel", "Border", "TextBlock",
            "DisplayListRenderer", "SoftwareRenderContext", "FontManager", "TextShaper",
            "BiDiAnalyzer", "LineBreaker", "TextLayout", "TextLayoutEngine",
            "DirectWriteTextEngine", "RoutedEvent", "EventRoute", "FocusManager", "InputManager", "LayoutManager",
            "Bitmap", "Graphics", "Pen", "Pens", "Brush", "Brushes", "GraphicsPath",
            "Theme", "ThemeManager", "DirtyRectTracker"
        )
        MsvcLibs       = @("dwrite.lib", "gdi32.lib", "user32.lib", "ole32.lib", "imm32.lib")
        GnuLibs        = @("-ldwrite", "-lgdi32", "-luser32", "-lole32", "-limm32")
        HasBench       = $false
        BenchRegex     = ""
    }
)

# 建立每條 Lane 的目錄 (清除舊物件避免測試 .obj 污染靜態庫)
foreach ($lane in $allLanes) {
    $laneObjDir     = "$objBase\$($lane.LaneId)"
    $laneTestObjDir = "$objBase\$($lane.LaneId)\tests"
    $laneBinDir     = "$binBase\$($lane.LaneId)"
    $laneLogDir     = "$logBase\$($lane.LaneId)"
    if (Test-Path $laneObjDir) {
        Remove-Item -Recurse -Force $laneObjDir
    }
    foreach ($d in @($laneObjDir, $laneTestObjDir, $laneBinDir, $laneLogDir)) {
        if (-not (Test-Path $d)) { New-Item -ItemType Directory -Path $d -Force | Out-Null }
    }
}

# =============================================================================
# 3. Phase 1: 平行編譯框架共用物件檔 (Shared Objects Precompilation)
# =============================================================================
Write-Host "`n[Phase 1] Precompiling shared framework objects in parallel across $MaxConcurrency threads..."
$swPhase1 = [System.Diagnostics.Stopwatch]::StartNew()

# 準備 Phase 1 任務清單
# MSVC: 每個 Lane 一個 /MP 任務
# Clang/GCC: 每個 Lane 每個檔案一個任務 (完全飽和多核心)
$phase1Tasks = @()

foreach ($lane in $allLanes) {
    $laneObjDir = "$objBase\$($lane.LaneId)"
    $laneLogDir = "$logBase\$($lane.LaneId)"

    if ($lane.CompilerType -eq "msvc") {
        $phase1Tasks += [PSCustomObject]@{
            Type         = "msvc_batch"
            LaneId       = $lane.LaneId
            CompilerPath = $lane.CompilerPath
            Standard     = $lane.Standard
            ObjDir       = $laneObjDir
            LogFile      = "$laneLogDir\shared_objects.log"
            Sources      = $frameworkSources
        }
    } else {
        foreach ($src in $frameworkSources) {
            $baseName = [System.IO.Path]::GetFileNameWithoutExtension($src)
            $objFile  = "$laneObjDir\$baseName$($lane.ObjExt)"
            $phase1Tasks += [PSCustomObject]@{
                Type         = $lane.CompilerType
                LaneId       = $lane.LaneId
                CompilerPath = $lane.CompilerPath
                Standard     = $lane.Standard
                SrcRel       = $src
                BaseName     = $baseName
                ObjFile      = $objFile
                LogFile      = "$laneLogDir\obj_$baseName.log"
            }
        }
    }
}

$sbPhase1 = {
    param($task, $rootPath, $compatInc)
    $commonDefsGnu  = @("-DCPPUI_HAS_SKIA=0", "-DCPPUI_HAS_X11=0", "-DCPPUI_HAS_WAYLAND=0", "-DUNICODE", "-D_UNICODE")
    $commonDefsMsvc = @("/DCPPUI_HAS_SKIA=0", "/DCPPUI_HAS_X11=0", "/DCPPUI_HAS_WAYLAND=0", "/DUNICODE", "/D_UNICODE")
    $global:LASTEXITCODE = -1
    $invokedOk = $false
    try {
        if ($task.Type -eq "msvc_batch") {
            $absSources = $task.Sources | ForEach-Object { "$rootPath\$_" }
            $fwdObjDir  = "$($task.ObjDir)/".Replace("\", "/")
            & $task.CompilerPath /nologo /c /MP /MD /O2 /EHsc /utf-8 /Zc:__cplusplus "/std:$($task.Standard)" `
                @commonDefsMsvc /I "$rootPath\include" /I "$compatInc" "/Fo$fwdObjDir" @absSources *>$task.LogFile
            $invokedOk = $?
            return ($invokedOk -and ($LASTEXITCODE -eq 0))
        } elseif ($task.Type -eq "clang") {
            $srcAbs = "$rootPath\$($task.SrcRel)"
            & $task.CompilerPath -c "-std=$($task.Standard)" -O2 -D_DLL `
                @commonDefsGnu -I "$rootPath\include" -isystem "$compatInc" $srcAbs -o $task.ObjFile *>$task.LogFile
            $invokedOk = $?
            return ($invokedOk -and ($LASTEXITCODE -eq 0))
        } elseif ($task.Type -eq "gcc") {
            $srcAbs = "$rootPath\$($task.SrcRel)"
            & $task.CompilerPath -c "-std=$($task.Standard)" -O2 `
                @commonDefsGnu -I "$rootPath\include" -isystem "$compatInc" $srcAbs -o $task.ObjFile *>$task.LogFile
            $invokedOk = $?
            return ($invokedOk -and ($LASTEXITCODE -eq 0))
        }
    } catch {
        "[Invocation Error] $($_.Exception.Message)" | Out-File -FilePath $task.LogFile -Encoding utf8
        return $false
    }
    return $false
}

$pool1 = [runspacefactory]::CreateRunspacePool(1, $MaxConcurrency)
$pool1.Open()

$runningHandles1 = @()
foreach ($task in $phase1Tasks) {
    $ps = [powershell]::Create().AddScript($sbPhase1).AddArgument($task).AddArgument($rootDir).AddArgument($compatIncludeDir)
    $ps.RunspacePool = $pool1
    $runningHandles1 += [PSCustomObject]@{
        Pipe   = $ps
        Handle = $ps.BeginInvoke()
        Task   = $task
    }
}

$p1Failed = 0
$p1Completed = 0
$totalP1 = $runningHandles1.Count

foreach ($h in $runningHandles1) {
    $res = $h.Pipe.EndInvoke($h.Handle)
    if (-not $res) {
        $p1Failed++
        Write-Warning "Failed compiling object for $($h.Task.LaneId): $($h.Task.LogFile)"
        if (Test-Path $h.Task.LogFile) {
            Get-Content $h.Task.LogFile -Tail 15 | ForEach-Object { Write-Host "  $_" -ForegroundColor DarkYellow }
        }
    }
    $p1Completed++
    $h.Pipe.Dispose()
}

$pool1.Close()
$swPhase1.Stop()

Write-Host "[Phase 1 Complete] $totalP1 object tasks finished in $([Math]::Round($swPhase1.ElapsedMilliseconds / 1000, 2))s (Failed: $p1Failed)"

if ($p1Failed -gt 0) {
    Write-Error "Phase 1 compilation encountered $p1Failed failures! Aborting matrix test."
    exit 1
}

# =============================================================================
# 3.5 Phase 1.5: 建立每條 Lane 的靜態函式庫 (libcppui_core.a / cppui_core.lib)
# =============================================================================
Write-Host "`n[Phase 1.5] Packing shared framework objects into static archive..."
$frameworkBaseNames = $frameworkSources | ForEach-Object { [System.IO.Path]::GetFileNameWithoutExtension($_) }
foreach ($lane in $allLanes) {
    $laneObjDir = "$objBase\$($lane.LaneId)"
    $allObjs = $frameworkBaseNames | ForEach-Object { "$laneObjDir\$_$($lane.ObjExt)" } | Where-Object { Test-Path $_ }
    if ($lane.CompilerType -eq "msvc") {
        & lib.exe /nologo "/out:$laneObjDir\cppui_core.lib" $allObjs *>$null
    } elseif ($lane.CompilerType -eq "gcc") {
        $arPath = if (Test-Path "C:\msys64\ucrt64\bin\ar.exe") { "C:\msys64\ucrt64\bin\ar.exe" }
                  elseif (Get-Command ar.exe -ErrorAction SilentlyContinue) { (Get-Command ar.exe).Source }
                  else { "ar.exe" }
        & $arPath rcs "$laneObjDir\libcppui_core.a" $allObjs *>$null
    } elseif ($lane.CompilerType -eq "clang") {
        $llvmArPath = if (Test-Path "C:\Program Files\LLVM\bin\llvm-ar.exe") { "C:\Program Files\LLVM\bin\llvm-ar.exe" }
                      elseif (Get-Command llvm-ar.exe -ErrorAction SilentlyContinue) { (Get-Command llvm-ar.exe).Source }
                      elseif (Test-Path "C:\msys64\ucrt64\bin\ar.exe") { "C:\msys64\ucrt64\bin\ar.exe" }
                      else { "ar.exe" }
        & $llvmArPath rcs "$laneObjDir\cppui_core.lib" $allObjs *>$null
    }
}

# =============================================================================
# 4. Phase 2a: 平行編譯與鏈接測試目標 (Parallel Compile & Link)
# =============================================================================
Write-Host "`n[Phase 2a] Compiling and linking test targets in parallel across $MaxConcurrency threads..."
$swPhase2 = [System.Diagnostics.Stopwatch]::StartNew()

$phase2Tasks = @()
foreach ($lane in $allLanes) {
    $laneObjDir = "$objBase\$($lane.LaneId)"
    $laneBinDir = "$binBase\$($lane.LaneId)"
    $laneLogDir = "$logBase\$($lane.LaneId)"

    foreach ($target in $testTargets) {
        $testExe = "$laneBinDir\$($target.Name).exe"
        $phase2Tasks += [PSCustomObject]@{
            LaneId       = $lane.LaneId
            Compiler     = $lane.Compiler
            CompilerType = $lane.CompilerType
            CompilerPath = $lane.CompilerPath
            Standard     = $lane.Standard
            ObjExt       = $lane.ObjExt
            TargetName   = $target.Name
            TargetSrc    = $target.Source
            IsSmoke      = $target.IsSmoke
            NeedObjs     = $target.NeedObjs
            MsvcLibs     = $target.MsvcLibs
            GnuLibs      = $target.GnuLibs
            HasBench     = $target.HasBench
            BenchRegex   = $target.BenchRegex
            LaneObjDir   = $laneObjDir
            TestExe      = $testExe
            CompileLog   = "$laneLogDir\$($target.Name)_compile.log"
            RunLog       = "$laneLogDir\$($target.Name)_run.log"
        }
    }
}

$sbPhase2 = {
    param($task, $rootPath, $compatInc)
    $objExt     = $task.ObjExt
    $laneObjDir = $task.LaneObjDir
    $staticLibMsvc = "$laneObjDir\cppui_core.lib"
    $defaultGnuSysLibs = @("-ldwrite", "-lgdi32", "-luser32", "-lole32", "-limm32", "-lshell32", "-lcomdlg32", "-luuid", "-ldwmapi", "-lshcore", "-lws2_32", "-lbthprops")
    $defaultMsvcSysLibs = @("dwrite.lib", "gdi32.lib", "user32.lib", "ole32.lib", "imm32.lib", "shell32.lib", "comdlg32.lib", "uuid.lib", "dwmapi.lib", "shcore.lib", "ws2_32.lib", "bthprops.lib")
    $commonDefsGnu  = @("-DCPPUI_HAS_SKIA=0", "-DCPPUI_HAS_X11=0", "-DCPPUI_HAS_WAYLAND=0", "-DUNICODE", "-D_UNICODE")
    $commonDefsMsvc = @("/DCPPUI_HAS_SKIA=0", "/DCPPUI_HAS_X11=0", "/DCPPUI_HAS_WAYLAND=0", "/DUNICODE", "/D_UNICODE")

    $testSrcAbs     = "$rootPath\$($task.TargetSrc)"
    $testExe        = $task.TestExe
    $laneTestObjDir = "$laneObjDir\tests"
    $fwdObjDir      = "$laneTestObjDir/".Replace("\", "/")

    $compileOk = $false
    $global:LASTEXITCODE = -1
    $invokedOk = $false
    try {
        if ($task.CompilerType -eq "msvc") {
            if ($task.IsSmoke) {
                & $task.CompilerPath /nologo /MD /EHsc /utf-8 /Zc:__cplusplus "/std:$($task.Standard)" `
                    @commonDefsMsvc /I "$rootPath\include" /I "$compatInc" `
                    $testSrcAbs "/Fe:$testExe" "/Fo$fwdObjDir" *>$task.CompileLog
            } else {
                & $task.CompilerPath /nologo /MD /O2 /EHsc /utf-8 /Zc:__cplusplus "/std:$($task.Standard)" `
                    @commonDefsMsvc /I "$rootPath\include" /I "$compatInc" `
                    $testSrcAbs $staticLibMsvc $defaultMsvcSysLibs "/Fe:$testExe" "/Fo$fwdObjDir" *>$task.CompileLog
            }
            $invokedOk = $?
            $compileOk = ($invokedOk -and ($LASTEXITCODE -eq 0) -and (Test-Path $testExe))
        } elseif ($task.CompilerType -eq "clang") {
            if ($task.IsSmoke) {
                & $task.CompilerPath "-std=$($task.Standard)" -D_DLL `
                    @commonDefsGnu -I "$rootPath\include" -isystem "$compatInc" `
                    $testSrcAbs -lucrt -lmsvcrt -o $testExe *>$task.CompileLog
            } else {
                & $task.CompilerPath "-std=$($task.Standard)" -O2 -D_DLL `
                    @commonDefsGnu -I "$rootPath\include" -isystem "$compatInc" `
                    $testSrcAbs $staticLibMsvc $defaultGnuSysLibs -lucrt -lmsvcrt -o $testExe *>$task.CompileLog
            }
            $invokedOk = $?
            $compileOk = ($invokedOk -and ($LASTEXITCODE -eq 0) -and (Test-Path $testExe))
        } elseif ($task.CompilerType -eq "gcc") {
            if ($task.IsSmoke) {
                & $task.CompilerPath "-std=$($task.Standard)" -static `
                    @commonDefsGnu -I "$rootPath\include" -isystem "$compatInc" `
                    $testSrcAbs -o $testExe *>$task.CompileLog
            } else {
                & $task.CompilerPath "-std=$($task.Standard)" -O2 -static `
                    @commonDefsGnu -I "$rootPath\include" -isystem "$compatInc" `
                    $testSrcAbs -L"$laneObjDir" -lcppui_core $defaultGnuSysLibs -o $testExe *>$task.CompileLog
            }
            $invokedOk = $?
            $compileOk = ($invokedOk -and ($LASTEXITCODE -eq 0) -and (Test-Path $testExe))
        }
    } catch {
        "[Invocation Error] $($_.Exception.Message)" | Out-File -FilePath $task.CompileLog -Encoding utf8
        $compileOk = $false
    }

    return [PSCustomObject]@{
        Compiler   = $task.Compiler
        Standard   = $task.Standard
        Target     = $task.TargetName
        Compile    = if ($compileOk) { "PASS" } else { "FAIL" }
        TestExe    = $testExe
        HasBench   = $task.HasBench
        BenchRegex = $task.BenchRegex
        CompileLog = $task.CompileLog
        RunLog     = $task.RunLog
    }
}

$pool2 = [runspacefactory]::CreateRunspacePool(1, $MaxConcurrency)
$pool2.Open()

$runningHandles2 = @()
foreach ($task in $phase2Tasks) {
    $ps = [powershell]::Create().AddScript($sbPhase2).AddArgument($task).AddArgument($rootDir).AddArgument($compatIncludeDir)
    $ps.RunspacePool = $pool2
    $runningHandles2 += [PSCustomObject]@{
        Pipe   = $ps
        Handle = $ps.BeginInvoke()
        Task   = $task
    }
}

$compiledResults = @()
foreach ($h in $runningHandles2) {
    $item = $h.Pipe.EndInvoke($h.Handle)
    $compiledResults += $item
    $h.Pipe.Dispose()
}

$pool2.Close()
$swPhase2.Stop()
Write-Host "[Phase 2a Complete] $($compiledResults.Count) tests compiled in $([Math]::Round($swPhase2.ElapsedMilliseconds / 1000, 2))s"

# =============================================================================
# 4.5 Phase 2b: 循序執行已編譯測試 (避免 CPU 競爭與 Win32 HWND/剪貼簿/計時器競態)
# =============================================================================
Write-Host "`n[Phase 2b] Executing compiled test executables sequentially..."
$swPhase2b = [System.Diagnostics.Stopwatch]::StartNew()
$rawResults = @()
foreach ($c in $compiledResults) {
    if ($c.Compile -ne "PASS") {
        $rawResults += [PSCustomObject]@{
            Compiler  = $c.Compiler
            Standard  = $c.Standard
            Target    = $c.Target
            Compile   = "FAIL"
            Run       = "N/A"
            Benchmark = "N/A"
            LogFile   = $c.CompileLog
        }
        continue
    }

    $maxAttempts = 3
    $runOut = $null
    $invokedOk = $false
    $runExitCode = -1
    for ($attempt = 1; $attempt -le $maxAttempts; $attempt++) {
        $runOut = $null
        $global:LASTEXITCODE = -1
        $invokedOk = $false
        try {
            $runOut = & $c.TestExe 2>&1
            $invokedOk = $?
            $runExitCode = $LASTEXITCODE
            $outText = if ($null -ne $runOut) { ($runOut -join "`n") } else { "" }
            $isTransientLock = (-not $invokedOk) -and ($runExitCode -eq -1) -and
                ($outText -match 'Access is denied|拒絕存取|being used by another process|另一個處理序')
            if ($isTransientLock -and ($attempt -lt $maxAttempts)) {
                Start-Sleep -Milliseconds (300 * $attempt)
                continue
            }
            break
        } catch {
            $invokedOk = $false
            $runExitCode = -1
            $errMsg = $_.Exception.Message
            $runOut = "[Invocation Error attempt $attempt/$maxAttempts] $errMsg"
            $isTransientLock = ($errMsg -match 'Access is denied|拒絕存取|being used by another process|另一個處理序')
            if ($isTransientLock -and ($attempt -lt $maxAttempts)) {
                Start-Sleep -Milliseconds (300 * $attempt)
                continue
            }
            break
        }
    }
    if ($null -ne $runOut) {
        $runOut | Out-File -FilePath $c.RunLog -Encoding utf8
    } else {
        "" | Out-File -FilePath $c.RunLog -Encoding utf8
    }
    $runOk = ($invokedOk -and ($runExitCode -eq 0))
    $runStatus = if ($runOk) { "PASS" } else { "FAIL" }

    $benchVal = "N/A"
    if ($runOk -and $c.HasBench) {
        $outStr = ($runOut -join "`n")
        if ($outStr -match $c.BenchRegex) {
            $benchVal = "$($matches[1]) ms"
        } else {
            $benchVal = "PASS"
        }
    }

    $rawResults += [PSCustomObject]@{
        Compiler  = $c.Compiler
        Standard  = $c.Standard
        Target    = $c.Target
        Compile   = "PASS"
        Run       = $runStatus
        Benchmark = $benchVal
        LogFile   = $c.RunLog
    }
}
$swPhase2b.Stop()
Write-Host "[Phase 2b Complete] $($rawResults.Count) tests executed sequentially in $([Math]::Round($swPhase2b.ElapsedMilliseconds / 1000, 2))s"

# =============================================================================
# 5. 格式化輸出報告 (保證排序與原生規格 100% 一致)
# =============================================================================
$compilerOrder = @{ "Clang++" = 1; "G++" = 2; "MSVC" = 3 }
$standardOrder = @{ "c++14" = 1; "c++17" = 2; "c++20" = 3; "c++23" = 4; "c++latest" = 5 }
$targetOrder   = @{
    "SmokeTest"    = 1
    "DisplayList"  = 2
    "PAL_Backend"  = 3
    "TextPipeline" = 4
    "LayoutEngine" = 5
    "InputEvents"  = 6
}

$sortedResults = $rawResults | Sort-Object {
    $cVal = if ($compilerOrder.ContainsKey($_.Compiler)) { $compilerOrder[$_.Compiler] } else { 99 }
    $sVal = if ($standardOrder.ContainsKey($_.Standard)) { $standardOrder[$_.Standard] } else { 99 }
    $tVal = if ($targetOrder.ContainsKey($_.Target))     { $targetOrder[$_.Target] }     else { 99 }
    "$cVal-$sVal-$tVal"
}

$swTotal.Stop()
$totalSec = [Math]::Round($swTotal.ElapsedMilliseconds / 1000, 2)

Write-Host "`n=========================================================================="
Write-Host " CPPUI Multi-Compiler x Multi-Standard Cross-Verification Matrix"
Write-Host "=========================================================================="
$sortedResults | Format-Table -AutoSize

$failures = @($sortedResults | Where-Object { $_.Compile -ne "PASS" -or $_.Run -ne "PASS" })
if ($failures.Count -gt 0) {
    foreach ($f in $failures) {
        Write-Warning "FAIL: $($f.Compiler) $($f.Standard) $($f.Target) (Compile=$($f.Compile), Run=$($f.Run))"
        if ($f.LogFile -and (Test-Path $f.LogFile)) {
            Get-Content $f.LogFile -Tail 15 | ForEach-Object { Write-Host "  $_" -ForegroundColor DarkYellow }
        }
    }
    Write-Error "$($failures.Count) test(s) failed in matrix suite!"
    exit 1
} else {
    Write-Host "`nAll $(@($sortedResults).Count) tests PASSED successfully in $totalSec seconds!" -ForegroundColor Green
}
