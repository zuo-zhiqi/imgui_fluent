<#
tools/capture_visuals.ps1 - 把演示程序各页面截成 PNG(基线图)

   pwsh -File fluent/tools/capture_visuals.ps1
   pwsh -File fluent/tools/capture_visuals.ps1 -Cases home_dark,settings -OutDir .\shots
   powershell -ExecutionPolicy Bypass -File fluent/tools/capture_visuals.ps1 -ExePath .\build_msvc\Release\im_fluent_demo.exe

抓图用 PrintWindow, 不抢焦点也不动真实光标。用例都带 --frozen, 所以画面里的动画停在固定相位;
但 ProgressRing 的相位是库内部按 ImGui 时间推的, 冻不住 —— 要做严格像素基线就避开 components 页。
#>
param(
    [string]$ExePath = "",
    [string]$OutDir = ".\visual_captures",
    [string[]]$Cases = @(),
    [int]$Width = 1100,
    [int]$Height = 760,
    [int]$HoldMs = 1500
)

$ErrorActionPreference = "Stop"
. (Join-Path $PSScriptRoot "visual_lib.ps1")

# 名字 -> 演示程序参数。名字就是输出文件名(<名字>.png), compare_visuals.ps1 用它当 -A/-B 的路径。
$Catalog = [ordered]@{
    home_dark      = @("--page=0", "--theme=dark")
    home_light     = @("--page=0", "--theme=light")
    components     = @("--page=1", "--theme=dark")
    input          = @("--page=2", "--theme=dark")
    views          = @("--page=3", "--theme=dark")
    settings       = @("--page=4", "--theme=dark")
    settings_light = @("--page=4", "--theme=light")
    notifications  = @("--page=5", "--theme=dark")
    extended       = @("--page=6", "--theme=dark")
}

$exe = Resolve-DemoExe $ExePath
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null

# 用 powershell -File 传 -Cases a,b 时, 5.1 不会把逗号串拆成数组, 这里自己拆一次
$pick = @($Cases | ForEach-Object { $_ -split ',' } | Where-Object { $_ })
if (-not $pick.Count) { $pick = @($Catalog.Keys) }
foreach ($name in $pick) {
    if (-not $Catalog.Contains($name)) { throw "没有这个用例: $name (可用: $($Catalog.Keys -join ', '))" }
}

$failed = 0
foreach ($name in $pick) {
    $out = Join-Path $OutDir "$name.png"
    try {
        $r = Invoke-DemoCapture -Exe $exe -CaseArgs $Catalog[$name] -OutPng $out `
                                -Width $Width -Height $Height -HoldMs $HoldMs
        if ($r.ExitCode -ne 0) { throw "演示程序退出码 $($r.ExitCode)" }
        Write-Host ("ok    {0,-16} {1,9}  {2}" -f $name, $r.Size, ($Catalog[$name] -join ' '))
    }
    catch {
        $failed++
        Write-Host ("FAIL  {0,-16} {1}" -f $name, $_.Exception.Message)
    }
}

Write-Host ""
Write-Host "共 $($pick.Count) 张, 失败 $failed, 输出目录 $((Resolve-Path $OutDir).Path)"
if ($failed) { exit 1 } else { exit 0 }
