// Slides shown while CLAUDE OS installs (Calamares slideshow API 1).
import QtQuick 2.0
import calamares.slideshow 1.0

Presentation {
    id: presentation
    Timer { interval: 12000; running: true; repeat: true; onTriggered: presentation.goToNextSlide() }

    component Card: Slide {
        property string heading
        property string body
        Rectangle { anchors.fill: parent; color: "#121826" }
        Column {
            anchors.centerIn: parent
            width: parent.width * 0.8
            spacing: 18
            Image { source: "logo.png"; width: 96; height: 96; anchors.horizontalCenter: parent.horizontalCenter; fillMode: Image.PreserveAspectFit }
            Text { text: heading; color: "#E5E9F0"; font.pixelSize: 26; font.bold: true; width: parent.width; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.WordWrap }
            Text { text: body; color: "#AAB4C3"; font.pixelSize: 16; width: parent.width; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.WordWrap }
        }
    }
    Card { heading: "Welcome to CLAUDE OS"; body: "A fast, clean desktop for work and games, built on Ubuntu and KDE Plasma." }
    Card { heading: "Made for gaming"; body: "Steam, Proton, GameMode and MangoHud are ready. Pick the Gaming profile in Gaming Center for maximum performance." }
    Card { heading: "Your displays, your refresh rate"; body: "1080p to 4K, 60 to 240 Hz and variable refresh rate: set them in CLAUDE Settings → Displays." }
    Card { heading: "NVIDIA graphics"; body: "After installation, CLAUDE Settings → Graphics drivers installs Ubuntu's signed NVIDIA driver in one click." }
    Card { heading: "Private by default"; body: "No telemetry. The optional AI assistant stays off and blocked until you turn it on." }
}
