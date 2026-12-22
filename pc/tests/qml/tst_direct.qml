// Clicking a PC opens its desktop at once, and closing the session comes back to the PCs.
// The real PcView, AppView and StreamSegue pages, with a pretend PC.
import QtQuick
import QtQuick.Controls
import QtTest
import ComputerManager 1.0

Item {
    id: window
    width: 1000; height: 600

    Item { id: toolBar }
    QtObject { id: streamSegueErrorDialog; property string text; property bool quitAfter; function open() {} }
    StackView { id: stackView; anchors.fill: parent }

    TestCase {
        name: "DirectToDesktop"
        when: windowShown

        function init() {
            window.visible = true
            stackView.clear()
            stackView.push(Qt.resolvedUrl("../../app/gui/PcView.qml"), StackView.Immediate)
            tryCompare(stackView, "busy", false)
        }

        function clickPc() {
            var grid = stackView.currentItem
            tryVerify(function() { return grid.itemAtIndex(0) !== null })
            mouseClick(grid.itemAtIndex(0))
        }

        function test_desktop() {
            ComputerManager.directIndex = 2
            ComputerManager.runningId = 0
            clickPc()
            compare(stackView.depth, 2)
            var page = stackView.currentItem
            verify(page.session, "the session page is on screen, not the app list")
            compare(page.session.appIndex, 2)
            compare(page.isResume, false)
            tryVerify(function() { return page.session.started })

            page.session.sessionFinished(0)
            tryCompare(stackView, "depth", 1)      // back to the PCs, no app list in between
            tryCompare(stackView, "busy", false)
            clickPc()                              // and it works again
            compare(stackView.depth, 2)
            verify(stackView.currentItem.session)
        }

        function test_resume() {
            ComputerManager.directIndex = 1
            ComputerManager.runningId = 42
            clickPc()
            compare(stackView.currentItem.isResume, true)
        }

        function test_noDesktop() {
            ComputerManager.directIndex = -1
            ComputerManager.runningId = 0
            clickPc()
            compare(stackView.depth, 2)
            verify(stackView.currentItem.appModel, "the app list")
        }

        // Picked by hand in the list, then closed: it must not start again by itself,
        // though the app is now seen as running
        function test_closeFromList() {
            ComputerManager.directIndex = -1
            ComputerManager.runningId = 0
            clickPc()
            tryCompare(stackView, "busy", false)
            var list = stackView.currentItem
            tryVerify(function() { return list.itemAtIndex(0) !== null })
            list.itemAtIndex(0).launchOrResumeSelectedApp(true)
            tryCompare(stackView, "busy", false)
            compare(stackView.depth, 3)
            ComputerManager.directIndex = 0
            ComputerManager.runningId = 7
            stackView.currentItem.session.sessionFinished(0)
            tryCompare(stackView, "busy", false)
            wait(300)
            compare(stackView.depth, 2)
        }
    }
}
