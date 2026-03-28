# KRunner Ollama Plugin

## Project Overview
A KRunner plugin for KDE Plasma 6 that queries local Ollama models. Users type a question ending with `?` in KRunner to get responses from local Ollama models.

**Query syntax:** `<question>?` (e.g., `What is the capital of France?`)

## Build System
- **Framework:** KDE Frameworks 6 (KF6), Qt 6, ECM 6.0+
- **Build:** `mkdir build && cd build && cmake .. && make`
- **Test:** `ollama_test` executable
- **Install:** `cd build && sudo make install`
- Plugins install to `kf6/krunner/` and `kf6/krunner/kcms/` namespaces via `kcoreaddons_add_plugin`

## Architecture

### Two build targets
1. **krunner_ollama** - the main runner plugin (.so)
2. **kcm_krunner_ollama** - KCM config module for runner settings

### Key classes
- `Ollama` (`src/Ollama.cpp`) - main AbstractRunner subclass, handles querying Ollama API

### Key files
- `src/plasma-runner-ollama.json` - runner plugin metadata
- `src/config/kcm_krunner_ollama.json` - KCM plugin metadata
- `src/config/config_keys.h` - shared config key constants
- `src/config/ollama_config.ui` - Qt Designer UI for config dialog

## How It Works
1. User enters a query in KRunner ending with `?` (e.g., `What is 2+2?`)
2. Plugin strips the trailing `?` and sends JSON POST to `http://localhost:11434/api/generate`
3. Ollama returns the response as JSON with a `response` field
4. Response is displayed as a QueryMatch with copy-to-clipboard action

## KF6/Qt6 Conventions
- Uses `KRunner::` namespace (not `Plasma::`)
- Plugin registered via `K_PLUGIN_CLASS_WITH_JSON` in .cpp files
- Actions use `KRunner::Action` (not `QAction`)
- Match relevance via `setCategoryRelevance()` (not `setType()`)
- Must use `QStringLiteral()` for all string literals (`QT_NO_CAST_FROM_ASCII`)
- Must use `Q_EMIT`/`Q_SLOTS` (not `emit`/`slots` - `QT_NO_KEYWORDS`)
- `QByteArray` <-> `QString` conversions must be explicit (`.toUtf8()`, `QString::fromUtf8()`)
- KCModule is QObject-based; UI goes on `widget()`, use `setNeedsSave(true)` instead of `changed()`
- Runner JSON must have `"X-KDE-ConfigModule": "kf6/krunner/kcms/<kcm_target_name>"` for the config button to appear
- KCM JSON `"X-KDE-ParentComponents"` must match the runner's CMake target name (e.g., `["krunner_ollama"]`)