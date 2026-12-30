# main.cpp 负责人的自测脚本：通过标准输入驱动 btopo.exe，检查菜单交互输出。
# 运行（在仓库根目录执行）：
#   powershell -NoProfile -ExecutionPolicy Bypass -File tests/test_main.ps1

$ErrorActionPreference = 'Stop'

$testDir = $PSScriptRoot
$root = Split-Path -Parent $testDir
$exe = Join-Path $root 'B\btopo.exe'

if (-not (Test-Path -LiteralPath $exe)) {
    Write-Error "找不到 $exe，请先在 B 目录编译 btopo.exe。"
    exit 1
}

$script:Passed = 0
$script:Failed = 0

$plainDot = Join-Path $testDir '_tmp_main_plain.dot'
$analysisDot = Join-Path $testDir '_tmp_main_analysis.dot'
$mainTestData = Join-Path $testDir '_tmp_main_input_graph.txt'
$extraEdgeFile = Join-Path $testDir '_tmp_main_extra_edges.txt'
$chineseInput = Join-Path $testDir '_tmp_main_测试图.txt'
$chineseOutput = Join-Path $testDir '_tmp_main_测试导出.dot'
$chineseAnalysisOutput = Join-Path $testDir '_tmp_main_测试分析导出.dot'

function Assert-Contains {
    param([string]$Text, [string]$Needle, [string]$Name)
    if ($null -eq $Text) { $Text = '' }
    if ($Text.IndexOf($Needle, [System.StringComparison]::Ordinal) -ge 0) {
        $script:Passed++
    } else {
        $script:Failed++
        Write-Host "[FAIL] $Name (missing: '$Needle')" -ForegroundColor Red
    }
}

function Assert-Equal {
    param([object]$Actual, [object]$Expected, [string]$Name)
    if ($Actual -eq $Expected) {
        $script:Passed++
    } else {
        $script:Failed++
        Write-Host "[FAIL] $Name (actual: '$Actual', expected: '$Expected')" -ForegroundColor Red
    }
}

function Invoke-Btopo {
    param([string]$InputText)

    $psi = New-Object System.Diagnostics.ProcessStartInfo
    $psi.FileName = $exe
    $psi.WorkingDirectory = $root
    $psi.UseShellExecute = $false
    $psi.CreateNoWindow = $true
    $psi.RedirectStandardInput = $true
    $psi.RedirectStandardOutput = $true
    $psi.RedirectStandardError = $true
    $psi.StandardOutputEncoding = [System.Text.Encoding]::UTF8
    $psi.StandardErrorEncoding = [System.Text.Encoding]::UTF8

    $p = New-Object System.Diagnostics.Process
    $p.StartInfo = $psi
    [void]$p.Start()
    # Windows PowerShell 5.1 的 StandardInput 默认按控制台编码写，中文路径会乱码；
    # 直接向 BaseStream 写 UTF-8 字节，保证子进程收到原始 UTF-8 输入。
    $payload = [System.Text.Encoding]::UTF8.GetBytes($InputText)
    $p.StandardInput.BaseStream.Write($payload, 0, $payload.Length)
    $p.StandardInput.BaseStream.Flush()
    $p.StandardInput.Close()
    $out = $p.StandardOutput.ReadToEnd()
    $err = $p.StandardError.ReadToEnd()
    $p.WaitForExit()
    $code = $p.ExitCode
    $p.Dispose()

    return New-Object psobject -Property @{ Text = $out; ErrorText = $err; Code = $code }
}

function Run-Session {
    param([string[]]$Lines)
    return Invoke-Btopo (($Lines -join "`r`n") + "`r`n")
}

function Cleanup {
    foreach ($path in @($plainDot, $analysisDot, $mainTestData, $extraEdgeFile, $chineseInput, $chineseOutput, $chineseAnalysisOutput)) {
        if (Test-Path -LiteralPath $path) {
            Remove-Item -LiteralPath $path -Force -ErrorAction SilentlyContinue
        }
    }
}

Cleanup

try {
    Write-Host '[main] menu and exit'
    $r = Run-Session @('0')
    Assert-Equal $r.Code 0 'exit code for 0'
    Assert-Contains $r.Text '1. 从控制台输入图' 'menu item 1'
    Assert-Contains $r.Text '7. 字典序最小拓扑排序' 'menu item 7'
    Assert-Contains $r.Text '9. 校验给定序列是否为拓扑序列' 'menu item 9'
    Assert-Contains $r.Text '10. 查找并输出一个环' 'menu item 10'
    Assert-Contains $r.Text '11. 展示图本身（导出dot文件）' 'menu item 11'
    Assert-Contains $r.Text '12. 展示分析过后的图（导出dot文件）' 'menu item 12'
    Assert-Contains $r.Text '程序已退出' 'exit message'

    Write-Host '[main] complete DAG workflow'
    $dagLines = @(
        '1', '6 6',
        '0 1', '0 2', '1 3', '2 3', '3 4', '4 5',
        '4', '5', '6', '7', '8', '9', '0 1 2 3 4 5',
        '10', '11', $plainDot, '12', $analysisDot, '0'
    )
    $r = Run-Session $dagLines
    Assert-Equal $r.Code 0 'DAG session exit code'
    Assert-Contains $r.Text 'list = [1, 2, 3, 3, 4, 5]' 'menu 4 list'
    Assert-Contains $r.Text 'h = [0, 2, 3, 4, 5, 6, 6]' 'menu 4 h'
    Assert-Contains $r.Text '拓扑序列: 0 2 1 3 4 5' 'menu 5 stack topo order'
    Assert-Contains $r.Text '拓扑排序结果不唯一' 'menu 6 uniqueness'
    Assert-Contains $r.Text '字典序最小拓扑序列: 0 1 2 3 4 5' 'menu 7 lexicographic topo'
    Assert-Contains $r.Text '共有 2 种拓扑序列' 'menu 8 all topological orders'
    Assert-Contains $r.Text '该序列是拓扑序列' 'menu 9 valid sequence'
    Assert-Contains $r.Text '图中无环' 'menu 10 no cycle'
    Assert-Contains $r.Text '普通 DOT 文件已保存' 'menu 11 save plain dot'
    Assert-Contains $r.Text '带分析结果的 DOT 文件已保存' 'menu 12 save analysis dot'
    if (-not (Test-Path -LiteralPath $plainDot)) {
        $script:Failed++
        Write-Host '[FAIL] plain DOT file not created' -ForegroundColor Red
    } else {
        $text = [System.IO.File]::ReadAllText($plainDot, [System.Text.Encoding]::UTF8)
        Assert-Contains $text 'digraph G' 'plain DOT begins with digraph'
        Assert-Contains $text '0 -> 1;' 'plain DOT contains edge 0 -> 1'
    }
    if (-not (Test-Path -LiteralPath $analysisDot)) {
        $script:Failed++
        Write-Host '[FAIL] analysis DOT file not created' -ForegroundColor Red
    } else {
        $text = [System.IO.File]::ReadAllText($analysisDot, [System.Text.Encoding]::UTF8)
        Assert-Contains $text '拓扑排序分析' 'analysis DOT title'
        Assert-Contains $text '拓扑序列不唯一' 'analysis DOT uniqueness text'
        Assert-Contains $text '字典序最小拓扑序列: 0 1 2 3 4 5' 'analysis DOT sequence'
    }

    Write-Host '[main] invalid topological sequences and reasons'
    $invalidLines = @(
        '1', '6 6',
        '0 1', '0 2', '1 3', '2 3', '3 4', '4 5',
        '9', '0 2 3 1 4 5',
        '9', '0 1 1 3 4 5',
        '9', '0 1 2 3 4 9',
        '9', '0 1 2',
        '9', '0 1 x 3 4 5',
        '0'
    )
    $r = Run-Session $invalidLines
    Assert-Equal $r.Code 0 'invalid-sequence session exit code'
    Assert-Contains $r.Text '边 1 -> 3 不满足先后顺序' 'violated edge reason'
    Assert-Contains $r.Text '顶点 1 重复出现' 'duplicate vertex reason'
    Assert-Contains $r.Text '顶点编号 9 越界' 'out-of-range vertex reason'
    Assert-Contains $r.Text '序列长度应为 6，但输入了 3 个顶点' 'sequence length reason'
    Assert-Contains $r.Text '输入格式错误' 'non-integer sequence reason'

    Write-Host '[main] cycle workflow'
    $cycleLines = @(
        '1', '3 3', '0 1', '1 2', '2 0',
        '5', '7', '8', '9', '0 1 2', '10', '0'
    )
    $r = Run-Session $cycleLines
    Assert-Equal $r.Code 0 'cycle session exit code'
    Assert-Contains $r.Text '图中存在环，不存在拓扑序列' 'cycle topo failure'
    Assert-Contains $r.Text '该序列不是拓扑序列' 'cycle sequence validation fails'
    Assert-Contains $r.Text '图中存在环，不存在拓扑序列' 'cycle validation reason'
    Assert-Contains $r.Text '找到一个环: 0 -> 1 -> 2 -> 0' 'menu 10 cycle output'

    Write-Host '[main] edgeless graph and m=0 input'
    $r = Run-Session @('1', '3 0', '5', '8', '0')
    Assert-Equal $r.Code 0 'edgeless session exit code'
    Assert-Contains $r.Text '共有 6 种拓扑序列' 'edgeless graph has 6 orders'

    Write-Host '[main] random DAG and file input'
    $r = Run-Session @('3', '5 8 1', '5', '0')
    Assert-Equal $r.Code 0 'random DAG session exit code'
    Assert-Contains $r.Text '拓扑序列:' 'random DAG topological order printed'

    $tmpInputText = "4 4`r`n0 1`r`n0 2`r`n2 1`r`n1 3`r`n"
    [System.IO.File]::WriteAllText($mainTestData, $tmpInputText, (New-Object System.Text.ASCIIEncoding))
    $r = Run-Session @('2', $mainTestData, '5', '0')
    Assert-Equal $r.Code 0 'file input session exit code'
    Assert-Contains $r.Text '拓扑序列: 0 2 1 3' 'file input topological order'

    Write-Host '[main] malformed graph input recovery and strict validation'
    $r = Run-Session @('1', '2 1', '0 1', '1', '2 2', '0 9', '0', '5', '0')
    Assert-Equal $r.Code 0 'bad-edge block session exit code'
    Assert-Contains $r.Text '第 2 行顶点编号越界:0 9' 'bad edge reports its line number'
    Assert-Contains $r.Text '拓扑序列: 0 1' 'previous valid graph is preserved after bad input block'

    $r = Run-Session @('1', '2 1', '0 1.5', '5', '0')
    Assert-Equal $r.Code 0 'decimal-edge session exit code'
    Assert-Contains $r.Text '第 2 行必须是两个整数 u v' 'decimal token rejected as invalid line'

    [System.IO.File]::WriteAllText($extraEdgeFile, "2 1`r`n0 1`r`n0 1`r`n", (New-Object System.Text.ASCIIEncoding))
    $r = Run-Session @('2', $extraEdgeFile, '0')
    Assert-Equal $r.Code 0 'extra-edge-file session exit code'
    Assert-Contains $r.Text '第 3 行：发现声明边数以外的数据' 'extra file edge line rejected'

    [System.IO.File]::WriteAllText($chineseInput, "3 2`r`n0 1`r`n1 2`r`n", (New-Object System.Text.UTF8Encoding($true)))
    $r = Run-Session @('2', $chineseInput, '5', '11', $chineseOutput, '12', $chineseAnalysisOutput, '0')
    Assert-Equal $r.Code 0 'Chinese-path session exit code'
    Assert-Contains $r.Text '拓扑序列: 0 1 2' 'Chinese input path and BOM work'
    Assert-Contains $r.Text '普通 DOT 文件已保存' 'Chinese output path for plain DOT'
    Assert-Contains $r.Text '带分析结果的 DOT 文件已保存' 'Chinese output path for analysis DOT'
    if (-not (Test-Path -LiteralPath $chineseOutput)) {
        $script:Failed++
        Write-Host '[FAIL] Chinese plain DOT output file not created' -ForegroundColor Red
    } else { $script:Passed++ }
    if (-not (Test-Path -LiteralPath $chineseAnalysisOutput)) {
        $script:Failed++
        Write-Host '[FAIL] Chinese analysis DOT output file not created' -ForegroundColor Red
    } else { $script:Passed++ }

    Write-Host '[main] menu error recovery'
    $r = Run-Session @('4', 'abc', '99', '0')
    Assert-Equal $r.Code 0 'invalid-menu session exit code'
    Assert-Contains $r.Text '当前还没有图' 'no graph prompt'
    Assert-Contains $r.Text '无效的菜单编号' 'non-integer menu prompt'
    Assert-Contains $r.Text '没有这个菜单编号' 'unknown menu number prompt'
}
finally {
    Cleanup
}

Write-Host ''
Write-Host ("main integration checks: {0}, failed: {1}" -f $script:Passed, $script:Failed)
if ($script:Failed -ne 0) {
    Write-Host 'MAIN INTEGRATION TESTS FAILED' -ForegroundColor Red
    exit 1
}
Write-Host 'MAIN INTEGRATION TESTS PASSED'
exit 0
