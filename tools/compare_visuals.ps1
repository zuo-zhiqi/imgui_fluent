<#
tools/compare_visuals.ps1 - 逐像素比对两张截图, 用退出码表结果(共用实现在 visual_lib.ps1)

回归模式(和基线一致才算过):
   powershell -File fluent/tools/compare_visuals.ps1 -A baseline\home_dark.png -B shots\home_dark.png -MaxDiffPercent 0.02

交互模式(必须看出变化, 用来证明点击/悬停真的生效):
   powershell -File fluent/tools/compare_visuals.ps1 -A before.png -B after.png -MustDiffer -MinDiffPercent 0.05 -Diff diff.png

  -ChannelTolerance : 单通道差多少算"这个像素变了"(默认 8), 吸收显卡/ClearType 的抖动
  -MaxDiffPercent   : 允许的差异像素占比(百分之几), 默认 0 = 要求逐像素一致
  -MinDiffPercent   : 配合 -MustDiffer, 至少要有这么多像素变化
  -Diff             : 把差异点标成品红写出一张图, 方便肉眼定位
退出码 0=通过, 1=不通过, 2=读图失败或尺寸不符。
#>
param(
    [Parameter(Mandatory)][string]$A,
    [Parameter(Mandatory)][string]$B,
    [int]$ChannelTolerance = 8,
    [double]$MaxDiffPercent = 0.0,
    [switch]$MustDiffer,
    [double]$MinDiffPercent = 0.05,
    [string]$Diff = ""
)

$ErrorActionPreference = "Stop"
. (Join-Path $PSScriptRoot "visual_lib.ps1")

# 相对路径按当前目录展开; 绝对路径原样用(Join-Path 拼盘符路径会得到非法路径)
if ($Diff -and -not [System.IO.Path]::IsPathRooted($Diff)) { $Diff = Join-Path (Get-Location) $Diff }
$r = Compare-Visuals -A $A -B $B -ChannelTolerance $ChannelTolerance -DiffPath $Diff
if (-not $r.Ok) {
    Write-Host "无法比较: $($r.Reason) ($A vs $B)"
    exit 2
}

Write-Host ("差异像素 {0} / {1} = {2:F4}%" -f $r.Different, $r.Total, $r.Percent)
$pass = if ($MustDiffer) { $r.Percent -ge $MinDiffPercent } else { $r.Percent -le $MaxDiffPercent }
$rule = if ($MustDiffer) { "要求至少 $MinDiffPercent%" } else { "允许至多 $MaxDiffPercent%" }
Write-Host ("判定: {0} ({1})" -f $(if ($pass) { "通过" } else { "不通过" }), $rule)
if ($pass) { exit 0 } else { exit 1 }
