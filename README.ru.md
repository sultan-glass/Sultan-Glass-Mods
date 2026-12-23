# Sultan Glass Mods

**Прозрачные Telegram, меню, «Параметры», Диспетчер задач и другое для Windows 11.** Набор модов для [Windhawk](https://windhawk.net).

[English](README.md) · **Русский**

![Telegram до и после](images/telegram-before-after.png)

*Слева обычная тёмная тема Telegram, справа с модом. Переписка и обои нарисованы для примера, цвета настоящие, из самого мода.*

## Что внутри

### Сделано для этого набора

| Мод | Что делает |
| --- | --- |
| [Telegram Acrylic](mods/telegram-acrylic-sultan.wh.cpp) | Прозрачный фон в Telegram Desktop. Буквы, картинки и сообщения остаются плотными. Спокойные синие цвета, их можно менять |
| [Discord Blur](mods/discord-blur-sultan.wh.cpp) | Лёгкое размытие вместо густого акрила Windows. Нужен [Vencord](https://vencord.dev) |
| [Widgets Board Glass](mods/widgets-glass-sultan.wh.cpp) | Прозрачное окно виджетов размером с карточку погоды |
| [Tray And Volume Glass](mods/small-glass-sultan.wh.cpp) | Прозрачные окошко скрытых значков и полоска громкости |
| [Quick Settings Brightness](mods/quick-brightness-sultan.wh.cpp) | Яркость внешнего монитора над громкостью (Win+A). Монитор должен поддерживать DDC/CI |
| [Tray Bin Beside Network](mods/tray-bin-sultan.wh.cpp) | Корзина MiniBin стоит рядом со значком сети |
| [Plain Folders](mods/plain-folders-sultan.wh.cpp) | Папки выглядят одинаково при любом размере, без картинки содержимого |
| [Folder Sound](mods/folder-sound-sultan.wh.cpp) | Звуки новых окон папок, «Обновить», печати, колёсика и окон. [Прочитайте пояснение](#звуки) |

### Изменённые версии чужих модов

Основная работа здесь принадлежит авторам оригиналов. Если вам хватает оригинала, ставьте его.

| Мод | Оригинал | Чем отличается |
| --- | --- | --- |
| [Explorer Translucent Menus](mods/explorer-translucent-menus-sultan.wh.cpp) | [alkali210](https://github.com/alkali210), GPL-3.0-or-later | Лёгкое размытие с затемнением 10 % |
| [Windows 11 Settings Styler](mods/windows-11-settings-styler-sultan.wh.cpp) | [m417z](https://github.com/m417z), GPL-3.0 | Видно рабочий стол за окном, даже когда окно неактивно |
| [Media Player Glass](mods/mediaplayer-glass-sultan.wh.cpp) | [m417z](https://github.com/m417z), GPL-3.0 | Settings Styler, переделанный для Медиаплеера Windows |
| [Translucent Task Manager](mods/translucent-taskmgr-sultan.wh.cpp) | [Andrey Gritsay](https://github.com/Andreigr0/translucent-taskmgr), MIT | Лёгкое размытие, свои кнопки окна |

Об ошибках в этих версиях пишите сюда, а не авторам оригиналов.

## Что нужно

- Windows 11, 64 бита. Проверено на одном компьютере с Windows 11 Pro, сборка 26300. На других сборках что-то может отличаться.
- [Windhawk](https://windhawk.net) 1.7.3 или новее.
- Включённые эффекты прозрачности: Параметры → Персонализация → Цвета.

## Установка

Берите только те моды, которые нравятся. Они работают отдельно друг от друга.

1. Установите [Windhawk](https://windhawk.net).
2. Откройте мод в папке [mods](mods) и нажмите **Copy raw file**.
3. В Windhawk нажмите **Create a New Mod** (создать новый мод), сотрите пример и вставьте код.
4. Нажмите **Compile Mod**, затем **Exit Editing Mode**.
5. Если для мода есть файл в следующем разделе, вставьте его текст на вкладке мода **Advanced** в поле **Mod settings** и сохраните.

Если оригинал изменённого мода уже стоит, сначала выключите его.

**Удаление:** выключите или удалите мод в Windhawk. Файлы Windows и программ моды не меняют.

## Настройки

| Для чего | Файл |
| --- | --- |
| Explorer Translucent Menus [Sultan] | [explorer-translucent-menus-sultan.json](settings/explorer-translucent-menus-sultan.json) |
| Windows 11 Settings Styler [Sultan] | [windows-11-settings-styler-sultan.json](settings/windows-11-settings-styler-sultan.json) |
| Media Player Glass [Sultan] | [mediaplayer-glass-sultan.json](settings/mediaplayer-glass-sultan.json) |
| Translucent Task Manager [Sultan] | [translucent-taskmgr-sultan.json](settings/translucent-taskmgr-sultan.json) |
| [Windows 11 Notification Center Styler](https://windhawk.net/mods/windows-11-notification-center-styler) (оригинал от m417z) | [notification-center-styler.json](settings/notification-center-styler.json) |
| Discord через Vencord | [discord-quickcss.css](settings/discord-quickcss.css), вставить в QuickCSS и выбрать материал окна acrylic |

## Цвета Telegram

Мод рассчитан на обычную **ночную** тему Telegram Desktop. Для другой темы впишите её цвета фона в настройки мода.

Маленькая программа в [tools/telegram-colors](tools/telegram-colors) меняет цвета и прозрачность прямо при открытом Telegram. Собрать её можно компилятором, который уже есть в Windows:

```powershell
C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe -target:winexe -win32icon:tools\telegram-colors\colors.ico -out:telegram-colors.exe tools\telegram-colors\colors.cs
```

## Звуки

Чтобы озвучивать печать, мод Folder Sound замечает нажатия клавиш во всех программах. **Какие клавиши вы нажимаете, он не сохраняет и никуда не отправляет.** Это можно проверить в [коде](mods/folder-sound-sultan.wh.cpp). Антивирус всё равно может предупредить.

Самих звуков в наборе нет. Впишите путь к своему файлу `.wav` в значение по умолчанию раздела `HKEY_CURRENT_USER\AppEvents\Schemes\Apps\Explorer\<событие>\.Current`. События: `Navigating`, `SultanRefresh`, `SultanTyping`, `SultanWheel`, `SultanMinimize`, `SultanRestore`, `SultanClose`, `SultanLangEn`, `SultanLangRu`. Событие без файла молчит.

## Полезно знать

- После обновления Telegram или Windows мод может сломаться, пока его не поправят. Если что-то выглядит не так, выключите мод.
- В Telegram ещё возможны мелкие огрехи, например по краям кнопок поверх картинок.
- Моды даются как есть, без гарантий.

## Лицензия и благодарности

Набор выложен под лицензией [GNU GPL v3](LICENSE). Оригинал Translucent Task Manager выложен под [лицензией MIT](licenses/MIT-translucent-taskmgr.txt).

Спасибо:

- [m417z](https://github.com/m417z) за Windhawk и моды-стайлеры. Четыре мода набора повторяют их код доступа к элементам окна.
- [TranslucentTB](https://github.com/TranslucentTB/TranslucentTB), откуда этот код пришёл (GPL-3.0).
- [alkali210](https://github.com/alkali210) и [Andrey Gritsay](https://github.com/Andreigr0) за оригиналы модов.

Это неофициальный проект. Он не связан с Telegram, Discord, Microsoft, Vencord, MiniBin и названными выше авторами. Названия программ принадлежат их владельцам.

Вы автор, и что-то о вашей работе указано неверно? Откройте issue, исправим или уберём.
