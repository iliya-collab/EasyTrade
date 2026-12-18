import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Application.Core 1.0
import Theme 1.0

TabBar {
    id: root

    // id активного инструмента
    readonly property string currentId: AppCore.marketState.current.info.id

    background: Rectangle {
        color: Theme.toolBarColor
    }

    Repeater {
        model: AppCore.marketState.openedInstruments

        TabButton {
            id: tab

            required property string symbol
            required property tInstrumentInfo instrument

            checked: root.currentId === instrument.id
            autoExclusive: false

            height: root.height
            z: checked ? 1 : 0
            implicitWidth: Math.max(80, contentItem.implicitWidth + 24)

            onClicked: AppCore.marketService.selectCurrentInstrument(instrument)

            background: Rectangle {
                color: tab.checked ? Theme.selectColor
                     : tab.pressed ? Theme.pressColor
                     : tab.hovered ? Theme.hoverColor
                     : "transparent"
                topLeftRadius: Theme.radius
                bottomRightRadius: Theme.radius
                border.color: Theme.borderColor
                border.width: Theme.borderWidth

                transform: Translate {
                    y: tab.checked ? -4 : 0
                    Behavior on y { NumberAnimation { duration: 120; easing.type: Easing.OutCubic } }
                }
                Behavior on color { ColorAnimation { duration: 150 } }
            }

            contentItem: RowLayout {
                spacing: 6

                transform: Translate {
                    y: tab.checked ? -4 : 0
                    Behavior on y { NumberAnimation { duration: 120; easing.type: Easing.OutCubic } }
                }

                Text {
                    text: tab.symbol
                    font.pixelSize: Theme.fontSizeBody
                    font.family: Theme.fontFamily
                    font.bold: tab.checked
                    color: Theme.textColor
                    verticalAlignment: Text.AlignVCenter
                }

                Item {
                    id: closeBtn
                    implicitWidth: 18
                    implicitHeight: 18
                    opacity: (tab.hovered || tab.checked) ? 1 : 0

                    Text {
                        anchors.centerIn: parent
                        text: "✕"
                        font.pixelSize: Theme.fontSizeSmall
                        color: closeArea.containsMouse ? Theme.accentColor : Theme.textColor
                    }

                    MouseArea {
                        id: closeArea
                        anchors.fill: parent
                        hoverEnabled: true
                        acceptedButtons: Qt.LeftButton
                        cursorShape: Qt.PointingHandCursor
                        onClicked: (mouse) => {
                            mouse.accepted = true
                            AppCore.marketService.closeInstrument(tab.instrument)
                        }
                    }
                }
            }
        }
    }
}