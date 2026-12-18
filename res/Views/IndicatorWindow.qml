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
    height: 300
    visible: true
    title: "Indicators"
    color: Theme.windowColor

    Component.onCompleted: {
        var path = AppCore.tradingState.indicatorModel.get(0).path
        AppCore.tradingService.createIndicator(path)
    }

    ColumnLayout {
        id: contentLayout
        anchors.fill: parent
        anchors.margins: Theme.margins

        CustomText {
            Layout.fillWidth: true
            text: AppCore.tradingState.indicatorsPath
            color: Theme.textSecondary
        }

        Rectangle {

            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.margins: Theme.margins

            color: "transparent"
            border.width: Theme.borderWidth
            border.color: Theme.borderColor
            radius: Theme.radius
            clip: true

            ListView {
                id: indicatorList

                anchors.fill: parent
                anchors.margins: Theme.margins

                model: AppCore.tradingState.indicatorModel
                delegate: Rectangle {
                    id: delegateRoot

                    required property string path
                    required property string name
                    required property string tf
                    required property int outputs
                    required property string description

                    width: ListView.view.width
                    height: 36
                    color: "transparent"
                    border.width: Theme.borderWidth
                    border.color: Theme.borderColor
                    radius: Theme.radius

                    CustomText {
                        anchors.verticalCenter: parent.verticalCenter
                        anchors.left: parent.left
                        anchors.leftMargin: Theme.margins
                        text: delegateRoot.name
                    }

                    ToolTip.text: delegateRoot.description
                    ToolTip.visible: hoverHandler.hovered && delegateRoot.description.length > 0

                    HoverHandler { id: hoverHandler }
                }
            }
        }

    }

} // settingsWindow
