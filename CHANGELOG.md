# Changelog

Here you can see the full list of changes between each release.

## Version 2.0.2

Released December 15th, 2026

### Added

- Add option to only allow one instance at a time via ``Run Only One Instance``.
- linux: Add option ``Skip Intro With Native Clicks Only`` to never skip the intro with a click from inside wine

### Changed

- linux: The application log says why ``Skip Intro`` could not click the game window natively

### Fixed

- linux: Fix the AppImage not starting on distributions with an older glibc or libwayland-client, like Ubuntu 24.04
- linux: Fix the main window having no title (``WM_NAME``) on X11

**Full Changelog**: [v2.0.1...v2.0.2](https://github.com/sh4nks/d2rloader/compare/v2.0.1...v2.0.2)


## Version 2.0.1

Released December 3rd, 2026

### Fixed

- linux: Fix game windows always starting maximized and ``Remember Window Position`` not restoring their size and position
- linux: Fix ``Skip Intro`` not working with Proton builds that name the game window after the Steam app (``steam_app_default``)
- linux: Fix the AppImage having no ``.DirIcon``

**Full Changelog**: [v2.0.0...v2.0.1](https://github.com/sh4nks/d2rloader/compare/v2.0.0...v2.0.1)


## Version 2.0.0

Released November 30th, 2026

D2RLoader has been rewritten in C++ with Qt+Kirigami.

The first start imports the settings and accounts of D2RLoader 1.x. The old account settings are renamed to ``accounts.json.bak``.

### Added

- Launch Sequences - start a group of accounts with one click. The accounts are started one after another with a configurable (and optionally randomized) delay.
- linux: Add option ``Launch in Parallel`` to start all accounts of a Launch Sequence at once
- Loot Filters - keep a library of loot filters (``.fltr``) and choose one for each account. The filter is given to all characters of the account before the game starts.
- Command line: start accounts with ``--launch`` and Launch Sequences with ``--sequence``. ``--minimized`` starts D2RLoader hidden in the system tray or minimized. If D2RLoader is running already, it takes over the launch.
- Add ``--config-dir`` to start D2RLoader with the settings, accounts, game settings and loot filters of another folder
- Add option ``Close to System Tray`` to keep D2RLoader running in the system tray
- Desktop notifications when the Terror Zone changes and when the Diablo Clone progress rises above a configurable threshold
- The TZ/DC infos can be refreshed automatically in a configurable interval
- The Diablo Clone tab can show more than one game mode
- Add option ``Window Title`` to change the title of the game windows. ``{name}``, ``{region}`` and ``{server}`` are replaced by the account's name, region and server. An account can have a title of its own.
- Add option in ``Account Settings -> Environment Variables`` to set environment variables for this account
- The token field of an account accepts the whole Battle.net login URL and takes the token out of it
- The info panel (TZ/DC/Log) and the menu bar can be hidden
- linux: Add option ``Remember Window Position`` to put the game window of an account back where it was (KDE Plasma only)
- linux: Add option ``Skip Intro`` to skip the intro videos (KDE Plasma only)
- linux: Flatpak with UMU-Launcher bundled
- linux: The AppImage can update itself (needs ``appimageupdatetool`` or [appimage-integrator](https://github.com/sh4nks/appimage-integrator))
- linux: Show an info while the WINEPREFIX is created or ``umu-run`` updates its environment
- windows: Installer which needs no administrator rights
- windows: Auto updater

### Changed

- windows: ``handle.exe`` and administrator rights are not needed anymore
- windows: The configuration files are stored in ``%LOCALAPPDATA%\d2rloader`` instead of ``%APPDATA%\d2rloader``
- linux: ``wmctrl`` is not needed anymore
- The application settings are stored in ``d2rloaderrc`` instead of ``settings.json``

### Removed

- Plugin API
- Region China

**Full Changelog**: [v1.7.1...v2.0.0](https://github.com/sh4nks/d2rloader/compare/v1.7.1...v2.0.0)


## Version 1.7.1

Released October 30th, 2026

### Fixed

- Fix ``Settings`` menu not opening due to Qt being upgraded earlier
- linux: Fix AppImage build. See [appimage.github.io#4912](https://github.com/AppImage/appimage.github.io/pull/4912#issuecomment-6479915277).

**Full Changelog**: [v1.7.0...v1.7.1](https://github.com/sh4nks/d2rloader/compare/v1.7.0...v1.7.1)


## Version 1.7.0

Released October 28th, 2026 

### Added

- Add option in ``Profile/Account Settings -> Game Path`` to use a different D2R installation for this profile. If left empty, the Game Path from ``File -> Settings`` is used. ([#35](https://github.com/sh4nks/d2rloader/issues/35))

### Fixed

- windows: Fix ``d2rloader.exe`` failing to start when a different OpenSSL version is installed in ``System32``. D2RLoader now uses the Windows-native TLS backend instead of the bundled OpenSSL. ([#29](https://github.com/sh4nks/d2rloader/issues/29)) UNTESTED
- linux: Fix a crash on startup when ``wmctrl`` is not installed. We are showing a warning now instead. ([#39](https://github.com/sh4nks/d2rloader/issues/39))
- linux: Fix the AppImage not starting on systems where the libraries needed by Qt's xcb platform plugin (e.g. ``libxcb-cursor``) are not installed

**Full Changelog**: [v1.6.2...v1.7.0](https://github.com/sh4nks/d2rloader/compare/v1.6.2...v1.7.0)


## Version 1.6.2

Released April 17rd, 2026

### Fixed

- linux: Fix default Proton version if PROTONPATH has not been set (UMU-Latest) ([#28](https://github.com/sh4nks/d2rloader/issues/28))
- windows: Fix a possible permission error when making a backup of Settings.json (-> Settings.json.bak)

**Full Changelog**: [v1.6.1...v1.6.2](https://github.com/sh4nks/d2rloader/compare/v1.6.1...v1.6.2)


## Version 1.6.1

Released April 14rd, 2026

### Fixed

- linux: Fix populating PROTONPATH in File -> Settings. ([#26](https://github.com/sh4nks/d2rloader/issues/26))

**Full Changelog**: [v1.6.0...v1.6.1](https://github.com/sh4nks/d2rloader/compare/v1.6.0...v1.6.1)


## Version 1.6.0

Released April 13rd, 2026

### Added

This is a release which only contains Linux-related things.

Recently, Valve's Proton version got updated and it contains a bug which prevents one to maximize Windowed D2R instances (i.e. double click on title bar). I found out however, that GE-Proton allows one to resize D2R Windows freely... so I implemented those settings. See the [UMU-Launcher](https://github.com/Open-Wine-Components/umu-launcher?tab=readme-ov-file#how-do-i-use-it) README for a list of possible values.

- linux: Add option in ``File -> Settings -> PROTONPATH`` to set a default Proton version for all profiles.
- linux: Add option in ``Profile/Account Settings -> PROTONPATH`` to use a different Proton version for this profile.

**Full Changelog**: [v1.5.2...v1.6.0](https://github.com/sh4nks/d2rloader/compare/v1.5.2...v1.6.0)


## Version 1.5.2

Released March 4nd, 2026

### Fixed

- Fix update checker not working correctly


**Full Changelog**: [v1.5.1...v1.5.2](https://github.com/sh4nks/d2rloader/compare/v1.5.1...v1.5.2)


## Version 1.5.1

Released March 4nd, 2026

### Fixed

- linux: Fix typo in "address" param which prevent one to use the selected region


**Full Changelog**: [v1.5.0...v1.5.1](https://github.com/sh4nks/d2rloader/compare/v1.5.0...v1.5.1)


## Version 1.5.0

Released March 2nd, 2026

### Added

- DC/TZ Infos for all! Just hit "Refresh TZ/DC Info". If you don't have a D2Emu User/Token you can use the one from D2RLoader via my own D2Emu API wrapper.
- Add 'Return of the Warlock' support for the TZ/DC info tabs (there is a small checkbox at the bottom)
- Update checker - get notified when a new version is available. Can be disabled in the settings.
- **Experimental:** Add support for launching D2R through Steam by selecting the 'Steam' Auth Method. However, note that only one instance can be run using this method. I have not tested this as I don't own the game on Steam.
- **Experimental:** Add China to the regions.


**Full Changelog**: [v1.4.0...v1.5.0](https://github.com/sh4nks/d2rloader/compare/v1.4.0...v1.5.0)


## Version 1.4.0

Released January 12th, 2026

### Added

- Linux: Switch from Lutris to [umu-launcher](github.com/Open-Wine-Components/umu-launcher).
  Lutris might still be useful to launch Battle.NET to keep D2R updated though
- Linux: Implemented Token Authentication


**Full Changelog**: [v1.3.6...v1.4.0](https://github.com/sh4nks/d2rloader/compare/v1.3.6...v1.4.0)


## Version 1.3.6

Released December 6th, 2025

### Fixed

- Fix crash in case 'wmctrl' doesn't work for some reason. See #6 for more information.
- Don't log sensitive account information (i.e. email address) when logging whole objects


**Full Changelog**: [v1.3.5...v1.3.6](https://github.com/sh4nks/d2rloader/compare/v1.3.5...v1.3.6)


## Version 1.3.5

Released September 30th, 2025

### Fixed

- Fix DC Info not working anymore due to "China" being added.
  Region China will be displayed as well now, but at the moment it is not possible to
  select this region as I don't know the battle.net server URI for it.


**Full Changelog**: [v1.3.4...v1.3.5](https://github.com/sh4nks/d2rloader/compare/v1.3.4...v1.3.5)


## Version 1.3.4

Released August 27th, 2025

### Added

- Cloned profiles will have a counted unique name (Cloned, Cloned1, Cloned2, ...)
- Ensure profile names are unique on input. If the profile name is not unique the
  WINEPREFIX cannot be reused and thus the profile not started


**Full Changelog**: [v1.3.3...v1.3.4](https://github.com/sh4nks/d2rloader/compare/v1.3.3...v1.3.4)


## Version 1.3.3

Released August 26th, 2025

### Added

- AppImage for Linux

### Fixed

- Fix canceling the "Load Account Settings" Dialog


**Full Changelog**: [v1.3.2...v1.3.3](https://github.com/sh4nks/d2rloader/compare/v1.3.2...v1.3.3)


## Version 1.3.2

Released April 14th, 2025

### Fixed

- Fix spacing of profile table
- linux: Fix error message for token-based authentication ([#3](https://github.com/sh4nks/d2rloader/issues/3))
- linux: Make 'gamemode' optional ([#4](https://github.com/sh4nks/d2rloader/issues/4))


**Full Changelog**: [v1.3.1...v1.3.2](https://github.com/sh4nks/d2rloader/compare/v1.3.1...v1.3.2)


## Version 1.3.1

Released April 1st, 2025

### Fixed

- Include the 'imptools' code to make packaging on (Arch) Linux easier


**Full Changelog**: [v1.3.0...v1.3.1](https://github.com/sh4nks/d2rloader/compare/v1.3.0...v1.3.1)


## Version 1.3.0

Released March 31st, 2025

### Added

- Plugin API - Its possible to hook into some parts of D2RLoader and extend it with plugins
- Refactored UI to have all relevant components/widgets inside its appropriate layouts


**Full Changelog**: [v1.2.1...v1.3.0](https://github.com/sh4nks/d2rloader/compare/v1.2.1...v1.3.0)


## Version 1.2.1

Released March 30th, 2025

### Added

- Linux: Window Titles are now renamed as well (this will only work as long as Proton/Wine uses X/XWayland)
- D2RLoader will look for running D2R instances at startup if the app was closed while some D2R instances where still running

### Fixed

- Fix initial startup in case 'settings.json' is not available
- Linux: Killing D2R instances now works correctly
- Linux: Add 'wmctrl' to dependencies


**Full Changelog**: [v1.2.0...v1.2.1](https://github.com/sh4nks/d2rloader/compare/v1.2.0...v1.2.1)


## Version 1.2.0

Released March 18th, 2025

### Added

- Linux: Add support for the Game Settings Switcher
- Linux: Add PKGBUILD to install D2RLoader directly from [AUR](https://aur.archlinux.org/packages/d2rloader-git)

### Fixed/Improved

- Improved the install and setup instructions


**Full Changelog**: [v1.1.0...v1.2.0](https://github.com/sh4nks/d2rloader/compare/v1.1.0...v1.2.0)


## Version 1.1.0

Released March 11th, 2025

### Added

- Windows: Game Settings Switcher - Custom game settings for each profile 
- Windows: Download and set up ``handle.exe`` via a button (Account Settings -> Download)
- Added Advanced Settings (File -> Settings) - Configure the D2Emu Token, Log Settings and the WINEPREFIX from within the App

### Fixed/Improved

- Windows: Suppress console window when running ``handle.exe``
- Remove password from logs when using authentication method ``Password``


**Full Changelog**: [v1.0.0...v1.0.0](https://github.com/sh4nks/d2rloader/compare/v1.0.0...v1.1.0)


## Version 1.0.0

Released February 21th, 2025

- Initial release
