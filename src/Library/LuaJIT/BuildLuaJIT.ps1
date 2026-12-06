param(
    [Parameter(Mandatory = $true)][string]$BuildRoot,
    [Parameter(Mandatory = $true)][ValidateSet('Debug', 'Release')][string]$Configuration,
    [Parameter(Mandatory = $true)][string]$CompilerEnvironment
)

$ErrorActionPreference = 'Stop'
$luaSourceRoot = [System.IO.Path]::GetFullPath($PSScriptRoot)
$luaOutputRoot = [System.IO.Path]::GetFullPath($BuildRoot)
$luaProjectRoot = [System.IO.Path]::GetFullPath((Join-Path $luaSourceRoot '..\..\ClientDLL'))
$luaExpectedRoot = [System.IO.Path]::GetFullPath((Join-Path $luaProjectRoot ($Configuration + '\LuaJIT')))

if (-not [string]::Equals($luaOutputRoot.TrimEnd('\'), $luaExpectedRoot.TrimEnd('\'), [StringComparison]::OrdinalIgnoreCase))
{
    throw 'LuaJIT output must be the ClientDLL configuration intermediate directory.'
}

if (-not (Test-Path -LiteralPath $CompilerEnvironment -PathType Leaf))
{
    throw 'The selected Visual C++ x86 environment was not found.'
}

[void][System.IO.Directory]::CreateDirectory($luaOutputRoot)

foreach ($luaSubdirectory in @('src', 'dynasm'))
{
    $luaCopyTarget = Join-Path $luaOutputRoot $luaSubdirectory
    [void][System.IO.Directory]::CreateDirectory($luaCopyTarget)
    Copy-Item -Path (Join-Path $luaSourceRoot ($luaSubdirectory + '\*')) -Destination $luaCopyTarget -Recurse -Force
}

Copy-Item -LiteralPath (Join-Path $luaSourceRoot '.relver') -Destination (Join-Path $luaOutputRoot '.relver') -Force

# Both DLL configurations use the main's release CRT/STL ABI. Debug retains symbols.
$luaRuntimeOption = '/MD'
$luaBuildTemplate = [System.IO.File]::ReadAllText((Join-Path $luaSourceRoot 'src\msvcbuild.bat'))
$luaBuildTemplate = $luaBuildTemplate.Replace("`r`n", "`n").Replace("`n", "`r`n")
$luaBuildTemplate = $luaBuildTemplate.Replace('@set LJCOMPILE=cl /nologo', ('@set LJCOMPILE=cl ' + $luaRuntimeOption + ' /nologo'))
$luaBuildTemplate = $luaBuildTemplate.Replace('@set LJCOMPILETARGET=/Zi', '@set LJCOMPILETARGET=/Z7')

if ($Configuration -eq 'Debug')
{
    $luaBuildTemplate = $luaBuildTemplate.Replace(' /c /O2 /W3 ', ' /c /Od /W3 ')
}

# The DLL links LuaJIT as a static library using /MD. Do not build or deploy lua51.dll/luajit.exe.
# Preserve the upstream script in src; only this intermediate copy is adapted.
$luaBuildTemplate = [regex]::Replace($luaBuildTemplate, '(?m)^:MTDLL\r?$', ":MTDLL`r`n@echo === IGC LuaJIT static library complete ===`r`n@exit /b 0")
$luaBuildScript = Join-Path $luaOutputRoot 'src\msvcbuild.bat'
[System.IO.File]::WriteAllText($luaBuildScript, $luaBuildTemplate, [System.Text.Encoding]::ASCII)

$luaLibraryPath = Join-Path $luaOutputRoot 'src\lua51.lib'

if (Test-Path -LiteralPath $luaLibraryPath)
{
    Remove-Item -LiteralPath $luaLibraryPath -Force
}

$luaCommandPath = Join-Path $luaOutputRoot 'BuildRuntime.cmd'
$luaCommand = "@echo off`r`ncall `"$CompilerEnvironment`" >nul`r`nif errorlevel 1 exit /b %errorlevel%`r`ncd /d `"$(Join-Path $luaOutputRoot 'src')`"`r`ncall msvcbuild.bat static`r`n"
[System.IO.File]::WriteAllText($luaCommandPath, $luaCommand, [System.Text.Encoding]::ASCII)

$luaBuildOutput = & $env:ComSpec /d /c ('"' + $luaCommandPath + '"') 2>&1
$luaBuildExitCode = $LASTEXITCODE
$luaBuildOutput | Write-Output

if ($luaBuildExitCode -ne 0 -or -not (Test-Path -LiteralPath $luaLibraryPath -PathType Leaf) -or -not ($luaBuildOutput -match '=== IGC LuaJIT static library complete ==='))
{
    throw 'LuaJIT static library build failed; the DLL must not link an old runtime.'
}
