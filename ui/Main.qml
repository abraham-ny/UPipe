import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import QtMultimedia 5.12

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
    property int activeView: 0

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
        activeView = 6
        upipeApp.playMediaAsync(selectedService, selectedResult.id, selectedResult.url)
    }

    function downloadSelected() {
        if (!selectedResult)
            return

        downloadFileName.text = selectedResult.title.replace(/[\\/:*?"<>|]/g, "_")
        downloadDialog.open()
        upipeApp.extractVideoAsync(selectedService, selectedResult.id, selectedResult.url)
    }

    function formatPlaybackTime(milliseconds) {
        const totalSeconds = Math.floor(Math.max(0, milliseconds) / 1000)
        const hours = Math.floor(totalSeconds / 3600)
        const minutes = Math.floor((totalSeconds % 3600) / 60)
        const seconds = totalSeconds % 60
        const paddedMinutes = hours > 0 ? (minutes < 10 ? "0" : "") + minutes : minutes
        return (hours > 0 ? hours + ":" : "") + paddedMinutes + ":" + (seconds < 10 ? "0" : "") + seconds
    }

    function playbackDetails() {
        const videoStreams = upipeApp.extractedVideo.videoStreams || []
        const audioStreams = upipeApp.extractedVideo.audioStreams || []
        const details = []
        if (videoStreams.length > 0) {
            const stream = videoStreams[0]
            if (stream.width > 0 && stream.height > 0)
                details.push(stream.width + "x" + stream.height)
            else if (stream.height > 0)
                details.push(stream.height + "p")
            if (stream.videoCodec)
                details.push(stream.videoCodec)
            if (stream.fps > 0)
                details.push(stream.fps + " fps")
        }
        if (audioStreams.length > 0 && audioStreams[0].codec)
            details.push(audioStreams[0].codec)
        return details.length > 0 ? details.join(" · ") : "Media stream"
    }

    function refreshDownloadFormats() {
        const formats = []
        const video = upipeApp.extractedVideo
        const audioStreams = video.audioStreams || []
        const videoStreams = video.videoStreams || []

        function fileSizeLabel(stream) {
            let size = Number(stream.sizeBytes || 0)
            if (!isFinite(size) || size <= 0)
                return "size unknown"

            const units = ["B", "KB", "MB", "GB"]
            let unitIndex = 0
            while (size >= 1024 && unitIndex < units.length - 1) {
                size /= 1024
                ++unitIndex
            }
            return (stream.sizeIsApproximate ? "~" : "") + size.toFixed(unitIndex === 0 ? 0 : 1) + " " + units[unitIndex]
        }

        function streamExtension(stream, audioOnly) {
            if (stream.extension)
                return "." + stream.extension
            const mimeType = stream.mimeType || ""
            if (mimeType.indexOf("mpeg") >= 0)
                return ".mp3"
            if (mimeType.indexOf("mp4") >= 0)
                return audioOnly ? ".m4a" : ".mp4"
            if (mimeType.indexOf("webm") >= 0)
                return ".webm"
            return ""
        }

        for (let i = 0; i < audioStreams.length; ++i) {
            const stream = audioStreams[i]
            const extension = streamExtension(stream, true)
            const parts = ["Audio only"]
            if (stream.codec)
                parts.push(stream.codec)
            if (stream.bitrate > 0)
                parts.push(stream.bitrate + " kbps")
            parts.push(extension || "extension unknown")
            parts.push(fileSizeLabel(stream))
            formats.push({
                kind: "audio",
                label: parts.join(" - "),
                url: stream.url,
                extension: extension
            })
        }
        for (let i = 0; i < videoStreams.length; ++i) {
            const stream = videoStreams[i]
            const extension = streamExtension(stream, false)
            const codec = stream.audioCodec && stream.audioCodec !== "none"
                ? stream.videoCodec + "+" + stream.audioCodec
                : stream.videoCodec
            const parts = [stream.hasAudio ? "Muxed video + audio" : "Video only (no audio)"]
            if (stream.width > 0 && stream.height > 0)
                parts.push(stream.width + "x" + stream.height)
            else if (stream.height > 0)
                parts.push(stream.height + "p")
            if (codec)
                parts.push(codec)
            if (stream.fps > 0)
                parts.push(stream.fps + " fps")
            if (stream.bitrate > 0)
                parts.push(stream.bitrate + " kbps")
            parts.push(extension || "extension unknown")
            parts.push(fileSizeLabel(stream))
            formats.push({
                kind: stream.hasAudio ? "muxed" : "video",
                label: parts.join(" - "),
                url: stream.url,
                extension: extension
            })
        }
        downloadFormats = formats
        selectedFormatIndex = 0
        for (let i = 0; i < formats.length; ++i) {
            if (formats[i].kind === "muxed") {
                selectedFormatIndex = i
                break
            }
        }
    }

    property color serviceAccent: {
        if (selectedService === "youtube_music") return "#ff6b5b"
        if (selectedService.indexOf("youtube") >= 0) return "#ef4444"
        if (selectedService === "soundcloud") return "#f97316"
        if (selectedService === "peertube") return "#15986b"
        if (selectedService === "bandcamp") return "#1683a8"
        if (selectedService === "mediaccc") return "#607d8b"
        return "#64748b"
    }

    property color serviceAccentSoft: {
        if (isTrueBlack) return Qt.darker(serviceAccent, 4.0)
        if (isDarkTheme) return Qt.darker(serviceAccent, 2.4)
        if (selectedService === "youtube_music") return "#ffe1dc"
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

    function defaultFeedQuery(serviceId) {
        if (serviceId === "youtube") return "trending"
        if (serviceId === "soundcloud") return "popular"
        if (serviceId === "peertube") return "recent"
        if (serviceId === "bandcamp") return "new"
        if (serviceId === "mediaccc") return "recent"
        return "trending"
    }

    function setService(serviceId) {
        selectedService = serviceId
        upipeApp.setSetting("activeService", serviceId)
        searchResults = []
        selectedResult = null
        upipeApp.status = serviceId + " selected"
        searchInput.text = defaultFeedQuery(serviceId)
        runSearch()
    }

    Component.onCompleted: {
        themeMode = upipeApp.getSetting("theme", "light").toString()
        selectedService = upipeApp.getSetting("activeService", "youtube").toString()
        searchInput.text = defaultFeedQuery(selectedService)
        runSearch()
    }

    Control {
        anchors.fill: parent
        padding: 0
        background: null
        palette.window: pageBackground
        palette.windowText: primaryText
        palette.base: surfaceBackground
        palette.text: primaryText
        palette.button: surfaceBackground
        palette.buttonText: primaryText
        palette.highlight: serviceAccent
        palette.highlightedText: "#ffffff"

        contentItem: ColumnLayout {
            anchors.fill: parent
            spacing: 0

        Rectangle {
            id: appBar
            visible: activeView !== 6
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(92, Math.max(72, root.height * 0.12))

            gradient: Gradient {
                orientation: Gradient.Vertical
                GradientStop { position: 0.0; color: serviceAccent }
                GradientStop { position: 0.42; color: serviceAccentSoft }
                GradientStop { position: 1.0; color: panelBackground }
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
                    placeholderTextColor: secondaryText
                    color: primaryText
                    selectByMouse: true
                    leftPadding: 18
                    rightPadding: 56
                    onTextChanged: {
                        updateSearchSuggestions()
                        if (activeFocus && searchSuggestions.length > 0)
                            suggestionPopup.open()
                        else
                            suggestionPopup.close()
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
                            implicitHeight: Math.min(220, searchSuggestions.length * 44)
                            clip: true
                            model: searchSuggestions
                            delegate: ItemDelegate {
                                width: parent.width
                                height: 44
                                text: modelData
                                contentItem: Text {
                                    text: parent.text
                                    color: primaryText
                                    verticalAlignment: Text.AlignVCenter
                                }
                                background: Rectangle {
                                    radius: 6
                                    color: parent.highlighted ? serviceAccentSoft : surfaceBackground
                                }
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
                        color: surfaceBackground
                        border.color: isDarkTheme ? "#475569" : "#d7dfdb"
                    }
                }
            }

            Menu {
                id: serviceMenu
                x: appBar.width < 520 ? 8 : 18
                y: appBar.height - 4
                width: Math.min(280, appBar.width - 16)
                background: Rectangle {
                    radius: 8
                    color: surfaceBackground
                    border.color: isDarkTheme ? "#475569" : "#d7dfdb"
                }

                Repeater {
                    model: upipeApp.serviceCatalog
                    delegate: MenuItem {
                        text: modelData.name
                        enabled: modelData.supportsSearch
                        onTriggered: setService(modelData.id)
                        contentItem: Text {
                            text: modelData.name
                            color: modelData.supportsSearch ? primaryText : secondaryText
                            verticalAlignment: Text.AlignVCenter
                        }
                        background: Rectangle {
                            radius: 6
                            color: parent.highlighted ? serviceAccentSoft : surfaceBackground
                        }
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: activeView !== 6
            color: pageBackground

            StackLayout {
                anchors.fill: parent
                currentIndex: Math.min(activeView, 5)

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
                                        id: resultThumbnail
                                        anchors.fill: parent
                                        source: modelData.thumbnailUrl || ""
                                        fillMode: Image.PreserveAspectCrop
                                        asynchronous: true
                                        cache: true
                                        visible: status === Image.Ready
                                    }

                                    Text {
                                        anchors.centerIn: parent
                                        visible: !modelData.thumbnailUrl || resultThumbnail.status !== Image.Ready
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
                                        color: primaryText
                                        font.pixelSize: root.width < 520 ? 14 : 16
                                        font.bold: true
                                        elide: Text.ElideRight
                                        wrapMode: Text.NoWrap
                                    }
                                    Text {
                                        Layout.fillWidth: true
                                        text: modelData.author || modelData.type
                                        color: secondaryText
                                        elide: Text.ElideRight
                                    }
                                }
                            }

                            background: Rectangle {
                                radius: 8
                                color: selectedResult === modelData ? serviceAccentSoft : surfaceBackground
                                border.color: selectedResult === modelData ? serviceAccent : (isDarkTheme ? "#334155" : "#dde6e1")
                            }
                        }

                        Label {
                            anchors.centerIn: parent
                            visible: searchResults.length === 0
                            text: upipeApp.workInProgress ? "Loading " + selectedService + " feed..." : (selectedService === "youtube_music" ? "YouTube Music is not live-supported yet" : upipeApp.status)
                            color: secondaryText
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
                                placeholderTextColor: secondaryText
                                color: primaryText
                                background: Rectangle {
                                    radius: 6
                                    color: surfaceBackground
                                    border.color: playlistNameInput.activeFocus ? serviceAccent : (isDarkTheme ? "#475569" : "#d7dfdb")
                                }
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

                            Text {
                                text: upipeApp.appName + " version " + upipeApp.version
                                color: secondaryText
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

                                    Text { text: "Content"; color: primaryText; font.bold: true }
                                    ComboBox {
                                        Layout.fillWidth: true
                                        palette.text: primaryText
                                        palette.button: surfaceBackground
                                        palette.buttonText: primaryText
                                        palette.base: surfaceBackground
                                        palette.highlight: serviceAccent
                                        background: Rectangle { radius: 6; color: surfaceBackground; border.color: isDarkTheme ? "#475569" : "#d7dfdb" }
                                        model: ["youtube", "soundcloud", "peertube", "bandcamp", "mediaccc"]
                                        Component.onCompleted: currentIndex = Math.max(0, model.indexOf(upipeApp.getSetting("defaultService", "youtube").toString()))
                                        onActivated: setPreference("defaultService", currentText)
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

                                    Text { text: "Player"; color: primaryText; font.bold: true }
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
                                    ComboBox {
                                        Layout.fillWidth: true
                                        palette.text: primaryText
                                        palette.button: surfaceBackground
                                        palette.buttonText: primaryText
                                        palette.base: surfaceBackground
                                        palette.highlight: serviceAccent
                                        background: Rectangle { radius: 6; color: surfaceBackground; border.color: isDarkTheme ? "#475569" : "#d7dfdb" }
                                        model: ["Best available", "Audio only", "High quality", "Data saver"]
                                    }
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

        Item {
            id: playerScreen
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: activeView === 6

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: root.width < 520 ? 12 : 24
                spacing: 10

                RowLayout {
                    Layout.fillWidth: true

                    Button {
                        text: "Back"
                        onClicked: activeView = 0
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1   // take the space left, not the title's length
                        spacing: 2
                        Text {
                            Layout.fillWidth: true
                            text: selectedResult ? selectedResult.title : "Now playing"
                            color: primaryText
                            font.pixelSize: 18
                            font.bold: true
                            elide: Text.ElideRight
                        }
                        Text {
                            Layout.fillWidth: true
                            text: selectedResult ? (selectedResult.author || selectedResult.type) : ""
                            color: secondaryText
                            font.pixelSize: 12
                            elide: Text.ElideRight
                        }
                    }
                    Button {
                        text: "Download"
                        enabled: selectedResult !== null
                        onClicked: downloadSelected()
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.minimumHeight: 160
                    Layout.preferredHeight: root.height * 0.52
                    color: "#000000"
                    radius: 8
                    clip: true

                    // Thumbnail until playback starts. Ubuntu Touch's media-hub plugin
                    // never emits videoAvailableChanged, so mediaPlayer.hasVideo stays
                    // false and cannot be used to decide what to show.
                    Image {
                        anchors.fill: parent
                        source: selectedResult && selectedResult.thumbnailUrl ? selectedResult.thumbnailUrl : ""
                        fillMode: Image.PreserveAspectFit
                        asynchronous: true
                        visible: mediaPlayer.playbackState !== MediaPlayer.PlayingState
                            && mediaPlayer.playbackState !== MediaPlayer.PausedState
                    }

                    // Must exist and stay visible for the whole session: media-hub only
                    // starts playback once this VideoOutput has handed it a GL consumer.
                    VideoOutput {
                        anchors.fill: parent
                        source: mediaPlayer
                        fillMode: VideoOutput.PreserveAspectFit
                    }

                    ProgressBar {
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.bottom: parent.bottom
                        anchors.margins: 12
                        visible: mediaPlayer.status === MediaPlayer.Loading
                            || mediaPlayer.status === MediaPlayer.Buffering
                            || mediaPlayer.status === MediaPlayer.Stalled
                        indeterminate: true
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    Text { text: formatPlaybackTime(mediaPlayer.position); color: secondaryText }
                    Slider {
                        id: seekSlider
                        Layout.fillWidth: true
                        from: 0
                        to: Math.max(1, mediaPlayer.duration)
                        enabled: mediaPlayer.seekable
                        onMoved: mediaPlayer.seek(value)
                    }
                    Binding {
                        target: seekSlider
                        property: "value"
                        value: mediaPlayer.position
                        when: !seekSlider.pressed
                    }
                    Text { text: formatPlaybackTime(mediaPlayer.duration); color: secondaryText }
                }

                Text {
                    Layout.fillWidth: true
                    text: playbackDetails()
                    color: secondaryText
                    font.pixelSize: 12
                    elide: Text.ElideRight
                }

                RowLayout {
                    Layout.fillWidth: true
                    // Buttons share the row equally; at their natural widths four
                    // buttons are wider than a phone screen and pushed the whole
                    // player page past the right edge.
                    Button {
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        text: "-10s"
                        enabled: mediaPlayer.seekable
                        onClicked: mediaPlayer.seek(Math.max(0, mediaPlayer.position - 10000))
                    }
                    Button {
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        text: mediaPlayer.playbackState === MediaPlayer.PlayingState ? "Pause" : "Play"
                        enabled: mediaPlayer.source.toString().length > 0
                        onClicked: mediaPlayer.playbackState === MediaPlayer.PlayingState
                            ? upipeApp.pausePlayback()
                            : upipeApp.resumePlayback()
                    }
                    Button {
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        text: "+10s"
                        enabled: mediaPlayer.seekable
                        onClicked: mediaPlayer.seek(Math.min(mediaPlayer.duration, mediaPlayer.position + 10000))
                    }
                    Button {
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        text: "Stop"
                        enabled: mediaPlayer.source.toString().length > 0
                        onClicked: upipeApp.stopPlayback()
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    Text { text: "Volume"; color: secondaryText }
                    Slider {
                        id: volumeSlider
                        Layout.preferredWidth: root.width < 520 ? 140 : 220
                        from: 0
                        to: 1
                        stepSize: 0.05
                        value: mediaPlayer.volume
                        onMoved: mediaPlayer.volume = value
                    }
                    Text {
                        Layout.preferredWidth: 42
                        text: Math.round(mediaPlayer.volume * 100) + "%"
                        color: secondaryText
                    }
                    Item { Layout.fillWidth: true }
                }

                Label {
                    Layout.fillWidth: true
                    text: mediaPlayer.error !== MediaPlayer.NoError
                        ? mediaPlayer.errorString
                        : (mediaPlayer.status === MediaPlayer.Buffering || mediaPlayer.status === MediaPlayer.Stalled
                            ? "Buffering..."
                            : upipeApp.status)
                    color: secondaryText
                    wrapMode: Text.Wrap
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: root.width < 520 ? 68 : 72
            visible: activeView !== 6
            color: surfaceBackground

            RowLayout {
                anchors.fill: parent
                spacing: 0

                Repeater {
                    model: [
                        { label: "Feed", icon: "⌂" },
                        { label: "Downloads", icon: "↓" },
                        { label: "Subscriptions", icon: "♥" },
                        { label: "Playlists", icon: "▤" },
                        { label: "Library", icon: "◷" }
                    ]
                    delegate: ItemDelegate {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        onClicked: {
                            activeView = index
                        }
                        contentItem: Column {
                            spacing: 2
                            anchors.centerIn: parent
                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: modelData.icon
                                font.pixelSize: root.width < 520 ? 19 : 21
                                color: activeView === index ? serviceAccent : secondaryText
                            }
                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: modelData.label
                                font.pixelSize: root.width < 520 ? 10 : 12
                                color: activeView === index ? serviceAccent : secondaryText
                            }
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

    }

    MediaPlayer {
        id: mediaPlayer
        autoPlay: false
        volume: 0.8
        onError: {
            if (error !== MediaPlayer.NoError) {
                upipeApp.status = errorString
                upipeApp.stopPlayback()
            }
        }
        onStatusChanged: {
            if (status === MediaPlayer.EndOfMedia)
                upipeApp.stopPlayback()
        }
    }

    Connections {
        target: upipeApp
        function onExtractedVideoChanged() { refreshDownloadFormats() }
        function onFeedResultsChanged() { searchResults = upipeApp.feedResults }
        function onPlaybackSourceChanged() {
            mediaPlayer.stop()
            mediaPlayer.source = upipeApp.playbackSource
        }
        function onPlaybackStateChanged() {
            if (upipeApp.playbackState === 1)
                mediaPlayer.play()
            else if (upipeApp.playbackState === 2)
                mediaPlayer.pause()
            else
                mediaPlayer.stop()
        }
    }

    Timer {
        interval: 1000
        repeat: true
        running: activeView === 6 && mediaPlayer.playbackState === MediaPlayer.PlayingState
        onTriggered: {
            if (selectedResult && selectedWatchMediaId.length > 0) {
                upipeApp.saveWatchPosition(selectedService, selectedWatchMediaId, selectedResult.title, upipeApp.playbackPosition + 1)
            }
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
                palette.text: primaryText
                palette.button: surfaceBackground
                palette.buttonText: primaryText
                palette.base: surfaceBackground
                palette.highlight: serviceAccent
                background: Rectangle { radius: 6; color: surfaceBackground; border.color: isDarkTheme ? "#475569" : "#d7dfdb" }
                model: downloadFormats.map(function(format) { return format.label })
                onActivated: selectedFormatIndex = currentIndex
            }

            TextField {
                id: downloadFileName
                Layout.fillWidth: true
                placeholderText: "File name"
                placeholderTextColor: secondaryText
                color: primaryText
                background: Rectangle {
                    radius: 6
                    color: surfaceBackground
                    border.color: downloadFileName.activeFocus ? serviceAccent : (isDarkTheme ? "#475569" : "#d7dfdb")
                }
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
            palette.window: pageBackground
            palette.windowText: primaryText
            palette.base: surfaceBackground
            palette.text: primaryText
            palette.button: surfaceBackground
            palette.buttonText: primaryText
            palette.highlight: serviceAccent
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

}
