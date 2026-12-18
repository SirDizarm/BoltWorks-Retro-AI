param([string]$ToolchainBin = "", [switch]$Test)
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$work = Join-Path $root 'build'
$out = Join-Path $work 'BWRETRO'
$oldPath = $env:Path
if ($ToolchainBin) { $env:Path = (Resolve-Path -LiteralPath $ToolchainBin).Path + ";" + $oldPath }
New-Item -ItemType Directory -Force -Path $work,$out | Out-Null
Push-Location $work
try {
 if ((& gcc.exe -dumpmachine) -ne 'i686-w64-mingw32') { throw 'Use an i686 MinGW-w64 compiler.' }
 Copy-Item "$root/src/*","$root/models/*.bin" -Destination $work -Force
 & windres.exe retro.rc -O coff -o retro.o
 if ($LASTEXITCODE) {throw 'Resource compilation failed'}
 & gcc.exe -std=gnu11 -O2 -Wall -Wno-unused-function -Wno-unknown-pragmas -march=i586 -mfpmath=387 -mno-sse -mno-sse2 -D_WIN32_WINNT=0x0501 -DWINVER=0x0501 -D__USE_MINGW_ANSI_STDIO=0 -DSOURCE_FNV=3877745094u -DXP_LAB -DUNICODE -D_UNICODE -fno-builtin -static -s -municode -mwindows -ffunction-sections -fdata-sections '-Wl,--gc-sections,--major-os-version,5,--minor-os-version,1,--major-subsystem-version,5,--minor-subsystem-version,1' retro.c win.c scan.c retro.o -lcomdlg32 -lgdi32 -lshell32 -lpsapi -lm -o RETRO.EXE
 if ($LASTEXITCODE) {throw 'Build failed'}
 Copy-Item RETRO.EXE,"$root/START.TXT","$root/NOTICES.md" -Destination $out -Force
 foreach ($dir in 'LICENCES','models/STORY15') {
  $dest=Join-Path $out (Split-Path $dir -Leaf)
  New-Item -Path $dest -ItemType Directory -Force | Out-Null
  Copy-Item "$root/$dir/*" -Destination $dest -Force
 }
 if ($Test) {
  $testdir=Join-Path $work ("test-"+[guid]::NewGuid().ToString("N"))
  Copy-Item -LiteralPath $out -Destination $testdir -Recurse
  foreach ($arg in '--game-test','--check-ui') {
   $p=Start-Process -FilePath "$testdir/RETRO.EXE" -ArgumentList $arg -WindowStyle Hidden -PassThru -Wait
   if($p.ExitCode -ne 0){throw "$arg failed with exit code $($p.ExitCode)"}
  }
  Write-Host "Passed game, prompt edits, both story models and image checks. Results in $testdir"
 }
 Write-Host "Built $out"
} finally {
 Pop-Location
 $env:Path=$oldPath
}
