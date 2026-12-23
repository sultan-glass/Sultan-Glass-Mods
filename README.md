# Sultan Glass Mods

**See-through Telegram, menus, Settings, Task Manager and more for Windows 11.** A set of [Windhawk](https://windhawk.net) mods.

**English** · [Русский](README.ru.md)

![Telegram before and after](images/telegram-before-after.png)

*Left: Telegram's usual dark theme. Right: with the mod. The chat and the wallpaper are drawn for this picture, the colors come from the mod itself.*

## What's inside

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
| [Folder Sound](mods/folder-sound-sultan.wh.cpp) | Sounds for new folder windows, Refresh, typing, the mouse wheel and windows. [Read the note](#folder-sound) |

### Changed versions of other people's mods

The main work here belongs to the original authors. If the original is enough for you, use the original.

| Mod | Original | What is different |
| --- | --- | --- |
| [Explorer Translucent Menus](mods/explorer-translucent-menus-sultan.wh.cpp) | [alkali210](https://github.com/alkali210), GPL-3.0-or-later | Light blur with a 10% shade |
| [Windows 11 Settings Styler](mods/windows-11-settings-styler-sultan.wh.cpp) | [m417z](https://github.com/m417z), GPL-3.0 | Shows the desktop behind the window, also while it is inactive |
| [Media Player Glass](mods/mediaplayer-glass-sultan.wh.cpp) | [m417z](https://github.com/m417z), GPL-3.0 | The Settings Styler, adapted to the Windows 11 Media Player |
| [Translucent Task Manager](mods/translucent-taskmgr-sultan.wh.cpp) | [Andrey Gritsay](https://github.com/Andreigr0/translucent-taskmgr), MIT | Light blur, own window buttons |

Please report problems with these versions here, not to the original authors.

## Requirements

- Windows 11, 64-bit. Tested on one computer with Windows 11 Pro, build 26300. Other builds may differ.
- [Windhawk](https://windhawk.net) 1.7.3 or newer.
- Transparency effects turned on: Settings → Personalization → Colors.

## Installation

Take only the mods you like. They work separately.

1. Install [Windhawk](https://windhawk.net).
2. Open a mod in the [mods](mods) folder and press **Copy raw file**.
3. In Windhawk press **Create a New Mod**, delete the example and paste the code.
4. Press **Compile Mod**, then **Exit Editing Mode**.
5. If the mod has a file in the next section, paste its text in the mod's **Advanced** tab, under **Mod settings**, and save.

If the original of a changed mod is already installed, disable it first.

**To remove:** disable or delete the mod in Windhawk. The mods don't change the files of Windows or of the programs.

## Settings

| For | File |
| --- | --- |
| Explorer Translucent Menus [Sultan] | [explorer-translucent-menus-sultan.json](settings/explorer-translucent-menus-sultan.json) |
| Windows 11 Settings Styler [Sultan] | [windows-11-settings-styler-sultan.json](settings/windows-11-settings-styler-sultan.json) |
| Media Player Glass [Sultan] | [mediaplayer-glass-sultan.json](settings/mediaplayer-glass-sultan.json) |
| Translucent Task Manager [Sultan] | [translucent-taskmgr-sultan.json](settings/translucent-taskmgr-sultan.json) |
| [Windows 11 Notification Center Styler](https://windhawk.net/mods/windows-11-notification-center-styler) (the original by m417z) | [notification-center-styler.json](settings/notification-center-styler.json) |
| Discord, through Vencord | [discord-quickcss.css](settings/discord-quickcss.css), put it in QuickCSS and choose the acrylic window material |

## Telegram colors

The mod is made for Telegram Desktop's standard **Night** theme. For another theme, put its background colors in the mod's settings.

The small program in [tools/telegram-colors](tools/telegram-colors) (in Russian) changes the colors and the transparency while Telegram is open. Build it with the compiler that comes with Windows:

```powershell
C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe -target:winexe -win32icon:tools\telegram-colors\colors.ico -out:telegram-colors.exe tools\telegram-colors\colors.cs
```

## Folder Sound

To play typing sounds, this mod notices that a key was pressed in any program. **It does not save or send which keys you press.** You can check this in [the code](mods/folder-sound-sultan.wh.cpp). An antivirus may still warn about it.

No sound files are included. Put the path of your own `.wav` in the default value of `HKEY_CURRENT_USER\AppEvents\Schemes\Apps\Explorer\<event>\.Current`. The events are `Navigating`, `SultanRefresh`, `SultanTyping`, `SultanWheel`, `SultanMinimize`, `SultanRestore`, `SultanClose`, `SultanLangEn` and `SultanLangRu`. Events without a file stay silent.

## Good to know

- An update of Telegram or Windows can break a mod until it is corrected. If something looks wrong, disable the mod.
- Small flaws are still possible in Telegram, for example at the edges of buttons over pictures.
- The mods come without any warranty.

## License and credits

The collection is published under the [GNU GPL v3](LICENSE). The original Translucent Task Manager is under the [MIT license](licenses/MIT-translucent-taskmgr.txt).

Thanks to:

- [m417z](https://github.com/m417z) for Windhawk and the styler mods. Four mods made here follow their code for reaching the elements of a window.
- [TranslucentTB](https://github.com/TranslucentTB/TranslucentTB), where that code comes from (GPL-3.0).
- [alkali210](https://github.com/alkali210) and [Andrey Gritsay](https://github.com/Andreigr0) for the original mods.

This is an unofficial project. It is not connected with Telegram, Discord, Microsoft, Vencord, MiniBin or the authors named above. Program names belong to their owners.

Are you an author and something about your work is wrong here? Open an issue and it will be corrected or removed.
