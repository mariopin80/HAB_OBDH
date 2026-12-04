param([string]$Verifyta = '')
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$models = @(Get-ChildItem -LiteralPath $root -Filter 'HAB_OBDH_5.7_*.xml' -File | Sort-Object Name)
if ($models.Count -ne 10) { throw "Esperados 10 modelos XML na pasta do script; encontrados $($models.Count)." }
if (-not $Verifyta) {
    $cmd = Get-Command verifyta.exe -ErrorAction SilentlyContinue
    if ($cmd) { $Verifyta = $cmd.Source }
}
if (-not $Verifyta) {
    Add-Type -AssemblyName System.Windows.Forms
    $dialog = New-Object System.Windows.Forms.OpenFileDialog
    $dialog.Title = 'Selecione verifyta.exe na pasta bin do UPPAAL'
    $dialog.Filter = 'verifyta.exe|verifyta.exe|Executaveis|*.exe'
    $dialog.CheckFileExists = $true
    if ($dialog.ShowDialog() -ne [System.Windows.Forms.DialogResult]::OK) { throw 'Nenhum executavel selecionado.' }
    $Verifyta = $dialog.FileName
}
if (-not (Test-Path -LiteralPath $Verifyta -PathType Leaf)) { throw "Executavel nao encontrado: $Verifyta" }
$logDir = Join-Path $root ('Resultados_' + (Get-Date -Format 'yyyyMMdd_HHmmss_fff'))
New-Item -ItemType Directory -Path $logDir | Out-Null
$report = Join-Path $logDir 'Resultados_5.7.csv'
$rows = @()
$total = 0
foreach ($model in $models) {
    [xml]$xml = Get-Content -LiteralPath $model.FullName -Raw -Encoding UTF8
    $queries = @($xml.SelectNodes('/nta/queries/query[normalize-space(formula)]'))
    $total += $queries.Count
    $scenario = $model.BaseName -replace '^HAB_OBDH_5\.7_', ''
    Write-Host "`n=== $scenario : $($queries.Count) queries ===" -ForegroundColor Cyan
    $timer = [Diagnostics.Stopwatch]::StartNew()
    $oldPreference = $ErrorActionPreference
    try {
        $ErrorActionPreference = 'Continue'
        $output = @(& $Verifyta $model.FullName 2>&1 | ForEach-Object { $_.ToString(); Write-Host $_.ToString() })
        $exitCode = $LASTEXITCODE
    } finally { $ErrorActionPreference = $oldPreference; $timer.Stop() }
    $raw = $output -join "`n"
    $raw | Set-Content -LiteralPath (Join-Path $logDir ($scenario + '.log')) -Encoding UTF8
    # Parse only explicit formula numbers and definitive verdicts; never infer success from exit code.
    $clean = [regex]::Replace($raw, '\x1B\[[0-?]*[ -/]*[@-~]', '')
    $headers = [regex]::Matches($clean, '(?im)\bVerifying\s+formula\s+(\d+)\b')
    $verdicts = @{}
    $ambiguous = @{}
    for ($h=0; $h -lt $headers.Count; $h++) {
        $number = [int]$headers[$h].Groups[1].Value
        $start = $headers[$h].Index + $headers[$h].Length
        $end = $clean.Length
        if ($h+1 -lt $headers.Count) { $end = $headers[$h+1].Index }
        $block = $clean.Substring($start, $end-$start)
        $matchesFound = [regex]::Matches($block, '(?i)\bFormula\s+is\s+(not\s+)?satisfied\b')
        if ($matchesFound.Count -eq 1 -and -not $verdicts.ContainsKey($number) -and -not $ambiguous.ContainsKey($number)) {
            if ($matchesFound[0].Groups[1].Success) { $verdicts[$number] = 'Nao satisfeita' } else { $verdicts[$number] = 'Satisfeita' }
        } elseif ($matchesFound.Count -gt 0) { $ambiguous[$number] = $true; $verdicts.Remove($number) }
    }
    for ($i=0; $i -lt $queries.Count; $i++) {
        $q = $queries[$i]
        $number = $i+1
        $status = 'Sem resultado conclusivo'
        if ($verdicts.ContainsKey($number)) { $status = $verdicts[$number] }
        $id = '{0}-{1:D2}' -f $scenario,$number
        $comment = [string]$q.comment
        if ($comment -match '^([^:]+):\s*(.*)$') { $id = $Matches[1]; $comment = $Matches[2] }
        $rows += [pscustomobject][ordered]@{
            Cenario=$scenario; ID=$id; Objetivo=$comment; 'Query UPPAAL'=[string]$q.formula;
            'Resultado esperado'='Satisfeita'; 'Resultado observado'=$status;
            'Tempo do cenario (s)'=[Math]::Round($timer.Elapsed.TotalSeconds,2); 'Codigo de saida'=$exitCode
        }
    }
    $rows | Export-Csv -LiteralPath $report -Delimiter ';' -NoTypeInformation -Encoding UTF8
    $ok = @($rows | Where-Object { $_.Cenario -eq $scenario -and $_.'Resultado observado' -eq 'Satisfeita' }).Count
    Write-Host "Resultado: $ok/$($queries.Count) satisfeitas; codigo de saida: $exitCode" 
}
$pass = @($rows | Where-Object { $_.'Resultado observado' -eq 'Satisfeita' }).Count
$fail = @($rows | Where-Object { $_.'Resultado observado' -eq 'Nao satisfeita' }).Count
$unknown = $rows.Count - $pass - $fail
Write-Host "`nTOTAL: $pass/$total satisfeitas; $fail nao satisfeitas; $unknown sem resultado conclusivo."
Write-Host "Relatorio: $report"
if ($total -ne 164 -or $fail -gt 0 -or $unknown -gt 0) { exit 1 }
exit 0
