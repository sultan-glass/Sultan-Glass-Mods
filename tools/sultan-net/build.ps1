# Builds Sultan Net.exe beside this file.
$fw = "$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319"; $md = "$env:WINDIR\System32\WinMetadata"
& "$fw\csc.exe" /nologo /target:winexe /platform:x64 /optimize+ /utf8output "/out:$PSScriptRoot\Sultan Net.exe" `
  "/r:$fw\WPF\PresentationFramework.dll" "/r:$fw\WPF\PresentationCore.dll" "/r:$fw\WPF\WindowsBase.dll" "/r:$fw\System.Xaml.dll" `
  "/r:$fw\System.Runtime.dll" "/r:$fw\System.Runtime.WindowsRuntime.dll" "/r:$md\Windows.Foundation.winmd" "/r:$md\Windows.Devices.winmd" "/r:$md\Windows.System.winmd" `
  "$PSScriptRoot\Core.cs" "$PSScriptRoot\App.cs"
