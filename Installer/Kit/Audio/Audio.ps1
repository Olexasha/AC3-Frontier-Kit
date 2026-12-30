# Windows PowerShell 5.1. The installer verifies the complete input and output
# against the two SHA-256 digests in audio.json before committing a staged file.
function New-AudioPatch {
    [CmdletBinding()]
    param(
        [Parameter(Mandatory=$true)] [string] $Source,
        [Parameter(Mandatory=$true)] [string] $Target,
        [Parameter(Mandatory=$true)] [string] $Recipe
    )
    $ErrorActionPreference = 'Stop'
    $sourcePath = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Source)
    $targetPath = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Target)
    $recipePath = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Recipe)
    $plan = ConvertFrom-Json -InputObject ([IO.File]::ReadAllText($recipePath))
    $move = $plan.move
    if ($plan.path -cne 'sounddata/pc/sounds_sfx.pck' -or
        $plan.size -ne 1716094170 -or $move.from -ne 27453847 -or
        $move.to -ne 27444031 -or $move.size -ne 28 -or $plan.edits.Count -ne 10 -or
        $plan.beforeSha256 -ne 'f866a8abebc02fa92d7464c32f7b81cc2650533a0e5906d57d8fd6b150cbde37' -or
        $plan.afterSha256 -ne 'c198f6c9b223b561b45fd8e5df5481ae84598e51b2a233f56df17c278016261a') {
        throw 'Unsupported audio recipe.'
    }

    $created = $false
    $complete = $false
    $reader = $null
    $writer = $null
    try {
        $reader = [IO.File]::Open($sourcePath, 'Open', 'Read', 'Read')
        if ($reader.Length -ne $plan.size) { throw 'Unexpected audio package length.' }
        # Exclusive CreateNew keeps the source and all pre-existing files untouched.
        $writer = [IO.File]::Open($targetPath, 'CreateNew', 'ReadWrite', 'None')
        $created = $true
        $reader.CopyTo($writer, 4194304)

        # Move the existing Wwise Stop action ahead of its first new caller.
        $writer.Position = [long]$move.to
        $distance = [int]$move.from - [int]$move.to
        $length = $distance + [int]$move.size
        $buffer = [byte[]]::new($length)
        $n = 0
        while ($n -lt $length) {
            $part = $writer.Read($buffer, $n, ($length - $n))
            if ($part -eq 0) { throw 'Incomplete Wwise event table.' }
            $n += $part
        }
        $writer.Position = [long]$move.to
        $writer.Write($buffer, $distance, [int]$move.size)
        $writer.Write($buffer, 0, $distance)

        # Edit only viewpoint control data and the three music gain endpoints.
        $offsets = @(27163246,27163696,27164146,27165594,27165625,27444040,27444072,44062597,44074820,44112166)
        $widths  = @(1,1,1,1,4,1,4,2,2,2)
        for ($i = 0; $i -lt $offsets.Count; $i++) {
            $change = $plan.edits[$i]
            if ($change.offset -ne $offsets[$i] -or
                $change.before -notmatch '^[0-9a-f]+$' -or $change.after -notmatch '^[0-9a-f]+$' -or
                $change.before.Length -ne (2 * $widths[$i]) -or $change.after.Length -ne (2 * $widths[$i])) {
                throw 'Invalid audio edit.'
            }
            $writer.Position = [long]$change.offset
            for ($j = 0; $j -lt $widths[$i]; $j++) {
                if ($writer.ReadByte() -ne [Convert]::ToByte($change.before.Substring(2*$j,2),16)) {
                    throw "Unexpected audio metadata at offset $($change.offset)."
                }
            }
            $writer.Position = [long]$change.offset
            for ($j = 0; $j -lt $widths[$i]; $j++) {
                $writer.WriteByte([Convert]::ToByte($change.after.Substring(2*$j,2),16))
            }
        }
        $writer.Flush($true)
        if ($writer.Length -ne $plan.size) { throw 'Staged audio package is incomplete.' }
        $complete = $true
    }
    finally {
        if ($null -ne $writer) { $writer.Dispose() }
        if ($null -ne $reader) { $reader.Dispose() }
        if ($created -and -not $complete) { [IO.File]::Delete($targetPath) }
    }
}
