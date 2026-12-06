pragma Singleton
import QtQuick

QtObject {
    function bytes(n) {
        if (n === undefined || n === null) return "–"
        const units = ["B", "KB", "MB", "GB", "TB"]
        let i = 0
        while (Math.abs(n) >= 1000 && i < units.length - 1) { n /= 1000; i++ }
        return (i === 0 ? n.toFixed(0) : n.toFixed(n < 10 ? 2 : 1)) + " " + units[i]
    }
    function rate(n) { return bytes(n) + "/s" }
    function pct(n) { return (n === undefined || n === null) ? "–" : Math.round(n) + " %" }
}
