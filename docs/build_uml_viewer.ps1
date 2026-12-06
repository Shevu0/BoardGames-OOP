# Builds Task1_UML_viewer.html from the ```mermaid blocks in Task1_Framework_Design.md
# Run:  powershell -ExecutionPolicy Bypass -File docs\build_uml_viewer.ps1
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$md   = Get-Content -Raw -Encoding UTF8 (Join-Path $here 'Task1_Framework_Design.md')

$titles = @(
  'Figure 1 - Framework classes (namespace bgf)',
  'Figure 2 - X-O game extending the framework',
  'Figure 3 - Console version: GameEngine::run()',
  'Figure 4 - Windows GUI version: submit_move() + step_ai()'
)

$blocks = [regex]::Matches($md, '(?s)```mermaid\r?\n(.*?)```')
$sb = New-Object System.Text.StringBuilder
for ($i = 0; $i -lt $blocks.Count; $i++) {
  $code  = [System.Net.WebUtility]::HtmlEncode($blocks[$i].Groups[1].Value)
  $title = if ($i -lt $titles.Count) { $titles[$i] } else { "Figure $($i+1)" }
  [void]$sb.AppendLine("<section><h2>$title</h2><pre class=`"mermaid`">$code</pre></section>")
}

$html = @"
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<title>CS213 A3 - Task 1 UML</title>
<style>
  body { font-family: Segoe UI, Arial, sans-serif; margin: 24px; background: #fff; color: #222; }
  h1 { font-size: 22px; } h2 { font-size: 17px; margin-top: 40px; border-bottom: 1px solid #ccc; padding-bottom: 4px; }
  section { page-break-inside: avoid; }
  .mermaid { background: #fff; }
</style>
</head>
<body>
<h1>CS213 Assignment 3 - Task 1: Framework &amp; X-O UML</h1>
$($sb.ToString())
<script type="module">
  import mermaid from 'https://cdn.jsdelivr.net/npm/mermaid@11/dist/mermaid.esm.min.mjs';
  mermaid.initialize({ startOnLoad: true, theme: 'default', class: { hideEmptyMembersBox: true } });
</script>
</body>
</html>
"@

$out = Join-Path $here 'Task1_UML_viewer.html'
[System.IO.File]::WriteAllText($out, $html, (New-Object System.Text.UTF8Encoding($false)))
"Wrote $out with $($blocks.Count) diagrams"
