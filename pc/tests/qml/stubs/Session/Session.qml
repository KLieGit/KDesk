import QtQuick
QtObject {
    property int appIndex
    property var launchWarnings: []
    property bool started: false
    signal stageStarting(string stage)
    signal stageFailed(string stage, int errorCode, string failingPorts)
    signal connectionStarted()
    signal displayLaunchError(string text)
    signal quitStarting()
    signal sessionFinished(int portTestResult)
    signal readyForDeletion()
    function initialize(window) { return true }
    function start() { started = true }
}
