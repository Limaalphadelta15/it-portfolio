import QtQuick

// A filled line of recent samples, newest on the right.
Canvas {
    id: spark
    property var values: []
    property real maximum: 100
    property color color: "white"

    onValuesChanged: requestPaint()
    onColorChanged: requestPaint()
    onWidthChanged: requestPaint()

    onPaint: {
        const ctx = getContext("2d")
        ctx.reset()
        const n = values.length
        if (n < 2)
            return
        const top = Math.max(maximum, Math.max.apply(null, values)) || 1
        const step = width / (n - 1)
        const x0 = width - (n - 1) * step
        const y = v => height - 1 - (v / top) * (height - 2)
        ctx.beginPath()
        ctx.moveTo(x0, height)
        for (let i = 0; i < n; ++i)
            ctx.lineTo(x0 + i * step, y(values[i]))
        ctx.lineTo(width, height)
        ctx.closePath()
        ctx.fillStyle = Qt.rgba(spark.color.r, spark.color.g, spark.color.b, 0.16)
        ctx.fill()
        ctx.beginPath()
        for (let i = 0; i < n; ++i)
            i === 0 ? ctx.moveTo(x0, y(values[0])) : ctx.lineTo(x0 + i * step, y(values[i]))
        ctx.strokeStyle = spark.color
        ctx.lineWidth = 1.5
        ctx.stroke()
    }
}
