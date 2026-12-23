<p align="center">
  <img src="images/banner.png" alt="Sultan Glass Mods" width="100%">
</p>

<p align="center">
  <img src="https://img.shields.io/badge/Windows%2011-2B5278?style=flat-square" alt="Windows 11">
  <a href="https://windhawk.net"><img src="https://img.shields.io/badge/Windhawk-1.7.3%2B-3B73A3?style=flat-square&labelColor=1D2D3F" alt="Windhawk 1.7.3+"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/Лицензия-GPL--3.0-3B73A3?style=flat-square&labelColor=1D2D3F" alt="GPL-3.0"></a>
</p>

<p align="center"><a href="README.md">English</a> &nbsp;·&nbsp; <b>Русский</b></p>

<p align="center">Тринадцать модов <a href="https://windhawk.net">Windhawk</a> для Telegram, Discord, меню, «Параметров», Диспетчера задач и панели задач.<br>Фон становится прозрачным, буквы остаются чёткими. Берите только то, что нравится.</p>

<p align="center">
  <a href="https://github.com/sultan-glass/Sultan-Glass-Mods/releases/latest"><img src="https://img.shields.io/badge/%D0%A1%D0%BA%D0%B0%D1%87%D0%B0%D1%82%D1%8C-0078D4?style=for-the-badge" alt="Скачать" height="36"></a>
</p>

<p align="center"><a href="#как-это-выглядит">Как это выглядит</a> &nbsp;·&nbsp; <a href="#моды">Моды</a> &nbsp;·&nbsp; <a href="#установка">Установка</a> &nbsp;·&nbsp; <a href="#подробности">Подробности</a> &nbsp;·&nbsp; <a href="#лицензия-и-благодарности">Лицензия и благодарности</a></p>

<p align="center">
  <img src="images/telegram-before-after.png" alt="Telegram" width="100%">
  <br>
  <sub>Слева обычная тёмная тема, справа с модом. Переписка и обои нарисованы, цвета настоящие, из самого мода.</sub>
</p>

## Как это выглядит

<p align="center">
  <img src="images/discord.png" alt="Discord" width="100%">
  <br>
  <sub>Discord. Это рисунок с затемнением и оттенком из файла настроек, поэтому настоящей переписки здесь нет.</sub>
</p>

| Параметры Windows | Медиаплеер |
| :---: | :---: |
| <img src="images/settings.png" alt="Параметры Windows"> | <img src="images/media-player.png" alt="Медиаплеер"> |

| Диспетчер задач | Plain Folders* |
| :---: | :---: |
| <img src="images/task-manager.png" alt="Диспетчер задач"> | <img src="images/folders.png" alt="Plain Folders*"> |

<p align="center">
  <img src="images/menu-and-taskbar.png" alt="Контекстное меню, полоска громкости, корзина рядом со значком сети и быстрые настройки с яркостью">
  <br>
  <sub>Контекстное меню, полоска громкости, корзина рядом со значком сети и быстрые настройки с яркостью</sub>
</p>

<p align="center">
  <img src="images/sultan-net.png" alt="Sultan Net, окно значка сети">
  <br>
  <sub>Sultan Net, окно по щелчку на значок сети. Цифры и название сети выдуманы.</sub>
</p>

<p align="center"><sub>Кроме Discord, это настоящие снимки поверх нарисованных обоев. Данные аккаунта и названия программ закрашены.<br>* Мод меняет только значки папок. Само окно размывает <a href="https://github.com/Maplespe/ExplorerBlurMica">ExplorerBlurMica</a>, в набор она не входит.</sub></p>

## Моды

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
| [Folder Sound](mods/folder-sound-sultan.wh.cpp) | Звуки новых окон папок, «Обновить», печати, колёсика и окон. Замечает нажатия клавиш, чтобы сыграть звук, но [не сохраняет и не отправляет их](#подробности) |

### Мод со своей программой (пробная версия)

| Мод | Что делает |
| --- | --- |
| [Internet Speed On Network Click](mods/net-click-sultan.wh.cpp) | Щелчок по значку сети открывает текущую скорость, замер и выбор между кабелем, Wi-Fi и телефоном. Работает только вместе с программой [Sultan Net](tools/sultan-net), смотрите [Подробности](#подробности) |

### Изменённые версии чужих модов

Основная работа здесь принадлежит авторам оригиналов. Если вам хватает оригинала, ставьте его.

| Мод | Оригинал | Чем отличается |
| --- | --- | --- |
| [Explorer Translucent Menus](mods/explorer-translucent-menus-sultan.wh.cpp) | [alkali210](https://github.com/alkali210), GPL-3.0-or-later | Лёгкое размытие с затемнением 10 % |
| [Windows 11 Settings Styler](mods/windows-11-settings-styler-sultan.wh.cpp) | [m417z](https://github.com/m417z), GPL-3.0 | Видно рабочий стол за окном, даже когда окно неактивно |
| [Media Player Glass](mods/mediaplayer-glass-sultan.wh.cpp) | [m417z](https://github.com/m417z), GPL-3.0 | Settings Styler, переделанный для Медиаплеера Windows |
| [Translucent Task Manager](mods/translucent-taskmgr-sultan.wh.cpp) | [Andrey Gritsay](https://github.com/Andreigr0/translucent-taskmgr), MIT | Лёгкое размытие, свои кнопки окна |

Об ошибках в этих версиях пишите сюда, а не авторам оригиналов.

## Установка

Берите только те моды, которые нравятся. Они работают отдельно друг от друга.

1. Установите [Windhawk](https://windhawk.net).
2. Откройте мод в папке [mods](mods) и нажмите **Copy raw file**.
3. В Windhawk нажмите **Create a New Mod** (создать новый мод), сотрите пример и вставьте код.
4. Нажмите **Compile Mod**, затем **Exit Editing Mode**.
5. Если для мода есть файл в разделе [Подробности](#подробности), вставьте его текст на вкладке мода **Advanced** в поле **Mod settings** и сохраните.

Если оригинал изменённого мода уже стоит, сначала выключите его.

**Удаление:** выключите или удалите мод в Windhawk. Файлы Windows и программ моды не меняют.

## Подробности

<details>
<summary><b>Что нужно</b></summary>

- Windows 11, 64 бита. Проверено на одном компьютере с Windows 11 Pro, сборка 26300. На других сборках что-то может отличаться.
- [Windhawk](https://windhawk.net) 1.7.3 или новее.
- Включённые эффекты прозрачности: Параметры → Персонализация → Цвета.

</details>

<details>
<summary><b>Готовые настройки</b></summary>

| Для чего | Файл |
| --- | --- |
| Explorer Translucent Menus [Sultan] | [explorer-translucent-menus-sultan.json](settings/explorer-translucent-menus-sultan.json) |
| Windows 11 Settings Styler [Sultan] | [windows-11-settings-styler-sultan.json](settings/windows-11-settings-styler-sultan.json) |
| Media Player Glass [Sultan] | [mediaplayer-glass-sultan.json](settings/mediaplayer-glass-sultan.json) |
| Translucent Task Manager [Sultan] | [translucent-taskmgr-sultan.json](settings/translucent-taskmgr-sultan.json) |
| [Windows 11 Notification Center Styler](https://windhawk.net/mods/windows-11-notification-center-styler) (оригинал от m417z) | [notification-center-styler.json](settings/notification-center-styler.json) |
| Discord через Vencord | [discord-quickcss.css](settings/discord-quickcss.css), вставить в QuickCSS и выбрать материал окна acrylic |

</details>

<details>
<summary><b>Цвета Telegram</b></summary>

Мод рассчитан на обычную **ночную** тему Telegram Desktop. Для другой темы впишите её цвета фона в настройки мода.

Маленькая программа в [tools/telegram-colors](tools/telegram-colors) меняет цвета и прозрачность прямо при открытом Telegram. Собрать её можно компилятором, который уже есть в Windows:

```powershell
C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe -target:winexe -win32icon:tools\telegram-colors\colors.ico -out:telegram-colors.exe tools\telegram-colors\colors.cs
```

</details>

<details>
<summary><b>Folder Sound: приватность и файлы звуков</b></summary>

Чтобы озвучивать печать, мод Folder Sound замечает нажатия клавиш во всех программах. **Какие клавиши вы нажимаете, он не сохраняет и никуда не отправляет.** Это можно проверить в [коде](mods/folder-sound-sultan.wh.cpp). Антивирус всё равно может предупредить.

Самих звуков в наборе нет. Впишите путь к своему файлу `.wav` в значение по умолчанию раздела `HKEY_CURRENT_USER\AppEvents\Schemes\Apps\Explorer\<событие>\.Current`. События: `Navigating`, `SultanRefresh`, `SultanTyping`, `SultanWheel`, `SultanMinimize`, `SultanRestore`, `SultanClose`, `SultanLangEn`, `SultanLangRu`. Событие без файла молчит.

</details>

<details>
<summary><b>Sultan Net: установка, сеть и приватность</b></summary>

**Это пробная версия.** Правила переключения проходят встроенную проверку, но переключение между двумя настоящими линиями ещё не проверено.

1. Скачайте репозиторий (**Code → Download ZIP**) и распакуйте.
2. Запустите `tools\sultan-net\Install.cmd`. Он соберёт программу компилятором, который уже есть в Windows, положит её в Program Files и включит запуск при входе.
3. Добавьте мод [Internet Speed On Network Click](mods/net-click-sultan.wh.cpp) в Windhawk, как остальные.

Что программа делает на компьютере:

- Работает с правами администратора: линию она выбирает через метрику интерфейса Windows. При закрытии выбор возвращается Windows.
- Автоматическое переключение включено сразу, его можно выключить в окне. Программа может сама включить Wi-Fi и подключается только к сетям, уже сохранённым в Windows.
- Раз в несколько секунд проверяет связь с 1.1.1.1 (Cloudflare), 8.8.8.8 (Google) и 77.88.8.8 (Яндекс).
- Скорость меряет через серверы Cloudflare, OVH и Hetzner, это может занять сотни мегабайт. Замер начинается и сам: при открытии окна, если прошло больше 30 минут, и примерно раз в 3 часа, когда две домашние линии свободны. Телефон по USB сам не замеряется.
- Журнал и настройки лежат в `%LOCALAPPDATA%\Sultan Net`. В журнале есть названия ваших сетей Wi-Fi. Программа его никуда не отправляет.

**Удаление:** запустите `Uninstall.cmd` в той же папке и выключите мод в Windhawk.

</details>

<details>
<summary><b>Полезно знать</b></summary>

- После обновления Telegram или Windows мод может сломаться, пока его не поправят. Если что-то выглядит не так, выключите мод.
- В Telegram ещё возможны мелкие огрехи, например по краям кнопок поверх картинок.
- Моды даются как есть, без гарантий.

</details>

## Лицензия и благодарности

Набор выложен под лицензией [GNU GPL v3](LICENSE). Оригинал Translucent Task Manager выложен под [лицензией MIT](licenses/MIT-translucent-taskmgr.txt).

Спасибо:

- [m417z](https://github.com/m417z) за Windhawk и моды-стайлеры. Пять модов набора повторяют их код доступа к элементам окна.
- [TranslucentTB](https://github.com/TranslucentTB/TranslucentTB), откуда этот код пришёл (GPL-3.0).
- [alkali210](https://github.com/alkali210) и [Andrey Gritsay](https://github.com/Andreigr0) за оригиналы модов.
- [netswitch-tray](https://github.com/backzso/netswitch-tray), [windows-ethernet-first](https://github.com/w1zardz/windows-ethernet-first) и [windows-wifi-failover](https://github.com/Ehco/windows-wifi-failover) за идеи для Sultan Net.

Это неофициальный проект. Он не связан с Telegram, Discord, Microsoft, Vencord, MiniBin и названными выше авторами. Названия программ принадлежат их владельцам.

Вы автор, и что-то о вашей работе указано неверно? Откройте issue, исправим или уберём.
