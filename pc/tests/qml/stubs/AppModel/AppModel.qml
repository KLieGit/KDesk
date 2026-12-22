import QtQuick
import ComputerManager 1.0
ListModel {
    signal computerLost()
    function initialize(manager, computer, hidden) {
        append({ name: "Steam", appid: 7, running: false, hidden: false, directLaunch: false,
                 isAppCollectorGame: false, boxart: "" })
    }
    function getDirectLaunchAppIndex() { return ComputerManager.directIndex }
    function getRunningAppId() { return ComputerManager.runningId }
    function createSessionForApp(i) {
        return ComputerManager.newSession(i)
    }
}
