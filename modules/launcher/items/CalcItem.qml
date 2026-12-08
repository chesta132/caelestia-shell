import QtQuick
import QtQuick.Layouts
import Quickshell
import Caelestia
import Caelestia.Config
import Caelestia.I18n
import qs.components
import qs.services

Item {
    id: root

    required property var list
    readonly property string math: list.search.text.slice(`${GlobalConfig.launcher.actionPrefix}calc `.length)
    readonly property bool hasMessage: math.length > 0 && Qalculator.message.length > 0
    // Extra height the list should reserve above the result row for the message panel
    readonly property real extraHeight: hasMessage ? msgPanel.implicitHeight + Tokens.spacing.small : 0

    function onClicked(): void {
        Quickshell.execDetached(["wl-copy", Qalculator.rawResult]);
        root.list.screenState.launcher = false;
    }

    onMathChanged: {
        if (math.length > 0)
            Qalculator.evalAsync(math);
    }

    implicitHeight: Math.max(Tokens.sizes.launcher.itemHeight, list.height)

    anchors.left: parent?.left
    anchors.right: parent?.right

    StyledRect {
        id: msgPanel

        opacity: root.hasMessage ? 1 : 0
        visible: opacity > 0
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right

        color: Qalculator.messageIsError ? Colours.palette.m3errorContainer : Colours.palette.m3surfaceContainerHigh
        radius: Tokens.rounding.large
        implicitHeight: msgText.implicitHeight + Tokens.padding.small * 2

        Behavior on opacity {
            Anim {
                type: Anim.DefaultEffects
            }
        }

        StyledText {
            id: msgText

            anchors.fill: parent
            anchors.margins: Tokens.padding.small
            anchors.leftMargin: Tokens.padding.medium
            anchors.rightMargin: Tokens.padding.medium
            verticalAlignment: Text.AlignVCenter

            text: Tr.trMarked(Qalculator.message)
            wrapMode: Text.Wrap
            color: Qalculator.messageIsError ? Colours.palette.m3onErrorContainer : Colours.palette.m3error
        }
    }

    Item {
        id: main

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        implicitHeight: Tokens.sizes.launcher.itemHeight

        StateLayer {
            radius: Tokens.rounding.large
            onClicked: root.onClicked()
        }

        RowLayout {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            anchors.margins: Tokens.padding.medium

            spacing: Tokens.spacing.medium

            MaterialIcon {
                text: "function"
                fontStyle: Tokens.font.icon.extraLarge
                Layout.alignment: Qt.AlignVCenter
            }

            StyledText {
                id: result

                color: root.math ? Colours.palette.m3onSurface : Colours.palette.m3onSurfaceVariant

                text: root.math.length > 0 ? (Qalculator.busy && !Qalculator.result ? Tr.tr("Calculating...") : Tr.trMarked(Qalculator.result)) : Tr.tr("Type an expression to calculate")
                elide: Text.ElideLeft

                Layout.fillWidth: true
                Layout.alignment: Qt.AlignVCenter
            }

            StyledRect {
                color: Colours.palette.m3tertiary
                radius: Tokens.rounding.large
                clip: true

                implicitWidth: (stateLayer.containsMouse ? label.implicitWidth + label.anchors.rightMargin : 0) + icon.implicitWidth + Tokens.padding.medium * 2
                implicitHeight: Math.max(label.implicitHeight, icon.implicitHeight) + Tokens.padding.small

                Layout.alignment: Qt.AlignVCenter

                StateLayer {
                    id: stateLayer

                    onClicked: {
                        Quickshell.execDetached([...GlobalConfig.general.apps.terminal, "fish", "-C", `exec qalc -i '${root.math}'`]);
                        root.list.screenState.launcher = false;
                    }

                    color: Colours.palette.m3onTertiary
                }

                StyledText {
                    id: label

                    anchors.verticalCenter: parent.verticalCenter
                    anchors.right: icon.left
                    anchors.rightMargin: Tokens.spacing.small

                    text: Tr.tr("Open in calculator")
                    color: Colours.palette.m3onTertiary
                    font: Tokens.font.label.medium

                    opacity: stateLayer.containsMouse ? 1 : 0

                    Behavior on opacity {
                        Anim {
                            type: Anim.DefaultEffects
                        }
                    }
                }

                MaterialIcon {
                    id: icon

                    anchors.verticalCenter: parent.verticalCenter
                    anchors.right: parent.right
                    anchors.rightMargin: Tokens.padding.medium

                    text: "open_in_new"
                    color: Colours.palette.m3onTertiary
                    fontStyle: Tokens.font.icon.large
                }

                Behavior on implicitWidth {
                    Anim {
                        type: Anim.Emphasized
                    }
                }
            }
        }
    }
}
