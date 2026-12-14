param([string]$IndexPath)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Windows.Forms
if (-not $IndexPath) {
    $d = New-Object System.Windows.Forms.OpenFileDialog
    $d.Title = 'Select the current ARENA theme index.html'
    $d.Filter = 'HTML files (*.html;*.htm)|*.html;*.htm'
    if ($d.ShowDialog() -ne [System.Windows.Forms.DialogResult]::OK) { exit 1 }
    $IndexPath = $d.FileName
}
$p = (Resolve-Path -LiteralPath $IndexPath).Path
$bytes = [IO.File]::ReadAllBytes($p)
if ($bytes.Length -lt 20 -or ($bytes[0] -eq 255 -and $bytes[1] -eq 254) -or ($bytes[0] -eq 254 -and $bytes[1] -eq 255)) { throw 'Unsupported HTML encoding. No changes made.' }
# Preserve the original ANSI or UTF-8 file byte-for-byte outside the changed attribute.
$enc = [Text.Encoding]::GetEncoding(28591)
$html = $enc.GetString($bytes)
if ($html.Contains('arena-internal:cs2-prime')) { Write-Host 'Update already present.'; exit 0 }
$marker = '(?i)(?:cs[\s_.-]*2|cs[\s_.-]*prime|counter[\s_.-]*strike[\s_.-]*2)'
$tagRx = [regex]'(?is)<(?:a|button|div|span|img|input)\b(?:[^>"'']|"[^"]*"|''[^'']*'')*>'
$eventRx = [regex]'(?i)\bonclick\s*=\s*(?:"([^"]*)"|''([^'']*)'')'
$attrRx = [regex]'(?i)\b(?:id|title|alt|data-game|data-action)\s*=\s*(?:"([^"]+)"|''([^'']+)'')'
$candidates = @()
foreach ($tag in $tagRx.Matches($html)) {
    $ev = $eventRx.Match($tag.Value)
    if (-not $ev.Success) { continue }
    $marked = $false
    foreach ($attr in $attrRx.Matches($tag.Value)) {
        $value = if ($attr.Groups[1].Success) { $attr.Groups[1].Value } else { $attr.Groups[2].Value }
        if ($value -match $marker) { $marked = $true }
    }
    $handler = if ($ev.Groups[1].Success) { $ev.Groups[1].Value } else { $ev.Groups[2].Value }
    if ($handler -match $marker) { $marked = $true }
    if ($marked) { $candidates += [pscustomobject]@{ Tag=$tag; Event=$ev } }
}
if ($candidates.Count -ne 1) {
    Write-Host 'Could not uniquely identify a direct CS2 click handler. No files changed.'
    Write-Host 'This theme may use an external JS handler. Send index.html and arena-ui.js for an exact patch.'
    exit 2
}
$c = $candidates[0]
Write-Host "Theme: $p"
Write-Host 'One matching inline CS2 click handler found.'
Write-Host 'Use only with the matching NEW VC9 bridge executable.'
if ((Read-Host 'Type YES to back up the HTML and change only this handler') -cne 'YES') { exit 1 }
$replacement = 'onclick="window.external.doShellExec(''arena-internal:cs2-prime''); if(window.event){window.event.cancelBubble=true;window.event.returnValue=false;} return false;"'
$start = $c.Tag.Index + $c.Event.Index
$new = $html.Remove($start,$c.Event.Length).Insert($start,$replacement)
$backup = $p + '.arena-prime-original'
if (Test-Path -LiteralPath $backup) { throw 'Backup already exists. No changes made.' }
[IO.File]::Copy($p,$backup,$false)
$tmp = $p + '.arena-prime.tmp'
try {
    [IO.File]::WriteAllBytes($tmp,$enc.GetBytes($new))
    [IO.File]::Copy($tmp,$p,$true)
} catch {
    [IO.File]::Copy($backup,$p,$true)
    throw
} finally {
    Remove-Item -LiteralPath $tmp -Force -ErrorAction SilentlyContinue
}
Write-Host 'HTML updated. Original backup:'
Write-Host $backup
Write-Host 'Use only on an isolated test theme. To undo, copy the backup over the HTML.'
