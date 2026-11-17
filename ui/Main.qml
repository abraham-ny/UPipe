import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12

ApplicationWindow {
    id: root
    width: 1100
    height: 720
    minimumWidth: 320
    minimumHeight: 480
    visible: true
    title: upipeApp.appName + " " + upipeApp.version
    color: pageBackground

    property string themeMode: upipeApp.getSetting("theme", "light").toString()
    property bool isTrueBlack: themeMode === "true_black"
    property bool isDarkTheme: themeMode === "dark" || isTrueBlack
    property color pageBackground: isTrueBlack ? "#000000" : (isDarkTheme ? "#111827" : "#f3f6f4")
    property color surfaceBackground: isTrueBlack ? "#000000" : (isDarkTheme ? "#1f2937" : "#ffffff")
    property color panelBackground: isTrueBlack ? "#000000" : (isDarkTheme ? "#18212f" : "#f8faf9")
    property color primaryText: isDarkTheme ? "#f8fafc" : "#172126"
    property color secondaryText: isDarkTheme ? "#cbd5e1" : "#65766f"

    property var searchResults: []
    property var selectedResult: null
    property var searchSuggestions: []
    property var downloadFormats: []
    property string selectedWatchMediaId: ""
    property int selectedFormatIndex: 0
    property string selectedService: "youtube"

    function runSearch() {
        const query = searchInput.text.trim()
        if (query.length === 0)
            return

        selectedResult = null
        upipeApp.searchAsync(selectedService, query)
    }

    function selectResult(result) {
        selectedResult = result
    }

    function updateSearchSuggestions() {
        const needle = searchInput.text.trim().toLowerCase()
        const suggestions = []
        for (let i = 0; i < upipeApp.recentSearches.length && suggestions.length < 6; ++i) {
            const item = upipeApp.recentSearches[i]
            if (needle.length === 0 || item.toLowerCase().indexOf(needle) >= 0)
                suggestions.push(item)
        }
        searchSuggestions = suggestions
    }

    function playSelected() {
        if (!selectedResult)
            return

        selectedWatchMediaId = selectedResult.id
        playerDialog.open()
        upipeApp.playMediaAsync(selectedService, selectedResult.id)
    }

    function downloadSelected() {
        if (!selectedResult)
            return

        downloadFileName.text = selectedResult.title.replace(/[\\/:*?"<>|]/g, "_")
        downloadDialog.open()
        upipeApp.extractVideoAsync(selectedService, selectedResult.id)
    }

    function refreshDownloadFormats() {
        const formats = []
        const video = upipeApp.extractedVideo
        const audioStreams = video.audioStreams || []
        const videoStreams = video.videoStreams || []

        for (let i = 0; i < audioStreams.length; ++i) {
            const stream = audioStreams[i]
            formats.push({
                label: "Audio only - " + (stream.bitrate || 128) + " kbps - " + (stream.mimeType || "audio"),
                url: stream.url,
                extension: stream.mimeType && stream.mimeType.indexOf("mp4") >= 0 ? ".m4a" : ".webm"
            })
        }
        for (let i = 0; i < videoStreams.length; ++i) {
            const stream = videoStreams[i]
            formats.push({
                label: "Video - " + (stream.height || "?") + "p - " + (stream.bitrate || "?") + " kbps",
                url: stream.url,
                extension: stream.mimeType && stream.mimeType.indexOf("mp4") >= 0 ? ".mp4" : ".webm"
            })
        }
        downloadFormats = formats
        selectedFormatIndex = 0
    }

    property color serviceAccent: {
        if (selectedService.indexOf("youtube") >= 0) return "#ef4444"
        if (selectedService === "soundcloud") return "#f97316"
        if (selectedService === "peertube") return "#15986b"
        if (selectedService === "bandcamp") return "#1683a8"
        if (selectedService === "mediaccc") return "#607d8b"
        return "#64748b"
    }

    property color serviceAccentSoft: {
        if (selectedService.indexOf("youtube") >= 0) return "#fee2e2"
        if (selectedService === "soundcloud") return "#ffedd5"
        if (selectedService === "peertube") return "#d1fae5"
        if (selectedService === "bandcamp") return "#dff3fa"
        if (selectedService === "mediaccc") return "#e8eef1"
        return "#e2e8f0"
    }

    function setTheme(mode) {
        themeMode = mode
        upipeApp.setSetting("theme", mode)
        upipeApp.status = mode === "true_black" ? "True black theme" : mode + " theme"
    }

    function setPreference(key, value) {
        upipeApp.setSetting(key, value)
    }

    function setService(serviceId) {
        selectedService = serviceId
        upipeApp.setSetting("activeService", serviceId)
        searchResults = []
        selectedResult = null
        upipeApp.status = serviceId + " selected"
        searchInput.text = "trending"
        runSearch()
    }

    Component.onCompleted: {
        themeMode = upipeApp.getSetting("theme", "light").toString()
        selectedService = upipeApp.getSetting("activeService", "youtube").toString()
        searchInput.text = "trending"
        runSearch()
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        Rectangle {
            id: appBar
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(92, Math.max(72, root.height * 0.12))

            gradient: Gradient {
                orientation: Gradient.Vertical
                GradientStop { position: 0.0; color: serviceAccent }
                GradientStop { position: 0.42; color: serviceAccentSoft }
                GradientStop { position: 1.0; color: "#f8faf9" }
            }

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: root.width < 520 ? 10 : 18
                anchors.rightMargin: root.width < 520 ? 10 : 18
                anchors.topMargin: 10
                anchors.bottomMargin: 10
                spacing: root.width < 520 ? 8 : 12

                RoundButton {
                    id: serviceButton
                    Layout.preferredWidth: 48
                    Layout.preferredHeight: 48
                    text: selectedService === "youtube" ? "YT" : selectedService.charAt(0).toUpperCase()
                    font.pixelSize: 14
                    font.bold: true
                    onClicked: serviceMenu.open()
                    background: Rectangle {
                        radius: 24
                        color: serviceAccent
                    }
                    contentItem: Text {
                        text: serviceButton.text
                        color: "#ffffff"
                        font: serviceButton.font
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                }

                TextField {
                    id: searchInput
                    Layout.fillWidth: true
                    Layout.preferredHeight: 48
                    placeholderText: "Search " + selectedService.replace("_", " ")
                    selectByMouse: true
                    leftPadding: 18
                    rightPadding: 56
                    onTextChanged: {
                        updateSearchSuggestions()
                        suggestionPopup.open()
                    }
                    onAccepted: {
                        suggestionPopup.close()
                        runSearch()
                    }

                    RoundButton {
                        anchors.right: searchInput.right
                        anchors.rightMargin: 4
                        anchors.verticalCenter: searchInput.verticalCenter
                        width: 40
                        height: 40
                        text: "Go"
                        onClicked: {
                            suggestionPopup.close()
                            runSearch()
                        }
                        background: Rectangle { radius: 20; color: serviceAccent }
                        contentItem: Text { text: parent.text; color: "#ffffff"; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter; font.bold: true }
                    }

                    background: Rectangle {
                        radius: 24
                        color: surfaceBackground
                        border.color: searchInput.activeFocus ? serviceAccent : (isDarkTheme ? "#475569" : "#d7dfdb")
                        border.width: 1
                    }

                    Popup {
                        id: suggestionPopup
                        y: searchInput.height + 6
                        width: searchInput.width
                        padding: 6
                        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
                        modal: false

                        contentItem: ListView {
                            implicitHeight: Math.min(220, upipeApp.recentSearches.length * 44)
                            clip: true
                            model: searchSuggestions
                            delegate: ItemDelegate {
                                width: parent.width
                                height: 44
                                text: modelData
                                onClicked: {
                                    searchInput.text = modelData
                                    suggestionPopup.close()
                                    runSearch()
                                }
                            }
                        }

                        background: Rectangle {
                            radius: 10
                            color: surfaceBackground
                            border.color: isDarkTheme ? "#475569" : "#d7dfdb"
                        }
                    }
                }

                RoundButton {
                    id: settingsButton
                    Layout.preferredWidth: 48
                    Layout.preferredHeight: 48
                    text: "S"
                    font.pixelSize: 18
                    onClicked: activeView = 5
                    background: Rectangle {
                        radius: 24
                        color: "#ffffff"
                        border.color: "#d7dfdb"
                    }
                }
            }

            Menu {
                id: serviceMenu
                x: appBar.width < 520 ? 8 : 18
                y: appBar.height - 4
                width: Math.min(280, appBar.width - 16)

                Repeater {
                    model: upipeApp.serviceCatalog
                    delegate: MenuItem {
                        text: modelData.name
                        enabled: modelData.supportsSearch
                        onTriggered: setService(modelData.id)
                        contentItem: Text {
                            text: modelData.name
                            color: modelData.supportsSearch ? "#172126" : "#9ca3af"
                            verticalAlignment: Text.AlignVCenter
                        }
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: pageBackground

            StackLayout {
                anchors.fill: parent
                currentIndex: activeView

                Item {
                    ProgressBar {
                        anchors.top: parent.top
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.margins: 8
                        visible: upipeApp.workInProgress
                        indeterminate: true
                        z: 10
                    }

                    ListView {
                        anchors.fill: parent
                        anchors.leftMargin: root.width < 520 ? 12 : 24
                        anchors.rightMargin: root.width < 520 ? 12 : 24
                        topMargin: 12
                        bottomMargin: 12
                        spacing: 8
                        clip: true
                        model: upipeApp.feedResults

                        delegate: ItemDelegate {
                            width: ListView.view.width
                            height: root.width < 520 ? 82 : 74
                            onClicked: selectedResult = modelData

                            contentItem: RowLayout {
                                spacing: 12

                                Rectangle {
                                    Layout.preferredWidth: root.width < 520 ? 74 : 96
                                    Layout.preferredHeight: 58
                                    radius: 8
                                    color: serviceAccentSoft
                                    clip: true

                                    Image {
                                        anchors.fill: parent
                                        source: modelData.thumbnailUrl || ""
                                        fillMode: Image.PreserveAspectCrop
                                        asynchronous: true
                                        visible: status === Image.Ready
                                    }

                                    Text {
                                        anchors.centerIn: parent
                                        visible: !modelData.thumbnailUrl
                                        text: modelData.title ? modelData.title.charAt(0).toUpperCase() : "?"
                                        color: serviceAccent
                                        font.pixelSize: 22
                                        font.bold: true
                                    }
                                }

                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 4

                                    Text {
                                        Layout.fillWidth: true
                                        text: modelData.title
                                        color: "#172126"
                                        font.pixelSize: root.width < 520 ? 14 : 16
                                        font.bold: true
                                        elide: Text.ElideRight
                                        wrapMode: Text.NoWrap
                                    }
                                    Text {
                                        Layout.fillWidth: true
                                        text: modelData.author || modelData.type
                                        color: "#65766f"
                                        elide: Text.ElideRight
                                    }
                                }
                            }

                            background: Rectangle {
                                radius: 8
                                color: selectedResult === modelData ? serviceAccentSoft : "#ffffff"
                                border.color: selectedResult === modelData ? serviceAccent : "#dde6e1"
                            }
                        }

                        Label {
                            anchors.centerIn: parent
                            visible: searchResults.length === 0
                            text: upipeApp.workInProgress ? "Loading " + selectedService + " feed..." : (selectedService === "youtube_music" ? "YouTube Music is not live-supported yet" : upipeApp.status)
                            color: "#6b7d75"
                            wrapMode: Text.Wrap
                            width: parent.width - 32
                            horizontalAlignment: Text.AlignHCenter
                        }
                    }

                    RowLayout {
                        anchors.bottom: parent.bottom
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.bottomMargin: 12
                        anchors.leftMargin: root.width < 520 ? 12 : 24
                        anchors.rightMargin: root.width < 520 ? 12 : 24
                        spacing: 10
                        visible: selectedResult !== null

                        Button {
                            Layout.fillWidth: true
                            text: "Play"
                            onClicked: playSelected()
                        }
                        Button {
                            Layout.fillWidth: true
                            text: "Download"
                            onClicked: downloadSelected()
                        }
                    }
                }

                Item {
                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 16
                        spacing: 8

                        RowLayout {
                            Layout.fillWidth: true
                            Text {
                                Layout.fillWidth: true
                                text: upipeApp.pendingDownloadCount + " downloads queued"
                                font.bold: true
                                font.pixelSize: 18
                            }
                            Button {
                                text: "Clear"
                                enabled: upipeApp.pendingDownloadCount > 0
                                onClicked: upipeApp.clearCompletedDownloads()
                            }
                        }

                        ListView {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            model: upipeApp.downloadTasks
                            delegate: ItemDelegate {
                                width: ListView.view.width
                                height: 92
                                contentItem: ColumnLayout {
                                    spacing: 6
                                    Text { text: modelData.title; color: primaryText; font.bold: true; elide: Text.ElideRight }
                                    ProgressBar {
                                        Layout.fillWidth: true
                                        value: (modelData.progress || 0) / 100
                                        indeterminate: modelData.active && (modelData.progress || 0) === 0
                                    }
                                    RowLayout {
                                        Layout.fillWidth: true
                                        Text {
                                            Layout.fillWidth: true
                                            text: modelData.active ? "Queued/active" : (modelData.paused ? "Paused" : "Waiting")
                                            color: secondaryText
                                            font.pixelSize: 12
                                        }
                                        Button {
                                            text: modelData.paused ? "Resume" : "Pause"
                                            onClicked: modelData.paused
                                                ? upipeApp.resumeDownload(modelData.id)
                                                : upipeApp.pauseDownload(modelData.id)
                                        }
                                        Button {
                                            text: "Cancel"
                                            onClicked: upipeApp.cancelDownload(modelData.id)
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                Item {
                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 16
                        spacing: 8

                        Text { text: "Subscriptions"; color: primaryText; font.bold: true; font.pixelSize: 18 }
                        Label {
                            Layout.fillWidth: true
                            visible: upipeApp.subscriptions.length === 0
                            text: "No subscriptions yet. Subscribe from a channel or video detail view."
                            color: secondaryText
                            wrapMode: Text.Wrap
                        }
                        ListView {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            model: upipeApp.subscriptions
                            delegate: ItemDelegate {
                                width: ListView.view.width
                                contentItem: ColumnLayout {
                                    Text { text: modelData.name; color: primaryText; font.bold: true; elide: Text.ElideRight }
                                    Text { text: modelData.serviceId; color: secondaryText; elide: Text.ElideRight }
                                }
                                onClicked: upipeApp.status = modelData.name
                            }
                        }
                    }
                }

                Item {
                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 16
                        spacing: 8

                        RowLayout {
                            Layout.fillWidth: true
                            TextField {
                                id: playlistNameInput
                                Layout.fillWidth: true
                                placeholderText: "New playlist name"
                            }
                            Button {
                                text: "Create"
                                enabled: playlistNameInput.text.trim().length > 0
                                onClicked: {
                                    upipeApp.createPlaylist(playlistNameInput.text)
                                    playlistNameInput.text = ""
                                }
                            }
                        }

                        ListView {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            model: upipeApp.playlists
                            delegate: ItemDelegate {
                                width: ListView.view.width
                                contentItem: Text { text: modelData.name; color: primaryText; font.bold: true }
                                onClicked: upipeApp.status = modelData.name
                            }
                        }

                        Label {
                            Layout.fillWidth: true
                            visible: upipeApp.playlists.length === 0
                            text: "No playlists yet"
                            color: secondaryText
                            horizontalAlignment: Text.AlignHCenter
                        }
                    }
                }
                Item {
                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 16
                        spacing: 8

                        Text {
                            text: "Library and history"
                            color: primaryText
                            font.bold: true
                            font.pixelSize: 18
                        }
                        Text { text: "Watch history"; color: primaryText; font.bold: true }
                        ListView {
                            Layout.fillWidth: true
                            Layout.preferredHeight: Math.min(180, upipeApp.watchHistory.length * 52)
                            clip: true
                            model: upipeApp.watchHistory
                            delegate: ItemDelegate {
                                width: ListView.view.width
                                contentItem: ColumnLayout {
                                    Text { text: modelData.title; color: primaryText; font.bold: true; elide: Text.ElideRight }
                                    Text { text: modelData.serviceId + " - " + modelData.positionSeconds + " sec"; color: secondaryText }
                                }
                            }
                        }
                        Text { text: "Search history"; color: primaryText; font.bold: true }

                        ListView {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            model: upipeApp.recentSearches
                            delegate: ItemDelegate {
                                width: ListView.view.width
                                text: modelData
                                onClicked: {
                                    searchInput.text = modelData
                                    activeView = 0
                                    runSearch()
                                }
                            }
                        }
                    }
                }

                Item {
                    Flickable {
                        anchors.fill: parent
                        contentWidth: width
                        contentHeight: settingsContent.height + 32
                        clip: true

                        ColumnLayout {
                            id: settingsContent
                            x: root.width < 520 ? 12 : 24
                            width: root.width < 568 ? root.width - 24 : Math.min(720, root.width - 48)
                            y: 16
                            spacing: 12

                            Text {
                                text: "Settings"
                                color: primaryText
                                font.pixelSize: 24
                                font.bold: true
                            }

                            Frame {
                                Layout.fillWidth: true
                                padding: 14
                                background: Rectangle { radius: 8; color: surfaceBackground; border.color: isDarkTheme ? "#334155" : "#dde6e1" }

                                ColumnLayout {
                                    anchors.fill: parent
                                    spacing: 8

                                    Text { text: "Appearance"; color: primaryText; font.bold: true }
                                    Repeater {
                                        model: ["Light", "Dark", "True Black"]
                                        delegate: RadioButton {
                                            Layout.fillWidth: true
                                            text: modelData
                                            checked: (modelData === "Light" && themeMode === "light") || (modelData === "Dark" && themeMode === "dark") || (modelData === "True Black" && themeMode === "true_black")
                                            onClicked: setTheme(modelData === "Light" ? "light" : (modelData === "Dark" ? "dark" : "true_black"))
                                            contentItem: Text { text: parent.text; color: primaryText; leftPadding: parent.indicator.width + 8; verticalAlignment: Text.AlignVCenter }
                                        }
                                    }
                                }
                            }

                            Frame {
                                Layout.fillWidth: true
                                padding: 14
                                background: Rectangle { radius: 8; color: surfaceBackground; border.color: isDarkTheme ? "#334155" : "#dde6e1" }

                                ColumnLayout {
                                    anchors.fill: parent
                                    spacing: 8

                                    Text { text: "Content and playback"; color: primaryText; font.bold: true }
                                    ComboBox {
                                        Layout.fillWidth: true
                                        model: ["youtube", "soundcloud", "peertube", "bandcamp", "mediaccc"]
                                        Component.onCompleted: currentIndex = Math.max(0, model.indexOf(upipeApp.getSetting("defaultService", "youtube").toString()))
                                        onActivated: setPreference("defaultService", currentText)
                                    }
                                    Switch {
                                        text: "Autoplay next item"
                                        checked: upipeApp.getSetting("autoplay", "false").toString() === "true"
                                        onToggled: setPreference("autoplay", checked ? "true" : "false")
                                        contentItem: Text { text: parent.text; color: primaryText; leftPadding: parent.indicator.width + 8; verticalAlignment: Text.AlignVCenter }
                                    }
                                    Switch {
                                        text: "Background playback"
                                        checked: upipeApp.getSetting("backgroundPlayback", "false").toString() === "true"
                                        onToggled: setPreference("backgroundPlayback", checked ? "true" : "false")
                                        contentItem: Text { text: parent.text; color: primaryText; leftPadding: parent.indicator.width + 8; verticalAlignment: Text.AlignVCenter }
                                    }
                                }
                            }

                            Frame {
                                Layout.fillWidth: true
                                padding: 14
                                background: Rectangle { radius: 8; color: surfaceBackground; border.color: isDarkTheme ? "#334155" : "#dde6e1" }

                                ColumnLayout {
                                    anchors.fill: parent
                                    spacing: 8
                                    Text { text: "Downloads and privacy"; color: primaryText; font.bold: true }
                                    ComboBox { Layout.fillWidth: true; model: ["Best available", "Audio only", "High quality", "Data saver"] }
                                    Switch {
                                        text: "Confirm downloads on mobile data"
                                        checked: upipeApp.getSetting("confirmMobileDownloads", "true").toString() === "true"
                                        onToggled: setPreference("confirmMobileDownloads", checked ? "true" : "false")
                                        contentItem: Text { text: parent.text; color: primaryText; leftPadding: parent.indicator.width + 8; verticalAlignment: Text.AlignVCenter }
                                    }
                                    Switch {
                                        text: "Save watch history"
                                        checked: upipeApp.getSetting("saveWatchHistory", "true").toString() === "true"
                                        onToggled: setPreference("saveWatchHistory", checked ? "true" : "false")
                                        contentItem: Text { text: parent.text; color: primaryText; leftPadding: parent.indicator.width + 8; verticalAlignment: Text.AlignVCenter }
                                    }
                                    Switch {
                                        text: "Save search history"
                                        checked: upipeApp.getSetting("saveSearchHistory", "true").toString() === "true"
                                        onToggled: setPreference("saveSearchHistory", checked ? "true" : "false")
                                        contentItem: Text { text: parent.text; color: primaryText; leftPadding: parent.indicator.width + 8; verticalAlignment: Text.AlignVCenter }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: root.width < 520 ? 68 : 72
            color: surfaceBackground

            RowLayout {
                anchors.fill: parent
                spacing: 0

                Repeater {
                    model: ["Feed", "Downloads", "Subscriptions", "Playlists", "Library"]
                    delegate: ItemDelegate {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        text: modelData
                        onClicked: {
                            activeView = index
                        }
                        contentItem: Text {
                            text: modelData
                            font.pixelSize: root.width < 520 ? 10 : 12
                            color: activeView === index ? serviceAccent : "#6b7d75"
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        background: Rectangle {
                            radius: 8
                            color: activeView === index ? serviceAccentSoft : "transparent"
                            border.width: activeView === index ? 2 : 0
                            border.color: activeView === index ? serviceAccent : "transparent"
                            scale: activeView === index ? 1.04 : 1.0
                        }
                    }
                }
            }
        }
    }

    property int activeView: 0

    Connections {
        target: upipeApp
        function onExtractedVideoChanged() { refreshDownloadFormats() }
        function onFeedResultsChanged() { searchResults = upipeApp.feedResults }
    }

    Timer {
        interval: 1000
        repeat: true
        running: playerDialog.opened && upipeApp.playbackState === 1
        onTriggered: {
            if (selectedResult && selectedWatchMediaId.length > 0) {
                upipeApp.saveWatchPosition(selectedService, selectedWatchMediaId, selectedResult.title, upipeApp.playbackPosition + 1)
            }
        }
    }

    Dialog {
        id: playerDialog
        anchors.centerIn: parent
        width: Math.min(root.width - 24, 720)
        height: Math.min(root.height - 24, 520)
        modal: true
        title: selectedResult ? selectedResult.title : "Player"
        background: Rectangle { radius: 12; color: isTrueBlack ? "#000000" : surfaceBackground; border.color: isDarkTheme ? "#334155" : "#d7dfdb" }

        ColumnLayout {
            anchors.fill: parent
            spacing: 10

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: root.width < 520 ? 180 : 260
                radius: 8
                color: isTrueBlack ? "#000000" : "#111827"
                clip: true

                Image {
                    anchors.fill: parent
                    source: selectedResult && selectedResult.thumbnailUrl ? selectedResult.thumbnailUrl : ""
                    fillMode: Image.PreserveAspectFit
                    asynchronous: true
                }

                ProgressBar {
                    anchors.bottom: parent.bottom
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.margins: 8
                    visible: upipeApp.workInProgress
                    indeterminate: true
                }
            }

            Text {
                Layout.fillWidth: true
                text: selectedResult ? (selectedResult.author || selectedResult.type) : ""
                color: secondaryText
                elide: Text.ElideRight
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Button { Layout.fillWidth: true; text: upipeApp.playbackState === 1 ? "Pause" : "Play"; onClicked: upipeApp.playbackState === 1 ? upipeApp.pausePlayback() : upipeApp.playMediaAsync(selectedService, selectedResult.id) }
                Button { Layout.fillWidth: true; text: "Stop"; onClicked: upipeApp.stopPlayback() }
                Button { Layout.fillWidth: true; text: "Queue"; onClicked: upipeApp.status = "Added to queue" }
            }

            Text {
                Layout.fillWidth: true
                text: upipeApp.workInProgress ? "Extracting and buffering..." : (upipeApp.playbackSource ? "Playback ready - " + upipeApp.playbackPosition + " sec" : upipeApp.status)
                color: secondaryText
                wrapMode: Text.Wrap
            }

            Text {
                Layout.fillWidth: true
                text: "Comments and statistics"
                color: primaryText
                font.bold: true
            }
            Label { Layout.fillWidth: true; text: "Comments are provider-dependent and will appear when supported."; color: secondaryText; wrapMode: Text.Wrap }
        }

        footer: DialogButtonBox {
            Button { text: "Close"; DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole }
        }
    }

    Dialog {
        id: downloadDialog
        anchors.centerIn: parent
        width: Math.min(root.width - 24, 620)
        height: Math.min(root.height - 24, 480)
        modal: true
        title: "Download media"
        background: Rectangle { radius: 12; color: isTrueBlack ? "#000000" : surfaceBackground; border.color: isDarkTheme ? "#334155" : "#d7dfdb" }

        ColumnLayout {
            anchors.fill: parent
            spacing: 10

            Text { Layout.fillWidth: true; text: upipeApp.workInProgress ? "Extracting available formats..." : (downloadFormats.length > 0 ? "Choose format" : upipeApp.status); color: secondaryText }
            ProgressBar { Layout.fillWidth: true; visible: upipeApp.workInProgress; indeterminate: true }

            ComboBox {
                id: formatPicker
                Layout.fillWidth: true
                enabled: downloadFormats.length > 0
                model: downloadFormats.map(function(format) { return format.label })
                onActivated: selectedFormatIndex = currentIndex
            }

            TextField {
                id: downloadFileName
                Layout.fillWidth: true
                placeholderText: "File name"
            }

            RowLayout {
                Layout.fillWidth: true
                Text { text: "Threads"; color: primaryText }
                SpinBox {
                    id: threadCount
                    Layout.fillWidth: true
                    from: 1
                    to: 16
                    value: 4
                }
            }

            Text { Layout.fillWidth: true; text: "Ubuntu Touch downloads use the app download queue. Thread count may depend on platform support."; color: secondaryText; wrapMode: Text.Wrap }
        }

        footer: DialogButtonBox {
            Button {
                text: "Download"
                enabled: downloadFormats.length > 0
                DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
                onClicked: {
                    const format = downloadFormats[selectedFormatIndex]
                    if (format) {
                        const suffix = format.extension || ""
                        let fileName = downloadFileName.text.trim()
                        if (fileName.length === 0)
                            fileName = "UPipe download"
                        if (!fileName.toLowerCase().endsWith(suffix.toLowerCase()))
                            fileName += suffix
                        upipeApp.downloadUrl(format.url, fileName)
                        upipeApp.status = "Queued " + fileName
                    }
                    downloadDialog.close()
                }
            }
            Button { text: "Cancel"; DialogButtonBox.buttonRole: DialogButtonBox.RejectRole }
        }
    }

/* Legacy hidden desktop shell retained temporarily for migration reference.
    RowLayout {
        visible: false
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
                    model: ["youtube", "youtube_music", "soundcloud", "peertube", "bandcamp", "mediaccc"]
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
                        id: legacySearchInput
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
*/
}
