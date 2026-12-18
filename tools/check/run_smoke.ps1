[CmdletBinding()]
param(
    [Parameter(Mandatory)] [string] $Runtime,
    [Parameter(Mandatory)] [string] $Disc,
    [Parameter(Mandatory)] [string] $OutputDirectory,
    [ValidateSet('Arcade', 'Parking', 'ScoreAttack', 'Versus')] [string] $Mode = 'Arcade',
    [ValidateRange(1, 3600)] [int] $TimeoutSeconds = 180,
    [switch] $CaptureAudio
)

$ErrorActionPreference = 'Stop'
$runtimePath = (Resolve-Path -LiteralPath $Runtime).ProviderPath
$discPath = (Resolve-Path -LiteralPath $Disc).ProviderPath
$outputPath = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($OutputDirectory)
if ($outputPath.Contains(',')) { throw 'The capture directory path cannot contain commas.' }
if (Test-Path -LiteralPath $outputPath) { throw "The output directory already exists: $outputPath" }

$start = 'start@120-440/40'
switch ($Mode) {
    Arcade {
        $presses = 'start@120-900/40,a@160-900/40,rt@920+1700'
        $frames = @(480, 720, 1020, 1440, 2400)
    }
    Parking {
        $presses = "$start,down@500,a@575,a@735,a@950,rt@1100+262,lt@1362+225"
        $frames = @(600, 840, 1200, 1430, 1550, 1670)
    }
    ScoreAttack {
        $presses = "$start,down@500-530/30,a@575,a@735,a@950,rt@1120+1600"
        $frames = @(600, 840, 1500, 1950, 2400)
    }
    Versus {
        $presses = "$start,down@500-560/30,a@575,a@740,2:a@740,a@950,2:a@950,rt@1120+1800,2:rt=195@1120+1800,2:stick-x=90@2180+30"
        $frames = @(600, 840, 1480, 2100, 2640)
    }
}

$endPicture = $frames[-1]
$failure = $null
# Quoted as the C runtime reads a command line: backslashes before the closing quote doubled, or
# a folder's path ending in one (D:\disc\) reached the game as D:\disc" and wasn't found.
$info = [Diagnostics.ProcessStartInfo]::new($runtimePath, '"' + ($discPath -replace '(\\+)$', '$1$1') + '"')
$info.UseShellExecute = $false
$info.CreateNoWindow = $true
$info.RedirectStandardOutput = $true
$info.RedirectStandardError = $true
$info.WorkingDirectory = $outputPath

# Every QILIN_ switch the calling shell has set (QILIN_PARTIAL_DISC, QILIN_SCALE, the traces...)
# would change the run: only the ones set below reach the game. WHEELER_SAVE_DIR too: the game
# takes it before QILIN_SAVE_DIR (host/src/paths.cpp), so the run would use, and write to, that
# folder's settings and saves instead of its own profile below.
foreach ($name in @($info.EnvironmentVariables.Keys)) {
    if ($name -like 'QILIN_*' -or $name -eq 'WHEELER_SAVE_DIR') { $info.EnvironmentVariables.Remove($name) }
}
$info.EnvironmentVariables['QILIN_HEADLESS'] = '1'
$info.EnvironmentVariables['QILIN_SCREEN'] = '640x480'
$info.EnvironmentVariables['QILIN_SCALE'] = '1'
$info.EnvironmentVariables['QILIN_SAVE_DIR'] = Join-Path $outputPath 'profile'
$info.EnvironmentVariables['QILIN_SHOT'] = (Join-Path $outputPath 'frames') + ',@' + ($frames -join ',')
$info.EnvironmentVariables['QILIN_PICTURES'] = [string]$endPicture
$info.EnvironmentVariables['QILIN_PRESS'] = $presses
$wavPath = Join-Path $outputPath 'mix.wav'
if ($CaptureAudio) { $info.EnvironmentVariables['QILIN_WAV'] = $wavPath }

[void][IO.Directory]::CreateDirectory($outputPath)
$errorLog = Join-Path $outputPath 'stderr.log'
$stdout = [IO.File]::Open((Join-Path $outputPath 'stdout.log'), 'CreateNew', 'Write', 'Read')
try {
    $stderr = [IO.File]::Open($errorLog, 'CreateNew', 'Write', 'Read')
    try {
        $game = [Diagnostics.Process]::Start($info)
        try {
            $stdoutCopy = $game.StandardOutput.BaseStream.CopyToAsync($stdout)
            $stderrCopy = $game.StandardError.BaseStream.CopyToAsync($stderr)
            $finished = $game.WaitForExit(1000 * $TimeoutSeconds)
            if (-not $finished) {
                try { $game.Kill() }
                catch [InvalidOperationException] { if (-not $game.HasExited) { throw } }
                $game.WaitForExit()
            }
            [Threading.Tasks.Task]::WaitAll(@($stdoutCopy, $stderrCopy))
            if (-not $finished) { $failure = "The game exceeded $TimeoutSeconds seconds." }
            elseif ($game.ExitCode -ne 0) { $failure = "The game exited with code $($game.ExitCode)." }
        } finally {
            $game.Dispose()
        }
    } finally {
        $stderr.Dispose()
    }
} finally {
    $stdout.Dispose()
}
if (-not $failure -and -not (Select-String -LiteralPath $errorLog -Pattern "^QILIN_PICTURES: reached $endPicture$" -Quiet)) {
    $failure = "The game exited before reaching picture $endPicture."
}
# A failed run's last lines of stderr (the stop report or fatal message), so the cause is on the
# console and not only in the log.
if ($failure) {
    $tail = (Get-Content -LiteralPath $errorLog -Tail 12 -ErrorAction SilentlyContinue) -join [Environment]::NewLine
    throw "$failure See $errorLog. Its last lines:$([Environment]::NewLine)$tail"
}
foreach ($frame in $frames) {
    $file = Join-Path $outputPath "frames/frame_$frame.ppm"
    if (-not (Test-Path -LiteralPath $file -PathType Leaf)) { throw "Missing capture: $file" }
}
if ($CaptureAudio) {
    $wav = [IO.File]::OpenRead($wavPath)
    try {
        $header = New-Object byte[] 44
        if ($wav.Read($header, 0, $header.Length) -ne $header.Length -or
            [Text.Encoding]::ASCII.GetString($header, 0, 4) -ne 'RIFF' -or
            [Text.Encoding]::ASCII.GetString($header, 8, 4) -ne 'WAVE' -or
            [Text.Encoding]::ASCII.GetString($header, 36, 4) -ne 'data' -or
            [BitConverter]::ToUInt16($header, 22) -ne 2 -or
            [BitConverter]::ToUInt32($header, 24) -ne 44100 -or
            [BitConverter]::ToUInt16($header, 34) -ne 16 -or
            [BitConverter]::ToUInt32($header, 4) -ne ($wav.Length - 8) -or
            [BitConverter]::ToUInt32($header, 40) -ne ($wav.Length - 44) -or $wav.Length -le 44) {
            throw "Invalid audio capture: $wavPath"
        }
    } finally {
        $wav.Dispose()
    }
}
Write-Output "$Mode reached picture $endPicture. Captures and logs are in $outputPath."
