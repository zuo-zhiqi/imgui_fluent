<#
tools/interaction_smoke.ps1 - 合成交互的冒烟测试: 证明"点了确实有效果"

   powershell -File fluent/tools/interaction_smoke.ps1
   powershell -File fluent/tools/interaction_smoke.ps1 -ExePath .\build_msvc\Release\im_fluent_demo.exe -OutDir .\smoke

每个用例抓两张图: 同一页面无交互 vs 带 --hover/--click 的同一页面, 然后要求差异像素占比在阈值以上。
差异太小 = 交互没生效(控件改名了、命中矩形错位、事件没注入进去)。
另外两个自检用例:
  stable_repeat  同一个用例跑两遍必须逐像素一致, 否则整套基线都不可信
  missing_probe  指定一个不存在的控件 KEY, 演示程序必须以退出码 3 报错(而不是默默什么也不做)
交互全部走 ImGui 事件队列, 不调用任何系统级输入 API。可用 KEY 用 --probe-list 查。
#>
param(
    [string]$ExePath = "",
    [string]$OutDir = ".\visual_smoke",
    [int]$Width = 1100,
    [int]$Height = 760,
    [int]$HoldMs = 1600,
    # 容差 2 是量出来的: 同一用例跑两遍逐像素相同(0 个像素), 而悬停高亮本身只有几个色阶的差别,
    # 用 8 会把真实的 hover 当成噪声吃掉。
    [int]$ChannelTolerance = 2
)

$ErrorActionPreference = "Stop"
. (Join-Path $PSScriptRoot "visual_lib.ps1")

# Min = 要求的最小差异像素占比(%), 取自实测值的一半以下、噪声之上
$Scenarios = @(
    @{ Name = 'stable_repeat';  Base = @('--page=0');                         After = @('--page=0')                                    ; Min = 0.0  }
    @{ Name = 'hover_button';   Base = @('--page=1');                         After = @('--page=1', '--hover=btn-standard')            ; Min = 0.10 }
    @{ Name = 'click_checkbox'; Base = @('--page=1');                         After = @('--page=1', '--click=check-auto-update')       ; Min = 0.02 }
    @{ Name = 'click_nav';      Base = @('--page=0');                         After = @('--page=0', '--click=nav-components')          ; Min = 0.50 }
    @{ Name = 'click_toast';    Base = @('--page=5');                         After = @('--page=5', '--click=toast-normal')            ; Min = 1.00 }
    @{ Name = 'click_dialog';   Base = @('--page=5');                         After = @('--page=5', '--click=dialog-open')             ; Min = 40.0 }
    @{ Name = 'click_theme';    Base = @('--page=0', '--theme=dark');         After = @('--page=0', '--theme=dark', '--click=switch-dark'); Min = 50.0 }
    # 消息条按钮在 760px 高度下位于折叠线以下, 先滚到能看见的位置再点
    @{ Name = 'click_msgbar';   Base = @('--page=6', '--scroll=760');         After = @('--page=6', '--scroll=760', '--click=msgbar-show'); Min = 0.60 }
)

$exe = Resolve-DemoExe $ExePath
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
Write-Host "演示程序: $exe"

$failed = 0
foreach ($s in $Scenarios) {
    $name = $s.Name
    $before = Join-Path $OutDir ($name + "_before.png")
    $after  = Join-Path $OutDir ($name + "_after.png")
    $diff   = Join-Path $OutDir ($name + "_diff.png")
    try {
        $r0 = Invoke-DemoCapture -Exe $exe -CaseArgs $s.Base -OutPng $before -Width $Width -Height $Height -HoldMs $HoldMs
        if ($r0.ExitCode -ne 0) { throw "基线那趟退出码 $($r0.ExitCode), 期望 0" }

        $r1 = Invoke-DemoCapture -Exe $exe -CaseArgs $s.After -OutPng $after -Width $Width -Height $Height -HoldMs $HoldMs
        if ($r1.ExitCode -ne 0) { throw "交互那趟退出码 $($r1.ExitCode), 期望 0(控件没找到就是非 0)" }

        $c = Compare-Visuals -A $before -B $after -ChannelTolerance $ChannelTolerance -DiffPath $diff
        if (-not $c.Ok) { throw $c.Reason }

        if ($s.Min -eq 0.0) {
            if ($c.Percent -gt 0.02) { throw "同参数两趟差了 $($('{0:F4}' -f $c.Percent))%, 截图不可复现" }
            Write-Host ("ok    {0,-16} 差异 {1,8:F4}%  (要求 < 0.02% 一致)" -f $name, $c.Percent)
        }
        elseif ($c.Percent -lt $s.Min) {
            throw "只差了 $($('{0:F4}' -f $c.Percent))%, 要求至少 $($s.Min)%"
        }
        else {
            Write-Host ("ok    {0,-16} 差异 {1,8:F4}%  (要求 >= $($s.Min)%)" -f $name, $c.Percent)
        }
    }
    catch {
        $failed++
        Write-Host ("FAIL  {0,-16} {1}" -f $name, $_.Exception.Message)
    }
}

# 自检: 不存在的 KEY 必须被报出来, 否则上面所有用例都可能是"点了个空"
try {
    $rc = Invoke-DemoRun -Exe $exe -CaseArgs @('--page=0', '--click=no_such_control') -Width $Width -Height $Height
    if ($rc -ne 3) { throw "退出码 $rc, 期望 3" }
    Write-Host "ok    missing_probe  不存在的控件按退出码 3 报错"
}
catch {
    $failed++
    Write-Host ("FAIL  {0,-16} {1}" -f 'missing_probe', $_.Exception.Message)
}

Write-Host ""
Write-Host "$($Scenarios.Count + 1) 个用例, 失败 $failed, 图片在 $((Resolve-Path $OutDir).Path)"
if ($failed) { exit 1 } else { exit 0 }
