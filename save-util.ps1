$ErrorActionPreference = 'Stop'

Push-Location -LiteralPath $PSScriptRoot
try {
    $sources = @(
        '.\src\main.cpp'
        '.\src\commands.cpp'
        '.\src\obsidian.cpp'
        '.\src\problem_reference.cpp'
        '.\src\review.cpp'
    )

    & g++ -std=c++17 -Wall -Wextra -Wpedantic $sources -o '.\cprog.exe'
    if ($LASTEXITCODE -ne 0) {
        throw "cprog build failed with exit code $LASTEXITCODE. The installed executable was not changed."
    }

    if (-not (Test-Path -LiteralPath '.\cprog.exe' -PathType Leaf)) {
        throw 'The compiler reported success but cprog.exe was not created.'
    }

    & '.\moveToPath.ps1'
    Write-Host 'cprog built and deployed successfully.'
}
finally {
    Pop-Location
}
