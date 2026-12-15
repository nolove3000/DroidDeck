package com.droiddeck.launcher.hud

import android.graphics.Canvas
import android.graphics.Paint
import android.graphics.Path
import androidx.compose.ui.graphics.asAndroidPath
import androidx.compose.ui.graphics.vector.PathParser

internal object WordmarkArt {
    const val BOX_X = 239.135f
    const val BOX_Y = 120.02f
    const val BOX_W = 711f - 239.135f
    const val BOX_H = 243.2f - 120.02f
    const val MARK_SCALE = 0.527445f

    const val LEFT_HALF = "M-31.98 0H56.055V40.489A71.81 71.81 0 0 0 56.055 183.231V223.72H-31.98Z"
    const val RIGHT_HALF = "M71.885 0.28A111.86 111.86 0 0 1 71.885 223.44V183.234A71.81 71.81 0 0 0 71.885 40.486Z"
    // The leading D is the two-tone mark drawn separately in both HUDs.
    const val LETTERS =
        "M360 123H407C489 123 489 241 407 241H360Z" +
        "M388 148V216H406C448 216 448 148 406 148Z" +
        "M536 121C616 121 616 243 536 243C456 243 456 121 536 121Z" +
        "M536 147C495 147 495 217 536 217C577 217 577 147 536 147Z" +
        "M609 123H701V144L673 170C716 174 719 243 656 243" +
        "Q624 243 604 222L623 204Q640 219 655 219" +
        "C683 219 683 191 655 191H638V172L665 148H609Z"

    private fun parse(d: String): Path = PathParser().parsePathString(d).toPath().asAndroidPath()
    private val letters by lazy { parse(LETTERS) }
    private val leftHalf by lazy { parse(LEFT_HALF) }
    private val rightHalf by lazy { parse(RIGHT_HALF) }
    private val paint = Paint(Paint.ANTI_ALIAS_FLAG).apply { style = Paint.Style.FILL }

    fun widthFor(height: Float): Float = height * BOX_W / BOX_H

    fun draw(canvas: Canvas, left: Float, top: Float, height: Float, inkColor: Int, ballColor: Int) {
        val k = height / BOX_H
        canvas.save()
        canvas.translate(left, top)
        canvas.scale(k, k)
        canvas.translate(-BOX_X, -BOX_Y)
        paint.color = inkColor
        canvas.drawPath(letters, paint)
        canvas.translate(239.135f, 123.36f)
        canvas.scale(MARK_SCALE, MARK_SCALE)
        canvas.translate(31.98f, 0f)
        canvas.drawPath(leftHalf, paint)
        canvas.drawPath(rightHalf, paint)
        paint.color = ballColor
        canvas.drawCircle(63.98f, 111.86f, 55.98f, paint)
        canvas.restore()
    }
}
