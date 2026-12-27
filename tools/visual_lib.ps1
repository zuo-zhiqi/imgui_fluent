# tools/visual_lib.ps1 - 三个视觉回归脚本共用的部分(被 dot-source, 不要直接运行)
#
# 抓图只用 PrintWindow(hwnd, hdc, PW_RENDERFULLCONTENT):
#   - 不把窗口提到前台, 不抢焦点, 也不动真实光标;
#   - 截的是窗口自己的 DC, 别的窗口压在上面也不会串进来。
# 演示程序通过命令行进入"脚本模式"(见 examples/im_fluent_demo/main.cpp), 鼠标事件是注入给
# ImGui 的, 不用 SetCursorPos/mouse_event —— 那套是全局输入, 会误点到用户自己的窗口。

Add-Type -AssemblyName System.Drawing

if (-not ('FluentVisualWin32' -as [type])) {
    Add-Type @"
using System;
using System.Runtime.InteropServices;
public static class FluentVisualWin32 {
  [StructLayout(LayoutKind.Sequential)] public struct RECT { public int Left; public int Top; public int Right; public int Bottom; }
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr hWnd, out RECT rect);
  [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr hWnd, IntPtr hdc, uint flags);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr hWnd);
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
}
"@
}

if (-not ('FluentVisualDiff' -as [type])) {
    # 编译这段 C# 要显式引用 System.Drawing(只 Add-Type -AssemblyName 是给运行时的)
    Add-Type -ReferencedAssemblies System.Drawing.dll @"
using System;
using System.Drawing;
using System.Drawing.Imaging;
using System.Runtime.InteropServices;

public static class FluentVisualDiff {
  // 返回 { 参与比较的像素数, 判定为不同的像素数 }; 尺寸不一致返回 {-1, -1}
  // outDiff 非空时: 复制 a 的画面, 把不同的像素涂成品红
  public static long[] Compare(Bitmap a, Bitmap b, int tolerance, Bitmap outDiff) {
    if (a.Width != b.Width || a.Height != b.Height)
      return new long[] { -1, -1 };

    int w = a.Width, h = a.Height;
    Rectangle rc = new Rectangle(0, 0, w, h);
    BitmapData da = a.LockBits(rc, ImageLockMode.ReadOnly, PixelFormat.Format32bppArgb);
    BitmapData db = b.LockBits(rc, ImageLockMode.ReadOnly, PixelFormat.Format32bppArgb);
    byte[] pa = new byte[da.Stride * h];
    byte[] pb = new byte[db.Stride * h];
    Marshal.Copy(da.Scan0, pa, 0, pa.Length);
    Marshal.Copy(db.Scan0, pb, 0, pb.Length);
    a.UnlockBits(da);
    b.UnlockBits(db);

    long total = (long)w * h, different = 0;
    int stride = da.Stride;
    byte[] pd = outDiff != null ? pa : null;

    for (int y = 0; y < h; y++) {
      int row = y * stride;
      for (int x = 0; x < w; x++) {
        int i = row + x * 4;
        bool same = Math.Abs(pa[i] - pb[i]) <= tolerance
                 && Math.Abs(pa[i + 1] - pb[i + 1]) <= tolerance
                 && Math.Abs(pa[i + 2] - pb[i + 2]) <= tolerance;
        if (!same) {
          different++;
          if (pd != null) { pd[i] = 255; pd[i + 1] = 0; pd[i + 2] = 255; pd[i + 3] = 255; }
        }
      }
    }

    if (outDiff != null) {
      BitmapData dd = outDiff.LockBits(rc, ImageLockMode.WriteOnly, PixelFormat.Format32bppArgb);
      Marshal.Copy(pd, 0, dd.Scan0, pd.Length);
      outDiff.UnlockBits(dd);
    }
    return new long[] { total, different };
  }
}
"@
}

# 读 PNG -> 32bpp 位图。自己拷一份是因为 System.Drawing 会锁住源文件, 且原图可能是 24bpp。
function New-BitmapFromPng([string]$path) {
    if (-not (Test-Path $path)) { throw "文件不存在: $path" }
    $fs = [System.IO.File]::Open((Resolve-Path $path).Path, 'Open', 'Read', 'None')
    try {
        $tmp = New-Object System.Drawing.Bitmap $fs
        $copy = New-Object System.Drawing.Bitmap $tmp.Width, $tmp.Height, ([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
        $g = [System.Drawing.Graphics]::FromImage($copy)
        $g.DrawImage($tmp, 0, 0, $tmp.Width, $tmp.Height)
        $g.Dispose(); $tmp.Dispose()
        return $copy
    } finally { $fs.Dispose() }
}

# 比对两张图; $DiffPath 非空时额外写一张差异标注图
function Compare-Visuals {
    param(
        [Parameter(Mandatory)][string]$A,
        [Parameter(Mandatory)][string]$B,
        [int]$ChannelTolerance = 8,
        [string]$DiffPath = ""
    )
    $bmpA = New-BitmapFromPng $A
    $bmpB = New-BitmapFromPng $B
    $bmpDiff = $null
    try {
        if ($DiffPath) {
            $dir = Split-Path -Parent $DiffPath
            if ($dir -and -not (Test-Path $dir)) { New-Item -ItemType Directory -Force -Path $dir | Out-Null }
            $bmpDiff = New-Object System.Drawing.Bitmap $bmpA.Width, $bmpA.Height, ([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
        }
        $r = [FluentVisualDiff]::Compare($bmpA, $bmpB, $ChannelTolerance, $bmpDiff)
    }
    finally {
        $bmpA.Dispose(); $bmpB.Dispose()
    }
    if ($r[0] -lt 0) {
        if ($bmpDiff) { $bmpDiff.Dispose() }
        return @{ Ok = $false; Reason = "尺寸不一致"; Total = 0; Different = 0; Percent = 0.0 }
    }
    if ($DiffPath -and $bmpDiff) {
        $bmpDiff.Save($DiffPath, [System.Drawing.Imaging.ImageFormat]::Png)
        $bmpDiff.Dispose()
    }
    return @{ Ok = $true; Reason = ""; Total = $r[0]; Different = $r[1];
              Percent = $(if ($r[0] -gt 0) { 100.0 * $r[1] / $r[0] } else { 0.0 }) }
}

$script:VisualDpiAware = $false

# 让 PS 进程也按物理像素工作, 否则高 DPI 下 GetWindowRect 拿到的是虚拟化的尺寸
function Enable-DpiAwareness {
    if (-not $script:VisualDpiAware) {
        [void][FluentVisualWin32]::SetProcessDPIAware()
        $script:VisualDpiAware = $true
    }
}

# 找演示程序: 显式给的就用, 否则在常见构建目录里找第一个匹配的工程
function Resolve-DemoExe([string]$explicit) {
    if ($explicit) {
        if (-not (Test-Path $explicit)) { throw "找不到可执行文件: $explicit" }
        return (Resolve-Path $explicit).Path
    }
    # tools/ 在本仓库根目录下, 工程根目录是它的上一级
    $root = Split-Path -Parent $PSScriptRoot
    $candidates = @(
        "$root/build/win/im_fluent_demo/im_fluent_demo.exe",
        "$root/build/win/im_fluent_demo/Release/im_fluent_demo.exe",
        "$root/build/im_fluent_demo/im_fluent_demo.exe",
        "$root/build/im_fluent_demo/Release/im_fluent_demo.exe",
        "$root/build/fluent-mingw/im_fluent_demo/im_fluent_demo.exe",
        "$root/build/fluent-mingw-dbg/im_fluent_demo/im_fluent_demo.exe",
        "$root/build_msvc/Release/im_fluent_demo.exe",
        "$root/build/Release/im_fluent_demo.exe"
    )
    foreach ($c in $candidates) { if (Test-Path $c) { return (Resolve-Path $c).Path } }
    # VS 生成器是多配置的, 产物在 <配置>/ 子目录里; 上面的固定路径没命中就递归搜一遍
    $hit = Get-ChildItem -Path "$root/build" -Filter im_fluent_demo.exe -Recurse -ErrorAction SilentlyContinue |
           Sort-Object FullName | Select-Object -First 1
    if ($hit) { return $hit.FullName }
    throw "没有编出 im_fluent_demo.exe, 先用 -ExePath 指路径(构建方法见 docs/zh-CN/demo.md)"
}

# 抓一张窗口截图; 返回实际尺寸, 尺寸和请求不一致时会警告
function Save-WindowPng($hwnd, [string]$path, [int]$expectW, [int]$expectH) {
    $rect = New-Object FluentVisualWin32+RECT
    [void][FluentVisualWin32]::GetWindowRect($hwnd, [ref]$rect)
    $w = $rect.Right - $rect.Left
    $h = $rect.Bottom - $rect.Top
    if ($w -le 1 -or $h -le 1) { throw "窗口尺寸异常: ${w}x${h}" }
    if ($expectW -and ($w -ne $expectW -or $h -ne $expectH)) {
        Write-Warning "截图尺寸 ${w}x${h}, 期望 ${expectW}x${expectH}"
    }
    $bmp = New-Object System.Drawing.Bitmap $w, $h
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    # 先涂满品红: PrintWindow 万一没画全, 结果一眼就能看出来(而不是悄悄留黑块)
    $g.Clear([System.Drawing.Color]::Magenta)
    $hdc = $g.GetHdc()
    $ok = [FluentVisualWin32]::PrintWindow($hwnd, $hdc, 2)  # 2 = PW_RENDERFULLCONTENT
    $g.ReleaseHdc($hdc)
    $g.Dispose()
    if (-not $ok) { $bmp.Dispose(); throw "PrintWindow 失败" }
    $bmp.Save($path, [System.Drawing.Imaging.ImageFormat]::Png)
    $bmp.Dispose()
    return "${w}x${h}"
}

# 跑一个演示程序用例: 启动 -> 等窗口 -> 抓图 -> 等它自己退出
#   $CaseArgs: 演示程序的命令行参数(不含公共部分)
#   $OutPng  : 输出路径
#   $HoldMs  : 窗口出现后到抓图之间的等待(要够动画收敛)
# 返回 @{ Png; ExitCode; Size }
function New-DemoArgList {
    param([string[]]$CaseArgs, [int]$Width, [int]$Height, [int]$HoldMs)
    # --exit-after 让进程自己收尾, 万一脚本被中断也不会留下孤儿窗口; 给抓图留两倍余量
    $hold_s = [math]::Round(($HoldMs * 2.0) / 1000.0, 1)
    $common = @("--size=${Width}x${Height}", "--pos=40,40", "--no-ini", "--frozen", "--exit-after=$hold_s")
    return , ($common + $CaseArgs)
}

function Invoke-DemoCapture {
    param(
        [Parameter(Mandatory)][string]$Exe,
        [Parameter(Mandatory)][string[]]$CaseArgs,
        [Parameter(Mandatory)][string]$OutPng,
        [int]$Width = 1100,
        [int]$Height = 760,
        [int]$HoldMs = 1500,
        [int]$WaitMs = 8000
    )
    Enable-DpiAwareness
    $argv = New-DemoArgList -CaseArgs $CaseArgs -Width $Width -Height $Height -HoldMs $HoldMs

    $p = Start-Process -FilePath $Exe -ArgumentList $argv -PassThru
    try {
        $deadline = (Get-Date).AddMilliseconds($WaitMs)
        $hwnd = [IntPtr]::Zero
        while ((Get-Date) -lt $deadline) {
            Start-Sleep -Milliseconds 60
            $p.Refresh()
            if ($p.HasExited) { break }
            if ($p.MainWindowHandle -ne [IntPtr]::Zero) { $hwnd = $p.MainWindowHandle; break }
        }
        if ($hwnd -eq [IntPtr]::Zero) {
            $p.WaitForExit(3000) | Out-Null
            throw "窗口没出现, 进程提前退出(退出码 $($p.ExitCode))"
        }

        Start-Sleep -Milliseconds $HoldMs
        $size = Save-WindowPng $hwnd $OutPng $Width $Height

        if (-not $p.WaitForExit([int]($WaitMs * 2))) { throw "进程没有按 --exit-after 退出" }
        return @{ Png = $OutPng; ExitCode = $p.ExitCode; Size = $size }
    }
    finally {
        $p.Refresh()
        if ($p -and -not $p.HasExited) { Stop-Process -Id $p.Id -Force }  # 只收拾自己生的进程
        $p.Dispose()
    }
}

# 只跑不看图(用于"这个控件应当找不到"这类按退出码判断的用例)
function Invoke-DemoRun {
    param(
        [Parameter(Mandatory)][string]$Exe,
        [Parameter(Mandatory)][string[]]$CaseArgs,
        [int]$Width = 1100,
        [int]$Height = 760,
        [int]$HoldMs = 1500,
        [int]$TimeoutMs = 20000
    )
    $argv = New-DemoArgList -CaseArgs $CaseArgs -Width $Width -Height $Height -HoldMs $HoldMs
    $p = Start-Process -FilePath $Exe -ArgumentList $argv -PassThru
    try {
        if (-not $p.WaitForExit($TimeoutMs)) { throw "进程 $([int]($TimeoutMs/1000)) 秒还没退" }
        return $p.ExitCode
    }
    finally {
        $p.Refresh()
        if ($p -and -not $p.HasExited) { Stop-Process -Id $p.Id -Force }
        $p.Dispose()
    }
}
