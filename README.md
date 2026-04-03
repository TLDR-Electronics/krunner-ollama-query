# Ollama Query for KDE KRunner (Plasma 6)

![Screenshot Runner](../../wiki/screenshot/interface.png)

This is a plugin for Plasma 6 KRunner. It's a wrapper for Ollama, intended to run local models from the application launcher.
This is mainly intended for simple queries that should return single-line answers.

## Usage

Syntax: `<query>?`
The question mark `?` initates the call to ollama

Example `What is 2+2?`

## Building from source

1. Clone this repo, `cd` into it, and run `./install.sh`
2. To uninstall, run `./uninstall.sh`

OR, if you prefer to build manually,

1. Install the dependencies listed below
2. Clone this repo, `cd` into it, and run
```sh
cmake -B build
cmake --build build --parallel --config Release
sudo cmake --install build --config Release
killall -q krunner  # or systemctl --user restart plasma-krunner
```
3. To uninstall, run
```sh
sudo cmake --build build --target uninstall
killall -q krunner  # or systemctl --user restart plasma-krunner
```

### Ubuntu Dependencies

Note: Requires Ubuntu 25.04 (Plucky) or newer.

```
build-essential cmake extra-cmake-modules qt6-base-dev libkf6runner-dev libkf6i18n-dev libkf6coreaddons-dev libkf6config-dev libkf6configwidgets-dev libkf6kcmutils-dev
```

### Fedora/openSUSE Dependencies

```
cmake extra-cmake-modules cmake(Qt6Core) cmake(Qt6Gui) cmake(Qt6Widgets) cmake(Qt6Network) cmake(KF6Runner) cmake(KF6I18n) cmake(KF6CoreAddons) cmake(KF6Config) cmake(KF6ConfigWidgets) cmake(KF6KCMUtils)
```

## Configuration
The configuration can be found in the system settings under the Plasma Search plugin settings.
Here you can choose from the list of installed models, and what address / port to point to.

## Acknowledgements

Thanks to the devs at [krunner-translator](https://github.com/naraesk/krunner-translator) for providing a good starting point for this plugin.