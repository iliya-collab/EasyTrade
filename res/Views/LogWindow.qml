import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import QtQuick.Window 2.15
import Application.Core 1.0
import Components.Custom 1.0
import Components.Crypto 1.0
import Theme 1.0

Window {
    id: root
    visible: true
    width: 700
    height: 400
    title: "Logs"
    color: Theme.windowColor

    readonly property var filteredLogModel: LogFilterProxyModel {
        sourceModel: AppCore.logModel
        level: ""
        category: ""
    }

    function colorFor(level) {
        return level === "error"   ? "#ff5555"
             : level === "warning" ? "#FFD700"
             :                       "#dddddd"
    }

    function setLevel(value) {
        filteredLogModel.level = value
        Qt.callLater(list.toEnd)
    }

    function setCategory(value) {
        filteredLogModel.category = value
        Qt.callLater(list.toEnd)
    }

    function resetFilters() {
        filteredLogModel.level = ""
        filteredLogModel.category = ""
        Qt.callLater(list.toEnd)
    }

    // Текст активных фильтров для строки статуса
    function filterSummary() {
        var parts = []
        if (filteredLogModel.level !== "")
            parts.push("level: " + filteredLogModel.level)
        if (filteredLogModel.category !== "")
            parts.push("category: " + filteredLogModel.category)
        return parts.length ? parts.join(", ") : "all"
    }

    TextEdit {
        id: clipboardHelper
        visible: false
    }

    function copyFiltered() {
        clipboardHelper.text = filteredLogModel.copyAll()
        clipboardHelper.selectAll()
        clipboardHelper.copy()
    }

    function copyAll() {
        clipboardHelper.text = AppCore.logModel.copyAll()
        clipboardHelper.selectAll()
        clipboardHelper.copy()
    }

    Shortcut {
        sequence: "Ctrl+C"
        onActivated: root.copyFiltered()()()
    }

    Shortcut {
        sequence: "Ctrl+Shift+C"
        onActivated: root.copyAll()()
    }

    // Пункт-радиокнопка для фильтра
    component FilterItem: MenuItem {
        property string current: ""
        property string value: ""
        checkable: true
        autoExclusive: true
        checked: current === value
    }

    CustomMenu {
        id: filterMenu

        CustomMenu {
            title: "Level"

            FilterItem {
                text: "All"
                current: root.filteredLogModel.level
                value: ""
                onTriggered: root.setLevel("")
            }
            FilterItem {
                text: "Errors"
                current: root.filteredLogModel.level
                value: "error"
                onTriggered: root.setLevel("error")
            }
            FilterItem {
                text: "Warnings"
                current: root.filteredLogModel.level
                value: "warning"
                onTriggered: root.setLevel("warning")
            }
            FilterItem {
                text: "Info"
                current: root.filteredLogModel.level
                value: "info"
                onTriggered: root.setLevel("info")
            }
        }

        CustomMenu {
            title: "Category"

            FilterItem {
                text: "All"
                current: root.filteredLogModel.category
                value: ""
                onTriggered: root.setCategory("")
            }
            FilterItem {
                text: "Core"
                current: root.filteredLogModel.category
                value: "app.core"
                onTriggered: root.setCategory("app.core")
            }
            FilterItem {
                text: "Market"
                current: root.filteredLogModel.category
                value: "app.market"
                onTriggered: root.setCategory("app.market")
            }
            FilterItem {
                text: "Account"
                current: root.filteredLogModel.category
                value: "app.account"
                onTriggered: root.setCategory("app.account")
            }
            FilterItem {
                text: "Trading"
                current: root.filteredLogModel.category
                value: "app.trading"
                onTriggered: root.setCategory("app.trading")
            }
        }

        MenuSeparator {}

        CustomMenu {
            title: "Actions"

            MenuItem {
                text: "Reset filters"
                onTriggered: root.resetFilters()
            }
            MenuItem {
                text: "Copy"
                onTriggered: root.copyFiltered()
            }
            MenuItem {
                text: "Copy all"
                onTriggered: root.copyAll()
            }
            MenuItem {
                text: "Clear"
                onTriggered: AppCore.logModel.clear()
            }
        }

    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 6
        spacing: 6

        RowLayout {
            CustomText {
                text: "Filter: " + root.filterSummary()
                color: Theme.textColor
            }
            Item { Layout.fillWidth: true }
            PingIndicator {
                pingValue: AppCore.marketState.pingMs
            }
        }

        ListView {
            id: list
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: root.filteredLogModel
            boundsBehavior: Flickable.StopAtBounds
            reuseItems: true
            cacheBuffer: 400

            ScrollBar.vertical: ScrollBar {}

            property bool stick: true

            function toEnd() {
                positionViewAtEnd()
                stick = false
            }

            // ПКМ по списку - контекстное меню с фильтрами
            TapHandler {
                acceptedButtons: Qt.RightButton
                onTapped: filterMenu.popup()
            }

            Connections {
                target: root.filteredLogModel

                function onRowsAboutToBeInserted() {
                    list.stick = list.stick || list.atYEnd
                }
                function onRowsInserted() {
                    if (list.stick)
                        Qt.callLater(list.toEnd)
                }
                function onModelReset() {
                    Qt.callLater(list.toEnd)
                }
            }

            Component.onCompleted: Qt.callLater(toEnd)

            delegate: CustomText {
                required property string time
                required property string level
                required property string category
                required property string message

                width: ListView.view.width
                wrapMode: TextEdit.Wrap
                color: root.colorFor(level)
                text: "[" + time + "] " + category + ": " + message
            }
        }
    }
}
