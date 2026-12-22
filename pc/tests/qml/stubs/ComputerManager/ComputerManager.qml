pragma Singleton
import QtQuick
import Session 1.0
QtObject {
    property int directIndex: -1   // what the PC's app list answers
    property int runningId: 0
    signal computerAddCompleted(bool success, bool blocked)
    // Like the real one, a session doesn't depend on the list it was started from
    property Component sessions: Component { Session {} }
    function newSession(i) { return sessions.createObject(null, { appIndex: i }) }
    function addNewHostManually(address) {}
}
