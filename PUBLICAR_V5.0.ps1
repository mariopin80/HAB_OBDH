# Publish the complete research package to the existing staging branch and create a pre-release.
# Prerequisites: Git and GitHub CLI (gh), authenticated with permission to push/release this repository.
# This script does not update main or modify old tags. It does not install software or delete files.
$ErrorActionPreference = 'Stop'
$repo = 'mariopin80/HAB_OBDH'
$branch = 'release/v5.0'
$tag = 'v5.0'
$root = $PSScriptRoot
function Run-Native {
    param([string]$Program,[string[]]$Arguments)
    & $Program @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Program failed (exit $LASTEXITCODE)." }
}
foreach ($program in @('git','gh')) {
    if (-not (Get-Command $program -ErrorAction SilentlyContinue)) { throw "Install $program before publishing." }
}
Run-Native gh @('auth','status','--hostname','github.com')
# Check the release listing before making any changes. An API error stops publication.
$releases = & gh api --paginate "repos/$repo/releases" --jq '.[].tag_name'
if ($LASTEXITCODE -ne 0) { throw 'Could not inspect existing releases.' }
if (@($releases) -contains $tag) { throw 'v5.0 already exists. No changes made.' }
$remoteTag = & git ls-remote --tags "https://github.com/$repo.git" "refs/tags/$tag"
if ($LASTEXITCODE -ne 0) { throw 'Could not inspect existing tags.' }
if ($remoteTag) { throw 'Tag v5.0 already exists. No changes made.' }
# Verify exact artifact bytes before any remote mutation.
$manifest = Get-Content -LiteralPath (Join-Path $root 'SHA256SUMS.txt')
foreach ($line in $manifest) {
    if ($line -notmatch '^([0-9a-f]{64})  (.+)$') { throw "Invalid manifest line: $line" }
    $expected = $Matches[1]; $rel = $Matches[2]
    $path = Join-Path $root $rel
    if (-not (Test-Path -LiteralPath $path -PathType Leaf)) { throw "Missing file: $rel" }
    if ((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash.ToLowerInvariant() -ne $expected) { throw "Hash mismatch: $rel" }
}
Write-Host 'Package integrity verified.'
Run-Native gh @('auth','setup-git','--hostname','github.com')
$work = Join-Path ([System.IO.Path]::GetTempPath()) ('HAB_OBDH_v5.0_' + [Guid]::NewGuid().ToString('N'))
Run-Native git @('clone','--branch',$branch,'--single-branch',"https://github.com/$repo.git",$work)
Push-Location $work
try {
    Run-Native git @('config','core.autocrlf','false')
    foreach ($line in $manifest) {
        $rel = $line.Substring(66)
        $src = Join-Path $root $rel; $dst = Join-Path $work $rel
        [void][System.IO.Directory]::CreateDirectory([System.IO.Path]::GetDirectoryName($dst))
        [System.IO.File]::Copy($src,$dst,$true)
    }
    [System.IO.File]::Copy((Join-Path $root 'SHA256SUMS.txt'),(Join-Path $work 'SHA256SUMS.txt'),$true)
    # Preserve historical changelogs and add a pointer to the new baseline once.
    foreach ($name in @('CHANGELOG.md','CHANGELOG.pt-BR.md')) {
        $p = Join-Path $work $name
        if (Test-Path -LiteralPath $p) {
            $s = [System.IO.File]::ReadAllText($p)
            if ($s -notmatch '(?m)^## v5\.0\b') {
                $extra = if ($name -eq 'CHANGELOG.md') { "`n`n## v5.0 - Experimental research baseline`n`nSee [release notes](RELEASE_NOTES_v5.0.md) and the [engineering report](docs/ENGINEERING_REPORT.pt-BR.md).`n" } else { "`n`n## v5.0 - Baseline experimental de pesquisa`n`nConsulte as [notas da versao](RELEASE_NOTES_v5.0.md) e o [relatorio de engenharia](docs/ENGINEERING_REPORT.pt-BR.md).`n" }
                [System.IO.File]::AppendAllText($p,$extra,[System.Text.UTF8Encoding]::new($false))
            }
        }
    }
    Run-Native git @('add','-A')
    # Check staged content against the source archive before committing (including CRLF and BOM).
    foreach ($line in $manifest) {
        $rel = $line.Substring(66)
        $expectedBlob = & git hash-object --no-filters -- (Join-Path $root $rel)
        if ($LASTEXITCODE -ne 0) { throw "Could not hash $rel" }
        $stagedBlob = & git rev-parse ":$rel"
        if ($LASTEXITCODE -ne 0 -or $expectedBlob -ne $stagedBlob) { throw "Staged Git content differs: $rel" }
    }
    $status = & git status --porcelain
    if ($LASTEXITCODE -ne 0) { throw 'Could not inspect Git status.' }
    if ($status) { Run-Native git @('commit','-m','Complete v5.0 research baseline with modular firmware and formal verification archive') }
    $sha = (& git rev-parse HEAD).Trim()
    if ($LASTEXITCODE -ne 0) { throw 'Could not resolve commit.' }
    Run-Native git @('push','origin',"HEAD:refs/heads/$branch")
    # A tag and release are created only after the complete archive has been pushed.
    Run-Native gh @('release','create',$tag,'--repo',$repo,'--target',$sha,'--prerelease','--title','v5.0 - Model-based OBDH research baseline','--notes-file',(Join-Path $root 'RELEASE_NOTES_v5.0.md'))
    Run-Native gh @('release','view',$tag,'--repo',$repo,'--json','url,tagName,isPrerelease')
    Write-Host "Published commit $sha. Local clone: $work"
} finally { Pop-Location }
