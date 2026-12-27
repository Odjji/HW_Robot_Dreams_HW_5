import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: rootWindow
    width: 1200
    height: 800
    visible: true
    title: "Операторський застосунок донаведення (HW 12)"

    property int selectedIndex: -1
    property var selectedScenario: null
    property int selectedId: -1

    function updateSelection() {
        if (selectedId !== -1 && scenarioModel.rowCount() > 0) {
            for (var r = 0; r < scenarioModel.rowCount(); ++r) {
                var scen = scenarioModel.getScenario(r);
                if (scen && scen.id === selectedId) {
                    selectedIndex = r;
                    selectedScenario = scen;
                    return;
                }
            }
        }
        if (scenarioModel.rowCount() > 0 && selectedIndex === -1) {
            selectedIndex = 0;
            selectedScenario = scenarioModel.getScenario(0);
            if (selectedScenario) selectedId = selectedScenario.id;
        }
    }

    Connections {
        target: scenarioModel
        function onRowsInserted() { rootWindow.updateSelection(); }
        function onRowsRemoved() { rootWindow.updateSelection(); }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 10

        // ==================== ВЕРХНЯ ПАНЕЛЬ: СТАН ЗВ'ЯЗКУ ====================
        Rectangle {
            Layout.fillWidth: true
            height: 40
            color: networkClient.isConnected ? "#d4edda" : "#f8d7da"
            border.color: networkClient.isConnected ? "#c3e6cb" : "#f5c6cb"
            radius: 5

            RowLayout {
                anchors.fill: parent
                anchors.margins: 10
                spacing: 15

                Rectangle {
                    width: 14; height: 14; radius: 7
                    color: networkClient.isConnected ? "#28a745" : "#dc3545"
                }

                Text {
                    text: networkClient.isConnected ?
                          "СТАН ЗВ'ЯЗКУ: Є ЗВ'ЯЗОК" :
                          "СТАН ЗВ'ЯЗКУ: НЕМАЄ ЗВ'ЯЗКУ (тиша " + networkClient.silentSeconds + " сек)"
                    font.bold: true
                    font.pixelSize: 14
                    color: networkClient.isConnected ? "#155724" : "#721c24"
                }

                Item { Layout.fillWidth: true }

                Text {
                    text: "Останні " + scenarioModel.count + " / 16 сценаріїв"
                    font.pixelSize: 13
                    color: "#555555"
                }
            }
        }

        // ==================== ГОЛОВНА ЗОНА: СПИСОК ТА СХЕМА ====================
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 10

            // --- ЛІВА ПАНЕЛЬ: СПИСОК ОСТАННІХ СЦЕНАРІЇВ ---
            Rectangle {
                Layout.preferredWidth: 280
                Layout.fillHeight: true
                color: "#ffffff"
                border.color: "#cccccc"
                radius: 5

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 5
                    spacing: 5

                    Text {
                        text: "Історія сценаріїв"
                        font.bold: true
                        font.pixelSize: 15
                        Layout.margins: 5
                    }

                    ListView {
                        id: scenarioListView
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        model: scenarioModel
                        clip: true

                        delegate: Rectangle {
                            width: scenarioListView.width
                            height: 50
                            color: (index === rootWindow.selectedIndex) ? "#e3f2fd" : "#ffffff"
                            border.color: "#e0e0e0"
                            radius: 3

                            RowLayout {
                                anchors.fill: parent
                                anchors.margins: 8
                                spacing: 10

                                Text {
                                    text: "#" + model.scenarioId
                                    font.bold: true
                                    font.pixelSize: 14
                                    color: "#0d47a1"
                                }

                                ColumnLayout {
                                    spacing: 2
                                    Text {
                                        text: "Боєприпас: " + model.ammoName
                                        font.pixelSize: 12
                                        color: "#555555"
                                    }
                                }
                            }

                            MouseArea {
                                anchors.fill: parent
                                onClicked: {
                                    rootWindow.selectedIndex = index;
                                    rootWindow.selectedScenario = scenarioModel.getScenario(index);
                                    if (rootWindow.selectedScenario) {
                                        rootWindow.selectedId = rootWindow.selectedScenario.id;
                                    }
                                }
                            }
                        }
                    }
                }
            }

            // --- ЦЕНТРАЛЬНА ПАНЕЛЬ: ДЕТАЛІ ВИБРАНОГО СЦЕНАРІЮ ---
            ScrollView {
                Layout.preferredWidth: 260
                Layout.fillHeight: true
                clip: true

                ColumnLayout {
                    width: parent.width - 10
                    spacing: 8

                    GroupBox {
                        title: "Параметри сценарію"
                        Layout.fillWidth: true
                        visible: rootWindow.selectedScenario !== null

                        ColumnLayout {
                            anchors.fill: parent
                            spacing: 4
                            Text { text: "ID Сценарію: #" + (rootWindow.selectedScenario ? rootWindow.selectedScenario.id : ""); font.bold: true }
                            Text { text: "Висота скиду: " + (rootWindow.selectedScenario ? rootWindow.selectedScenario.altitude.toFixed(1) : "") + " м" }
                            Text { text: "Вітер X: " + (rootWindow.selectedScenario ? rootWindow.selectedScenario.windX.toFixed(1) : "") + " м/с" }
                            Text { text: "Вітер Y: " + (rootWindow.selectedScenario ? rootWindow.selectedScenario.windY.toFixed(1) : "") + " м/с" }
                            Text { text: "Модель: " + (rootWindow.selectedScenario ? rootWindow.selectedScenario.trajectoryModel : "") }
                        }
                    }

                    GroupBox {
                        title: "Результати рішення"
                        Layout.fillWidth: true
                        visible: rootWindow.selectedScenario !== null

                        ColumnLayout {
                            anchors.fill: parent
                            spacing: 4
                            Text { text: "Боєприпас: " + (rootWindow.selectedScenario ? rootWindow.selectedScenario.ammoName : ""); font.bold: true }
                            Text { text: "Радіус: " + (rootWindow.selectedScenario ? rootWindow.selectedScenario.blastRadius.toFixed(1) : "") + " м" }
                            Text { text: "Знищено цілей: " + (rootWindow.selectedScenario ? rootWindow.selectedScenario.destroyedCount : "") }
                            Text { text: "Цінність: " + (rootWindow.selectedScenario ? rootWindow.selectedScenario.valueSum.toFixed(1) : "") }
                            Text { text: "Ціна: " + (rootWindow.selectedScenario ? rootWindow.selectedScenario.price.toFixed(1) : "") }
                            Text { text: "Net: " + (rootWindow.selectedScenario ? rootWindow.selectedScenario.net.toFixed(1) : ""); font.bold: true; color: "green" }
                        }
                    }

                    GroupBox {
                        title: "Точки координації"
                        Layout.fillWidth: true
                        visible: rootWindow.selectedScenario !== null

                        ColumnLayout {
                            anchors.fill: parent
                            spacing: 4
                            Text { text: "Точка влучання: (" + (rootWindow.selectedScenario ? rootWindow.selectedScenario.hitX.toFixed(1) : "") + "; " + (rootWindow.selectedScenario ? rootWindow.selectedScenario.hitY.toFixed(1) : "") + ")" }
                            Text { text: "Точка скиду: (" + (rootWindow.selectedScenario ? rootWindow.selectedScenario.dropX.toFixed(1) : "") + "; " + (rootWindow.selectedScenario ? rootWindow.selectedScenario.dropY.toFixed(1) : "") + ")" }
                        }
                    }
                }
            }
            // --- ПРАВА ПАНЕЛЬ: CANVAS СХЕМИ ---
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                color: "#f8f9fa"
                border.color: "#cccccc"
                radius: 5

                Canvas {
                    id: sceneCanvas
                    anchors.fill: parent
                    anchors.margins: 5

                    onPaint: {
                        var ctx = getContext("2d");
                        ctx.clearRect(0, 0, width, height);

                        if (!rootWindow.selectedScenario) return;
                        var scen = rootWindow.selectedScenario;

                        // Сітка
                        ctx.strokeStyle = "#e9ecef"; ctx.lineWidth = 1;
                        for (var gx = 0; gx < width; gx += 40) { ctx.beginPath(); ctx.moveTo(gx, 0); ctx.lineTo(gx, height); ctx.stroke(); }
                        for (var gy = 0; gy < height; gy += 40) { ctx.beginPath(); ctx.moveTo(0, gy); ctx.lineTo(width, gy); ctx.stroke(); }

                        // Масштабування
                        var targets = scen.targets || [];
                        var minX = -10.0, maxX = 10.0, minY = -10.0, maxY = 10.0;
                        for (var i = 0; i < targets.length; ++i) {
                            if (targets[i].x < minX) minX = targets[i].x;
                            if (targets[i].x > maxX) maxX = targets[i].x;
                            if (targets[i].y < minY) minY = targets[i].y;
                            if (targets[i].y > maxY) maxY = targets[i].y;
                        }
                        var r = scen.blastRadius || 0;
                        if (scen.hitX - r < minX) minX = scen.hitX - r;
                        if (scen.hitX + r > maxX) maxX = scen.hitX + r;
                        if (scen.hitY - r < minY) minY = scen.hitY - r;
                        if (scen.hitY + r > maxY) maxY = scen.hitY + r;

                        var margin = 50;
                        var scale = Math.min((width - 2 * margin) / (maxX - minX || 1.0), (height - 2 * margin) / (maxY - minY || 1.0));
                        function toScreenX(x) { return margin + (x - minX) * scale; }
                        function toScreenY(y) { return height - margin - (y - minY) * scale; }

                        // 1. Коло радіуса ураження
                        if (r > 0) {
                            ctx.beginPath();
                            ctx.arc(toScreenX(scen.hitX), toScreenY(scen.hitY), r * scale, 0, 2 * Math.PI);
                            ctx.fillStyle = "rgba(220, 53, 69, 0.2)";
                            ctx.fill();
                            ctx.strokeStyle = "#dc3545";
                            ctx.lineWidth = 2;
                            ctx.stroke();
                        }

                        // 2. Цілі
                        for (var j = 0; j < targets.length; ++j) {
                            var t = targets[j];
                            var tx = toScreenX(t.x);
                            var ty = toScreenY(t.y);
                            ctx.fillStyle = (t.type === "PERSONNEL") ? "#ff9800" : (t.type === "TANK" ? "#d32f2f" : "#1976d2");
                            ctx.beginPath(); ctx.arc(tx, ty, 8, 0, 2 * Math.PI); ctx.fill();
                            ctx.fillStyle = "#000000"; ctx.font = "10px sans-serif";
                            ctx.fillText(t.type + " (HP:" + t.hp + ")", tx + 10, ty + 4);
                        }

                        // 3. Точка влучання (хрестик)
                        var hx = toScreenX(scen.hitX);
                        var hy = toScreenY(scen.hitY);
                        ctx.strokeStyle = "#dc3545"; ctx.lineWidth = 3;
                        ctx.beginPath(); ctx.moveTo(hx - 8, hy - 8); ctx.lineTo(hx + 8, hy + 8); ctx.stroke();
                        ctx.beginPath(); ctx.moveTo(hx + 8, hy - 8); ctx.lineTo(hx - 8, hy + 8); ctx.stroke();

                        // 4. Точка скиду (квадрат)
                        var dx = toScreenX(scen.dropX);
                        var dy = toScreenY(scen.dropY);
                        ctx.fillStyle = "#28a745";
                        ctx.fillRect(dx - 6, dy - 6, 12, 12);

                        // 5. Вектор вітру
                        if (scen.windX !== 0 || scen.windY !== 0) {
                            var wx = width - 80, wy = 50;
                            ctx.strokeStyle = "#17a2b8"; ctx.lineWidth = 3;
                            ctx.beginPath(); ctx.moveTo(wx, wy); ctx.lineTo(wx + scen.windX * 5, wy - scen.windY * 5); ctx.stroke();
                            ctx.fillStyle = "#17a2b8"; ctx.font = "11px sans-serif";
                            ctx.fillText("Вітер (" + scen.windX.toFixed(1) + ";" + scen.windY.toFixed(1) + ")", wx - 20, wy + 20);
                        }
                    }
                }

                Connections {
                    target: rootWindow
                    function onSelectedScenarioChanged() { sceneCanvas.requestPaint(); }
                }
            }
        }
    }
}


