$ErrorActionPreference = "Stop"

$exe = Join-Path $PSScriptRoot "sed_simplified.exe"

if (-not (Test-Path $exe)) {
    throw "Program not found. Run make first."
}

function Run-Test($name, $content, $arguments, $expected) {
    $path = Join-Path $env:TEMP "sed_test_$([guid]::NewGuid().ToString('N')).txt"

    try {
        [System.IO.File]::WriteAllText(
            $path,
            $content,
            [System.Text.Encoding]::ASCII
        )

        $allArguments = @($path) + $arguments

        $argumentLine = ($allArguments | ForEach-Object {
            '"' + $_ + '"'
        }) -join ' '

        $process = Start-Process `
            -FilePath $exe `
            -ArgumentList $argumentLine `
            -Wait `
            -PassThru `
            -NoNewWindow

        if ($process.ExitCode -ne 0) {
            throw "Program returned an error."
        }
        $actual = [System.IO.File]::ReadAllText($path)
        $actual = $actual -replace "`r`n", "`n"

        if ($actual -cne $expected) {
            throw "Wrong result. Actual: [$actual]"
        }

        Write-Host "[OK] $name" -ForegroundColor Green
    }
    finally {
        if (Test-Path $path) {
            Remove-Item $path
        }
    }
}

Run-Test "Prefix" "Hello!`nSecond line.`n" @("-p", "Test: ") "Test: Hello!`nTest: Second line.`n"

Run-Test "Suffix" "Hello!`nSecond line.`n" @("-s", " END") "Hello! END`nSecond line. END`n"

Run-Test "Replacement" "Hello!`nHello again!`n" @("-r", "Hello", "Hi") "Hi!`nHi again!`n"

Run-Test "Deletion" "Hello!`nThis is a test.`nThird line.`n" @("-d", "test") "Hello!`nThird line.`n"

Run-Test "No matches" "Hello!`nSecond line.`n" @("-r", "Python", "C") "Hello!`nSecond line.`n"

Run-Test "Empty replacement" "Hello!`nHello again!`n" @("-r", "Hello", "") "!`n again!`n"

Run-Test "Empty lines" "First`n`nThird`n" @("-p", "X") "XFirst`nX`nXThird`n"

Run-Test "Final line without newline" "First`nLast" @("-s", "!") "First!`nLast!"

Run-Test "Empty file" "" @("-p", "X") ""

Write-Host "`nAll tests passed!" -ForegroundColor Green