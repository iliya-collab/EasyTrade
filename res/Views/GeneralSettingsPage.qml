import QtQuick 2.15
import QtQuick.Layouts 2.15
import QtQuick.Controls 2.15
import Components.Custom 1.0
import Theme 1.0
import Application.Core 1.0

Item {
    id: root

    property bool instrumentsOpen: false

    Flickable {
        id: flickable
        anchors.fill: parent
        contentWidth: width
        contentHeight: contentColumn.implicitHeight + 10
        clip: true

        ScrollBar.vertical: ScrollBar {
            policy: ScrollBar.AsNeeded
        }

        ColumnLayout {
            id: contentColumn
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: Theme.margins
            spacing: Theme.spacing

            CustomText {
                Layout.fillWidth: true
                font.pixelSize: Theme.fontSizeHeader
                font.bold: true
                wrapMode: Text.WordWrap
                text: "Theme"
            }

            ListModel {
                id: themeModel
                ListElement { label: "System"; value: "system" }
                ListElement { label: "Dark";   value: "dark"   }
                ListElement { label: "Light";  value: "light"  }
            }

            CustomComboBox {
                id: themeCombo
                Layout.fillWidth: true

                model: themeModel
                textRole: "label"
                valueRole: "value"

                onActivated: Theme.mode = currentValue
            }

            CustomLabel {
                visible: Theme.mode === "system"
                text: "System theme: " + (Theme.systemIsDark ? "dark" : "light")
            }

            Rectangle { Layout.fillWidth: true; height: 1; color: Theme.borderColor }

            CustomSwitch {
                text: "Auto connection"
                checked: ConfigurationManager.autoConnection
                onToggled: ConfigurationManager.autoConnection = checked
            }

            CustomSwitch {
                text: "Testnet"
                checked: ConfigurationManager.testnet
                onToggled: ConfigurationManager.testnet = checked
            }

            CustomSwitch {
                text: "Enable trades"
                checked: ConfigurationManager.enableTrades
                onToggled: ConfigurationManager.enableTrades = checked
            }

            CustomSwitch {
                text: "Ignore unknown instruments"
                checked: ConfigurationManager.ignoreUnknownInstruments
                onToggled: ConfigurationManager.ignoreUnknownInstruments = checked
            }

            CustomSwitch {
                text: "Ensure current instrument"
                checked: ConfigurationManager.ensureCurrentInstrument
                onToggled: ConfigurationManager.ensureCurrentInstrument = checked
            }


            RowLayout {
                Layout.fillWidth: true
                CustomText {
                    text: root.instrumentsOpen ? "▾ Instruments" : "▸ Instruments"
                    color: "#8bc34a"
                    font.pixelSize: Theme.fontSizeBody
                    MouseArea {
                        anchors.fill: parent
                        onClicked: root.instrumentsOpen = !root.instrumentsOpen
                    }
                }
                Item { Layout.fillWidth: true }
            }

            // Поле добавления нового инструмента
            ColumnLayout {
                Layout.fillWidth: true
                visible: root.instrumentsOpen

                RowLayout {
                    Layout.fillWidth: true
                    spacing: Theme.spacing

                    CustomTextField {
                        id: instrumentInput
                        Layout.fillWidth: true
                        placeholderText: "spot:BTCUSDT"
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.fontSizeBody

                        // Добавление по нажатию Enter
                        onAccepted: addBtn.clicked()
                    }

                    CustomButton {
                        id: addBtn
                        text: "Add"
                        enabled: instrumentInput.text.trim().length > 0
                        onClicked: {
                            if (ConfigurationManager.addInstrument(instrumentInput.text)) {
                                instrumentInput.clear()
                            }
                        }
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: Theme.spacing

                    Repeater {
                        model: ConfigurationManager.instruments

                        delegate: Rectangle {
                            id: itemRoot
                            required property string modelData
                            readonly property bool isSelected: ConfigurationManager.currentInstrument === modelData

                            Layout.fillWidth: true
                            height: 36
                            radius: 6
                            // Подсвечиваем выбранный элемент
                            color: isSelected ? Theme.textPrimary : (mouseArea.containsMouse ? Theme.hoverColor : "transparent")
                            border.width: 1
                            border.color: isSelected ? Theme.accentColor : Theme.borderColor

                            // Область клика для выбора инструмента
                            MouseArea {
                                id: mouseArea
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: ConfigurationManager.currentInstrument = itemRoot.modelData
                            }

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 12
                                anchors.rightMargin: 8

                                CustomLabel {
                                    Layout.fillWidth: true
                                    text: itemRoot.modelData
                                    font.bold: itemRoot.isSelected
                                    color: itemRoot.isSelected ? Theme.accentColor : Theme.textColor
                                }

                                CustomButton {
                                    text: "✕"
                                    z: 1
                                    onClicked: ConfigurationManager.removeInstrument(itemRoot.modelData)
                                }
                            }
                        }
                    }
                }

            }

        } // contentColumn
    } // flickable

    Connections {
        target: Theme
        function onModeChanged() {
            themeCombo.currentIndex = themeCombo.indexOfValue(Theme.mode)
        }
    }

}
