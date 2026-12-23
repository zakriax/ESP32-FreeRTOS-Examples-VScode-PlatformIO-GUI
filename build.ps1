# =============================================================================
# Project      : ESP32 FreeRTOS Examples
# File         : build.ps1
# Author       : Syed Zakria Ibrahim
# Email        : zakria.ibrahim.official@gmail.com
# Description  : Windows GUI utility for building, uploading, cleaning, and
#                monitoring ESP32 FreeRTOS examples using PlatformIO.
# Environment  : Windows PowerShell + Visual Studio Code + PlatformIO
# =============================================================================
# Shortcuts: Ctrl+B Build | Ctrl+U Upload | Ctrl+M Monitor | Ctrl+L Clear | Esc Stop

Add-Type -AssemblyName PresentationFramework, PresentationCore, WindowsBase
Add-Type -Namespace Native -Name Dpi -MemberDefinition '[DllImport("user32.dll")] public static extern bool SetProcessDPIAware();'
[void][Native.Dpi]::SetProcessDPIAware()

$ProjectRoot  = $PSScriptRoot
$SettingsFile = Join-Path $env:LOCALAPPDATA "esp32_freertos_gui.json"

function Stop-WithError([string]$Message) {
    [void][System.Windows.MessageBox]::Show($Message, "Cannot start", "OK", "Error")
    exit
}
if (-not (Test-Path (Join-Path $ProjectRoot "platformio.ini"))) {
    Stop-WithError "platformio.ini was not found.`nRun this script from the repository."
}
$Pio = Get-Command pio -ErrorAction SilentlyContinue
if (-not $Pio) { Stop-WithError "PlatformIO CLI was not found.`nInstall PlatformIO Core and add 'pio' to PATH." }

$Names = @(
    "Industrial Production Line", "Mutex-Based Shared Resource Protection",
    "Production and Inventory Management", "Machine Monitoring Using Queue Sets",
    "Task Notifications", "Machine Monitoring Using Shared Queue",
    "Startup Coordination Using Event Groups", "Industrial Monitoring and Emergency Shutdown",
    "Interrupt-Driven Emergency Shutdown", "UART Communication Using Stream Buffers",
    "Dual-Core Sensor Monitoring", "Industrial Production-Line Controller"
)
$Examples = for ($i = 0; $i -lt $Names.Count; $i++) {
    [pscustomobject]@{ Num = "{0:D2}" -f ($i + 1); Name = $Names[$i]; Env = "example_{0:D2}" -f ($i + 1); State = "Not built"; Color = "#6F8296" }
}

[xml]$Xaml = @'
<Window xmlns="http://schemas.microsoft.com/winfx/2006/xaml/presentation"
        xmlns:x="http://schemas.microsoft.com/winfx/2006/xaml"
        Title="ESP32 FreeRTOS Examples" Width="1320" Height="860" MinWidth="1040" MinHeight="660"
        WindowStartupLocation="CenterScreen" FontFamily="Segoe UI" FontSize="13" Foreground="#E8EEF5"
        UseLayoutRounding="True" TextOptions.TextFormattingMode="Ideal">
  <Window.Background>
    <LinearGradientBrush StartPoint="0,0" EndPoint="1,1">
      <GradientStop Color="#16212E" Offset="0"/><GradientStop Color="#080C12" Offset="1"/>
    </LinearGradientBrush>
  </Window.Background>
  <Window.Resources>
    <Style x:Key="Panel" TargetType="Border">
      <Setter Property="Background" Value="#121C28"/><Setter Property="BorderBrush" Value="#27384B"/>
      <Setter Property="BorderThickness" Value="1"/><Setter Property="CornerRadius" Value="10"/>
      <Setter Property="Padding" Value="14"/>
    </Style>
    <Style TargetType="Button">
      <Setter Property="Background" Value="#2A3C52"/><Setter Property="Foreground" Value="White"/>
      <Setter Property="FontWeight" Value="SemiBold"/><Setter Property="Margin" Value="0,0,8,8"/>
      <Setter Property="Padding" Value="16,10"/><Setter Property="Cursor" Value="Hand"/>
      <Setter Property="Template"><Setter.Value>
        <ControlTemplate TargetType="Button">
          <Border x:Name="Face" Background="{TemplateBinding Background}" CornerRadius="7" BorderThickness="1" BorderBrush="#55FFFFFF">
            <Border CornerRadius="6" Padding="{TemplateBinding Padding}">
              <Border.Background>
                <LinearGradientBrush StartPoint="0,0" EndPoint="0,1">
                  <GradientStop Color="#38FFFFFF" Offset="0"/><GradientStop Color="#05FFFFFF" Offset="0.5"/><GradientStop Color="#40000000" Offset="1"/>
                </LinearGradientBrush>
              </Border.Background>
              <ContentPresenter HorizontalAlignment="Center" VerticalAlignment="Center"/>
            </Border>
          </Border>
          <ControlTemplate.Triggers>
            <Trigger Property="IsMouseOver" Value="True"><Setter TargetName="Face" Property="BorderBrush" Value="#FFD9B45B"/></Trigger>
            <Trigger Property="IsKeyboardFocused" Value="True"><Setter TargetName="Face" Property="BorderBrush" Value="White"/></Trigger>
            <Trigger Property="IsPressed" Value="True"><Setter TargetName="Face" Property="RenderTransform"><Setter.Value><TranslateTransform Y="2"/></Setter.Value></Setter></Trigger>
            <Trigger Property="IsEnabled" Value="False"><Setter TargetName="Face" Property="Opacity" Value="0.35"/></Trigger>
          </ControlTemplate.Triggers>
        </ControlTemplate>
      </Setter.Value></Setter>
    </Style>
  </Window.Resources>
  <Grid Margin="18">
    <Grid.RowDefinitions><RowDefinition Height="Auto"/><RowDefinition/><RowDefinition Height="Auto"/></Grid.RowDefinitions>
    <DockPanel Margin="0,0,0,14">
      <Border DockPanel.Dock="Right" Style="{StaticResource Panel}" Padding="14,8" VerticalAlignment="Center">
        <StackPanel Orientation="Horizontal">
          <Ellipse x:Name="StatusDot" Width="11" Height="11" Fill="#3DDC97" Margin="0,0,9,0"/>
          <TextBlock x:Name="StatusText" Text="Ready" FontWeight="SemiBold"/>
        </StackPanel>
      </Border>
      <StackPanel>
        <TextBlock Text="ESP32 FreeRTOS Examples" FontSize="27" FontWeight="Bold"/>
        <TextBlock Text="Build, upload and monitor with PlatformIO" Foreground="#8FA3B8"/>
      </StackPanel>
    </DockPanel>
    <Grid Grid.Row="1">
      <Grid.ColumnDefinitions><ColumnDefinition Width="320"/><ColumnDefinition/></Grid.ColumnDefinitions>
      <Border Style="{StaticResource Panel}" Margin="0,0,14,0">
        <DockPanel>
          <TextBlock DockPanel.Dock="Top" Text="Search examples" Foreground="#8FA3B8" Margin="0,0,0,5"/>
          <TextBox x:Name="Search" DockPanel.Dock="Top" Padding="8,6" Background="#0A1119" Foreground="White" CaretBrush="White" BorderBrush="#35495F" Margin="0,0,0,10"/>
          <ListBox x:Name="List" Background="Transparent" BorderThickness="0" Foreground="#E8EEF5" HorizontalContentAlignment="Stretch" ScrollViewer.HorizontalScrollBarVisibility="Disabled">
            <ListBox.Resources>
              <SolidColorBrush x:Key="{x:Static SystemColors.HighlightBrushKey}" Color="#245A8C"/>
              <SolidColorBrush x:Key="{x:Static SystemColors.InactiveSelectionHighlightBrushKey}" Color="#245A8C"/>
              <SolidColorBrush x:Key="{x:Static SystemColors.HighlightTextBrushKey}" Color="White"/>
              <SolidColorBrush x:Key="{x:Static SystemColors.InactiveSelectionHighlightTextBrushKey}" Color="White"/>
            </ListBox.Resources>
            <ListBox.ItemTemplate><DataTemplate>
              <DockPanel Margin="3,6">
                <TextBlock Text="{Binding Num}" FontSize="18" FontWeight="Bold" Foreground="#D9B45B" Width="34"/>
                <StackPanel>
                  <TextBlock Text="{Binding Name}" TextWrapping="Wrap"/>
                  <TextBlock Text="{Binding State}" Foreground="{Binding Color}" FontSize="11"/>
                </StackPanel>
              </DockPanel>
            </DataTemplate></ListBox.ItemTemplate>
          </ListBox>
        </DockPanel>
      </Border>
      <Grid Grid.Column="1">
        <Grid.RowDefinitions><RowDefinition Height="Auto"/><RowDefinition Height="Auto"/><RowDefinition/></Grid.RowDefinitions>
        <Border Style="{StaticResource Panel}" Margin="0,0,0,12">
          <Grid>
            <Grid.ColumnDefinitions><ColumnDefinition Width="Auto"/><ColumnDefinition/></Grid.ColumnDefinitions>
            <Viewbox Width="250" Height="130">
              <Canvas Width="250" Height="130">
                <Rectangle Width="250" Height="130" RadiusX="9" RadiusY="9" Fill="#10231F" Stroke="#3B6658" StrokeThickness="2"/>
                <Line X1="14" Y1="10" X2="240" Y2="10" Stroke="#D9B45B" StrokeThickness="8" StrokeDashArray="0.8,0.7"/>
                <Line X1="14" Y1="120" X2="240" Y2="120" Stroke="#D9B45B" StrokeThickness="8" StrokeDashArray="0.8,0.7"/>
                <Rectangle Canvas.Left="18" Canvas.Top="23" Width="142" Height="84" Fill="#070D0C"/>
                <Polyline Points="24,32 46,32 46,45 26,45 26,58 46,58 46,71 26,71 26,84 46,84 46,98" Stroke="#D9B45B" StrokeThickness="3"/>
                <Border Canvas.Left="55" Canvas.Top="28" Width="100" Height="74" CornerRadius="3" BorderBrush="#E8EDF0" BorderThickness="1">
                  <Border.Background>
                    <LinearGradientBrush StartPoint="0,0" EndPoint="1,1">
                      <GradientStop Color="#D5DADD" Offset="0"/><GradientStop Color="#8E979D" Offset="0.45"/><GradientStop Color="#C3C9CD" Offset="0.65"/><GradientStop Color="#737C83" Offset="1"/>
                    </LinearGradientBrush>
                  </Border.Background>
                  <TextBlock Text="ESP32-WROOM" Foreground="#20282E" FontSize="11" FontWeight="Bold" HorizontalAlignment="Center" VerticalAlignment="Center"/>
                </Border>
                <Rectangle Canvas.Left="178" Canvas.Top="65" Width="36" Height="36" Fill="#15191D" Stroke="#59636B"/>
                <Rectangle Canvas.Left="222" Canvas.Top="45" Width="34" Height="40" RadiusX="3" RadiusY="3" Fill="#AEB6BC" Stroke="#E1E5E8"/>
                <Ellipse x:Name="Led" Canvas.Left="188" Canvas.Top="30" Width="15" Height="15" Fill="#3DDC97">
                  <Ellipse.Effect><DropShadowEffect x:Name="Glow" Color="#3DDC97" BlurRadius="22" ShadowDepth="0"/></Ellipse.Effect>
                </Ellipse>
              </Canvas>
            </Viewbox>
            <StackPanel Grid.Column="1" Margin="22,0,0,0" VerticalAlignment="Center">
              <TextBlock x:Name="Title" FontSize="19" FontWeight="SemiBold" TextWrapping="Wrap"/>
              <TextBlock x:Name="EnvText" Foreground="#8FA3B8" Margin="0,0,0,10"/>
              <TextBlock x:Name="RamText" Text="RAM: build to measure"/>
              <ProgressBar x:Name="Ram" Height="9" Margin="0,3,0,8" Background="#0A1119" Foreground="#3EA6FF" BorderThickness="0"/>
              <TextBlock x:Name="FlashText" Text="Flash: build to measure"/>
              <ProgressBar x:Name="Flash" Height="9" Margin="0,3,0,0" Background="#0A1119" Foreground="#D9B45B" BorderThickness="0"/>
            </StackPanel>
          </Grid>
        </Border>
        <StackPanel Grid.Row="1">
          <WrapPanel>
            <Button x:Name="BuildBtn" Content="Build" Background="#1F6FBF"/>
            <Button x:Name="UploadBtn" Content="Upload" Background="#198A63"/>
            <Button x:Name="RunBtn" Content="Upload and monitor" Background="#127D7A"/>
            <Button x:Name="MonitorBtn" Content="Serial monitor" Background="#3D657A"/>
            <Button x:Name="AllBtn" Content="Build all" Background="#6A55B0"/>
            <Button x:Name="CleanBtn" Content="Clean" Background="#A76B1F"/>
            <Button x:Name="CleanAllBtn" Content="Clean all" Background="#8A5212"/>
            <Button x:Name="StopBtn" Content="Stop" Background="#B93445" IsEnabled="False"/>
          </WrapPanel>
          <WrapPanel Margin="0,0,0,8">
            <TextBlock Text="Serial port" VerticalAlignment="Center" Margin="0,0,8,0"/>
            <ComboBox x:Name="Port" Width="120" Foreground="Black" Margin="0,0,8,0"/>
            <Button x:Name="RefreshBtn" Content="Refresh ports" Padding="10,4" Margin="0,0,16,0"/>
            <CheckBox x:Name="KeepGoing" Content="Build/Clean all: continue after failures" Foreground="#E8EEF5" VerticalAlignment="Center" Margin="0,0,16,0"/>
            <Button x:Name="CodeBtn" Content="Open in VS Code" Padding="10,4" Margin="0,0,8,0"/>
            <Button x:Name="FolderBtn" Content="Open folder" Padding="10,4" Margin="0"/>
          </WrapPanel>
        </StackPanel>
        <Border Grid.Row="2" Style="{StaticResource Panel}" Background="#05090E">
          <DockPanel>
            <DockPanel DockPanel.Dock="Top">
              <StackPanel DockPanel.Dock="Right" Orientation="Horizontal">
                <Button x:Name="CopyBtn" Content="Copy" Padding="10,3"/>
                <Button x:Name="SaveBtn" Content="Save log" Padding="10,3"/>
                <Button x:Name="ClearBtn" Content="Clear" Padding="10,3" Margin="0,0,0,8"/>
              </StackPanel>
              <TextBlock x:Name="Counts" Text="0 errors, 0 warnings" Foreground="#8FA3B8" VerticalAlignment="Center"/>
            </DockPanel>
            <RichTextBox x:Name="Log" IsReadOnly="True" Background="Transparent" BorderThickness="0" Foreground="#C9D6E2" FontFamily="Cascadia Mono, Consolas" FontSize="12.5" VerticalScrollBarVisibility="Auto"/>
          </DockPanel>
        </Border>
      </Grid>
    </Grid>
    <DockPanel Grid.Row="2" Margin="0,12,0,0">
      <TextBlock x:Name="Elapsed" DockPanel.Dock="Right" Text="00:00" Width="60" TextAlignment="Right"/>
      <ProgressBar x:Name="Progress" Height="8" Maximum="1" Background="#0A1119" Foreground="#3DDC97" BorderThickness="0"/>
    </DockPanel>
  </Grid>
</Window>
'@

$Window = [Windows.Markup.XamlReader]::Load((New-Object System.Xml.XmlNodeReader $Xaml))
$UI = @{}
foreach ($n in "StatusDot StatusText Search List Led Glow Title EnvText RamText Ram FlashText Flash BuildBtn UploadBtn RunBtn MonitorBtn AllBtn CleanBtn CleanAllBtn StopBtn Port RefreshBtn KeepGoing CodeBtn FolderBtn CopyBtn SaveBtn ClearBtn Counts Log Elapsed Progress".Split()) {
    $UI[$n] = $Window.FindName($n)
}
$Area = [System.Windows.SystemParameters]::WorkArea
$Window.Width  = [Math]::Min(1320, $Area.Width)
$Window.Height = [Math]::Min(860, $Area.Height)
$Brush = New-Object Windows.Media.BrushConverter

$script:Process = $null
$script:Selected = $Examples[0]
$script:Errors = 0
$script:Warnings = 0

function Write-Log([string]$Line) {
    $Color = "#C9D6E2"
    if ($Line -match '(?i)\berror\b|FAILED') { $Color = "#FF6B7A" }
    elseif ($Line -match '(?i)\bwarning\b') { $Color = "#F2C14E" }
    elseif ($Line -match 'SUCCESS') { $Color = "#3DDC97" }
    elseif ($Line -match '^(===|>)') { $Color = "#64B5FF" }
    $Paragraph = New-Object Windows.Documents.Paragraph (New-Object Windows.Documents.Run $Line)
    $Paragraph.Margin = "0"
    $Paragraph.Foreground = $Brush.ConvertFromString($Color)
    $Blocks = $UI.Log.Document.Blocks
    $Blocks.Add($Paragraph)
    if ($Blocks.Count -gt 3000) { [void]$Blocks.Remove($Blocks.FirstBlock) }
    $UI.Log.ScrollToEnd()
}

function Set-Status([string]$Text, [string]$Color) {
    $UI.StatusText.Text = $Text
    $UI.StatusDot.Fill = $Brush.ConvertFromString($Color)
    $UI.Led.Fill = $Brush.ConvertFromString($Color)
    $UI.Glow.Color = [Windows.Media.ColorConverter]::ConvertFromString($Color)
}

function Set-Busy([bool]$Busy) {
    foreach ($n in "BuildBtn UploadBtn RunBtn MonitorBtn AllBtn CleanBtn CleanAllBtn List Search Port RefreshBtn KeepGoing".Split()) {
        $UI[$n].IsEnabled = -not $Busy
    }
    $UI.StopBtn.IsEnabled = $Busy
}

function Update-List {
    $Query = $UI.Search.Text.Trim()
    $Keep = $script:Selected
    $UI.List.ItemsSource = @($Examples | Where-Object { "$($_.Num) $($_.Name)".IndexOf($Query, [StringComparison]::OrdinalIgnoreCase) -ge 0 })
    $UI.List.SelectedItem = $Keep
    $UI.List.Items.Refresh()
}

function Update-Ports {
    $Old = $UI.Port.SelectedItem
    $UI.Port.ItemsSource = @("Auto") + @([System.IO.Ports.SerialPort]::GetPortNames() | Sort-Object -Unique)
    $UI.Port.SelectedItem = $Old
    if ($UI.Port.SelectedIndex -lt 0) { $UI.Port.SelectedIndex = 0 }
}

function Open-Monitor {
    $Root = $ProjectRoot.Replace("'", "''")
    $Command = "Set-Location -LiteralPath '$Root'; pio device monitor -e $($script:Selected.Env)"
    if ($UI.Port.SelectedIndex -gt 0) { $Command += " --port $($UI.Port.SelectedItem)" }
    try {
        Start-Process powershell.exe -ArgumentList "-NoExit", "-ExecutionPolicy", "Bypass", "-Command", "`"$Command`"" -ErrorAction Stop
        Write-Log "> Serial monitor opened for $($script:Selected.Env). Close it before the next upload."
    } catch { Write-Log "ERROR: $($_.Exception.Message)" }
}

function Start-Next {
    $script:Current = $script:Queue.Dequeue()
    $Arguments = @("run", "-e", $script:Current.Env)
    if ($script:Action -in "upload", "run") {
        $Arguments += "-t", "upload"
        if ($UI.Port.SelectedIndex -gt 0) { $Arguments += "--upload-port", $UI.Port.SelectedItem }
    }
    if ($script:Action -in "clean", "cleanall") { $Arguments += "-t", "clean" }

    $script:Current.State = "Running"; $script:Current.Color = "#64B5FF"; $UI.List.Items.Refresh()
    Set-Status "Running $($script:Action) on $($script:Current.Env)" "#3EA6FF"
    Write-Log "=== pio $($Arguments -join ' ')"

    $script:Files = @([IO.Path]::GetTempFileName(), [IO.Path]::GetTempFileName())
    try {
        $script:Process = Start-Process -FilePath $Pio.Source -ArgumentList $Arguments -WorkingDirectory $ProjectRoot -NoNewWindow -PassThru -RedirectStandardOutput $script:Files[0] -RedirectStandardError $script:Files[1] -ErrorAction Stop
        [void]$script:Process.Handle   # keeps ExitCode readable
        $script:Readers = @($script:Files | ForEach-Object {
            New-Object IO.StreamReader (New-Object IO.FileStream($_, 'Open', 'Read', 'ReadWrite'))
        })
        $script:Partial = @("", "")
        $Timer.Start()
    } catch {
        Write-Log "ERROR: $($_.Exception.Message)"
        Complete-Run "Failed to start" "#FF5C6C"
    }
}

function Read-Output([bool]$Final) {
    for ($i = 0; $i -lt 2; $i++) {
        $Lines = ($script:Partial[$i] + $script:Readers[$i].ReadToEnd()) -split "`r?`n|`r"
        $Last = $Lines.Count - 1
        $script:Partial[$i] = $Lines[$Last]
        if ($Final) { $Last++ }
        for ($j = 0; $j -lt $Last; $j++) {
            $Line = $Lines[$j] -replace '\x1B\[[0-9;]*[A-Za-z]', ''
            if (-not $Line) { continue }
            if ($Line -match '^(RAM|Flash):.*?([\d.]+)%\s*(\(.*\))') {
                $Kind = $Matches[1]
                $UI[$Kind].Value = [double]::Parse($Matches[2], [Globalization.CultureInfo]::InvariantCulture)
                $UI["${Kind}Text"].Text = "${Kind}: $($Matches[2])% $($Matches[3])"
            }
            if ($Line -match '(?i)\berror:') { $script:Errors++ }
            if ($Line -match '(?i)\bwarning:') { $script:Warnings++ }
            Write-Log $Line
        }
    }
    $UI.Counts.Text = "$($script:Errors) errors, $($script:Warnings) warnings"
}

function Close-Run {
    $Timer.Stop()
    if ($script:Readers) { $script:Readers | ForEach-Object { $_.Dispose() } }
    if ($script:Files) { Remove-Item $script:Files -ErrorAction SilentlyContinue }
    $script:Readers = $null
    $script:Process = $null
}

function Complete-Run([string]$Text, [string]$Color) {
    Set-Status $Text $Color
    Set-Busy $false
    $script:Watch.Stop()
}

function Start-Operation([string]$Action) {
    if ($script:Process -or -not $script:Selected) { return }
    $Question = @{
        upload   = "Is your ESP32 connected through USB? Continue with upload?"
        run      = "Upload to the ESP32, then open the serial monitor?"
        clean    = "Clean build files for $($script:Selected.Env)?"
        buildall = "Build all 12 examples one after another?"
        cleanall = "Clean build files for all 12 examples?"
    }[$Action]
    if ($Question -and [System.Windows.MessageBox]::Show($Window, $Question, "Confirm", "YesNo", "Question") -ne "Yes") { return }

    $script:Action = $Action
    $script:Queue = New-Object System.Collections.Queue
    if ($Action -in "buildall", "cleanall") { $Examples | ForEach-Object { $script:Queue.Enqueue($_) } }
    else { $script:Queue.Enqueue($script:Selected) }
    $script:Total = $script:Queue.Count
    $script:Failures = 0; $script:Errors = 0; $script:Warnings = 0
    $UI.Log.Document.Blocks.Clear()
    $UI.Progress.Value = 0
    $UI.Progress.IsIndeterminate = ($script:Total -eq 1)
    $script:Watch = [Diagnostics.Stopwatch]::StartNew()
    Set-Busy $true
    Start-Next
}

function Stop-Operation {
    if (-not $script:Process) { return }
    & taskkill.exe /PID $script:Process.Id /T /F 2>&1 | Out-Null
    $script:Current.State = "Stopped"; $script:Current.Color = "#F2C14E"; $UI.List.Items.Refresh()
    Close-Run
    $UI.Progress.IsIndeterminate = $false
    Write-Log "Warning: operation stopped by user."
    Complete-Run "Stopped" "#F2C14E"
}

$Timer = New-Object Windows.Threading.DispatcherTimer
$Timer.Interval = [TimeSpan]::FromMilliseconds(200)
$Timer.Add_Tick({
    $UI.Elapsed.Text = $script:Watch.Elapsed.ToString("mm\:ss")
    $UI.Led.Opacity = if ($script:Watch.ElapsedMilliseconds % 1000 -lt 500) { 1 } else { 0.3 }
    $Done = $script:Process.HasExited
    Read-Output $Done
    if (-not $Done) { return }

    $script:Process.WaitForExit()
    $Ok = $script:Process.ExitCode -eq 0
    Close-Run
    $UI.Led.Opacity = 1
    if ($Ok) {
        $State = @{ build = "Built"; buildall = "Built"; upload = "Uploaded"; run = "Uploaded"; clean = "Cleaned"; cleanall = "Cleaned" }[$script:Action]
        $script:Current.State = "$State at $(Get-Date -Format 'dd MMM HH:mm')"; $script:Current.Color = "#3DDC97"
        Write-Log "[SUCCESS] $($script:Current.Env)"
    } else {
        $script:Failures++
        $script:Current.State = "Failed at $(Get-Date -Format 'dd MMM HH:mm')"; $script:Current.Color = "#FF6B7A"
        Write-Log "[FAILED] $($script:Current.Env)"
    }
    $UI.List.Items.Refresh()
    $UI.Progress.Value = ($script:Total - $script:Queue.Count) / $script:Total

    if ($script:Queue.Count -and ($Ok -or $UI.KeepGoing.IsChecked)) { Start-Next; return }
    $UI.Progress.IsIndeterminate = $false
    $UI.Progress.Value = 1
    if ($script:Failures) { Complete-Run "Failed: $($script:Failures) example(s)" "#FF5C6C" }
    else {
        Complete-Run "Completed successfully" "#3DDC97"
        if ($script:Action -eq "run") { Open-Monitor }
    }
})

$UI.List.Add_SelectionChanged({
    $Item = $UI.List.SelectedItem
    if (-not $Item -or ($Item -eq $script:Selected -and $UI.Title.Text)) { return }
    $script:Selected = $Item
    $UI.Title.Text = $Item.Name
    $UI.EnvText.Text = "Environment $($Item.Env)"
    $UI.Ram.Value = 0; $UI.Flash.Value = 0
    $UI.RamText.Text = "RAM: build to measure"; $UI.FlashText.Text = "Flash: build to measure"
})
$UI.Search.Add_TextChanged({ Update-List })
$UI.BuildBtn.Add_Click({ Start-Operation "build" })
$UI.UploadBtn.Add_Click({ Start-Operation "upload" })
$UI.RunBtn.Add_Click({ Start-Operation "run" })
$UI.AllBtn.Add_Click({ Start-Operation "buildall" })
$UI.CleanBtn.Add_Click({ Start-Operation "clean" })
$UI.CleanAllBtn.Add_Click({ Start-Operation "cleanall" })
$UI.StopBtn.Add_Click({ Stop-Operation })
$UI.MonitorBtn.Add_Click({ Open-Monitor })
$UI.RefreshBtn.Add_Click({ Update-Ports })
$UI.ClearBtn.Add_Click({ $UI.Log.Document.Blocks.Clear() })
$UI.CopyBtn.Add_Click({
    $Text = (New-Object Windows.Documents.TextRange($UI.Log.Document.ContentStart, $UI.Log.Document.ContentEnd)).Text
    if ($Text) { [System.Windows.Clipboard]::SetText($Text) }
})
$UI.SaveBtn.Add_Click({
    $Dialog = New-Object Microsoft.Win32.SaveFileDialog
    $Dialog.Filter = "Log file (*.log)|*.log"
    $Dialog.FileName = "$($script:Selected.Env)_$(Get-Date -Format yyyyMMdd_HHmm).log"
    if ($Dialog.ShowDialog()) {
        (New-Object Windows.Documents.TextRange($UI.Log.Document.ContentStart, $UI.Log.Document.ContentEnd)).Text | Set-Content $Dialog.FileName
    }
})
$UI.CodeBtn.Add_Click({
    if (Get-Command code -ErrorAction SilentlyContinue) { & code $ProjectRoot }
    else { Write-Log "Warning: 'code' was not found in PATH." }
})
$UI.FolderBtn.Add_Click({ Invoke-Item -LiteralPath $ProjectRoot })

$Window.Add_PreviewKeyDown({
    param($Source, $Key)
    if ($Key.Key -eq "Escape") { Stop-Operation }
    if ([Windows.Input.Keyboard]::Modifiers -ne "Control") { return }
    switch ([string]$Key.Key) {
        "B" { Start-Operation "build";  $Key.Handled = $true }
        "U" { Start-Operation "upload"; $Key.Handled = $true }
        "M" { if (-not $script:Process) { Open-Monitor }; $Key.Handled = $true }
        "L" { $UI.Log.Document.Blocks.Clear(); $Key.Handled = $true }
    }
})

$Window.Add_Closing({
    Stop-Operation
    @{ Env = $script:Selected.Env; Port = $UI.Port.SelectedItem; Results = @($Examples | Select-Object Env, State, Color) } | ConvertTo-Json -Depth 3 | Set-Content $SettingsFile -ErrorAction SilentlyContinue
})

$env:PYTHONUNBUFFERED = "1"
$env:PLATFORMIO_NO_ANSI = "true"
Update-Ports
$Saved = try { Get-Content $SettingsFile -Raw -ErrorAction Stop | ConvertFrom-Json } catch { $null }
foreach ($Result in $Saved.Results) {
    $Item = $Examples | Where-Object { $_.Env -eq $Result.Env }
    if ($Item) { $Item.State = $Result.State; $Item.Color = $Result.Color }
}
$Start = $Examples | Where-Object { $_.Env -eq $Saved.Env }
if ($Start) { $script:Selected = $Start }
if ($Saved.Port -and $UI.Port.Items.Contains($Saved.Port)) { $UI.Port.SelectedItem = $Saved.Port }
Update-List
Write-Log "> PlatformIO detected. Select an example and choose an action."
[void]$Window.ShowDialog()
