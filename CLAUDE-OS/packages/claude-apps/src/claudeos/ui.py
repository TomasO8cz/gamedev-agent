"""QML front end shared by all CLAUDE apps.

Each app is a Kirigami QML file under /usr/share/claude-os/qml/<app>/Main.qml.
QML talks to Python through one object, `backend`: `backend.call(name, args)`
runs a registered backend function on a worker thread and answers with the
`result(id, value)`, `failed(id, message)` or `progress(id, percent, text)`
signals, so the UI never blocks.

    claude-app <app> [--page NAME] [--self-test]
"""
from __future__ import annotations

import argparse
import itertools
import json
import os
import subprocess
import sys
import traceback
from pathlib import Path

from PySide6.QtCore import QObject, QRunnable, QThreadPool, QTimer, QTranslator, QUrl, Signal, Slot
from PySide6.QtGui import QGuiApplication, QIcon
from PySide6.QtQml import QQmlApplicationEngine
from PySide6.QtQuickControls2 import QQuickStyle

from .i18n import _, catalog
from .ki18n import KI18nContext

from . import (CONFIG_DIR, __version__, ai, appearance, display, drivers, gaming, monitor, profiles, region,
               sysinfo, updates)

QML_DIR = Path(os.environ.get("CLAUDEOS_QML_DIR", "/usr/share/claude-os/qml"))
APPS = {
    "settings": ("Settings", "org.claudeos.settings"),
    "welcome": ("Welcome to CLAUDE OS", "org.claudeos.welcome"),
    "updates": ("Update Manager", "org.claudeos.updates"),
    "monitor": ("System Monitor", "org.claudeos.monitor"),
    "gaming": ("Gaming Center", "org.claudeos.gaming"),
    "ai": ("AI Settings", "org.claudeos.ai"),
}
# Applications the UI may open (desktop file ids), nothing else.
LAUNCHABLE = {"org.claudeos.settings", "org.claudeos.updates", "org.claudeos.monitor", "org.claudeos.gaming",
              "org.claudeos.ai", "org.kde.discover", "systemsettings", "org.kde.konsole", "org.kde.dolphin",
              "steam", "org.mozilla.firefox", "firefox", "claude-installer"}
SETTINGS_MODULES = {"kcm_kscreen", "kcm_lookandfeel", "kcm_networkmanagement", "kcm_pulseaudio", "kcm_bluetooth",
                    "kcm_users", "kcm_firewall", "kcm_regionandlang", "kcm_powerdevilprofilesconfig",
                    "kcm_mouse", "kcm_keyboard", "kcm_notifications", "kcm_screenlocker", "kcm_wallpaper"}


class GettextTranslator(QTranslator):
    """qsTr() in the QML files, answered from the gettext catalogue."""

    def translate(self, context, source, disambiguation=None, n=-1):  # noqa: N802 (Qt API)
        # None (a null QString) means "no translation": Qt then keeps the source
        # text. An empty string would replace it with nothing.
        if not source:
            return None
        out = catalog().gettext(source)
        return out if out != source else None

    def isEmpty(self) -> bool:  # noqa: N802
        return False


def _launch(args: dict) -> dict:
    app = args.get("app", "")
    if app in SETTINGS_MODULES:
        subprocess.Popen(["systemsettings", app], start_new_session=True)
    elif app in LAUNCHABLE:
        subprocess.Popen(["gtk-launch", app] if _has("gtk-launch") else ["kstart", "--application", app],
                         start_new_session=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    else:
        raise ValueError(f"not allowed to launch {app!r}")
    return {"launched": app}


def _has(cmd: str) -> bool:
    from shutil import which
    return which(cmd) is not None


def _open_url(args: dict) -> dict:
    url = args.get("url", "")
    if not url.startswith(("https://", "file:///usr/share/doc/claude-os/")):
        raise ValueError("only https:// links and the bundled documentation can be opened")
    subprocess.Popen(["xdg-open", url], start_new_session=True)
    return {"opened": url}


def _logout(_args: dict) -> dict:
    """Ask Plasma to log out (with its usual confirmation), so a new language applies."""
    subprocess.Popen(["qdbus6", "org.kde.LogoutPrompt", "/LogoutPrompt", "promptLogout"],
                     start_new_session=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    return {"logout": "requested"}


def _welcome_state(_args: dict) -> dict:
    f = CONFIG_DIR / "welcome-done"
    return {"done": f.exists(), "live": "boot=casper" in Path("/proc/cmdline").read_text()}


def _welcome_done(args: dict) -> dict:
    f = CONFIG_DIR / "welcome-done"
    f.parent.mkdir(parents=True, exist_ok=True)
    if args.get("show_again"):
        f.unlink(missing_ok=True)
    else:
        f.write_text(__version__ + "\n")
    return _welcome_state({})


_sampler: monitor.Sampler | None = None


def _sample(_args: dict) -> dict:
    global _sampler
    if _sampler is None:
        _sampler = monitor.Sampler()
    return _sampler.sample()


REGISTRY = {
    "sys.summary": lambda a: sysinfo.summary(),
    "sys.size": lambda a: sysinfo.size_report(),
    "monitor.sample": _sample,
    "monitor.processes": lambda a: monitor.processes(a.get("sort", "cpu"), int(a.get("limit", 60))),
    "monitor.end": lambda a: monitor.end_process(int(a["pid"]), bool(a.get("force"))),
    "updates.overview": lambda a, report=None: updates.overview(report),
    "updates.install": lambda a, report=None: updates.install_updates(list(a.get("ids", [])), report),
    "updates.flatpak": lambda a: updates.flatpak_updates(),
    "updates.flatpak_update": lambda a, report=None: updates.flatpak_update(report),
    "updates.firmware": lambda a: updates.firmware_updates(),
    "appearance.state": lambda a: appearance.state(),
    "appearance.theme": lambda a: appearance.set_theme(a["mode"]),
    "appearance.animations": lambda a: appearance.set_animations(bool(a["enabled"])),
    "appearance.transparency": lambda a: appearance.set_transparency(bool(a["enabled"])),
    "display.outputs": lambda a: {"outputs": display.outputs()},
    "display.mode": lambda a: display.set_mode(a["output"], a["mode"]),
    "display.scale": lambda a: display.set_scale(a["output"], a["scale"]),
    "display.vrr": lambda a: display.set_vrr(a["output"], a["policy"]),
    "profile.current": lambda a: profiles.current(),
    "profile.apply": lambda a: profiles.apply(a["profile"]),
    "drivers.status": lambda a: drivers.status(),
    "drivers.install": lambda a, report=None: drivers.install(a.get("package"), report),
    "drivers.recover": lambda a, report=None: drivers.recover(report),
    "gaming.overview": lambda a: gaming.overview(),
    "gaming.launch_steam": lambda a: gaming.launch_steam(),
    "gaming.mangohud": lambda a: gaming.set_mangohud_global(bool(a["enabled"])),
    "ai.status": lambda a: ai.status(),
    "ai.ask": lambda a: ai.ask(str(a["prompt"])),
    "ai.set_consent": lambda a: ai.set_consent(bool(a["consent"])),
    "ai.admin": lambda a: ai.admin(a["action"], a.get("key")),
    "region.state": lambda a: region.state(),
    "region.language": lambda a: region.set_language(a["language"], a.get("formats")),
    "region.formats": lambda a: region.set_formats(a["formats"]),
    "region.system_language": lambda a: region.set_system_language(a["language"]),
    "region.timezones": lambda a: {"timezones": region.timezones()},
    "region.timezone": lambda a: region.set_timezone(a["timezone"]),
    "region.keyboard": lambda a: region.set_keyboard(list(a["layouts"]), a.get("switch", "grp:alt_shift_toggle")),
    "session.logout": _logout,
    "launch": _launch,
    "open_url": _open_url,
    "welcome.state": _welcome_state,
    "welcome.done": _welcome_done,
}


def _plain(value):
    """Convert to JSON-compatible types (tuples, numbers, nested) for QVariant."""
    return json.loads(json.dumps(value, default=str))


class _Job(QRunnable):
    def __init__(self, backend: "Backend", job_id: int, name: str, args: dict):
        super().__init__()
        self.b, self.id, self.name, self.args = backend, job_id, name, args

    def run(self) -> None:
        fn = REGISTRY[self.name]
        try:
            report = lambda pct, text="": self.b.progress.emit(self.id, int(pct), str(text))  # noqa: E731
            try:
                value = fn(self.args, report=report)
            except TypeError as e:
                if "report" not in str(e):
                    raise
                value = fn(self.args)
            self._emit(self.b.result, _plain(value))
        except Exception as e:  # shown to the user, details on stderr
            traceback.print_exc()
            self._emit(self.b.failed, str(e) or e.__class__.__name__)

    def _emit(self, signal, value) -> None:
        try:
            signal.emit(self.id, value)
        except RuntimeError:
            pass  # window closed while the job ran


class Backend(QObject):
    result = Signal(int, "QVariant")
    failed = Signal(int, str)
    progress = Signal(int, int, str)

    def __init__(self, app_id: str, page: str):
        super().__init__()
        self._ids = itertools.count(1)
        self._app_id, self._page = app_id, page
        self.pool = QThreadPool.globalInstance()
        self.pool.setMaxThreadCount(max(4, self.pool.maxThreadCount()))

    @Slot(str, "QVariant", result=int)
    def call(self, name: str, args) -> int:
        job_id = next(self._ids)
        if name not in REGISTRY:
            QTimer.singleShot(0, lambda: self.failed.emit(job_id, f"unknown call {name}"))
            return job_id
        args = args.toVariant() if hasattr(args, "toVariant") else (args or {})
        self.pool.start(_Job(self, job_id, name, dict(args)))
        return job_id

    @Slot(result=str)
    def initialPage(self) -> str:
        return self._page

    @Slot(result=str)
    def version(self) -> str:
        return __version__


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(prog="claude-app")
    ap.add_argument("app", choices=sorted(APPS))
    ap.add_argument("--page", default="")
    ap.add_argument("--self-test", action="store_true",
                    help="load the UI off-screen, check it for QML errors and exit")
    ap.add_argument("--first-run", action="store_true", help="(welcome) only if not completed before")
    ap.add_argument("--screenshot", metavar="PNG", help="render off-screen, save the window to PNG and exit")
    args = ap.parse_args(argv)

    if args.first_run and (CONFIG_DIR / "welcome-done").exists():
        return 0
    if args.self_test or args.screenshot:
        os.environ["QT_QPA_PLATFORM"] = "offscreen"
    if args.screenshot:
        os.environ.setdefault("QT_QUICK_BACKEND", "software")
    title, desktop_id = APPS[args.app]
    title = _(title)
    app = QGuiApplication(sys.argv[:1])
    translator = GettextTranslator(app)
    app.installTranslator(translator)
    app.setApplicationName(desktop_id.split(".")[-1])
    app.setApplicationDisplayName(title)
    app.setOrganizationDomain("claudeos.org")
    app.setDesktopFileName(desktop_id)
    app.setApplicationVersion(__version__)
    app.setWindowIcon(QIcon.fromTheme(desktop_id, QIcon.fromTheme("claude-os")))
    if not os.environ.get("QT_QUICK_CONTROLS_STYLE"):
        QQuickStyle.setStyle("org.kde.desktop")

    engine = QQmlApplicationEngine()
    engine.addImportPath(str(QML_DIR / "common"))
    warnings: list[str] = []
    engine.warnings.connect(lambda ws: warnings.extend(w.toString() for w in ws))
    backend = Backend(desktop_id, args.page)
    i18n = KI18nContext()
    engine.rootContext().setContextObject(i18n)  # i18n(), i18nc() ... for KDE components
    engine.rootContext().setContextProperty("backend", backend)
    engine.rootContext().setContextProperty("appTitle", title)
    engine.load(QUrl.fromLocalFile(str(QML_DIR / args.app / "Main.qml")))
    if not engine.rootObjects():
        print("\n".join(warnings) or "QML failed to load", file=sys.stderr)
        return 1
    if args.screenshot:
        def shoot():
            win = engine.rootObjects()[0]
            win.grabWindow().save(args.screenshot)
            app.quit()
        QTimer.singleShot(int(os.environ.get("CLAUDEOS_SCREENSHOT_DELAY", "4000")), shoot)
        app.exec()
        backend.pool.waitForDone(30000)
        return 0
    if args.self_test:
        QTimer.singleShot(3000, app.quit)  # let deferred components and first backend calls run
        app.exec()
        backend.pool.waitForDone(60000)
        errors = [w for w in warnings if "Binding loop" not in w]
        print(json.dumps({"app": args.app, "loaded": True, "qml_warnings": errors}))
        return 1 if errors else 0
    code = app.exec()
    backend.pool.waitForDone(10000)
    return code


if __name__ == "__main__":
    sys.exit(main())
