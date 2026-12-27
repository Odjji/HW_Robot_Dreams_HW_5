import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    width: 1024
    height: 768
    visible: true
    title: "Тестовий застосунок донаведення (HW 11)"

    RowLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 15

        // ==================== ЛІВА ПАНЕЛЬ: КЕРУВАННЯ ТА РЕЗУЛЬТАТИ ====================
        ScrollView {
            Layout.preferredWidth: 400
            Layout.fillHeight: true
            clip: true

            ColumnLayout {
                width: parent.width - 20
                spacing: 10

                Text {
                    text: "Параметри сцени"
                    font.bold: true
                    font.pixelSize: 16
                }

                // --- Висота польоту ---
                RowLayout {
                    Text { text: "Висота скиду (м):"; Layout.preferredWidth: 140 }
                    TextField {
                        id: altField
                        text: adapter.altitude.toString()
                        Layout.fillWidth: true
                        onEditingFinished: {
                            var val = parseFloat(text)
                            if (!isNaN(val)) adapter.altitude = val
                        }
                    }
                }

                // --- Вітер X ---
                RowLayout {
                    Text { text: "Вітер X (м/с):"; Layout.preferredWidth: 140 }
                    TextField {
                        id: windXField
                        text: adapter.windX.toString()
                        Layout.fillWidth: true
                        onEditingFinished: {
                            var val = parseFloat(text)
                            if (!isNaN(val)) adapter.windX = val
                        }
                    }
                }

                // --- Вітер Y ---
                RowLayout {
                    Text { text: "Вітер Y (м/с):"; Layout.preferredWidth: 140 }
                    TextField {
                        id: windYField
                        text: adapter.windY.toString()
                        Layout.fillWidth: true
                        onEditingFinished: {
                            var val = parseFloat(text)
                            if (!isNaN(val)) adapter.windY = val
                        }
                    }
                }

                // --- Модель траєкторії ---
                RowLayout {
                    Text { text: "Модель:"; Layout.preferredWidth: 140 }
                    ComboBox {
                        id: modelCombo
                        model: ["hover", "forward"]
                        Layout.fillWidth: true
                        onCurrentTextChanged: adapter.trajectoryModel = currentText
                    }
                }

                Rectangle { Layout.fillWidth: true; height: 1; color: "#cccccc" }

                Text {
                    text: "Додавання цілі"
                    font.bold: true
                    font.pixelSize: 16
                }

                RowLayout {
                    Text { text: "X (м):"; Layout.preferredWidth: 60 }
                    TextField { id: targetXField; text: "0.0"; Layout.fillWidth: true }
                    Text { text: "Y (м):"; Layout.preferredWidth: 60 }
                    TextField { id: targetYField; text: "0.0"; Layout.fillWidth: true }
                }

                RowLayout {
                    Text { text: "HP:"; Layout.preferredWidth: 60 }
                    TextField { id: targetHpField; text: "15.0"; Layout.fillWidth: true }
                }

                RowLayout {
                    Text { text: "Тип цілі:"; Layout.preferredWidth: 100 }
                    ComboBox {
                        id: targetTypeCombo
                        model: ["PERSONNEL", "LOGISTICS", "APC", "TANK", "RADAR"]
                        Layout.fillWidth: true
                    }
                }

                RowLayout {
                    Button {
                        text: "Додати ціль"
                        Layout.fillWidth: true
                        onClicked: {
                            var x = parseFloat(targetXField.text)
                            var y = parseFloat(targetYField.text)
                            var hp = parseFloat(targetHpField.text)
                            if (isNaN(x) || isNaN(y) || isNaN(hp)) {
                                errorLabel.text = "Введіть коректні числа в поля цілі"
                                return
                            }
                            adapter.addTarget(x, y, hp, targetTypeCombo.currentText)
                        }
                    }
                    Button {
                        text: "Очистити цілі"
                        Layout.fillWidth: true
                        onClicked: adapter.clearTargets()
                    }
                }

                Text { text: "Цілей у списку: " + adapter.targetList.length; font.italic: true }

                Rectangle { Layout.fillWidth: true; height: 1; color: "#cccccc" }

                Button {
                    text: "РОЗРАХУВАТИ"
                    highlighted: true
                    Layout.fillWidth: true
                    onClicked: adapter.calculate()
                }

                // Повідомлення про помилки
                Text {
                    id: errorLabel
                    text: adapter.errorMessage
                    color: "red"
                    font.bold: true
                    visible: text !== ""
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }

                // --- ТЕКСТОВІ РЕЗУЛЬТАТИ ---
                GroupBox {
                    title: "Результати розрахунку"
                    visible: adapter.hasResult
                    Layout.fillWidth: true

                    ColumnLayout {
                        anchors.fill: parent
                        Text { text: "Точка влучання: " + Number(adapter.calculationResult.impactX).toFixed(2) + " ; " + Number(adapter.calculationResult.impactY).toFixed(2) }
                        Text { text: "Точка скиду: " + Number(adapter.calculationResult.releaseX).toFixed(2) + " ; " + Number(adapter.calculationResult.releaseY).toFixed(2) }
                        Text { text: "Боєприпас: " + adapter.calculationResult.ammoName; font.bold: true }
                        Text { text: "Знищено цілей: " + adapter.calculationResult.destroyed }
                        Text { text: "Сумарна цінність: " + adapter.calculationResult.valueSum }
                        Text { text: "Ціна боєприпасу: " + adapter.calculationResult.price }
                        Text { text: "Чистий виграш (Net): " + adapter.calculationResult.net; font.bold: true; color: "green" }
                    }
                }
            }
        }

        // ==================== ПРАВА ПАНЕЛЬ: CANVAS СЦЕНИ ====================
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: "#f5f5f5"
            border.color: "#cccccc"

            Canvas {
                id: sceneCanvas
                anchors.fill: parent
                anchors.margins: 5

                Connections {
                    target: adapter
                    function onInputDataChanged() { sceneCanvas.requestPaint() }
                    function onResultChanged() { sceneCanvas.requestPaint() }
                    function onTargetListChanged() { sceneCanvas.requestPaint() }
                }

                onPaint: {
                    var ctx = getContext("2d")
                    ctx.clearRect(0, 0, width, height)
                    sceneCanvas.drawScene(ctx)
                }

                function drawScene(ctx) {
                    ctx.strokeStyle = "#e0e0e0"; ctx.lineWidth = 1
                    for (var gx = 0; gx < width; gx += 50) { ctx.beginPath(); ctx.moveTo(gx, 0); ctx.lineTo(gx, height); ctx.stroke(); }
                    for (var gy = 0; gy < height; gy += 50) { ctx.beginPath(); ctx.moveTo(0, gy); ctx.lineTo(width, gy); ctx.stroke(); }

                    var targets = adapter.targetList
                    var hasRes = adapter.hasResult
                    var res = adapter.calculationResult

                    var minX = -10.0, maxX = 10.0, minY = -10.0, maxY = 10.0
                    for (var i = 0; i < targets.length; ++i) {
                        if (targets[i].x < minX) minX = targets[i].x
                        if (targets[i].x > maxX) maxX = targets[i].x
                        if (targets[i].y < minY) minY = targets[i].y
                        if (targets[i].y > maxY) maxY = targets[i].y
                    }
                    if (hasRes) {
                        var r = res.radius || 0
                        if (res.impactX - r < minX) minX = res.impactX - r
                        if (res.impactX + r > maxX) maxX = res.impactX + r
                        if (res.impactY - r < minY) minY = res.impactY - r
                        if (res.impactY + r > maxY) maxY = res.impactY + r
                        if (res.releaseX < minX) minX = res.releaseX
                        if (res.releaseX > maxX) maxX = res.releaseX
                        if (res.releaseY < minY) minY = res.releaseY
                        if (res.releaseY > maxY) maxY = res.releaseY
                    }

                    var margin = 60
                    var scale = Math.min((width - 2 * margin) / (maxX - minX || 1.0), (height - 2 * margin) / (maxY - minY || 1.0))
                    function toScreenX(x) { return margin + (x - minX) * scale }
                    function toScreenY(y) { return height - margin - (y - minY) * scale }

                    sceneCanvas.drawTargets(ctx, targets, toScreenX, toScreenY)
                    if (hasRes) sceneCanvas.drawResult(ctx, res, scale, toScreenX, toScreenY)
                    sceneCanvas.drawWindAndLegend(ctx, width, height)
                }

                function drawTargets(ctx, targets, toScreenX, toScreenY) {
                    for (var j = 0; j < targets.length; ++j) {
                        var target = targets[j]
                        var sx = toScreenX(target.x)
                        var sy = toScreenY(target.y)
                        var type = target.type

                        ctx.lineWidth = 2
                        if (type === "PERSONNEL") {
                            ctx.fillStyle = "#ff9800"
                            ctx.beginPath(); ctx.arc(sx, sy, 8, 0, 2 * Math.PI); ctx.fill(); ctx.stroke()
                        } else if (type === "LOGISTICS") {
                            ctx.fillStyle = "#4caf50"
                            ctx.fillRect(sx - 7, sy - 7, 14, 14); ctx.strokeRect(sx - 7, sy - 7, 14, 14)
                        } else if (type === "APC") {
                            ctx.fillStyle = "#2196f3"
                            ctx.beginPath(); ctx.moveTo(sx, sy - 8); ctx.lineTo(sx - 8, sy + 8); ctx.lineTo(sx + 8, sy + 8); ctx.closePath(); ctx.fill(); ctx.stroke()
                        } else if (type === "TANK") {
                            ctx.fillStyle = "#f44336"
                            ctx.fillRect(sx - 9, sy - 9, 18, 18); ctx.strokeRect(sx - 9, sy - 9, 18, 18)
                        } else if (type === "RADAR") {
                            ctx.fillStyle = "#9c27b0"
                            ctx.beginPath(); ctx.moveTo(sx, sy - 10); ctx.lineTo(sx + 10, sy); ctx.lineTo(sx, sy + 10); ctx.lineTo(sx - 10, sy); ctx.closePath(); ctx.fill(); ctx.stroke()
                        }
                        ctx.fillStyle = "black"
                        ctx.font = "10px sans-serif"
                        ctx.fillText("(" + target.x.toFixed(1) + "," + target.y.toFixed(1) + ")", sx + 10, sy + 4)
                    }
                }

                function drawResult(ctx, res, scale, toScreenX, toScreenY) {
                    var impSx = toScreenX(res.impactX)
                    var impSy = toScreenY(res.impactY)
                    var radPx = (res.radius || 0) * scale

                    ctx.strokeStyle = "rgba(244, 67, 54, 0.7)"
                    ctx.fillStyle = "rgba(244, 67, 54, 0.15)"
                    ctx.lineWidth = 2
                    ctx.beginPath()
                    ctx.arc(impSx, impSy, radPx, 0, 2 * Math.PI)
                    ctx.fill(); ctx.stroke()

                    ctx.strokeStyle = "#d32f2f"; ctx.lineWidth = 3
                    ctx.beginPath()
                    ctx.moveTo(impSx - 10, impSy); ctx.lineTo(impSx + 10, impSy)
                    ctx.moveTo(impSx, impSy - 10); ctx.lineTo(impSx, impSy + 10)
                    ctx.stroke()
                    ctx.fillStyle = "#d32f2f"
                    ctx.font = "bold 12px sans-serif"
                    ctx.fillText("Влучання (" + res.impactX.toFixed(2) + ", " + res.impactY.toFixed(2) + ")", impSx + 12, impSy - 5)

                    var relSx = toScreenX(res.releaseX)
                    var relSy = toScreenY(res.releaseY)

                    ctx.fillStyle = "#1976d2"
                    ctx.beginPath()
                    ctx.arc(relSx, relSy, 7, 0, 2 * Math.PI)
                    ctx.fill()
                    ctx.font = "bold 12px sans-serif"
                    ctx.fillText("Скид (" + res.releaseX.toFixed(2) + ", " + res.releaseY.toFixed(2) + ")", relSx + 10, relSy + 15)

                    ctx.strokeStyle = "#1976d2"; ctx.lineWidth = 1.5
                    ctx.setLineDash([4, 4])
                    ctx.beginPath(); ctx.moveTo(relSx, relSy); ctx.lineTo(impSx, impSy); ctx.stroke()
                    ctx.setLineDash([])
                }

                function drawWindAndLegend(ctx, width, height) {
                    var wx = adapter.windX, wy = adapter.windY
                    var wLen = Math.sqrt(wx * wx + wy * wy)
                    ctx.fillStyle = "#333333"; ctx.font = "bold 12px sans-serif"
                    ctx.fillText("Вітер: " + wx + " / " + wy + " м/с", 15, 25)

                    if (wLen > 0) {
                        var startWx = 40, startWy = 50
                        var arrowLen = Math.min(60, wLen * 10)
                        var endWx = startWx + (wx / wLen) * arrowLen
                        var endWy = startWy - (wy / wLen) * arrowLen
                        ctx.strokeStyle = "#ff5722"; ctx.lineWidth = 3
                        ctx.beginPath(); ctx.moveTo(startWx, startWy); ctx.lineTo(endWx, endWy); ctx.stroke()
                    }

                    ctx.fillStyle = "rgba(255, 255, 255, 0.85)"; ctx.fillRect(width - 160, 10, 150, 110)
                    ctx.strokeStyle = "#ccc"; ctx.lineWidth = 1; ctx.strokeRect(width - 160, 10, 150, 110)
                    ctx.font = "11px sans-serif"; ctx.fillStyle = "black"
                    ctx.fillText("Легенда цілей:", width - 150, 25)

                    var legendTypes = [
                        { name: "PERSONNEL", color: "#ff9800" },
                        { name: "LOGISTICS", color: "#4caf50" },
                        { name: "APC",       color: "#2196f3" },
                        { name: "TANK",      color: "#f44336" },
                        { name: "RADAR",     color: "#9c27b0" }
                    ]
                    for (var k = 0; k < legendTypes.length; ++k) {
                        var ly = 40 + k * 16
                        ctx.fillStyle = legendTypes[k].color
                        ctx.fillRect(width - 150, ly - 8, 10, 10)
                        ctx.fillStyle = "black"
                        ctx.fillText(legendTypes[k].name, width - 132, ly)
                    }
                }

            }
        }

    }
}

