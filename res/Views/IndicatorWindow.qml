import QtQuick 2.15
import QtQuick.Window 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import Application.Core 1.0
import Theme 1.0
import Components.Custom 1.0

Window {
    id: root
    width: 500
    height: 400
    minimumWidth: 360
    minimumHeight: 240
    visible: true
    title: "Indicators"
    color: Theme.windowColor

    ColumnLayout {
        id: contentLayout
        anchors.fill: parent
        anchors.margins: Theme.margins
        spacing: Theme.spacing

        RowLayout {
            Layout.fillWidth: true

            CustomText {
                Layout.fillWidth: true
                text: AppCore.tradingState.indicatorsPath
                color: Theme.textSecondary
                elide: Text.ElideMiddle
            }

            CustomButton {
                text: "⟲"
                onClicked: AppCore.tradingService.refreshIndicatorScripts()
            }
        }


        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.margins: Theme.margins

            color: "transparent"
            border.width: Theme.borderWidth
            border.color: Theme.borderColor
            radius: Theme.radius

            ListView {
                id: indicatorList

                anchors.fill: parent
                anchors.margins: Theme.margins
                spacing: 4
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar {}

                model: AppCore.tradingState.indicatorModel

                delegate: ItemDelegate {
                    id: delegateRoot

                    required property string path
                    required property var meta

                    width: ListView.view.width
                    padding: Theme.padding

                    onDoubleClicked: AppCore.tradingService.createIndicator(path)

                    ToolTip.text: meta.description
                    ToolTip.delay: 500
                    ToolTip.visible: hovered && description.truncated

                    scale: down ? 0.97 : 1.0
                    Behavior on scale {
                        NumberAnimation {
                            duration: 100
                            easing.type: Easing.OutCubic
                        }
                    }

                    background: Rectangle {
                        radius: Theme.radius
                        border.width: Theme.borderWidth
                        border.color: delegateRoot.hovered ? Theme.textSecondary
                                                           : Theme.borderColor
                        color: Qt.alpha(Theme.textSecondary,
                                        delegateRoot.down ?
                                            0.2 :
                                            delegateRoot.hovered ?
                                                0.08 :
                                                0)
                        Behavior on color {
                            ColorAnimation {
                                duration: 100
                            }
                        }
                    }

                    contentItem: RowLayout {
                        spacing: Theme.margins

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2

                            CustomText {
                                Layout.fillWidth: true
                                text: delegateRoot.meta.name
                                font.bold: true
                                elide: Text.ElideRight
                            }

                            CustomText {
                                id: description
                                Layout.fillWidth: true
                                visible: text.length > 0
                                text: delegateRoot.meta.description
                                color: Theme.textSecondary
                                elide: Text.ElideRight
                                maximumLineCount: 1
                            }
                        }

                        CustomText {
                            text: [delegateRoot.meta.target,
                                   delegateRoot.meta.tf,
                                   delegateRoot.meta.period].filter(v => v).join(" · ")
                            color: Theme.textSecondary
                        }

                        CustomButton {
                            text: "+"
                            implicitWidth: 32
                            onClicked: AppCore.tradingService.createIndicator(delegateRoot.path)
                            scale: down ? 0.97 : 1.0
                            Behavior on scale {
                                NumberAnimation {
                                    duration: 100
                                }
                            }
                        }
                    }
                }
            }

            CustomText {
                anchors.centerIn: parent
                visible: indicatorList.count === 0
                text: "No indicators available"
                color: Theme.textSecondary
            }
        }

    }

} // settingsWindow
