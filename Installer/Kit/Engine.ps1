# Frontier Kit 1.0. Windows PowerShell 5.1 x64. No network, registry or save access.
[CmdletBinding()]
param(
 [Parameter(Mandatory)][ValidateSet('Check','Install','Verify','Remove')][string]$Action,
 [Parameter(Mandatory)][string]$Game,
 [AllowEmptyString()][string]$Modules='quick,stealth,english,core,frontier,audio',
 [ValidateSet('ru','en')][string]$Lang='en'
)
Set-StrictMode -Version 2
$ErrorActionPreference='Stop'
function Msg($ru,$en) { if($Lang -eq 'ru'){$ru}else{$en} }
function Require($test,[string]$message) { if(!$test){throw $message} }
function ReadJson($file) { ConvertFrom-Json -InputObject ([IO.File]::ReadAllText($file)) }
function Store($dir,$rel) {
    $abs=[IO.Path]::GetFullPath([IO.Path]::Combine($dir,$rel))
    Require ($abs.StartsWith($dir+'\',[StringComparison]::OrdinalIgnoreCase)) "Outside root / За пределами папки ($rel)"
    $cur=$abs
    while($cur -ne $dir){
        if([IO.File]::Exists($cur) -or [IO.Directory]::Exists($cur)){
            Require (!([IO.File]::GetAttributes($cur) -band [IO.FileAttributes]::ReparsePoint)) "Link / Ссылка ($cur)"
        }
        $cur=[IO.Path]::GetDirectoryName($cur)
    }
    return $abs
}
function HashFile([string]$Path) {
    Require ([IO.File]::Exists($Path)) "Missing / Нет файла ($Path)"
    $fs=[IO.File]::Open($Path,'Open','Read','Read')
    try {
        $algo=[Security.Cryptography.SHA256]::Create()
        try { return [BitConverter]::ToString($algo.ComputeHash($fs)).Replace('-','').ToLowerInvariant() }
        finally { $algo.Dispose() }
    } finally { $fs.Dispose() }
}
function MatchFile([string]$Path,[string]$Wanted) {
    $actual=HashFile $Path
    Require ($actual -eq $Wanted) ((Msg 'Другая версия или конфликт модов' 'Wrong build or mod conflict')+" ($Path) SHA-256 $actual")
}
function CheckX64([string]$rel) {
    $p=Store $rootDir $rel
    Require ([IO.File]::Exists($p)) ((Msg "Требуется библиотека x64 рядом с ACIII.exe" "Required x64 library next to ACIII.exe")+" ($rel)")
    $r=New-Object IO.BinaryReader([IO.File]::OpenRead($p))
    try {
        $r.BaseStream.Position=60
        $r.BaseStream.Position=$r.ReadUInt32()
        Require ($r.ReadUInt32() -eq 0x4550 -and $r.ReadUInt16() -eq 0x8664) "Expected x64 / Нужна версия x64 ($rel)"
    } finally { $r.Dispose() }
}
function CheckClosed {
    Require (!(Get-Process -Name 'ACIII','ACLiberation','AnvilToolkit' -ErrorAction SilentlyContinue)) (Msg 'Закрой игру и AnvilToolkit.' 'Close the game and AnvilToolkit.')
}
function CheckSelection([string]$csv) {
    $ids=@($csv.Split(',') | ForEach-Object {$_.Trim().ToLowerInvariant()} | Select-Object -Unique)
    foreach($m in $ids){ Require ($m -in 'quick','hud','stealth','english','core','frontier','areas','audio') (Msg 'Выбери модули.' 'Select modules.') }
    Require ('hud' -notin $ids -or 'quick' -in $ids) 'HUD requires QuickSelect / Для HUD нужен QuickSelect'
    return $ids
}
function ValidatePackage {
    foreach($it in $contents) {
        Require ($it.file -match '^[a-zA-Z0-9_./-]+$') 'Invalid kit path'
        MatchFile (Store $PSScriptRoot $it.file) $it.hash
    }
}
function Plan {
    foreach($entry in $items){
        if($entry.group -notin $selection){continue}
        $rel=$entry.name.Replace('/','\')
        Require ($rel -match '^(scripts\\AC3_[a-zA-Z_]+\.(ini|asi)|AC3_QuickSelectHUD\.addon64|DataPC_DX11[A-Za-z0-9_]*\.forge|sounddata\\pc\\sounds_sfx\.pck)$') "Unsupported path ($rel)"
        $short=[IO.Path]::GetFileName($rel)
        [pscustomobject]@{rel=$rel; path=(Store $rootDir $rel); module=$entry.group; before=$entry.source; after=$entry.target; size=[long]$entry.bytes;
             original=(Store $rootDir ($folder+'\'+$short+'.original')); next=(Store $rootDir ($folder+'\'+$short+'.stage'));
             used=(Store $rootDir ($folder+'\'+$short+'.removed')); ini=$rel.EndsWith('.ini'); file=$short }
    }
}
function InspectNew {
    Require (![IO.Directory]::Exists($vault) -and ![IO.File]::Exists($vault)) (Msg 'Обнаружена папка _FrontierKit_1. Сначала проверь или удали предыдущую установку.' 'Found _FrontierKit_1. Verify or remove the previous installation first.')
    if(@($selection | Where-Object {$_ -in 'quick','stealth','english','core'}).Count -gt 0){ CheckX64 'dinput8.dll' }
    if('hud' -in $selection){ CheckX64 'dxgi.dll' }
    foreach($row in $planRows) {
        if(!$row.before){
            Require (!(Test-Path -LiteralPath $row.path) -and !(Test-Path -LiteralPath (Store $rootDir $row.file))) ((Msg 'Файл уже существует. Замена отменена' 'File already exists. Refusing to overwrite')+" ($($row.rel))")
        }else{
            Require ([IO.File]::Exists($row.path)) "Missing / Нет файла ($($row.rel))"
            Require (!([IO.File]::GetAttributes($row.path) -band [IO.FileAttributes]::ReadOnly)) "Read-only / Только чтение ($($row.rel))"
        }
    }
    if('frontier' -in $selection -or 'areas' -in $selection) {
        Write-Output (Msg 'Проверяю шаблоны Бостона…' 'Checking Boston templates…')
        MatchFile (Store $rootDir 'DataPC_DX11_AC3_Boston.forge') '05e5d7b5c113b81d66ebc385c2fb549e4563b0c94acf300e706da1b566689b10'
    }
    $need=256MB
    foreach($row in $planRows) {
        $need+=$row.size
        if($row.before){
            Write-Output ("SHA-256  "+$row.rel)
            MatchFile $row.path $row.before
        }
    }
    $disk=New-Object IO.DriveInfo ([IO.Path]::GetPathRoot($rootDir))
    $gib=[math]::Ceiling($need/1GB*10)/10
    Write-Output ((Msg 'Требуется свободного места' 'Required disk space')+"  $gib GiB")
    Require ($disk.AvailableFreeSpace -ge $need) (Msg 'Недостаточно места для резервных копий.' 'Not enough space for backups.')
}
function UndoPlan {
    # Never trust a list of paths from the game directory. Rebuild the plan from the kit.
    foreach($row in $planRows) {
        if([IO.File]::Exists($row.original)){MatchFile $row.original $row.before}
        if([IO.File]::Exists($row.path)){
            $curHash=HashFile $row.path
            if($row.before -and $curHash -eq $row.before){continue}
            if($row.ini){continue}
            Require ($curHash -eq $row.after) ((Msg 'Изменённый файл сохранён. Откат остановлен' 'Changed file kept. Removal stopped')+" ($($row.rel))")
        }
        if($row.before){Require ([IO.File]::Exists($row.original)) "Missing backup / Нет резерва ($($row.rel))"}
    }
    CheckClosed
    foreach($row in $planRows) {
        $path=Store $rootDir $row.rel
        $present=[IO.File]::Exists($path)
        if($row.before){
            if($present){
                $again=HashFile $path
                if($again -eq $row.before){continue}
                Require ($again -eq $row.after) "Changed during removal / Файл изменился ($path)"
            }
            MatchFile $row.original $row.before
            Write-Output ((Msg 'Возвращаю' 'Restoring')+'  '+$row.rel)
            if($present){[IO.File]::Replace($row.original,$path,$row.used)}
            else{[IO.File]::Move($row.original,$path)}
            MatchFile $path $row.before
        }elseif($present){
            if($row.ini -and (HashFile $path) -ne $row.after){
                $custom=$path+'.'+[DateTime]::Now.ToString('yyyyMMdd-HHmmss')+'.bak'
                [IO.File]::Move($path,$custom)
                Write-Output ((Msg 'Сохранил настройки' 'Preserved settings')+"  $custom")
            }else{
                MatchFile $path $row.after
                [IO.File]::Move($path,$row.used)
            }
        }
    }
    foreach($row in $planRows){
        foreach($p in @($row.used,$row.next,$row.original)){
            if([IO.File]::Exists($p)){
                if($p -eq $row.original){MatchFile $p $row.before; MatchFile $row.path $row.before}
                if($p -eq $row.used){MatchFile $p $row.after}
                [IO.File]::Delete($p)
            }
        }
    }
    if($madeScripts -and [IO.Directory]::Exists($scripts) -and [IO.Directory]::GetFileSystemEntries($scripts).Length -eq 0){[IO.Directory]::Delete($scripts)}
    $left=@([IO.Directory]::GetFileSystemEntries($vault) | Where-Object { $_ -ne $state })
    if($left.Count -gt 0){throw "Unexpected files kept / Лишние файлы сохранены ($vault)"}
    [IO.File]::Delete($state)
    [IO.Directory]::Delete($vault)
}
function BuildFiles {
    if('audio' -in $selection){. (Store $PSScriptRoot 'Audio\Audio.ps1')}
    if('core' -in $selection -or 'frontier' -in $selection -or 'areas' -in $selection){
        if(!('ForgePatch' -as [type])){Add-Type -TypeDefinition ([IO.File]::ReadAllText((Store $PSScriptRoot 'Forge\Forge.cs'))) -Language CSharp}
    }
    $idx=0
    foreach($row in $planRows) {
        $idx++
        Write-Output ("[$idx/$($planRows.Count)] "+(Msg 'Подготовка' 'Staging')+'  '+$row.rel)
        if(!$row.before){[IO.File]::Copy((Store $PSScriptRoot ('Payload\'+$row.rel)),$row.next)}
        elseif($row.module -eq 'audio'){
            New-AudioPatch -Source $row.path -Target $row.next -Recipe (Store $PSScriptRoot 'Audio\audio.json')
        }else{ [ForgePatch]::Build($rootDir,$row.file,$row.next,(Store $PSScriptRoot 'Forge')) }
        MatchFile $row.next $row.after
    }
}
function CommitFiles {
    CheckClosed
    if($madeScripts){[void][IO.Directory]::CreateDirectory($scripts)}
    foreach($row in $planRows){
        Write-Output ((Msg 'Установка' 'Installing')+'  '+$row.rel)
        $null=Store $rootDir $row.rel
        if($row.before){
            CheckClosed
            MatchFile $row.path $row.before
            [IO.File]::Replace($row.next,$row.path,$row.original)
        }else{[IO.File]::Move($row.next,$row.path)}
    }
}
function InspectActive {
    foreach($row in $planRows){
        Write-Output ("SHA-256  "+$row.rel)
        if($row.ini -and (HashFile $row.path) -ne $row.after){
            Write-Output (Msg 'Используются пользовательские настройки.' 'Custom configuration in use.')
        }else{ MatchFile $row.path $row.after }
        if($row.before){MatchFile $row.original $row.before}
    }
}

Require ([Environment]::Is64BitProcess) (Msg 'Нужен Windows PowerShell x64.' 'Requires 64-bit Windows PowerShell.')
$rootDir=[IO.Path]::GetFullPath($Game.Trim().Trim('"')).TrimEnd('\')
if([IO.Path]::GetFileName($rootDir) -ieq 'ACIII.exe'){$rootDir=[IO.Path]::GetDirectoryName($rootDir)}
Require ([IO.Directory]::Exists($rootDir) -and $rootDir -match '^[A-Za-z]:\\.' -and !([IO.File]::GetAttributes($rootDir) -band [IO.FileAttributes]::ReparsePoint)) (Msg 'Укажи локальную папку с ACIII.exe.' 'Select a local directory containing ACIII.exe.')
$lock=New-Object System.Threading.Mutex($false,'Local\ACIII_FrontierKit_1')
$locked=$false
try {
    try {$locked=$lock.WaitOne(0)}catch [Threading.AbandonedMutexException]{$locked=$true}
    Require $locked (Msg 'Установщик уже работает.' 'Another operation is in progress.')
    CheckClosed
    $folder='_FrontierKit_1'
    $vault=Store $rootDir $folder
    $state=Store $rootDir ($folder+'\install.json')
    $scripts=Store $rootDir 'scripts'
    $contents=ReadJson (Store $PSScriptRoot 'Integrity.json')
    ValidatePackage
    $items=ReadJson (Store $PSScriptRoot 'Files.json')
    if($Action -in 'Remove','Verify'){
        Require ([IO.File]::Exists($state)) (Msg 'Нет записи об установке Frontier Kit в этой папке.' 'No Frontier Kit installation here.')
        $record=ReadJson $state
        Require ($record.version -ceq 'fk-1.0' -and $record.madeScripts -is [bool]) 'Unknown installation record'
        $selection=@(CheckSelection $record.modules)
        $madeScripts=$record.madeScripts
    }else{
        $selection=@(CheckSelection $Modules)
        $madeScripts=(![IO.Directory]::Exists($scripts) -and @($selection | Where-Object {$_ -in 'quick','stealth','english','core'}).Count -gt 0)
    }
    $planRows=@(Plan)
    Require ($planRows.Count -gt 0) 'No files selected'
    Write-Output ("Frontier Kit 1.0     "+($selection -join ', '))
    if($Action -ne 'Remove'){
        MatchFile (Store $rootDir 'ACIII.exe') '450b76dea323089077a8bb8f0a9bafd3b7c02f48a46de48811f2f00b63aa13d1'
    }
    switch ($Action) {
        'Remove' {
            UndoPlan
            Write-Output (Msg 'Сборка удалена. Исходные файлы проверены.' 'Kit removed. Original files checked.')
        }
        'Verify' {
            InspectActive
            Write-Output (Msg 'Установленные файлы и резервные копии в порядке.' 'Installed files and backups match.')
        }
        default {
            InspectNew
            if($Action -eq 'Check'){
                Write-Output (Msg 'Проверка пройдена. Ничего не установлено.' 'Preflight passed. No changes were made.')
                return
            }
            $json=@{version='fk-1.0';modules=($selection -join ',');madeScripts=$madeScripts} | ConvertTo-Json
            [void][IO.Directory]::CreateDirectory($vault)
            $stream=[IO.File]::Open($state,'CreateNew','Write','None')
            try {
                $buf=[Text.Encoding]::UTF8.GetBytes($json)
                $stream.Write($buf,0,$buf.Length)
                $stream.Flush($true)
            }finally{$stream.Dispose()}
            try {
                BuildFiles
                CommitFiles
                InspectActive
            }catch{
                $reason=$_.Exception.Message
                try { UndoPlan } catch {throw "$reason | $(Msg 'Не удаляй _FrontierKit_1. Повтори удаление после устранения ошибки' 'Keep _FrontierKit_1. Retry removal after fixing the error') | $($_.Exception.Message)"}
                throw "$reason | $(Msg 'Изменения отменены.' 'Changes rolled back.')"
            }
            Write-Output (Msg 'Готово. Для отката сохрани _FrontierKit_1 и распакованный установщик.' 'Installed. Keep _FrontierKit_1 and the extracted kit for removal.')
        }
    }
}finally{
    if($locked){$lock.ReleaseMutex()}
    $lock.Dispose()
}
