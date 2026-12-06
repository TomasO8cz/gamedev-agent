// Asynchronous bridge to the Python backend (see claudeos/ui.py).
import QtQuick

QtObject {
    id: api
    property var _callbacks: ({})
    property int busy: 0
    signal error(string message)

    function call(name, args, onResult, onError, onProgress) {
        const id = backend.call(name, args || {})
        _callbacks[id] = { ok: onResult, err: onError, progress: onProgress }
        busy++
        return id
    }

    property Connections _connections: Connections {
        target: backend
        function onResult(id, value) {
            const c = api._callbacks[id]
            if (!c) return
            delete api._callbacks[id]
            api.busy--
            if (c.ok) c.ok(value)
        }
        function onFailed(id, message) {
            const c = api._callbacks[id]
            if (c) { delete api._callbacks[id]; api.busy-- }
            if (c && c.err) c.err(message)
            else api.error(message)
        }
        function onProgress(id, percent, text) {
            const c = api._callbacks[id]
            if (c && c.progress) c.progress(percent, text)
        }
    }
}
