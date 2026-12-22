import QtQuick
ListModel {
    signal pairingCompleted(var error)
    signal connectionTestCompleted(int result, string ports)
    function initialize(manager) {
        append({ name: "PC de test", online: true, paired: true, serverSupported: true,
                 statusUnknown: false, wakeable: false, details: "" })
    }
}
