# Feature test on this PC, then a code and picture review by Gemini 4 Neon through the Antigravity CLI (agy).
# Nothing here moves your mouse, changes settings or edits files outside the "results" folder.
param([string]$Vigil = "", [string]$Model = "gemini-4-neon-high", [string]$Agy = "agy", [switch]$SkipReview)
$ErrorActionPreference = "Continue"
$here = Split-Path -Parent $MyInvocation.MyCommand.Path; $root = Split-Path -Parent $here; $out = Join-Path $here "results"
New-Item -ItemType Directory -Force $out | Out-Null
if (-not $Vigil) { $Vigil = Join-Path $root "Vigil.exe" }
if (-not (Test-Path $Vigil)) { Write-Host "Vigil.exe should be in $root"; exit 1 }
$log = Join-Path $env:LOCALAPPDATA "Vigil\vigil.log"; $rows = @()

$toPng = 'param($a, $b) Add-Type -AssemblyName System.Drawing; $im = [System.Drawing.Image]::FromFile($a); try { $im.Save($b, [System.Drawing.Imaging.ImageFormat]::Png) } finally { $im.Dispose() }'

# ---- 1. features: each one opens a small test window for a few seconds, saves a picture and its log
$tests = @(
  @("iris-natural",   '{"form":1,"gfx":4}',                                          "Iris, natural pattern, round pupil, green"),
  @("iris-heart",     '{"form":1,"iris_style":1,"iris_pupil":4,"theme":4,"gfx":4}',   "Iris, crystal pattern, heart pupil, pink"),
  @("dial",           '{"form":2,"theme":1,"gfx":4}',                                "A clock dial in orange that shows the real time"),
  @("circuit-radar",  '{"form":3,"chip_style":2,"theme":3,"gfx":4}',                  "Circuit eye, radar style, blue"),
  @("galaxy-ring",    '{"form":4,"gal_style":2,"theme":2,"gfx":4}',                   "Galaxy eye, ring style, violet"),
  @("hole",           '{"form":5,"gfx":4}',                                          "Event horizon: black hole with a bright disc"),
  @("look-braille",   '{"form":1,"look":3,"gfx":4}',                                 "Drawn with fine braille dots"),
  @("look-crt",       '{"form":1,"look":1,"gfx":4}',                                 "Old terminal look: scan lines and a curved screen"),
  @("look-thermal",   '{"form":1,"look":8,"gfx":4}',                                 "Thermal camera colours"),
  @("look-blueprint", '{"form":1,"look":10,"gfx":4}',                                "White on blue with a grid"),
  @("own-words",      '{"form":1,"chars":5,"own_chars":"HELLO ","gfx":4}',            "Drawn with the word HELLO repeated"),
  @("quality-low",    '{"form":1,"gfx":1}',                                          "Low quality: fewer characters, no glow, still clearly an eye"),
  @("limit-60",       '{"form":1,"gfx":4,"fps":1}',                                  "Frame rate held at 60"),
  @("match-display",  '{"form":1,"gfx":4,"fps":7}',                                  "Frame rate matches the display"),
  @("odd-settings",   '{"density":0,"scale":0,"form":77,"theme":"red","app":5}',      "Nonsense settings: must still draw an eye, never crash"),
  @("driver-reset",   '{"form":4,"gfx":4,"app":{"test_reset":1}}',                    "Graphics restarted half way: must come back and draw")
)
$n = 0
foreach ($t in $tests) {
  $n++; Write-Host ("[{0}/{1}] {2}" -f $n, $tests.Count, $t[0]); $set = Join-Path $out ($t[0] + ".json"); $bmp = Join-Path $out ($t[0] + ".bmp"); $png = Join-Path $out ($t[0] + ".png")
  Remove-Item -ErrorAction SilentlyContinue $bmp, $png, $log; $p = $null; $done = $false  # nothing left over from the last test
  [IO.File]::WriteAllText($set, $t[1])
  $p = Start-Process -FilePath $Vigil -PassThru -ArgumentList @("--test-mode", "--windowed=1280x720", "--seconds=5", ('--snapshot="{0}"' -f $bmp), "--quit-after", ('--settings="{0}"' -f $set))
  if ($p) { $null = $p.Handle; $done = $p.WaitForExit(30000); if (-not $done) { $p.Kill() } }
  $text = if (Test-Path $log) { Get-Content $log -Raw } else { "" }; [IO.File]::WriteAllText((Join-Path $out ($t[0] + ".log")), "$text")
  try { & ([scriptblock]::Create($toPng)) $bmp $png; if (Test-Path $png) { Remove-Item $bmp } } catch { }  # without it, the .bmp is used instead
  $pic = if (Test-Path $png) { $t[0] + ".png" } elseif (Test-Path $bmp) { $t[0] + ".bmp" } else { "none" }
  $fps = [regex]::Matches("$text", "([\d.]+) fps, (\d+x\d+)"); $last = if ($fps.Count) { $fps[$fps.Count - 1].Value } else { "none" }
  $exit = if (-not $p) { "did not start" } elseif ($done) { $p.ExitCode } else { "hung" }
  $rows += [pscustomobject]@{ test = $t[0]; expected = $t[2]; exit = $exit; picture = $pic; speed = $last; ok = ($done -and $p.ExitCode -eq 0 -and $pic -ne "none") }
}
$table = "| Test | Expected | Exit | Picture | Last speed | Ran |`n|---|---|---|---|---|---|`n" + (($rows | ForEach-Object { "| $($_.test) | $($_.expected) | $($_.exit) | $($_.picture) | $($_.speed) | $(if ($_.ok) { 'yes' } else { 'NO' }) |" }) -join "`n")
$card = [regex]::Match((Get-Content (Join-Path $out "iris-natural.log") -Raw), "graphics: (.+)").Groups[1].Value
[IO.File]::WriteAllText((Join-Path $out "features.md"), "Graphics: $card`n`n$table`n"); $rows | Format-Table test, exit, speed, ok -AutoSize | Out-Host

# ---- 2. Gemini 4 Neon: three code reviews and one look at the pictures.
$report = "# Vigil: Neon report`n`nModel: $Model`n`n## Feature runs on this PC`n`nGraphics: $card`n`n$table`n"
if (-not $SkipReview) {
  if (-not (Get-Command $Agy -ErrorAction SilentlyContinue)) { Write-Host "The Antigravity CLI (agy) isn't installed or isn't on PATH. Feature results are in $out"; $report += "`nNeon did not run: agy not found.`n" }
  else {
    try { [Console]::OutputEncoding = [Text.Encoding]::UTF8 } catch { }
    # Neon works in a throwaway copy, with every command kept in agy's sandbox, so it can't touch the real files.
    # Not "--mode plan": without a person at the keyboard, that mode can't look for files.
    $copy = Join-Path ([IO.Path]::GetTempPath()) ("vigil-neon-" + [guid]::NewGuid().ToString("N").Substring(0, 8)); New-Item -ItemType Directory $copy | Out-Null
    foreach ($name in @("src", "assets", "tests", "gl", "android", "README.md", "ui.src.html", "ui_build.py")) { $from = Join-Path $root $name; if (Test-Path $from) { Copy-Item -Recurse $from $copy } }
    $phone = Join-Path (Split-Path -Parent $root) "android"; if (-not (Test-Path (Join-Path $copy "android")) -and (Test-Path $phone)) { Copy-Item -Recurse $phone $copy }
    New-Item -ItemType Directory (Join-Path $copy "neon") | Out-Null; Copy-Item (Join-Path $here "*.md") (Join-Path $copy "neon") -Exclude "neon-report.md"; Copy-Item -Recurse $out (Join-Path $copy "neon")
    $rules = Join-Path $copy "agy-settings.json"; [IO.File]::WriteAllText($rules, '{"agentMode": "", "toolPermission": "proceed-in-sandbox"}')
    Push-Location $copy
    foreach ($job in @(@("Windows code", "1-windows"), @("Drawing engine and shaders", "2-engine"), @("Settings window and phone app", "3-ui-android"), @("Feature pictures", "4-features"))) {
      Write-Host "Neon: $($job[0]) (this can take a while)"; $err = Join-Path $out "agy-errors.txt"; $result = Join-Path $copy "RESULT-$($job[1]).md"
      $ask = "Read neon/$($job[1]).md and do exactly what it says. Write your answer to RESULT-$($job[1]).md, first as a stub and then filled in as you go. Change no other file."
      $said = (& $Agy --sandbox --mode accept-edits --settings $rules --model $Model --print-timeout 45m --print $ask 2>$err | Out-String).Trim(); $code = $LASTEXITCODE
      $answer = if (Test-Path $result) { [IO.File]::ReadAllText($result).Trim() } else { $said }
      if (-not $answer) { $answer = "No answer (exit $code). " + (Get-Content $err -Raw -ErrorAction SilentlyContinue) }
      $report += "`n## $($job[0])`n`n$answer`n"
    }
    Pop-Location
  }
}
$file = Join-Path $here "neon-report.md"; [IO.File]::WriteAllText($file, $report); Write-Host "`nDone. Send this file back to Claude: $file"
