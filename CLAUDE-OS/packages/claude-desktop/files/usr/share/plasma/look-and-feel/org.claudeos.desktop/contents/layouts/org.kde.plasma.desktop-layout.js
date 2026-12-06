// CLAUDE Desktop default layout (Plasma 6 desktop scripting API).
// Windows 11-style: one full-width bottom taskbar, Start button and pinned/running
// apps centred, system tray (network, audio, Bluetooth, power, notifications) and
// clock on the right. Applied for every new user; users can change everything.

var wallpaper = "file:///usr/share/wallpapers/ClaudeOS/";

var allDesktops = desktops();
for (var i = 0; i < allDesktops.length; i++) {
    var d = allDesktops[i];
    d.wallpaperPlugin = "org.kde.image";
    d.currentConfigGroup = ["Wallpaper", "org.kde.image", "General"];
    d.writeConfig("Image", wallpaper);
}

var panel = new Panel;
panel.location = "bottom";
panel.height = 2 * Math.ceil(gridUnit * 2.4 / 2);
panel.floating = false;
panel.hiding = "none";
panel.alignment = "center";

panel.addWidget("org.kde.plasma.panelspacer");

var kickoff = panel.addWidget("org.kde.plasma.kickoff");
kickoff.currentConfigGroup = ["General"];
kickoff.writeConfig("icon", "start-here-claude-os");
kickoff.writeConfig("favorites", [
    "org.kde.dolphin.desktop",
    "org.kde.konsole.desktop",
    "org.kde.kwrite.desktop",
    "org.kde.discover.desktop",
    "systemsettings.desktop",
    "org.kde.spectacle.desktop"
]);
kickoff.writeConfig("favoritesPortedToKAstats", false);

var tasks = panel.addWidget("org.kde.plasma.icontasks");
tasks.currentConfigGroup = ["General"];
// Launchers whose application is not installed (e.g. in smaller profiles) are
// not shown by the task manager.
tasks.writeConfig("launchers", [
    "applications:firefox.desktop",
    "applications:org.kde.dolphin.desktop",
    "applications:org.kde.konsole.desktop",
    "applications:org.kde.discover.desktop",
    "applications:org.claudeos.gaming.desktop",
    "applications:org.claudeos.settings.desktop"
]);
tasks.writeConfig("indicateAudioStreams", true);

panel.addWidget("org.kde.plasma.panelspacer");

panel.addWidget("org.kde.plasma.systemtray");

var clock = panel.addWidget("org.kde.plasma.digitalclock");
clock.currentConfigGroup = ["Appearance"];
clock.writeConfig("showDate", true);
clock.writeConfig("dateDisplayFormat", "BelowTime");

panel.addWidget("org.kde.plasma.showdesktop");
