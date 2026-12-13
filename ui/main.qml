// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.kcmutils as KCM

KCM.SimpleKCM {
    id: root

    title: i18n("AppArmor")

    property int currentTab: 0
    property string searchQuery: ""
    property string modeFilter: "all"
    property string logFilter: "ALL"
    property bool showRawLogs: false

    actions: [
        Kirigami.Action {
            icon.name: "view-refresh"
            text: kcm.unlocked ? i18n("Refresh") : i18n("Unlock & Load")
            enabled: !kcm.busy && kcm.kernelEnabled && kcm.toolsInstalled
            onTriggered: {
                if (root.currentTab === 2) {
                    kcm.refreshLogs()
                } else {
                    kcm.refreshPrivilegedStatus()
                }
            }
        },
        Kirigami.Action {
            icon.name: "system-reboot"
            text: i18n("Reload Profiles")
            enabled: !kcm.busy && kcm.kernelEnabled && kcm.toolsInstalled
            onTriggered: kcm.reloadAllProfiles()
        }
    ]

    function filteredProfiles() {
        var out = []
        var q = root.searchQuery.toLowerCase().trim()
        var list = kcm.profiles
        for (var i = 0; i < list.length; ++i) {
            var item = list[i]
            if (root.modeFilter === "enforce" && item.mode !== "enforce") continue
            if (root.modeFilter === "complain" && item.mode !== "complain") continue
            if (root.modeFilter === "active" && item.processCount <= 0) continue
            if (q.length > 0 && item.name.toLowerCase().indexOf(q) === -1) continue
            out.push(item)
        }
        return out
    }

    function filteredProcesses() {
        var out = []
        var q = root.searchQuery.toLowerCase().trim()
        var list = kcm.processes
        for (var i = 0; i < list.length; ++i) {
            var item = list[i]
            if (q.length > 0 &&
                item.exe.toLowerCase().indexOf(q) === -1 &&
                item.profile.toLowerCase().indexOf(q) === -1 &&
                item.status.toLowerCase().indexOf(q) === -1) {
                continue
            }
            out.push(item)
        }
        return out
    }

    function filteredLogs() {
        var out = []
        var q = root.searchQuery.toLowerCase().trim()
        var list = kcm.logs
        for (var i = 0; i < list.length; ++i) {
            var item = list[i]
            if (root.logFilter !== "ALL" && item.event !== root.logFilter) continue
            if (q.length > 0 && item.raw.toLowerCase().indexOf(q) === -1) continue
            out.push(item)
        }
        return out
    }

    ColumnLayout {
        spacing: Kirigami.Units.largeSpacing

        Kirigami.InlineMessage {
            Layout.fillWidth: true
            visible: kcm.statusMessage.length > 0
            text: kcm.statusMessage
            type: kcm.statusError ? Kirigami.MessageType.Error : Kirigami.MessageType.Information
            showCloseButton: true
            onVisibleChanged: {
                if (!visible && kcm.statusMessage.length > 0) {
                    kcm.clearMessage()
                }
            }
        }

        // Kernel & Service Status Card
        Kirigami.AbstractCard {
            Layout.fillWidth: true

            contentItem: ColumnLayout {
                spacing: Kirigami.Units.smallSpacing

                RowLayout {
                    Layout.fillWidth: true
                    spacing: Kirigami.Units.smallSpacing

                    Kirigami.Icon {
                        source: kcm.kernelEnabled ? "security-high" : "security-low"
                        Layout.preferredWidth: Kirigami.Units.iconSizes.medium
                        Layout.preferredHeight: Kirigami.Units.iconSizes.medium
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2

                        QQC2.Label {
                            text: kcm.kernelEnabled
                                ? i18n("AppArmor LSM Active")
                                : i18n("AppArmor Disabled in Kernel")
                            font.bold: true
                        }
                        QQC2.Label {
                            Layout.fillWidth: true
                            wrapMode: Text.Wrap
                            opacity: 0.75
                            font.pointSize: Kirigami.Theme.smallFont.pointSize
                            text: kcm.activeLsms.length > 0
                                ? i18n("Active LSMs: %1", kcm.activeLsms)
                                : i18n("Boot with lsm=...,apparmor or apparmor=1 to enable.")
                        }
                    }

                    QQC2.BusyIndicator {
                        running: kcm.busy
                        visible: kcm.busy
                        Layout.preferredWidth: Kirigami.Units.iconSizes.smallMedium
                        Layout.preferredHeight: Kirigami.Units.iconSizes.smallMedium
                    }
                }

                Kirigami.Separator { Layout.fillWidth: true }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: Kirigami.Units.smallSpacing

                    QQC2.Label {
                        Layout.fillWidth: true
                        text: i18n("Boot service (apparmor.service): %1",
                                   kcm.serviceEnabled ? i18n("Enabled") : i18n("Disabled"))
                    }

                    QQC2.Switch {
                        checked: kcm.serviceEnabled
                        enabled: !kcm.busy && kcm.kernelEnabled && kcm.toolsInstalled
                        onToggled: kcm.toggleServiceEnabled(checked)
                    }
                }

                Flow {
                    Layout.fillWidth: true
                    spacing: Kirigami.Units.smallSpacing
                    visible: kcm.unlocked

                    QQC2.Label {
                        text: i18n("Enforce: %1", kcm.enforceCount)
                        color: Kirigami.Theme.positiveTextColor
                        font.bold: true
                    }
                    QQC2.Label { text: "·"; opacity: 0.5 }
                    QQC2.Label {
                        text: i18n("Complain: %1", kcm.complainCount)
                        color: Kirigami.Theme.neutralTextColor
                        font.bold: true
                    }
                    QQC2.Label { text: "·"; opacity: 0.5 }
                    QQC2.Label {
                        text: i18n("Confined procs: %1", kcm.confinedProcessCount)
                    }
                    QQC2.Label { text: "·"; opacity: 0.5 }
                    QQC2.Label {
                        text: i18n("Unconfined w/ profile: %1", kcm.unconfinedProcessCount)
                        color: kcm.unconfinedProcessCount > 0 ? Kirigami.Theme.neutralTextColor : Kirigami.Theme.textColor
                    }
                }
            }
        }

        // Unlock prompt if not yet authenticated
        Kirigami.PlaceholderMessage {
            Layout.fillWidth: true
            Layout.topMargin: Kirigami.Units.largeSpacing
            visible: !kcm.unlocked
            icon.name: "lock"
            text: i18n("Administrator Privileges Required")
            explanation: kcm.toolsInstalled
                ? i18n("AppArmor profile inspection and management require root privileges via Polkit.")
                : i18n("The apparmor userspace tools (aa-status) were not found. Install the apparmor package first.")
            helpfulAction: Kirigami.Action {
                icon.name: "unlock"
                text: i18n("Unlock & Load Profiles")
                enabled: !kcm.busy && kcm.kernelEnabled && kcm.toolsInstalled
                onTriggered: kcm.refreshPrivilegedStatus()
            }
        }

        // Main unlocked content
        ColumnLayout {
            Layout.fillWidth: true
            visible: kcm.unlocked
            spacing: Kirigami.Units.mediumSpacing

            // Tab selector
            RowLayout {
                Layout.fillWidth: true
                spacing: Kirigami.Units.smallSpacing

                QQC2.Button {
                    Layout.fillWidth: true
                    checkable: true
                    checked: root.currentTab === 0
                    text: i18n("Profiles (%1)", kcm.profiles.length)
                    onClicked: root.currentTab = 0
                }
                QQC2.Button {
                    Layout.fillWidth: true
                    checkable: true
                    checked: root.currentTab === 1
                    text: i18n("Processes (%1)", kcm.processes.length)
                    onClicked: root.currentTab = 1
                }
                QQC2.Button {
                    Layout.fillWidth: true
                    checkable: true
                    checked: root.currentTab === 2
                    text: kcm.deniedLogCount > 0
                        ? i18n("Logs (%1 · %2 denied)", kcm.logs.length, kcm.deniedLogCount)
                        : i18n("Logs (%1)", kcm.logs.length)
                    onClicked: {
                        root.currentTab = 2
                        if (kcm.logs.length === 0) {
                            kcm.refreshLogs()
                        }
                    }
                }
            }

            // Search + filter bar
            RowLayout {
                Layout.fillWidth: true
                spacing: Kirigami.Units.smallSpacing

                Kirigami.SearchField {
                    Layout.fillWidth: true
                    placeholderText: root.currentTab === 0
                        ? i18n("Filter profiles...")
                        : (root.currentTab === 1 ? i18n("Filter processes...") : i18n("Filter audit logs..."))
                    onTextChanged: root.searchQuery = text
                }

                QQC2.ComboBox {
                    visible: root.currentTab === 0
                    model: [
                        { label: i18n("All"), value: "all" },
                        { label: i18n("Enforce"), value: "enforce" },
                        { label: i18n("Complain"), value: "complain" },
                        { label: i18n("With Processes"), value: "active" }
                    ]
                    textRole: "label"
                    onActivated: root.modeFilter = model[currentIndex].value
                }

                QQC2.ComboBox {
                    visible: root.currentTab === 2
                    model: [
                        { label: i18n("All Events"), value: "ALL" },
                        { label: i18n("Denied"), value: "DENIED" },
                        { label: i18n("Allowed"), value: "ALLOWED" },
                        { label: i18n("Status"), value: "STATUS" }
                    ]
                    textRole: "label"
                    onActivated: root.logFilter = model[currentIndex].value
                }
            }

            // TAB 0: Profiles
            Repeater {
                model: root.currentTab === 0 ? root.filteredProfiles() : []

                delegate: Kirigami.AbstractCard {
                    required property var modelData
                    Layout.fillWidth: true

                    contentItem: ColumnLayout {
                        spacing: Kirigami.Units.smallSpacing

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Kirigami.Units.smallSpacing

                            QQC2.Label {
                                Layout.fillWidth: true
                                text: modelData.name
                                font.bold: true
                                elide: Text.ElideMiddle
                            }

                            QQC2.Label {
                                text: modelData.mode.toUpperCase()
                                font.bold: true
                                font.pointSize: Kirigami.Theme.smallFont.pointSize
                                color: modelData.mode === "enforce"
                                    ? Kirigami.Theme.positiveTextColor
                                    : (modelData.mode === "complain"
                                        ? Kirigami.Theme.neutralTextColor
                                        : Kirigami.Theme.negativeTextColor)
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: Kirigami.Units.smallSpacing

                            QQC2.Label {
                                Layout.fillWidth: true
                                opacity: 0.75
                                font.pointSize: Kirigami.Theme.smallFont.pointSize
                                text: modelData.processCount > 0
                                    ? i18np("%1 running process", "%1 running processes", modelData.processCount)
                                    : (modelData.modifiable ? i18n("No active processes") : i18n("Subprofile"))
                            }

                            QQC2.Button {
                                visible: modelData.modifiable && modelData.mode !== "enforce"
                                enabled: !kcm.busy
                                text: i18n("Enforce")
                                onClicked: kcm.setProfileMode(modelData.name, "enforce")
                            }
                            QQC2.Button {
                                visible: modelData.modifiable && modelData.mode !== "complain"
                                enabled: !kcm.busy
                                text: i18n("Complain")
                                onClicked: kcm.setProfileMode(modelData.name, "complain")
                            }
                            QQC2.Button {
                                visible: modelData.modifiable
                                enabled: !kcm.busy
                                text: i18n("Disable")
                                onClicked: kcm.setProfileMode(modelData.name, "disable")
                            }
                        }
                    }
                }
            }

            // TAB 1: Processes
            Repeater {
                model: root.currentTab === 1 ? root.filteredProcesses() : []

                delegate: Kirigami.AbstractCard {
                    required property var modelData
                    Layout.fillWidth: true

                    contentItem: RowLayout {
                        spacing: Kirigami.Units.smallSpacing

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2

                            QQC2.Label {
                                Layout.fillWidth: true
                                text: modelData.exe + " (PID " + modelData.pid + ")"
                                font.bold: true
                                elide: Text.ElideMiddle
                            }
                            QQC2.Label {
                                Layout.fillWidth: true
                                opacity: 0.75
                                font.pointSize: Kirigami.Theme.smallFont.pointSize
                                text: i18n("Profile: %1", modelData.profile)
                                elide: Text.ElideMiddle
                            }
                        }

                        QQC2.Label {
                            text: modelData.status.toUpperCase()
                            font.bold: true
                            font.pointSize: Kirigami.Theme.smallFont.pointSize
                            color: modelData.status === "enforce"
                                ? Kirigami.Theme.positiveTextColor
                                : Kirigami.Theme.neutralTextColor
                        }
                    }
                }
            }

            // TAB 2: AppArmor Audit Logs
            ColumnLayout {
                Layout.fillWidth: true
                visible: root.currentTab === 2
                spacing: Kirigami.Units.smallSpacing

                RowLayout {
                    Layout.fillWidth: true
                    spacing: Kirigami.Units.smallSpacing

                    QQC2.CheckBox {
                        text: i18n("Show raw audit lines")
                        checked: root.showRawLogs
                        onToggled: root.showRawLogs = checked
                    }

                    Item { Layout.fillWidth: true }

                    QQC2.Button {
                        icon.name: "view-refresh"
                        text: i18n("Refresh Logs")
                        enabled: !kcm.busy
                        onClicked: kcm.refreshLogs()
                    }
                }

                Kirigami.PlaceholderMessage {
                    Layout.fillWidth: true
                    visible: root.filteredLogs().length === 0
                    icon.name: "checkmark"
                    text: i18n("No Matching Log Entries")
                    explanation: root.logFilter === "DENIED"
                        ? i18n("No apparmor=\"DENIED\" entries were found in the kernel log.")
                        : i18n("Click Refresh Logs to load recent AppArmor audit events from the kernel journal.")
                }

                Repeater {
                    model: root.currentTab === 2 ? root.filteredLogs() : []

                    delegate: Kirigami.AbstractCard {
                        required property var modelData
                        Layout.fillWidth: true

                        contentItem: ColumnLayout {
                            spacing: 4

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: Kirigami.Units.smallSpacing

                                QQC2.Label {
                                    text: modelData.event
                                    font.bold: true
                                    font.pointSize: Kirigami.Theme.smallFont.pointSize
                                    color: modelData.event === "DENIED"
                                        ? Kirigami.Theme.negativeTextColor
                                        : (modelData.event === "ALLOWED"
                                            ? Kirigami.Theme.neutralTextColor
                                            : Kirigami.Theme.positiveTextColor)
                                }

                                QQC2.Label {
                                    Layout.fillWidth: true
                                    text: (modelData.profile.length > 0 ? modelData.profile : modelData.comm)
                                        + (modelData.operation.length > 0 ? " — " + modelData.operation : "")
                                    font.bold: true
                                    elide: Text.ElideMiddle
                                }

                                QQC2.Label {
                                    text: modelData.time
                                    opacity: 0.65
                                    font.pointSize: Kirigami.Theme.smallFont.pointSize
                                }
                            }

                            QQC2.Label {
                                Layout.fillWidth: true
                                visible: modelData.name.length > 0
                                text: modelData.requested.length > 0
                                    ? i18n("Target: %1 (requested: %2, denied: %3)",
                                           modelData.name, modelData.requested, modelData.denied)
                                    : i18n("Target: %1", modelData.name)
                                wrapMode: Text.WrapAnywhere
                                font.pointSize: Kirigami.Theme.smallFont.pointSize
                            }

                            QQC2.Label {
                                Layout.fillWidth: true
                                visible: root.showRawLogs
                                text: modelData.raw
                                wrapMode: Text.WrapAnywhere
                                opacity: 0.75
                                font.family: "monospace"
                                font.pointSize: Kirigami.Theme.smallFont.pointSize
                            }
                        }
                    }
                }
            }
        }
    }
}
