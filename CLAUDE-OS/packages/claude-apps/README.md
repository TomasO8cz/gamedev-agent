# claude-apps

CLAUDE OS's own applications, written in Python 3 + PySide6 with Kirigami QML
front ends, so they look and behave like the rest of Plasma 6.

| Command | App | What it does |
|---|---|---|
| `claude-settings` | CLAUDE Settings | Theme (dark/light/auto), animations, transparency; per display resolution, refresh rate, scale and VRR; the 4 performance profiles; graphics drivers (NVIDIA install/recovery); updates; privacy & AI; About this PC |
| `claude-welcome` | Welcome | First-login tour (autostarts once, `--first-run`) |
| `claude-updates` | Update Manager | System packages via PackageKit, Flatpak apps, firmware list (fwupd), automatic-update state, reboot-required |
| `claude-monitor` | System Monitor | CPU, memory, disk and network rates, GPU (nvidia-smi or sysfs), temperatures, battery, processes (end own processes) |
| `claude-gaming` | Gaming Center | Steam state and launch, Proton versions, profile, GameMode, MangoHud overlay, gamescope, Vulkan devices, controllers |
| `claude-ai` | AI Settings | The optional claude-ai component: on, off, blocked; API key; per-user consent |
| `claude-profile` | CLI | `list`, `get`, `set NAME`, `restore` (run at login) |
| `claude-sysinfo` | CLI | System summary, `--json` |

Layout:

* `src/claudeos/` – backend modules, plain Python without Qt (unit-tested in
  `tests/`), and `ui.py`, the bridge: QML calls `backend.call(name, args)`,
  the function runs on a worker thread and answers by signal.
* `qml/<app>/Main.qml` – one window per app; `qml/common/org/claudeos/ui` –
  shared components (`Api`, `StatTile`, `PageHeader`, `Fmt`).
* `claude-<app> --self-test` loads the UI off-screen and fails on QML warnings.

Nothing here runs as root. Privileged actions go through polkit: PackageKit
for updates, `pkexec` helpers from `claude-system` (drivers) and `claude-ai`.
