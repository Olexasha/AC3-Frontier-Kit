# Windows PowerShell 5.1, STA. Keep the engine off the WPF dispatcher thread.
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName WindowsBase, PresentationCore, PresentationFramework
$window = [Windows.Markup.XamlReader]::Parse([IO.File]::ReadAllText((Join-Path $PSScriptRoot 'UI.xaml')))
$ui = @{}
foreach ($name in ('Terrain Scaler Canvas Guide GuideLabel Ru En Hint Folder Browse ModulesLabel Count Defaults DefaultLabel ModulesGrid Requirements LogTitle StateDot Status Log Progress Verify Remove Check Install' -split ' ')) {
    $ui[$name] = $window.FindName($name)
}
$work = [Windows.SystemParameters]::WorkArea
$scale = [Math]::Min(1.0, [Math]::Min(($work.Width - 34) / 1000, ($work.Height - 54) / 718))
$window.Width = [Math]::Floor(1000 * $scale) + 18
$window.Height = [Math]::Floor(718 * $scale) + 40
$kit = @{
    Lang = if ([Globalization.CultureInfo]::CurrentUICulture.TwoLetterISOLanguageName -eq 'ru') {'ru'} else {'en'}
    Game = ''
    Engine = Join-Path $PSScriptRoot 'Engine.ps1'
    Guide = Join-Path (Split-Path -Parent $PSScriptRoot) 'Guide.html'
    Status = 'Ready'
    Task = $null
    Cards = [ordered]@{}
    Defaults = @('quick','stealth','english','core','frontier','audio')
    Timer = [Windows.Threading.DispatcherTimer]::new()
    LogStarted = $false
}
$labels = @{
    ru = @{
        quick = 'Быстрый выбор','Колесо мыши и боковые кнопки для оружия и гаджетов'
        hud = 'Панель быстрого выбора','Значки соседних предметов и корабельных снарядов'
        stealth = 'Скрытность','X — присесть или встать, Shift — выйти из приседа'
        english = 'Английские клавиши','Подсказки на латинице при любой раскладке'
        core = 'Рекруты и торговля','Экипировка, бой, опыт за контракты и товары Мириам'
        frontier = 'Вызов во Фронтире','Q — позвать рекрутов во Фронтире'
        areas = 'Ещё 12 локаций','Вызов на дополнительных сухопутных картах'
        audio = 'Музыка точек обзора','Завершение темы вышек и усиление музыки на 3 дБ'
        Guide = 'Руководство'
        Browse = 'Выбрать ACIII.exe'
        Hint = 'Выбери ACIII.exe в корневой папке игры'
        Modules = 'Модули'
        Defaults = 'По умолчанию'
        LogTitle = 'ЖУРНАЛ'
        Check = 'Проверить'
        Install = 'Установить'
        Verify = 'Проверить установленное'
        Remove = 'Удалить сборку'
        Depend = 'Потребуется'
        Boston = 'исходный архив Бостона'
        Nothing = 'Выбери модули для установки. Для проверки и удаления установленной сборки выбор не нужен.'
        Internal = 'Дополнительные библиотеки не нужны.'
        Ready = 'Ожидание'
        Busy = 'Выполняется…'
        Failed = 'Ошибка'
        Done = 'Готово'
        Intro = "Закрой игру, выбери ACIII.exe и нажми «Проверить». Проверка выбранных модулей не меняет файлы."
        NotGame = 'Выбери именно ACIII.exe из Assassinʼs Creed III Remastered.'
        MissingGuide = 'Не найден файл Guide.html. Распакуй архив целиком.'
        ConfirmInstall = 'Установить выбранные модули?'
        ConfirmRemove = 'Удалить все установленные модули Frontier Kit и восстановить резервные копии?'
        ConfirmTitle = 'Подтверждение'
        Close = 'Дождись завершения операции перед выходом.'
        CheckTip = 'Проверить совместимость выбранных модулей до установки'
        VerifyTip = 'Сверить файлы всего установленного набора Frontier Kit'
        RemoveTip = 'Удалить весь установленный набор независимо от галочек'
        HudNote = 'Панель требует «Быстрый выбор». Галочки связаны автоматически.'
    }
    en = @{
        quick = 'QuickSelect','Mouse wheel and thumb buttons for weapons and tools'
        hud = 'QuickSelect HUD','Preview nearby items and naval ammunition'
        stealth = 'Stealth','X toggles crouch, Shift returns to standing'
        english = 'English key prompts','Latin key labels with any keyboard layout'
        core = 'Recruits and trade','Loadouts, combat, contract XP and Myriamʼs wares'
        frontier = 'Frontier recruits','Press Q to call recruits in the Frontier'
        areas = '12 extra locations','Call recruits on additional land maps'
        audio = 'Viewpoint music','End the viewpoint loop and boost music by 3 dB'
        Guide = 'Guide'
        Browse = 'Select ACIII.exe'
        Hint = 'Choose ACIII.exe in the game folder'
        Modules = 'Modules'
        Defaults = 'Restore defaults'
        LogTitle = 'ACTIVITY'
        Check = 'Check'
        Install = 'Install'
        Verify = 'Verify installation'
        Remove = 'Uninstall kit'
        Depend = 'Required'
        Boston = 'original Boston archive'
        Nothing = 'Select modules to install. You can verify or uninstall the current kit without selecting modules.'
        Internal = 'No additional libraries are required.'
        Ready = 'Ready'
        Busy = 'Working…'
        Failed = 'Failed'
        Done = 'Complete'
        Intro = 'Close the game, choose ACIII.exe and click Check. The compatibility check leaves your files untouched.'
        NotGame = 'Choose ACIII.exe from Assassinʼs Creed III Remastered.'
        MissingGuide = 'Guide.html is missing. Extract the entire archive.'
        ConfirmInstall = 'Install the selected modules?'
        ConfirmRemove = 'Uninstall all Frontier Kit modules and restore the backups?'
        ConfirmTitle = 'Confirm'
        Close = 'Wait for the current operation to finish before closing.'
        CheckTip = 'Check compatibility of the selected modules before installation'
        VerifyTip = 'Verify the entire installed Frontier Kit'
        RemoveTip = 'Remove the entire installed kit regardless of the checkboxes'
        HudNote = 'HUD requires QuickSelect. The two checkboxes are linked automatically.'
    }
}
foreach ($n in 0..16) {
    $line = [Windows.Shapes.Path]::new()
    $line.Stroke = '#4FBECC'
    $line.StrokeThickness = if ($n % 5 -eq 0) {1.1} else {0.7}
    $line.Opacity = if ($n % 5 -eq 0) {0.27} else {0.14}
    $line.Data = 'M0,-75 C30,-5 50,-30 80,40 S185,48 210,107 S190,145 300,174'
    $line.RenderTransform = [Windows.Media.TranslateTransform]::new(396+($n*17), 3-($n*5))
    [void]$ui.Terrain.Children.Add($line)
}
$glyphs = [ordered]@{
    quick = 'M12,1 A8,8 0 0 1 20,9 L20,17 A8,8 0 0 1 4,17 L4,9 A8,8 0 0 1 12,1Z M12,1V6 M12,6 A1.5,1.5 0 0 1 13.5,7.5 V10 A1.5,1.5 0 0 1 10.5,10 V7.5 A1.5,1.5 0 0 1 12,6 M1,8V13'
    hud = 'M1,10 V4 H7 M19,4 H25 V10 M25,16 V22 H19 M7,22 H1 V16 M13,6 L20,13 13,20 6,13 Z M11,13H15'
    stealth = 'M2,2 L24,24 M5,8 L1,13 Q10,26 20,19 M9,6 Q18,3 25,13 L22,16 M8,11 A5,5 0 0 0 15,18 M13,8 A5,5 0 0 1 18,13'
    english = 'M3,4 H23 Q25,4 25,6 V20 Q25,22 23,22 H3 Q1,22 1,20 V6 Q1,4 3,4Z M5,9 H7 M10,9 H12 M15,9 H17 M20,9 H22 M5,13 H7 M10,13 H12 M15,13 H17 M20,13 H22 M7,17 H19'
    core = 'M13,3 A4,4 0 1 0 13,11 A4,4 0 1 0 13,3 M6,23 V21 A7,7 0 0 1 20,21 V23 Z M5,6 A3,3 0 1 0 5,12 M21,6 A3,3 0 1 1 21,12 M6,15 A5,5 0 0 0 1,20 H3 M20,15 A5,5 0 0 1 25,20 H23'
    frontier = 'M1,18 L9,3 13,10 17,5 25,18 1,18 Z M5,11 L9,12 12,9 M13,10 L17,16 M5,22H21'
    areas = 'M1,5 L9,2 17,5 25,2 V21 L17,24 9,21 1,24 Z M9,2V21 M17,5V24'
    audio = 'M3,10 V16 M8,6 V20 M13,1 V25 M18,6 V20 M23,10 V16'
}
foreach ($id in $glyphs.Keys) {
    $index = $kit.Cards.Count
    $button = [Windows.Controls.CheckBox]::new()
    $button.Style = $window.FindResource('module')
    $button.Tag = [Windows.Media.Geometry]::Parse($glyphs[$id])
    $button.Margin = '0,0,0,8'
    $button.IsChecked = $kit.Defaults -contains $id
    [Windows.Controls.Grid]::SetRow($button,($index % 4))
    [Windows.Controls.Grid]::SetColumn($button, $(if($index -lt 4){0}else{2}))
    $content = [Windows.Controls.StackPanel]::new()
    $heading = [Windows.Controls.StackPanel]::new()
    $heading.Orientation = 'Horizontal'
    $titleBlock = [Windows.Controls.TextBlock]::new()
    $titleBlock.Foreground='#EEF7FC'
    $titleBlock.FontWeight='SemiBold'
    $titleBlock.FontSize=15.5
    [void]$heading.Children.Add($titleBlock)
    $description = [Windows.Controls.TextBlock]::new()
    $description.Foreground='#ACC3D0'
    $description.FontSize=13.25
    $description.Margin='0,2,0,0'
    [void]$content.Children.Add($heading)
    [void]$content.Children.Add($description)
    $button.Content=$content
    [void]$ui.ModulesGrid.Children.Add($button)
    $kit.Cards[$id] = @{Button=$button; Title=$titleBlock; Info=$description}
}

function Get-KitModules {
    foreach ($id in $kit.Cards.Keys) { if ($kit.Cards[$id].Button.IsChecked) { $id } }
}

function Update-KitSelection {
    $s = $labels[$kit.Lang]
    $chosen = @(Get-KitModules)
    $ui.Count.Text = "$($chosen.Count) / 8"
    $deps = @()
    if ($chosen -match '^(quick|stealth|english|core)$') { $deps += 'Ultimate ASI Loader x64 (dinput8.dll)' }
    if ($chosen -contains 'hud') { $deps += 'ReShade full add-on' }
    if ($chosen -match '^(areas|frontier)$') { $deps += $s.Boston }
    $ui.Requirements.Text = if (-not $chosen.Count) {$s.Nothing} elseif ($deps.Count) {$s.Depend + '   ·   ' + ($deps -join '   ·   ')} else {$s.Internal}
    $ui.Install.IsEnabled = $ui.Check.IsEnabled = ($chosen.Count -gt 0 -and $null -eq $kit.Task)
}

function Set-KitStatus($state) {
    $kit.Status = $state
    $ui.Status.Text = $labels[$kit.Lang][$state]
    $ui.Status.Foreground = $ui.StateDot.Fill = switch ($state) {
        'Failed' {'#FF9B8F'}
        'Busy'   {'#F8CA7A'}
        'Done'   {'#73E0D3'}
        default  {'#A6BECC'}
    }
}

function Set-KitLanguage($language) {
    $kit.Lang = $language
    $s = $labels[$language]
    foreach ($key in @('Browse','Check','Install','Verify','Remove')) { $ui[$key].Content = $s[$key] }
    $ui.GuideLabel.Text = $s.Guide
    $ui.Hint.Text = $s.Hint
    $ui.ModulesLabel.Text = $s.Modules
    $ui.DefaultLabel.Text = $s.Defaults
    $ui.LogTitle.Text = $s.LogTitle
    $ui.Check.ToolTip = $s.CheckTip
    $ui.Verify.ToolTip = $s.VerifyTip
    $ui.Remove.ToolTip = $s.RemoveTip
    $kit.Cards.hud.Button.ToolTip = $s.HudNote
    $kit.Cards.quick.Button.ToolTip = $s.HudNote
    foreach ($key in @('Ru','En')) {
        $ui[$key].Foreground = if ($key -eq $language) {'#09252C'} else {'#CCDBE7'}
        $ui[$key].Background = if ($key -eq $language) {'#73E0D3'} else {'#142A39'}
        $ui[$key].BorderBrush = if ($key -eq $language) {'#73E0D3'} else {'#385464'}
    }
    foreach ($id in $kit.Cards.Keys) {
        $kit.Cards[$id].Title.Text = $s[$id][0]
        $kit.Cards[$id].Info.Text = $s[$id][1]
        [Windows.Automation.AutomationProperties]::SetName($kit.Cards[$id].Button, $s[$id][0])
    }
    if (-not $kit.LogStarted) { $ui.Log.Text = $s.Intro }
    Set-KitStatus $kit.Status
    Update-KitSelection
}

function Set-KitBusy([bool]$value) {
    foreach ($id in @('ModulesGrid','Defaults','Ru','En','Verify','Remove','Browse')) { $ui[$id].IsEnabled = -not $value }
    $ui.Progress.IsIndeterminate = $value
    $ui.Progress.Visibility = if ($value) {'Visible'} else {'Hidden'}
    Update-KitSelection
}

function Write-KitLog([string]$line) {
    $kit.LogStarted=$true
    if ($ui.Log.Text.Length -gt 0) { $ui.Log.AppendText([Environment]::NewLine) }
    $ui.Log.AppendText($line)
    $ui.Log.ScrollToEnd()
}
function Report-KitError([string]$message) {
    Set-KitStatus 'Failed'
    Write-KitLog $message
}

function Select-KitPath {
    $s = $labels[$kit.Lang]
    $pick = [Microsoft.Win32.OpenFileDialog]::new()
    $pick.Title = $s.Browse
    $pick.Filter = 'Assassinʼs Creed III Remastered (ACIII.exe)|ACIII.exe'
    $pick.CheckFileExists = $true
    $pick.Multiselect = $false
    if ($kit.Game) { $pick.InitialDirectory = $kit.Game }
    if ($pick.ShowDialog($window) -ne $true) {return}
    if ([IO.Path]::GetFileName($pick.FileName) -ine 'ACIII.exe') {Report-KitError $s.NotGame; return}
    $kit.Game = [IO.Path]::GetDirectoryName($pick.FileName)
    $ui.Folder.Text = $kit.Game
    $ui.Folder.ToolTip = $kit.Game
    $ui.Folder.ScrollToEnd()
    $ui.Hint.Visibility = 'Collapsed'
    $kit.LogStarted = $false
    $ui.Log.Text = $s.Intro
    Set-KitStatus 'Ready'
}

function Start-KitTask([string]$operation) {
    if ($null -ne $kit.Task) { return }
    $s = $labels[$kit.Lang]
    if (-not $kit.Game) {
        Select-KitPath
        if (-not $kit.Game) {return}
    }
    $chosen = @(Get-KitModules)
    if ($operation -in @('Check','Install') -and $chosen.Count -eq 0) {return}
    if ($operation -in @('Install','Remove')) {
        $msg = $s['Confirm' + $operation] + [Environment]::NewLine + [Environment]::NewLine + $kit.Game
        if ($operation -eq 'Install') {
            $msg += [Environment]::NewLine + [Environment]::NewLine + (($chosen | ForEach-Object {$s[$_][0]}) -join ', ')
        }
        if ([Windows.MessageBox]::Show($window,$msg,$s.ConfirmTitle,'YesNo','Question','No') -ne 'Yes') {return}
    }
    $ui.Log.Clear()
    Write-KitLog ($s[$operation] + '   /   ' + $kit.Game)
    $runner = $null
    try {
        $runner = [PowerShell]::Create()
        $queue = [Collections.Concurrent.ConcurrentQueue[string]]::new()
        $scriptText = {
            param($engineFile, $operationName, $gameRoot, $selected, $locale, $outputQueue)
            $ErrorActionPreference = 'Stop'
            & $engineFile -Action $operationName -Game $gameRoot -Modules $selected -Lang $locale |
                ForEach-Object { $outputQueue.Enqueue([string]$_) }
        }
        [void]$runner.AddScript($scriptText.ToString()).AddArgument($kit.Engine).AddArgument($operation).AddArgument($kit.Game).AddArgument(($chosen -join ',')).AddArgument($kit.Lang).AddArgument($queue)
        $kit.Task = @{Runner=$runner; Queue=$queue; Handle=$runner.BeginInvoke()}
        Set-KitBusy $true
        Set-KitStatus 'Busy'
        $kit.Timer.Start()
    } catch {
        if ($runner) {$runner.Dispose()}
        $kit.Task = $null
        Set-KitBusy $false
        Report-KitError $_.Exception.GetBaseException().Message
    }
}

function Update-KitTask {
    $job = $kit.Task
    if ($null -eq $job) { return }
    $done = $job.Handle.IsCompleted
    $line = ''
    while ($job.Queue.TryDequeue([ref]$line)) { Write-KitLog $line }
    if (-not $done) { return }
    $kit.Timer.Stop()
    try {
        [void]$job.Runner.EndInvoke($job.Handle)
        if ($job.Runner.Streams.Error.Count -gt 0) { throw $job.Runner.Streams.Error[0].Exception }
        Set-KitStatus 'Done'
        Write-KitLog $labels[$kit.Lang].Done
    } catch {
        Report-KitError $_.Exception.GetBaseException().Message
    } finally {
        $job.Runner.Dispose()
        $kit.Task = $null
        Set-KitBusy $false
    }
}

$kit.Timer.Interval = [TimeSpan]::FromMilliseconds(125)
$kit.Timer.Add_Tick({Update-KitTask})
$ui.En.Add_Click({Set-KitLanguage 'en'})
$ui.Ru.Add_Click({Set-KitLanguage 'ru'})
$ui.Guide.Add_Click({
    try {
        if (-not [IO.File]::Exists($kit.Guide)) {throw $labels[$kit.Lang].MissingGuide}
        $page=if($kit.Lang -eq 'en'){[IO.Path]::Combine([IO.Path]::GetDirectoryName($kit.Guide),'Guide-EN.html')}else{$kit.Guide}
        Start-Process -FilePath $page
    } catch {Report-KitError $_.Exception.GetBaseException().Message}
})
$ui.Browse.Add_Click({Select-KitPath})
$ui.Folder.Add_MouseDoubleClick({if (-not $kit.Task) {Select-KitPath}})
$ui.Defaults.Add_Click({
    foreach ($id in $kit.Cards.Keys) { $kit.Cards[$id].Button.IsChecked = $kit.Defaults -contains $id }
    Update-KitSelection
})
$kit.Cards.hud.Button.Add_Checked({$kit.Cards.quick.Button.IsChecked = $true})
$kit.Cards.quick.Button.Add_Unchecked({$kit.Cards.hud.Button.IsChecked = $false})
foreach ($card in $kit.Cards.Values) {
    $card.Button.Add_Checked({Update-KitSelection})
    $card.Button.Add_Unchecked({Update-KitSelection})
}
$ui.Check.Add_Click({Start-KitTask 'Check'})
$ui.Install.Add_Click({Start-KitTask 'Install'})
$ui.Verify.Add_Click({Start-KitTask 'Verify'})
$ui.Remove.Add_Click({Start-KitTask 'Remove'})
$window.Add_Closing({
    if ($null -ne $kit.Task) {
        $_.Cancel = $true
        Write-KitLog $labels[$kit.Lang].Close
    }
})
Set-KitLanguage $kit.Lang
if ($MyInvocation.InvocationName -ne '.') { [void]$window.ShowDialog() }
