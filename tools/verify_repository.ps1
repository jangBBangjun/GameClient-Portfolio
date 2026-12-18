$ErrorActionPreference = 'Stop'

$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$errors = [System.Collections.Generic.List[string]]::new()
$checks = [System.Collections.Generic.List[string]]::new()

function Add-Error([string]$message) {
    $errors.Add($message)
}

function Add-Pass([string]$message) {
    $checks.Add("PASS: $message")
}

$markdownFiles = Get-ChildItem -LiteralPath $root -Recurse -File -Filter '*.md'
$linkPattern = [regex]'\[[^\]]*\]\(([^)]+)\)'
foreach ($file in $markdownFiles) {
    $text = Get-Content -LiteralPath $file.FullName -Raw
    foreach ($match in $linkPattern.Matches($text)) {
        $target = $match.Groups[1].Value.Trim()
        if ($target -match '^(https?://|mailto:|#)') {
            continue
        }
        $pathPart = ($target -split '#', 2)[0]
        if ([string]::IsNullOrWhiteSpace($pathPart)) {
            continue
        }
        $decoded = [System.Uri]::UnescapeDataString($pathPart)
        $resolved = Join-Path $file.DirectoryName $decoded
        if (-not (Test-Path -LiteralPath $resolved)) {
            Add-Error "Broken link in $($file.FullName.Substring($root.Length + 1)): $target"
        }
    }
}
if (-not ($errors | Where-Object { $_ -like 'Broken link*' })) {
    Add-Pass "Markdown relative links"
}

$allFiles = Get-ChildItem -LiteralPath $root -Recurse -File -Force | Where-Object {
    $_.FullName -notmatch '[\\/]\.git[\\/]'
}
$forbiddenExtensions = @('.exe', '.dll', '.pdb', '.bmp', '.zip', '.7z', '.rar', '.pdf')
foreach ($file in $allFiles) {
    if ($file.Length -ge 100MB) {
        Add-Error "File is 100 MiB or larger: $($file.FullName.Substring($root.Length + 1))"
    }
    if ($forbiddenExtensions -contains $file.Extension.ToLowerInvariant()) {
        Add-Error "Forbidden binary/archive extension: $($file.FullName.Substring($root.Length + 1))"
    }
}
if (-not ($errors | Where-Object { $_ -match '100 MiB|Forbidden binary' })) {
    Add-Pass "No binary/archive or 100 MiB candidate"
}

$textExtensions = @('.md','.txt','.csv','.json','.cs','.cpp','.h','.hlsl','.ps1','.cmake')
$secretPatterns = @(
    @{ Name='GitHub token'; Regex='ghp_[A-Za-z0-9]{20,}|github_pat_[A-Za-z0-9_]+' },
    @{ Name='AWS access key'; Regex='AKIA[0-9A-Z]{16}' },
    @{ Name='Private key'; Regex='-----BEGIN (RSA |EC |OPENSSH )?PRIVATE KEY-----' },
    @{ Name='Credential in URL'; Regex='https?://[^/\s:@]+:[^/\s@]+@' },
    @{ Name='Local user path'; Regex='[A-Za-z]:\\Users\\' },
    @{ Name='Private source path'; Regex=('Token' + 'Workspace|ProjectD-O-release_' + 'clonecheck|GameClient_Portfolio_Codex_' + 'Handoff\\Input') },
    @{ Name='Personal email'; Regex='[A-Za-z0-9._%+-]+@(?!users\.noreply\.github\.com)[A-Za-z0-9.-]+\.[A-Za-z]{2,}' }
)
foreach ($file in $allFiles | Where-Object { $textExtensions -contains $_.Extension.ToLowerInvariant() -or $_.Name -eq 'CMakeLists.txt' }) {
    $text = Get-Content -LiteralPath $file.FullName -Raw
    foreach ($pattern in $secretPatterns) {
        if ($text -match $pattern.Regex) {
            Add-Error "$($pattern.Name) candidate in $($file.FullName.Substring($root.Length + 1))"
        }
    }
}
if (-not ($errors | Where-Object { $_ -match 'token|access key|Private key|Credential|Local user path|Private source path|Personal email' })) {
    Add-Pass "Secret, absolute path, and personal-email scan"
}

$manifestPath = Join-Path $root 'SOURCE_HASHES.sha256'
foreach ($line in Get-Content -LiteralPath $manifestPath) {
    if ($line -notmatch '^([a-f0-9]{64})  (.+)$') {
        Add-Error "Malformed hash-manifest line: $line"
        continue
    }
    $expected = $Matches[1]
    $relative = $Matches[2].Replace('/', [System.IO.Path]::DirectorySeparatorChar)
    $candidate = Join-Path $root $relative
    if (-not (Test-Path -LiteralPath $candidate)) {
        Add-Error "Hash-manifest file missing: $relative"
        continue
    }
    $actual = (Get-FileHash -Algorithm SHA256 -LiteralPath $candidate).Hash.ToLowerInvariant()
    if ($actual -ne $expected) {
        Add-Error "Hash mismatch: $relative"
    }
}
if (-not ($errors | Where-Object { $_ -match 'hash-manifest|Hash mismatch' })) {
    Add-Pass "Source and evidence SHA-256 manifest"
}

$expectedDraws = @{ 36=@{Off=4;On=40;OnInstanced=5}; 144=@{Off=4;On=148;OnInstanced=5}; 576=@{Off=4;On=580;OnInstanced=5} }
foreach ($count in 36,144,576) {
    $base = Join-Path $root "03_CPP_DirectX11\OutlineInstancing\evidence\attached_rtx2060\props_$count"
    $preflight = Get-Content -LiteralPath (Join-Path $base 'preflight.txt') -Raw
    $runInfo = Get-Content -LiteralPath (Join-Path $base 'run_info.txt') -Raw
    if ($preflight -notmatch 'status=pass' -or $runInfo -notmatch 'status=complete') {
        Add-Error "DX11 attached status failed for props_$count"
    }
    $pooled = Import-Csv -LiteralPath (Join-Path $base 'summary.csv') | Where-Object { $_.repeat -eq '0' }
    foreach ($condition in 'Off','On','OnInstanced') {
        $row = $pooled | Where-Object { $_.condition -eq $condition }
        if ($null -eq $row -or [int]$row.total_draws -ne $expectedDraws[$count][$condition]) {
            Add-Error "DX11 draw count mismatch: props_$count $condition"
        }
        if ($null -eq $row -or [int]$row.valid_gpu_frames -ne 900) {
            Add-Error "DX11 GPU sample mismatch: props_$count $condition"
        }
    }
}
if (-not ($errors | Where-Object { $_ -like 'DX11*' })) {
    Add-Pass "DX11 attached status, draw counts, and 900-sample rows"
}

$liveSummary = Get-Content -LiteralPath (Join-Path $root '04_TechnicalCaseStudies\LivePatchValidation\evidence\new_windows\summary.json') -Raw | ConvertFrom-Json
if ($liveSummary.landing_passes.legacy -ne 2 -or $liveSummary.landing_passes.revalidate -ne 6) {
    Add-Error 'LivePatch landing summary mismatch'
}
if ($liveSummary.loading.preload.peak_payload_mib -ne 96 -or
    $liveSummary.loading.demand.peak_payload_mib -ne 24 -or
    $liveSummary.loading.prefetch.peak_payload_mib -ne 24) {
    Add-Error 'LivePatch payload summary mismatch'
}
if (-not ($errors | Where-Object { $_ -like 'LivePatch*' })) {
    Add-Pass "LivePatch landing and payload invariants"
}

$checks | ForEach-Object { Write-Output $_ }
if ($errors.Count -gt 0) {
    $errors | ForEach-Object { Write-Error $_ }
    exit 1
}

Write-Output "PASS: repository verification ($($allFiles.Count) files)"
