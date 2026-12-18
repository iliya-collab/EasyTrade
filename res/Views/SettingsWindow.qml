import QtQuick 2.15
import QtQuick.Window 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import Theme 1.0
import Components.Custom 1.0
import Application.Core 1.0

Window {
    id: root
    width: 1000
    height: 600
    visible: true
    title: "Settings"
    color: Theme.windowColor

    SplitView {
        id: contentLayout
        anchors.fill: parent
        anchors.margins: Theme.margins
        orientation: Qt.Horizontal

        handle: Rectangle {
            implicitWidth: 6
            color: SplitHandle.pressed ? Theme.accentColor
                 : SplitHandle.hovered ? Qt.lighter(Theme.borderColor, 1.5)
                 : "transparent"

            Rectangle {
                anchors.centerIn: parent
                width: 1
                height: parent.height
                color: Theme.borderColor
            }
        }

        // Панель навигации (слева)
        Rectangle {
            id: navPanel
            SplitView.fillHeight: true
            SplitView.preferredWidth: 220
            SplitView.minimumWidth: contentLayout.width * 0.1
            SplitView.maximumWidth: contentLayout.width * 0.3
            color: "transparent"

            ListModel {
                id: settingsModel
                ListElement { category: "General";  title: "General";   pageId: "general" }
                ListElement { category: "Account";  title: "API";       pageId: "api" }
            }

            ListView {
                id: settingsList
                anchors.fill: parent
                anchors.margins: Theme.margins
                spacing: 4
                model: settingsModel
                clip: true
                currentIndex: 0

                section.property: "category"
                section.criteria: ViewSection.FullString
                section.delegate: CustomLabel {
                    width: settingsList.width
                    text: section
                    font.bold: true
                    topPadding: 16
                    bottomPadding: 6
                    leftPadding: 12
                }

                delegate: ItemDelegate {
                    id: delegateItem
                    width: settingsList.width
                    text: model.title
                    highlighted: ListView.isCurrentItem

                    background: Rectangle {
                        radius: 6
                        color: delegateItem.highlighted
                               ? Theme.selectColor
                               : (delegateItem.hovered ? Theme.hoverColor : "transparent")
                    }

                    contentItem: CustomLabel {
                        text: delegateItem.text
                        color: delegateItem.highlighted ? Theme.textPrimary : Theme.textColor
                        font.bold: delegateItem.highlighted
                        verticalAlignment: Text.AlignVCenter
                        leftPadding: 8
                    }

                    onClicked: {
                        settingsList.currentIndex = index
                        navPanel.openPage(model.pageId)
                    }
                }

            }

            function openPage(pageId) {
                switch (pageId) {
                case "general":
                    contentStack.showGeneralSettingsPage()
                    break
                case "api":
                    contentStack.showAPISettingsPage()
                    break
                }
            }

        } // navPanel

        // Сдержание страницы настройки (справа)
        Rectangle {
            id: mainPage
            SplitView.fillHeight: true
            SplitView.fillWidth: true
            SplitView.minimumWidth: contentLayout.width * 0.3
            color: "transparent"

            ColumnLayout {
                anchors.fill: parent
                spacing: 0

                StackView {
                    id: contentStack
                    Layout.fillHeight: true
                    Layout.fillWidth: true

                    initialItem: GeneralSettingsPage {}

                    function showAPISettingsPage() {
                        contentStack.replace("ApiSettingsPage.qml", StackView.Immediate)
                    }

                    function showGeneralSettingsPage() {
                        contentStack.replace("GeneralSettingsPage.qml", StackView.Immediate)
                    }

                } // contentStack

                CustomButton {
                    text: "Save"
                    // Прижимаем к правому краю
                    Layout.alignment: Qt.AlignRight
                    // Задаем отступы (справа, снизу, сверху)
                    Layout.margins: Theme.margins
                    onClicked: ConfigurationManager.saveConfig()
                }
            }

        }

    } // contentLayout

} // settingsWindow
