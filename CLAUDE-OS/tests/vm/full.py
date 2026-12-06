"""Checks for the full image (phases 4-8): CLAUDE apps, profiles, gaming stack,
drivers, the optional AI component and the installers.

They run through the serial console as the desktop user (who may sudo) and
exercise the real backends: kscreen-doctor against the running KWin, GameMode
through the session bus, the AI service under systemd with its sandbox and
the nftables block, the driver helper as root.
"""
from __future__ import annotations

import re
import time

from desktop import SESSION_CONFIG, SESSION_ENV, ScreenRecorder, check, wake

PY = "python3 -c "
APPS = ("settings", "welcome", "updates", "monitor", "gaming", "ai")
FAKE_KEY = "sk-ant-api03-claude-os-vm-test-not-a-real-key-0000000000"


def full_checks(user: str, live: bool) -> list[tuple[str, str, str]]:
    c = [
        # --- Phase 4: apps ---------------------------------------------------------
        ("all six CLAUDE apps load without QML errors",
         "for a in " + " ".join(APPS) + "; do timeout 180 claude-$a --self-test 2>/dev/null | tail -n1; done "
         "| grep -c '\"qml_warnings\": \\[\\]'", r"^6$"),
        ("claude-sysinfo reports the system", "claude-sysinfo", r"^OS: +CLAUDE OS"),
        ("Welcome opened at first login", f"pgrep -u {user} -f 'claudeos.ui welcome' >/dev/null && echo yes",
         r"^yes$"),
        ("saved profile re-applied at login (autostart)", "cat ~/.local/state/claude-os/profile", r"^balanced$"),
        ("System Monitor backend samples CPU, memory, processes",
         PY + "\"import time; from claudeos import monitor as m; s=m.Sampler(); time.sleep(1); x=s.sample(); "
         "print(x['cpu'] >= 0, x['memory']['total'] > 0, len(m.processes()) > 5)\"", r"^True True True$"),
        ("Update Manager backend: PackageKit answers, security updates automatic",
         PY + "\"from claudeos import updates as u; print(u.auto_updates()['security_updates_automatic']); "
         "print(type(u.list_updates()['packages']).__name__)\" 2>&1 | tail -n2", r"^True\nlist$"),
        # Displays through kscreen-doctor against the running KWin.
        ("Displays backend reads the outputs (kscreen-doctor)",
         SESSION_ENV + PY + "\"from claudeos import display as d; o=d.outputs()[0]; "
         "print(o['name'], o['current'] is not None, len(o['modes']) > 1, o['vrr_capable'])\"",
         r"^\S+ True True (True|False)$"),
        ("Displays backend changes the scale (125 %) and back",
         SESSION_ENV + PY + "\"from claudeos import display as d; n=d.outputs()[0]['name']; "
         "a=d.set_scale(n, 1.25)['outputs'][0]['scale']; b=d.set_scale(n, 1)['outputs'][0]['scale']; print(a, b)\"",
         r"^1\.25 1(\.0)?$"),
        ("Appearance: animations off and on",
         SESSION_ENV + PY + "\"from claudeos import appearance as a; print(a.set_animations(False)['animations'], "
         "a.set_animations(True)['animations'])\"; " + SESSION_CONFIG +
         "kreadconfig6 --file kdeglobals --group KDE --key AnimationDurationFactor", r"^False True\n0\.75$"),
        # --- Language, formats and keyboard (English / Czech) ------------------------
        ("Czech locale generated, translations installed (system, Plasma, apps, Firefox)",
         "locale -a | grep -ci '^cs_CZ.utf8$'; "
         "for f in claude-os plasmashell kcm_keyboard; do test -f /usr/share/locale/cs/LC_MESSAGES/$f.mo || echo MISSING $f; done; "
         "dpkg-query -W -f='${Status}\\n' language-pack-cs firefox-l10n-cs hunspell-cs | grep -c 'install ok installed'",
         r"^1\n3$"),
        ("apps speak Czech when the language is Czech",
         "LANGUAGE=cs:en_US " + PY + "\"from claudeos.i18n import _; print(_('Settings'), '|', _('Keyboard'))\"",
         r"^Nastavení \| Klávesnice$"),
        ("keyboard: CZ + US layouts applied in the running session (KWin)",
         SESSION_ENV + PY + "\"import time; from claudeos import region as r; r.set_keyboard(['cz', 'us'], 'grp:alt_shift_toggle'); "
         "time.sleep(3); print(r.active_layouts()); r.set_keyboard(['us']); time.sleep(3); print(r.active_layouts())\"",
         r"^\['cz', 'us'\]\n\['us'\]$"),
        ("language and formats: Czech saved for the next login, English restored",
         SESSION_ENV + PY + "\"from claudeos import region as r; s=r.set_language('cs_CZ', 'cs_CZ'); "
         "print(s['language'], s['formats'], s['relogin_needed'], s['missing_locales']); "
         "s=r.set_language('en_US', 'en_US'); print(s['language'], s['formats'])\"; "
         "grep -E '^(LANG|LANGUAGE)=' ~/.config/plasma-localerc",
         r"^cs_CZ cs_CZ True \[\]\nen_US en_US\nLANG=en_US.UTF-8\nLANGUAGE=en_US$"),
        ("Appearance: transparency off and on (KWin blur)",
         SESSION_ENV + PY + "\"from claudeos import appearance as a; print(a.set_transparency(False)['transparency'], "
         "a.set_transparency(True)['transparency'])\"", r"^False True$"),
        ("Firefox is a real deb from Mozilla (no snap)",
         "readlink -f /usr/bin/firefox; dpkg -l snapd 2>/dev/null | grep -c '^ii'; "
         # The image ships without package indexes, so check the origin by the
         # maintainer field, the repository entry and the pin.
         "dpkg-query -W -f='${Maintainer}\\n' firefox; "
         "grep -c packages.mozilla.org /etc/apt/sources.list.d/mozilla.sources; "
         "grep -c 'Pin: origin packages.mozilla.org' /etc/apt/preferences.d/mozilla-firefox",
         r"^/usr/lib/firefox/firefox(-bin)?\n0\nMozilla <release@mozilla.com>\n[1-9]\n1$"),
        # --- Phase 5: gaming and profiles ----------------------------------------------
        ("i386 architecture enabled", "dpkg --print-foreign-architectures", r"^i386$"),
        ("Steam installed (64- and 32-bit libraries)",
         "dpkg-query -W -f '${Status}\\n' steam-installer steam-libs-i386:i386 | grep -c 'install ok installed'; "
         "test -x /usr/games/steam && echo steam-ok", r"^2\nsteam-ok$"),
        ("GameMode, MangoHud, gamescope, vulkan-tools installed",
         "for t in gamemoded mangohud /usr/games/gamescope /usr/games/gamemoderun vulkaninfo; do "
         "command -v $t >/dev/null || echo MISSING $t; done; echo done", r"^done$"),
        ("Vulkan device available (Mesa)", "vulkaninfo --summary 2>/dev/null | grep -c 'deviceName'", r"^[1-9]"),
        # power-profiles-daemon allows switching only from the active desktop
        # session (polkit allow_active). The checks run on the serial console,
        # an inactive session, so a test-only polkit rule grants it to this user
        # for the profile checks and is removed after them.
        ("test setup: allow power profile switching from the console",
         "printf '%s\\n' 'polkit.addRule(function(a, s) {' "
         f"'  if (a.id.indexOf(\"org.freedesktop.UPower.PowerProfiles.\") == 0 && s.user == \"{user}\")' "
         "'    return polkit.Result.YES; });' | sudo tee /etc/polkit-1/rules.d/90-vm-test.rules >/dev/null; "
         "sleep 2; echo ok", r"^ok$"),
        ("Gaming profile holds GameMode active, Balanced releases it",
         SESSION_ENV + "claude-profile set gaming >/dev/null 2>&1; sleep 3; gamemoded -s; "
         "claude-profile set balanced >/dev/null 2>&1; sleep 3; gamemoded -s",
         r"gamemode is active\n.*gamemode is inactive"),
        ("Performance profile sets the power profile (power-profiles-daemon)",
         SESSION_ENV + "claude-profile set performance >/dev/null 2>&1; "
         "if powerprofilesctl list | grep -q 'performance:'; then powerprofilesctl get; else echo not-offered; fi; "
         "claude-profile set power-saving >/dev/null 2>&1; powerprofilesctl get; "
         "claude-profile set balanced >/dev/null 2>&1; powerprofilesctl get",
         r"^(performance|not-offered)\npower-saver\nbalanced$"),
        ("test setup: remove the test polkit rule",
         "sudo rm -f /etc/polkit-1/rules.d/90-vm-test.rules; sudo test -e /etc/polkit-1/rules.d/90-vm-test.rules && echo present || echo gone",
         r"^gone$"),
        ("MangoHud overlay switch (environment.d)",
         PY + "\"from claudeos import gaming as g; print(g.set_mangohud_global(True)['mangohud_global'], "
         "g.set_mangohud_global(False)['mangohud_global'])\"", r"^True False$"),
        ("Gaming Center backend overview",
         PY + "\"from claudeos import gaming as g; o=g.overview(); "
         "v=o['vulkan']; print(o['steam']['installed'], o['mangohud'], o['gamescope'], v['available'], "
         "len(v['devices']) > 0 or v.get('error'))\"",
         # Under software emulation vulkaninfo can exceed its 60 s limit; the
         # overview must still load (the Vulkan device itself is checked above).
         r"^True True True True (True|timeout)$"),
        # --- Phase 6: drivers ---------------------------------------------------------
        ("driver status without NVIDIA hardware",
         PY + "\"from claudeos import drivers; print(drivers.status()['state'])\"", r"^no-nvidia$"),
        ("driver helper refuses when no NVIDIA driver is offered",
         "sudo /usr/libexec/claude-os/driver-helper install 2>&1 | tail -n1; echo rc=${PIPESTATUS[0]}",
         r"no NVIDIA driver is offered for this computer\nrc=1$"),
        ("driver helper refuses names it was not offered",
         "sudo /usr/libexec/claude-os/driver-helper install 'nvidia-driver-620-open;id' 2>&1 | tail -n1",
         r"invalid driver name"),
        ("driver recovery is a no-op without NVIDIA packages",
         "sudo /usr/libexec/claude-os/driver-helper recover 2>&1 | tail -n1; echo rc=${PIPESTATUS[0]}",
         r"nothing to do\nrc=0$"),
        ("polkit actions for the helpers registered",
         "pkaction | grep -c '^org\\.claudeos\\.'", r"^2$"),
        # --- Phase 7: AI component off and blocked by default -------------------------
        ("AI: off and blocked by default",
         PY + "\"from claudeos import ai; print(ai.status()['state'])\"; systemctl is-enabled claude-ai.service; "
         "systemctl is-active claude-ai-block.service", r"^blocked\nmasked\nactive$"),
        ("AI: network traffic of the claude-ai user is rejected (nftables counter)",
         "sudo -u claude-ai python3 -c \"import socket; s=socket.socket(); s.settimeout(10); "
         "s.connect(('10.0.2.2', 443))\" 2>&1 | tail -n1; "
         "sudo nft list table inet claude_ai_block | grep -o 'packets [0-9]*'",
         r"Error.*\npackets [1-9]"),
        ("AI: no API key stored, config readable", "test -e /etc/claude-os/ai/api-key && echo KEY || echo nokey; " +
         PY + "\"import json; print(json.load(open('/etc/claude-os/ai/config.json'))['model'])\"",
         r"^nokey\nclaude-opus-5-5$"),
        ("AI: key stored root-only, service starts sandboxed as claude-ai, block lifted",
         f"echo {FAKE_KEY} | sudo /usr/lib/claude-ai/claude-ai-admin set-key; "
         "sudo /usr/lib/claude-ai/claude-ai-admin enable; for i in $(seq 60); do test -S /run/claude-ai/ai.sock && break; sleep 1; done; "
         "stat -c '%a %U' /etc/claude-os/ai/api-key; systemctl is-active claude-ai.service; "
         "ps -eo user:20,args | grep -m1 '[c]laude-ai-daemon' | awk '{print $1}'; "
         "test -S /run/claude-ai/ai.sock && echo socket; "
         "sudo nft list table inet claude_ai_block >/dev/null 2>&1 && echo BLOCKED || echo unblocked",
         r"key stored\nenabled\n600 root\nactive\nclaude-ai\nsocket\nunblocked$"),
        ("AI: without consent nothing is sent",
         PY + "\"from claudeos import ai; ai.set_consent(False); ai.ask('hello')\" 2>&1 | tail -n1",
         r"PermissionError"),
        ("AI: question goes through the service and the SDK (fake key: clean error)",
         PY + "\"from claudeos import ai; ai.set_consent(True); ai.ask('hello')\" 2>&1 | tail -n1; "
         "sudo journalctl -u claude-ai -b --no-pager | grep -c 'request from uid'",
         r"RuntimeError: (the API key was rejected; check it in AI Settings|cannot reach the Claude API.*)\n[1-9]"),
        ("AI: service log never contains the question",
         "sudo journalctl -u claude-ai -b --no-pager | grep -c 'hello'; true", r"^0$"),
        ("AI: turn off completely: masked, stopped, socket gone, network blocked",
         "sudo /usr/lib/claude-ai/claude-ai-admin disable; systemctl is-enabled claude-ai.service; "
         "systemctl is-active claude-ai.service; test -S /run/claude-ai/ai.sock && echo socket || echo nosocket; "
         "sudo nft list table inet claude_ai_block 2>/dev/null | grep -c 'skuid'",
         r"disabled and blocked\nmasked\n(inactive|failed)\nnosocket\n1$"),
        ("AI: key deleted, consent withdrawn",
         "sudo /usr/lib/claude-ai/claude-ai-admin delete-key; " + PY +
         "\"from claudeos import ai; s=ai.set_consent(False); print(s['state'], s['has_key'], s['consent'])\"",
         r"key deleted\nblocked False False$"),
    ]
    if live:
        c += [
            ("live: installer icon on the desktop", "ls \"$(xdg-user-dir DESKTOP)\"/claude-installer.desktop",
             r"claude-installer\.desktop$"),
            ("live: graphical installer configured (Calamares + CLAUDE branding)",
             "test -e /etc/calamares/branding/claude-os/logo.png && grep -c '^branding: claude-os' "
             "/etc/calamares/settings.conf", r"^1$"),
            ("live: both installers remove the live and installer packages",
             "cat /cdrom/casper/filesystem.manifest-remove | tr '\\n' ' '",
             r"casper.*calamares.*claude-installer"),
            ("live: dual boot prepared (GPT/UEFI, Windows EFI partition reused, clock step, os-prober)",
             "grep -cE '^requiredPartitionTableType: \\[ gpt \\]|^initialPartitioningChoice: none|^    minimumSize: 64MiB' "
             "/etc/calamares/modules/partition.conf; grep -c 'shellprocess@dualboot_clock' /etc/calamares/settings.conf; "
             "grep -c '/Microsoft' /etc/calamares/modules/shellprocess_efi_fallback.conf; command -v os-prober",
             r"^3\n1\n1\n/usr/bin/os-prober$"),
        ]
    else:
        c += [
            ("installed: live session and installer packages removed",
             "dpkg -l casper calamares claude-installer 2>/dev/null | grep -c '^ii'; true", r"^0$"),
            ("installed: GRUB has the safe graphics entry",
             "sudo grep -c \"menuentry 'CLAUDE OS (safe graphics)'\" /boot/grub/grub.cfg", r"^1$"),
            ("installed: GRUB looks for Windows (os-prober enabled and installed)",
             "grep -c '^GRUB_DISABLE_OS_PROBER=false' /etc/default/grub.d/50-claude-os.cfg; command -v os-prober",
             r"^1\n/usr/bin/os-prober$"),
            ("installed: no Windows here, so the hardware clock stays in UTC",
             "grep -c LOCAL /etc/adjtime 2>/dev/null; true", r"^0$|^$"),
            ("installed: AI block active from boot (nftables rule loaded)",
             "sudo nft list table inet claude_ai_block | grep -c 'skuid'", r"^1$"),
        ]
    return c


def run_checks(con, report: dict, checks) -> None:
    for name, shell, rx in checks:
        out = con.run(shell, timeout=900)
        ok = re.search(rx, out, re.M) is not None
        check(report, name, ok, out)
        if not ok:
            print(f"        output: {out[-400:]!r}", flush=True)


def apps_tour(con, rec: ScreenRecorder, report: dict, live: bool) -> None:
    """Screenshots of the apps and, in the live session, the graphical installer."""
    con.run(SESSION_ENV + "(setsid kde-inhibit --power --screenSaver sleep 3600 >/dev/null 2>&1 &)")
    wake(rec)
    rec.shot("app-welcome")  # opened by autostart at first login
    con.run("pkill -f 'claudeos.ui welcome'; true")
    for app, page in (("settings", "display"), ("settings", "region"), ("settings", "keyboard"), ("settings", "about"), ("gaming", ""), ("monitor", ""),
                      ("updates", ""), ("ai", "")):
        arg = f" --page {page}" if page else ""
        con.run(SESSION_ENV + f"(setsid claude-{app}{arg} >/dev/null 2>&1 &)")
        time.sleep(45)
        wake(rec)
        rec.shot(f"app-{app}{'-' + page if page else ''}")
        con.run(f"pkill -f 'claudeos.ui {app}'; true")
        time.sleep(5)
    if live:
        con.run(SESSION_ENV + "(setsid claude-installer >/tmp/claude-installer.log 2>&1 &)")
        time.sleep(90)
        wake(rec)
        rec.shot("installer-calamares")
        out = con.run("pgrep -x calamares >/dev/null && echo running; "
                      "sudo grep -ciE 'initiali[sz]ation failed|could not be loaded|Bad config' "
                      "/root/.cache/calamares/session.log; true", timeout=120)
        check(report, "graphical installer starts and loads all modules (Calamares)",
              re.search(r"^running\n0$", out, re.M) is not None, out)
        con.run("sudo pkill -x calamares; true")
