# Run as administrator (Install.cmd does it). Builds, installs or updates Sultan Net. -Mode off removes it.
param([ValidateSet('on', 'off')][string]$Mode = 'on')
$ErrorActionPreference = 'Stop'
$dir = "$env:ProgramFiles\Sultan Net"; $exe = "$dir\Sultan Net.exe"; $task = 'Sultan Net'
$link = "$env:APPDATA\Microsoft\Windows\Start Menu\Programs\Sultan Net.lnk"
try {
    if ($Mode -eq 'on') {
        & "$PSScriptRoot\build.ps1"
        if ($LASTEXITCODE -ne 0) { throw 'The program was not built.' }
    }
    if (Test-Path $exe) {
        Start-Process $exe --quit -Wait
        # Leaves by itself and gives the choice of the line back to Windows.
        for ($i = 0; $i -lt 20 -and (Get-Process 'Sultan Net' -ErrorAction SilentlyContinue | Where-Object Path -eq $exe); $i++) { Start-Sleep -m 250 }
        Get-Process 'Sultan Net' -ErrorAction SilentlyContinue | Where-Object Path -eq $exe | Stop-Process -Force
    }
    if ($Mode -eq 'off') {
        if (Test-Path $exe) { Start-Process $exe --reset -Wait }
        Unregister-ScheduledTask $task -Confirm:$false -ErrorAction SilentlyContinue
        Remove-Item $link, $exe -ErrorAction SilentlyContinue
        'Removed. Now disable the mod in Windhawk.'
    } else {
        # In Program Files only an administrator can replace a program that starts with full rights.
        $null = New-Item -ItemType Directory $dir -Force
        Copy-Item "$PSScriptRoot\Sultan Net.exe" $exe -Force
        $user = [Security.Principal.WindowsIdentity]::GetCurrent().Name
        $set = New-ScheduledTaskSettingsSet -AllowStartIfOnBatteries -DontStopIfGoingOnBatteries -ExecutionTimeLimit 0 -Priority 5 -RestartCount 3 -RestartInterval (New-TimeSpan -Minutes 1)
        $null = Register-ScheduledTask $task -Force -Action (New-ScheduledTaskAction -Execute $exe) -Trigger (New-ScheduledTaskTrigger -AtLogOn -User $user) `
            -Principal (New-ScheduledTaskPrincipal -UserId $user -LogonType Interactive -RunLevel Highest) -Settings $set
        Start-ScheduledTask $task
        $s = (New-Object -ComObject WScript.Shell).CreateShortcut($link); $s.TargetPath = $exe; $s.Save()
        'Installed.'
    }
} catch { "ERROR $_" }
Read-Host 'Press Enter to close'
