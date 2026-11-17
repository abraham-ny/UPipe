import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

ApplicationWindow {
    id: root
    width: 1100
    height: 720
    minimumWidth: 640
    minimumHeight: 480
    visible: true
    title: upipeApp.appName + " " + upipeApp.version
    color: "#eef2f4"

    property var searchResults: []
    property var selectedResult: null
    property string selectedService: "soundcloud"

    function runSearch() {
        const query = searchInput.text.trim()
        if (query.length === 0)
            return

        searchResults = upipeApp.search(selectedService, query)
        selectedResult = null
        upipeApp.status = searchResults.length > 0
            ? "Found " + searchResults.length + " results"
            : "No results found"
    }

    function selectResult(result) {
        selectedResult = result
    }

    function playSelected() {
        if (!selectedResult)
            return

        if (upipeApp.playMedia(selectedService, selectedResult.id))
            upipeApp.status = "Playing " + selectedResult.title
        else
            upipeApp.status = "Unable to play " + selectedResult.title
    }

    function downloadSelected() {
        if (!selectedResult)
            return

        const fileName = selectedResult.title.replace(/[\\/:*?"<>|]/g, "_") + ".mp3"
        if (upipeApp.downloadMedia(selectedService, selectedResult.id, fileName))
            upipeApp.status = "Queued " + fileName
        else
            upipeApp.status = "Unable to queue " + selectedResult.title
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {
            Layout.preferredWidth: root.width >= 820 ? 220 : 170
            Layout.fillHeight: true
            color: "#172126"

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 16
                spacing: 12

                Text {
                    text: upipeApp.appName
                    color: "#f7faf9"
                    font.pixelSize: 24
                    font.bold: true
                }

                Text {
                    text: "Library"
                    color: "#8fa69f"
                    font.pixelSize: 12
                    font.capitalization: Font.AllUppercase
                }

                ComboBox {
                    id: servicePicker
                    Layout.fillWidth: true
                    model: ["soundcloud", "peertube", "bandcamp", "mediaccc"]
                    onActivated: selectedService = currentText
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 1
                    color: "#33443e"
                }

                Text {
                    text: "Recent searches"
                    color: "#c7d3ce"
                    font.pixelSize: 13
                    font.bold: true
                }

                ListView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: 4
                    clip: true
                    model: upipeApp.recentSearches

                    delegate: ItemDelegate {
                        width: ListView.view.width
                        text: modelData
                        onClicked: {
                            searchInput.text = modelData
                            runSearch()
                        }
                        contentItem: Text {
                            text: modelData
                            color: "#dce7e2"
                            elide: Text.ElideRight
                            verticalAlignment: Text.AlignVCenter
                        }
                        background: Rectangle {
                            radius: 4
                            color: parent.hovered ? "#263b34" : "transparent"
                        }
                    }
                }

                Text {
                    text: upipeApp.status
                    Layout.fillWidth: true
                    color: "#b8c8c1"
                    font.pixelSize: 12
                    wrapMode: Text.Wrap
                }
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 86
                color: "#ffffff"

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 24
                    anchors.rightMargin: 24
                    spacing: 12

                    TextField {
                        id: searchInput
                        Layout.fillWidth: true
                        placeholderText: "Search " + selectedService
                        selectByMouse: true
                        onAccepted: runSearch()
                    }

                    Button {
                        text: "Search"
                        implicitWidth: 96
                        onClicked: runSearch()
                    }
                }
            }

            SplitView {
                Layout.fillWidth: true
                Layout.fillHeight: true
                orientation: Qt.Horizontal

                ListView {
                    SplitView.fillWidth: true
                    SplitView.minimumWidth: 320
                    clip: true
                    spacing: 8
                    leftMargin: 24
                    rightMargin: 24
                    topMargin: 16
                    bottomMargin: 16
                    model: searchResults

                    delegate: ItemDelegate {
                        width: ListView.view.width
                        height: 74
                        onClicked: selectResult(modelData)

                        contentItem: RowLayout {
                            spacing: 12

                            Rectangle {
                                Layout.preferredWidth: 52
                                Layout.preferredHeight: 52
                                radius: 6
                                color: selectedResult === modelData ? "#0f766e" : "#dce5e1"

                                Text {
                                    anchors.centerIn: parent
                                    text: modelData.title ? modelData.title.charAt(0).toUpperCase() : "?"
                                    color: selectedResult === modelData ? "#ffffff" : "#52665e"
                                    font.pixelSize: 20
                                    font.bold: true
                                }
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 3

                                Text {
                                    Layout.fillWidth: true
                                    text: modelData.title
                                    color: "#172126"
                                    font.pixelSize: 15
                                    font.bold: true
                                    elide: Text.ElideRight
                                }

                                Text {
                                    Layout.fillWidth: true
                                    text: modelData.author || modelData.type
                                    color: "#6b7d75"
                                    font.pixelSize: 13
                                    elide: Text.ElideRight
                                }
                            }
                        }

                        background: Rectangle {
                            radius: 6
                            color: selectedResult === modelData ? "#dcebe7" : "#ffffff"
                            border.color: selectedResult === modelData ? "#65a89b" : "#dde5e1"
                        }
                    }

                    Label {
                        anchors.centerIn: parent
                        visible: searchResults.length === 0
                        text: "Search for media to begin"
                        color: "#7a8b84"
                    }
                }

                Rectangle {
                    SplitView.preferredWidth: root.width >= 820 ? 280 : 220
                    SplitView.minimumWidth: 220
                    color: "#f7f9f8"

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 20
                        spacing: 12

                        Text {
                            text: "Selected media"
                            color: "#7a8b84"
                            font.pixelSize: 12
                            font.capitalization: Font.AllUppercase
                        }

                        Text {
                            Layout.fillWidth: true
                            text: selectedResult ? selectedResult.title : "Nothing selected"
                            color: "#172126"
                            font.pixelSize: 20
                            font.bold: true
                            wrapMode: Text.Wrap
                        }

                        Text {
                            Layout.fillWidth: true
                            text: selectedResult ? (selectedResult.author || selectedResult.type) : "Choose a result to inspect it."
                            color: "#607169"
                            wrapMode: Text.Wrap
                        }

                        Item { Layout.fillHeight: true }

                        Button {
                            Layout.fillWidth: true
                            text: "Play"
                            enabled: selectedResult !== null
                            onClicked: playSelected()
                        }

                        Button {
                            Layout.fillWidth: true
                            text: "Download"
                            enabled: selectedResult !== null
                            onClicked: downloadSelected()
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8

                            Button {
                                Layout.fillWidth: true
                                text: "Pause"
                                enabled: upipeApp.playbackState === 1
                                onClicked: upipeApp.pausePlayback()
                            }

                            Button {
                                Layout.fillWidth: true
                                text: "Stop"
                                enabled: upipeApp.playbackState !== 0
                                onClicked: upipeApp.stopPlayback()
                            }
                        }

                        Text {
                            Layout.fillWidth: true
                            text: upipeApp.playbackSource.length > 0
                                ? "Playback ready"
                                : "No active playback"
                            color: "#607169"
                            font.pixelSize: 12
                        }

                        Text {
                            Layout.fillWidth: true
                            text: upipeApp.pendingDownloadCount + " download queued"
                            color: "#607169"
                            font.pixelSize: 12
                        }
                    }
                }
            }
        }
    }
}
