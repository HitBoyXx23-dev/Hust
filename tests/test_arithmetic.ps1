param(
    [string]$Interpreter = (Join-Path $PSScriptRoot '..\bin\HustInterpreter.exe')
)
$ErrorActionPreference = 'Stop'
$Interpreter = (Resolve-Path -LiteralPath $Interpreter).Path
$temp = Join-Path ([System.IO.Path]::GetTempPath()) ('hust-arithmetic-' + [guid]::NewGuid())
New-Item -ItemType Directory -Path $temp | Out-Null

function Test-Expression {
    param([string]$Name, [string]$Expression, [int]$ExpectedExit, [string]$ExpectedLine)
    $source = Join-Path $temp ($Name + '.hs')
    @("fn main()", "    print($Expression)", '    print("AFTER")', 'end') |
        Set-Content -LiteralPath $source -Encoding ascii
    $output = @(& $Interpreter $source)
    $status = $LASTEXITCODE
    if ($status -ne $ExpectedExit) {
        throw "$Name expected exit $ExpectedExit, got $status. Output: $output"
    }
    if ($output -notcontains $ExpectedLine) {
        throw "$Name missing expected line '$ExpectedLine'. Output: $output"
    }
    if (($ExpectedExit -eq 0) -ne ($output -contains 'AFTER')) {
        throw "$Name unexpected execution after arithmetic operation. Output: $output"
    }
    Write-Host "PASS: $Name"
}
try {
    Test-Expression 'division' '21 / 3' 0 '7'
    Test-Expression 'remainder' '22 % 5' 0 '2'
    Test-Expression 'negative-division' '-21 / 3' 0 '-7'
    Test-Expression 'negative-remainder' '-22 % 5' 0 '-2'
    Test-Expression 'zero-division' '21 / 0' 1 'Hust runtime error: division or remainder by zero'
    Test-Expression 'zero-remainder' '21 % 0' 1 'Hust runtime error: division or remainder by zero'
    Test-Expression 'division-overflow' '(-9223372036854775807 - 1) / -1' 1 'Hust runtime error: signed division overflow'
    Test-Expression 'remainder-overflow' '(-9223372036854775807 - 1) % -1' 1 'Hust runtime error: signed division overflow'
} finally {
    Remove-Item -LiteralPath $temp -Recurse -Force
}
