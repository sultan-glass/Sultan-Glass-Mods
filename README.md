<p align="center">
  <img src="images/banner.png" alt="Sultan Glass Mods" width="100%">
</p>

<p align="center">
  <img src="https://img.shields.io/badge/Windows%2011-2B5278?style=flat-square" alt="Windows 11">
  <a href="https://windhawk.net"><img src="https://img.shields.io/badge/Windhawk-1.7.3%2B-3B73A3?style=flat-square&labelColor=1D2D3F" alt="Windhawk 1.7.3+"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-GPL--3.0-3B73A3?style=flat-square&labelColor=1D2D3F" alt="GPL-3.0"></a>
</p>

<p align="center"><b>English</b> &nbsp;·&nbsp; <a href="README.ru.md">Русский</a></p>

<p align="center">Thirteen <a href="https://windhawk.net">Windhawk</a> mods for Telegram, Discord, menus, Settings, Task Manager and the taskbar.<br>Backgrounds become see-through, text stays sharp. Take only the ones you like.</p>

<p align="center">
  <a href="https://github.com/sultan-glass/Sultan-Glass-Mods/releases/latest"><img src="https://img.shields.io/badge/Download-0078D4?style=for-the-badge" alt="Download" height="36"></a>
</p>

<p align="center"><a href="#screenshots">Screenshots</a> &nbsp;·&nbsp; <a href="#mods">Mods</a> &nbsp;·&nbsp; <a href="#installation">Installation</a> &nbsp;·&nbsp; <a href="#details">Details</a> &nbsp;·&nbsp; <a href="#license-and-credits">License and credits</a></p>

<p align="center">
  <img src="images/telegram-before-after.png" alt="Telegram" width="100%">
  <br>
  <sub>Left: the usual dark theme. Right: with the mod. The chat and the wallpaper are drawn, the colors come from the mod itself.</sub>
</p>

## Screenshots

<p align="center">
  <img src="images/discord.png" alt="Discord" width="100%">
  <br>
  <sub>Discord. This one is a drawing with the darkness and tint from the settings file, so no real chats are shown.</sub>
</p>

| Windows Settings | Media Player |
| :---: | :---: |
| <img src="images/settings.png" alt="Windows Settings"> | <img src="images/media-player.png" alt="Media Player"> |

| Task Manager | Plain Folders* |
| :---: | :---: |
| <img src="images/task-manager.png" alt="Task Manager"> | <img src="images/folders.png" alt="Plain Folders*"> |

<p align="center">
  <img src="images/menu-and-taskbar.png" alt="Context menu, volume bar, the bin beside the network icon, and quick settings with the brightness slider">
  <br>
  <sub>Context menu, volume bar, the bin beside the network icon, and quick settings with the brightness slider</sub>
</p>

<p align="center">
  <img src="images/sultan-net.png" alt="Sultan Net, the window of the network icon">
  <br>
  <sub>Sultan Net, the window that opens from the network icon. The numbers and the network name are made up.</sub>
</p>

<p align="center"><sub>Except for Discord, these are real screenshots over a drawn wallpaper, from a Russian Windows. Account details and program names are painted over.<br>* The mod only changes the folder icons. The window itself is blurred by <a href="https://github.com/Maplespe/ExplorerBlurMica">ExplorerBlurMica</a>, which is not part of this set.</sub></p>

## Mods

### Made for this collection

| Mod | What it does |
| --- | --- |
| [Telegram Acrylic](mods/telegram-acrylic-sultan.wh.cpp) | See-through background in Telegram Desktop. Text, pictures and messages stay solid. Calm blue colors, which you can change |
| [Discord Blur](mods/discord-blur-sultan.wh.cpp) | Clear blur instead of the thick Windows acrylic. Needs [Vencord](https://vencord.dev) |
| [Widgets Board Glass](mods/widgets-glass-sultan.wh.cpp) | See-through widgets board, as small as the weather card |
| [Tray And Volume Glass](mods/small-glass-sultan.wh.cpp) | See-through panel of hidden tray icons and volume bar |
| [Quick Settings Brightness](mods/quick-brightness-sultan.wh.cpp) | Brightness slider for an external monitor above the volume (Win+A). The monitor must support DDC/CI |
| [Tray Bin Beside Network](mods/tray-bin-sultan.wh.cpp) | Keeps the MiniBin recycle bin icon next to the network icon |
| [Plain Folders](mods/plain-folders-sultan.wh.cpp) | Folders keep their own icon at every size, without a preview of their contents |
| [Folder Sound](mods/folder-sound-sultan.wh.cpp) | Sounds for new folder windows, Refresh, typing, the mouse wheel and windows. Notices key presses to play a sound, [does not save or send them](#details) |

### Mod with its own program (trial version)

| Mod | What it does |
| --- | --- |
| [Internet Speed On Network Click](mods/net-click-sultan.wh.cpp) | A click on the network icon opens the current speed, a speed test and the choice between cable, Wi-Fi and phone. Works only together with the program [Sultan Net](tools/sultan-net), see the [Details](#details) |

### Changed versions of other people's mods

The main work here belongs to the original authors. If the original is enough for you, use the original.

| Mod | Original | What is different |
| --- | --- | --- |
| [Explorer Translucent Menus](mods/explorer-translucent-menus-sultan.wh.cpp) | [alkali210](https://github.com/alkali210), GPL-3.0-or-later | Light blur with a 10% shade |
| [Windows 11 Settings Styler](mods/windows-11-settings-styler-sultan.wh.cpp) | [m417z](https://github.com/m417z), GPL-3.0 | Shows the desktop behind the window, also while it is inactive |
| [Media Player Glass](mods/mediaplayer-glass-sultan.wh.cpp) | [m417z](https://github.com/m417z), GPL-3.0 | The Settings Styler, adapted to the Windows 11 Media Player |
| [Translucent Task Manager](mods/translucent-taskmgr-sultan.wh.cpp) | [Andrey Gritsay](https://github.com/Andreigr0/translucent-taskmgr), MIT | Light blur, own window buttons |

Please report problems with these versions here, not to the original authors.

## Installation

Take only the mods you like. They work separately.

1. Install [Windhawk](https://windhawk.net).
2. Open a mod in the [mods](mods) folder and press **Copy raw file**.
3. In Windhawk press **Create a New Mod**, delete the example and paste the code.
4. Press **Compile Mod**, then **Exit Editing Mode**.
5. If the mod has a file in the [Details](#details), paste its text in the mod's **Advanced** tab, under **Mod settings**, and save.

If the original of a changed mod is already installed, disable it first.

**To remove:** disable or delete the mod in Windhawk. The mods don't change the files of Windows or of the programs.

## Details

<details>
<summary><b>Requirements</b></summary>

- Windows 11, 64-bit. Tested on one computer with Windows 11 Pro, build 26300. Other builds may differ.
- [Windhawk](https://windhawk.net) 1.7.3 or newer.
- Transparency effects turned on: Settings → Personalization → Colors.

</details>

<details>
<summary><b>Ready settings</b></summary>

| For | File |
| --- | --- |
| Explorer Translucent Menus [Sultan] | [explorer-translucent-menus-sultan.json](settings/explorer-translucent-menus-sultan.json) |
| Windows 11 Settings Styler [Sultan] | [windows-11-settings-styler-sultan.json](settings/windows-11-settings-styler-sultan.json) |
| Media Player Glass [Sultan] | [mediaplayer-glass-sultan.json](settings/mediaplayer-glass-sultan.json) |
| Translucent Task Manager [Sultan] | [translucent-taskmgr-sultan.json](settings/translucent-taskmgr-sultan.json) |
| [Windows 11 Notification Center Styler](https://windhawk.net/mods/windows-11-notification-center-styler) (the original by m417z) | [notification-center-styler.json](settings/notification-center-styler.json) |
| Discord, through Vencord | [discord-quickcss.css](settings/discord-quickcss.css), put it in QuickCSS and choose the acrylic window material |

</details>

<details>
<summary><b>Telegram colors</b></summary>

The mod is made for Telegram Desktop's standard **Night** theme. For another theme, put its background colors in the mod's settings.

The small program in [tools/telegram-colors](tools/telegram-colors) (in Russian) changes the colors and the transparency while Telegram is open. Build it with the compiler that comes with Windows:

```powershell
C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe -target:winexe -win32icon:tools\telegram-colors\colors.ico -out:telegram-colors.exe tools\telegram-colors\colors.cs
```

</details>

<details>
<summary><b>Folder Sound: privacy and sound files</b></summary>

To play typing sounds, this mod notices that a key was pressed in any program. **It does not save or send which keys you press.** You can check this in [the code](mods/folder-sound-sultan.wh.cpp). An antivirus may still warn about it.

No sound files are included. Put the path of your own `.wav` in the default value of `HKEY_CURRENT_USER\AppEvents\Schemes\Apps\Explorer\<event>\.Current`. The events are `Navigating`, `SultanRefresh`, `SultanTyping`, `SultanWheel`, `SultanMinimize`, `SultanRestore`, `SultanClose`, `SultanLangEn` and `SultanLangRu`. Events without a file stay silent.

</details>

<details>
<summary><b>Sultan Net: installation, network and privacy</b></summary>

**This is a trial version, in Russian only.** The rules for switching pass their built-in test, but switching between two real connections has not been tried yet.

1. Download the repository (**Code → Download ZIP**) and unpack it.
2. Run `tools\sultan-net\Install.cmd`. It builds the program with the compiler that comes with Windows, copies it to Program Files and starts it at every sign-in.
3. Add the mod [Internet Speed On Network Click](mods/net-click-sultan.wh.cpp) in Windhawk like the others.

What it does on your computer:

- It runs with administrator rights, because it chooses a connection by changing the interface metric in Windows. When it closes, Windows decides again.
- Automatic switching is on from the start. You can turn it off in the window. It can turn on Wi-Fi and joins only networks that are already saved in Windows.
- Every few seconds it checks the connection with 1.1.1.1 (Cloudflare), 8.8.8.8 (Google) and 77.88.8.8 (Yandex).
- Speed tests use the servers of Cloudflare, OVH and Hetzner and can use hundreds of megabytes. They also start by themselves: when you open the window, if the last one was over 30 minutes ago, and about every 3 hours when two home connections are idle. Phone connections by USB are not tested by themselves.
- The log and the settings stay in `%LOCALAPPDATA%\Sultan Net`. The log contains the names of your Wi-Fi networks. The program does not send it anywhere.

**To remove:** run `Uninstall.cmd` in the same folder and disable the mod in Windhawk.

</details>

<details>
<summary><b>Good to know</b></summary>

- An update of Telegram or Windows can break a mod until it is corrected. If something looks wrong, disable the mod.
- Small flaws are still possible in Telegram, for example at the edges of buttons over pictures.
- The mods come without any warranty.

</details>

## License and credits

The collection is published under the [GNU GPL v3](LICENSE). The original Translucent Task Manager is under the [MIT license](licenses/MIT-translucent-taskmgr.txt).

Thanks to:

- [m417z](https://github.com/m417z) for Windhawk and the styler mods. Five mods made here follow their code for reaching the elements of a window.
- [TranslucentTB](https://github.com/TranslucentTB/TranslucentTB), where that code comes from (GPL-3.0).
- [alkali210](https://github.com/alkali210) and [Andrey Gritsay](https://github.com/Andreigr0) for the original mods.
- [netswitch-tray](https://github.com/backzso/netswitch-tray), [windows-ethernet-first](https://github.com/w1zardz/windows-ethernet-first) and [windows-wifi-failover](https://github.com/Ehco/windows-wifi-failover) for ideas used in Sultan Net.

This is an unofficial project. It is not connected with Telegram, Discord, Microsoft, Vencord, MiniBin or the authors named above. Program names belong to their owners.

Are you an author and something about your work is wrong here? Open an issue and it will be corrected or removed.
