// SPDX-License-Identifier: Apache-2.0
package org.example.swipelab

import android.content.Context
import android.view.MotionEvent
import android.view.ViewConfiguration
import android.widget.LinearLayout
import kotlin.math.min

/** Child buttons handle taps and accessibility. Crossing the slop cancels the
 * pressed key and captures the remainder of a single-finger swipe instead. */
internal class LetterGrid(context: Context, private val submit: (FloatArray) -> Unit) :
    LinearLayout(context) {
    var swipeEnabled = false
    private val slop = ViewConfiguration.get(context).scaledTouchSlop.toFloat()
    private val trace = FloatArray(2048)
    private var size = 0
    private var dragging = false
    private var interrupted = false

    init {
        orientation = VERTICAL
        isMotionEventSplittingEnabled = false
    }

    fun invalidateStroke() {
        if (size > 0) interrupted = true
        trace.fill(0f, 0, size)
        size = 0
        dragging = false
    }

    private fun collect(x: Float, y: Float) {
        val px = (x * 10f / width).coerceIn(0f, 10f)
        val py = (y * 3f / height).coerceIn(0f, 3f)
        if (size >= 2) {
            val dx = px - trace[size - 2]
            val dy = py - trace[size - 1]
            if (dx * dx + dy * dy < 0.0025f) return
        }
        if (size == trace.size) size -= 2
        trace[size++] = px
        trace[size++] = py
    }

    private fun cancelChild(event: MotionEvent) {
        val cancel = MotionEvent.obtain(event)
        cancel.action = MotionEvent.ACTION_CANCEL
        super.dispatchTouchEvent(cancel)
        cancel.recycle()
    }

    override fun dispatchTouchEvent(event: MotionEvent): Boolean {
        if (event.actionMasked == MotionEvent.ACTION_DOWN) {
            invalidateStroke()
            interrupted = false
            if (!swipeEnabled || width <= 0 || height <= 0) return super.dispatchTouchEvent(event)
            collect(event.x, event.y)
            super.dispatchTouchEvent(event)
            return true
        }
        if (interrupted) return true
        if (size == 0) return super.dispatchTouchEvent(event)
        if (event.actionMasked == MotionEvent.ACTION_CANCEL || event.pointerCount != 1 ||
            !swipeEnabled) {
            if (!dragging) cancelChild(event)
            invalidateStroke()
            return true
        }
        for (n in 0 until event.historySize) {
            collect(event.getHistoricalX(n), event.getHistoricalY(n))
        }
        collect(event.x, event.y)
        if (!dragging) {
            val threshold = min(slop * 1.5f, width * 0.045f)
            for (i in 2 until size step 2) {
                val dx = (trace[i] - trace[0]) * width / 10f
                val dy = (trace[i + 1] - trace[1]) * height / 3f
                if (dx * dx + dy * dy >= threshold * threshold) {
                    cancelChild(event)
                    dragging = true
                    break
                }
            }
        }
        val ended = event.actionMasked == MotionEvent.ACTION_UP
        if (!dragging) super.dispatchTouchEvent(event)
        else if (ended) submit(trace.copyOf(size))
        if (ended) invalidateStroke()
        return true
    }
}
