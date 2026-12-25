# Runs the tests on Windows, after CMake has built them with -DVOCULATOR_TESTS=ON:
#   cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DVOCULATOR_TESTS=ON
#   cmake --build build --config Release --parallel --target Voculator_VST3 VoculatorTests VoculatorHostTest VoculatorSoundTests
#   powershell -ExecutionPolicy Bypass -File Tests\run_tests.ps1
# There is no recorded speech here, so the tests that need it (clicks underneath words, Ask on several voices, most of the whisper
# test) run on a Mac only. The others use made-up speech from make_voice.
param ([string] $Build = "build", [string] $Results = "$Build/results")
$ErrorActionPreference = "Stop"
$Build = (Resolve-Path $Build).Path; New-Item -ItemType Directory -Force $Results | Out-Null; $Results = (Resolve-Path $Results).Path
$sound = "$Build/sound-tests/Release"; $plugin = "$Build/Voculator_artefacts/Release/VST3/VOCULATOR.vst3"
$whole = "$Build/VoculatorTests_artefacts/Release/VoculatorTests.exe"; $hosted = "$Build/VoculatorHostTest_artefacts/Release/VoculatorHostTest.exe"

# Weaknesses that README.md describes, and one that comes from made-up speech. Any other failure is news.
$known = @{
    "structure"  = "and all of them together wait less than 200 ms*"
    "characters" = "speech stays as loud as it was, worst is Behind the wall*"
}
$script:failed = $false
function Test ([string] $name, [string] $exe, [string[]] $with, [int] $minutes = 15)
{
    $out = "$Results/$name.txt"; $clock = [Diagnostics.Stopwatch]::StartNew()
    $quoted = $with | ForEach-Object { '"' + $_ + '"' }
    $p = Start-Process -FilePath $exe -ArgumentList $quoted -WorkingDirectory $Results -NoNewWindow -PassThru -RedirectStandardOutput $out -RedirectStandardError "$out.err"
    $null = $p.Handle                                                      # without this the exit code is lost
    if (-not $p.WaitForExit($minutes * 60000)) { $p.Kill(); Write-Host "LOOK  $name`: stopped after $minutes minutes"; $script:failed = $true; return }
    $p.WaitForExit(); $lines = @(Get-Content $out); $last = if ($lines.Count) { $lines[-1] } else { "" }; $new = $false; $fails = @($lines | Where-Object { $_ -clike "FAIL*" })
    foreach ($line in $fails) { $check = $line.Substring(4).Trim(); if ($known.ContainsKey($name) -and $check -like $known[$name]) { Write-Host "KNOWN $name`: $check" } else { Write-Host "LOOK  $name`: $check"; $new = $true } }
    # The last line counts the problems, and so does the exit code (the host test only says yes or no). Anything else is a crash.
    if ($last -notmatch '^\d+ problems$' -or ($fails.Count -eq 0 -and $p.ExitCode -ne 0)) { Write-Host "LOOK  $name`: did not finish, exit code $($p.ExitCode), last line: $last"; $new = $true }
    if ($new) { $script:failed = $true } elseif ($fails.Count -eq 0) { Write-Host ("ok    {0}  ({1:0} s)" -f $name, $clock.Elapsed.TotalSeconds) }
}

Push-Location $Results; & "$sound/make_voice.exe" 48000; $made = $LASTEXITCODE; Pop-Location; if ($made -ne 0) { throw "make_voice failed" }
foreach ($rate in 44100, 48000, 96000) { foreach ($t in "fx_test", "tone_test", "clean_test", "voice_test", "whisper_test") { Test "$t`_$rate" "$sound/$t.exe" @("$rate") } }
Test "voice_bench" "$sound/voice_bench.exe" @("48000")
foreach ($t in "audio", "structure", "midi", "mouse", "keeping") { Test $t $whole @($t) }
Test "characters" $whole @("characters", "speech_48000.wav")
Test "shots" $whole @("shots", "pictures")
Test "host" $hosted @($plugin)
if ($script:failed) { Write-Host "Something needs a look."; exit 1 }
Write-Host "No new problems."; exit 0
