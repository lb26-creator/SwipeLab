// SPDX-License-Identifier: Apache-2.0
package org.example.swipelab

import android.graphics.Color
import android.inputmethodservice.InputMethodService
import android.text.InputType
import android.view.Gravity
import android.view.KeyEvent
import android.view.View
import android.view.ViewGroup.LayoutParams.MATCH_PARENT
import android.view.inputmethod.EditorInfo
import android.view.inputmethod.InputMethodManager
import android.widget.Button
import android.widget.LinearLayout
import android.widget.Space
import android.widget.TextView
import java.util.Locale

object Ranker {
    init { System.loadLibrary("swipelab") }
    external fun candidates(path: FloatArray, context: String, blocked: String): String?
}

class SwipeService : InputMethodService() {
    private val letters = listOf("qwertyuiop", "asdfghjkl", "zxcvbnm")
    private val numbers = listOf("1234567890", "@#%&*-+=/", "()!?':;")
    // Contains only explicit choices from the bundled English vocabulary.
    // Nothing is persisted when this input service instance ends.
    private val blocked = linkedSetOf<String>()
    private var instant = true
    private var symbols = false
    private var shift = false
    private var eligible = false
    private var insertionPoint = false
    private var generation = 0L
    private var pending = false
    private lateinit var grid: LetterGrid
    private lateinit var mode: Button
    private lateinit var status: TextView
    private lateinit var shiftKey: Button
    private lateinit var layer: Button
    private val keys = mutableListOf<Button>()
    private val choices = mutableListOf<Button>()
    private val keyHeight: Int
        get() = dp((resources.configuration.screenHeightDp / 8).coerceIn(30, 50))

    private fun allowed(info: EditorInfo?): Boolean {
        if (info == null || info.inputType and InputType.TYPE_MASK_CLASS != InputType.TYPE_CLASS_TEXT ||
            info.inputType and InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS != 0 ||
            info.imeOptions and EditorInfo.IME_FLAG_NO_PERSONALIZED_LEARNING != 0) return false
        return when (info.inputType and InputType.TYPE_MASK_VARIATION) {
            InputType.TYPE_TEXT_VARIATION_NORMAL,
            InputType.TYPE_TEXT_VARIATION_SHORT_MESSAGE,
            InputType.TYPE_TEXT_VARIATION_LONG_MESSAGE -> true
            else -> false
        }
    }

    private fun row() = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL }

    private fun LinearLayout.key(label: String, weight: Float = 1f, tap: () -> Unit): Button {
        val key = Button(this@SwipeService).apply {
            text = label
            isAllCaps = false
            textSize = 16f
            setTextColor(Color.rgb(15, 28, 56))
            setBackgroundColor(Color.WHITE)
            setPadding(0, 0, 0, 0)
            minWidth = 0
            minHeight = 0
            setSingleLine(true)
            setOnClickListener { tap() }
        }
        addView(key, LinearLayout.LayoutParams(0, keyHeight - 2 * dp(1), weight).apply {
            setMargins(dp(1), dp(1), dp(1), dp(1))
        })
        return key
    }

    override fun onCreateInputView(): View {
        keys.clear()
        choices.clear()
        val main = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            layoutDirection = View.LAYOUT_DIRECTION_LTR
            setBackgroundColor(Color.rgb(216, 222, 234))
        }
        val bar = row()
        mode = bar.key("Instant", 1.3f) {
            instant = !instant
            clearPending()
        }.apply {
            textSize = 14f
            setOnLongClickListener {
                blocked.clear()
                clearPending()
                status.text = "All words restored"
                true
            }
        }
        status = TextView(this).apply {
            gravity = Gravity.CENTER
            textSize = 14f
            setTextColor(Color.rgb(25, 43, 73))
        }
        bar.addView(status, LinearLayout.LayoutParams(0, keyHeight, 4f))
        repeat(3) { choices += bar.key("", 1.35f) {} }
        main.addView(bar, MATCH_PARENT, keyHeight)

        grid = LetterGrid(this, ::onTrace)
        for (line in letters) {
            val band = row()
            val side = (10 - line.length) / 2f
            fun edge() {
                if (side > 0f) band.addView(Space(this), LinearLayout.LayoutParams(0, keyHeight, side))
            }
            edge()
            for (letter in line) {
                val index = keys.size
                keys += band.key(letter.toString()) { tapText(keys[index].text.toString()) }
            }
            edge()
            grid.addView(band, MATCH_PARENT, keyHeight)
        }
        main.addView(grid, MATCH_PARENT, keyHeight * 3)
        val controls = row()
        controls.key("IME") {
            clearPending()
            getSystemService(InputMethodManager::class.java)?.showInputMethodPicker()
        }.apply { textSize = 13f; contentDescription = "Switch keyboard" }
        layer = controls.key("123") {
            symbols = !symbols
            shift = false
            clearPending()
        }.apply { textSize = 14f }
        shiftKey = controls.key("↑") { shift = !shift; clearPending() }
        controls.key(",") { tapText(",") }
        controls.key("Space", 1.9f) { tapText(" ") }
        controls.key(".") { tapText(".") }
        controls.key("⌫") {
            val dismissOnly = pending
            clearPending()
            if (!dismissOnly) sendDownUpKeyEvents(KeyEvent.KEYCODE_DEL)
        }.contentDescription = "Delete"
        controls.key("↵") {
            clearPending()
            if (!sendDefaultEditorAction(true)) sendDownUpKeyEvents(KeyEvent.KEYCODE_ENTER)
        }.contentDescription = "Return"
        main.addView(controls, MATCH_PARENT, keyHeight)
        clearPending()
        return main
    }

    private fun clearPending() {
        generation++
        pending = false
        if (!::grid.isInitialized) return
        choices.forEach {
            it.visibility = View.GONE
            it.text = ""
            it.setOnClickListener(null)
            it.setOnLongClickListener(null)
        }
        val canSwipe = eligible && insertionPoint && !symbols
        grid.swipeEnabled = canSwipe
        mode.isEnabled = canSwipe
        mode.text = if (instant) "Instant" else "Pick"
        mode.contentDescription = if (instant) "Switch to Pick mode" else "Switch to Instant mode"
        status.visibility = View.VISIBLE
        status.text = when {
            !canSwipe -> "Tap keys only"
            instant -> "Lift to insert"
            else -> "Swipe, then choose a word"
        }
        shiftKey.isEnabled = !symbols
        shiftKey.contentDescription = if (shift) "Shift on" else "Shift off"
        shiftKey.text = if (shift) "⇧" else "↑"
        layer.text = if (symbols) "ABC" else "123"
        val labels = (if (symbols) numbers else letters).joinToString("")
        keys.forEachIndexed { i, key ->
            key.text = if (shift) labels[i].uppercaseChar().toString() else labels[i].toString()
        }
    }

    private fun tapText(text: String) {
        shift = false
        clearPending()
        currentInputConnection?.commitText(text, 1)
    }

    private fun onTrace(path: FloatArray) {
        clearPending()
        if (!grid.swipeEnabled || !allowed(currentInputEditorInfo)) return
        val connection = currentInputConnection ?: return
        val epoch = generation
        val prefix = connection.getTextBeforeCursor(128, 0)?.toString()?.takeLast(128).orEmpty()
        // The starter lexicon is English ASCII. Replace other code units
        // with boundaries so JNI modified UTF-8 cannot split surrogate pairs.
        val ascii = prefix.map { if (it.code in 1..127) it else ' ' }.joinToString("")
        val words = Ranker.candidates(path, ascii, blocked.joinToString("\n")).orEmpty().lineSequence()
            .filter { it.isNotBlank() }
            .take(3)
            .map { if (shift) it.replaceFirstChar { c -> c.titlecase(Locale.US) } else it }
            .toList()
        if (epoch != generation) return
        if (words.isEmpty()) {
            status.text = "No match. Tap to spell."
            return
        }
        val addSpace = prefix.lastOrNull()?.let { it.isLetterOrDigit() || it in ".,;:!?)]" } == true
        fun commit(word: String) {
            if (epoch != generation || !grid.swipeEnabled || !allowed(currentInputEditorInfo)) return
            if (connection !== currentInputConnection) { clearPending(); return }
            if (!instant) {
                val now = connection.getTextBeforeCursor(128, 0)?.toString()?.takeLast(128).orEmpty()
                if (epoch != generation || now != prefix) { clearPending(); return }
            }
            shift = false
            clearPending()
            connection.commitText((if (addSpace) " " else "") + word, 1)
        }
        if (instant) {
            commit(words.first())
        } else {
            pending = true
            status.visibility = View.GONE
            words.forEachIndexed { i, word ->
                choices[i].apply {
                    text = word
                    visibility = View.VISIBLE
                    setOnClickListener { commit(word) }
                    setOnLongClickListener {
                        if (generation == epoch) {
                            blocked.add(word.lowercase(Locale.US))
                            clearPending()
                            status.text = "Hidden this session — $word"
                        }
                        true
                    }
                }
            }
        }
    }

    private fun begin(info: EditorInfo?) {
        eligible = allowed(info)
        insertionPoint = info != null && info.initialSelStart >= 0 &&
            info.initialSelStart == info.initialSelEnd
        shift = false
        symbols = false
        if (::grid.isInitialized) grid.invalidateStroke()
        clearPending()
    }

    override fun onStartInput(attribute: EditorInfo?, restarting: Boolean) {
        super.onStartInput(attribute, restarting)
        begin(attribute)
    }

    override fun onStartInputView(info: EditorInfo?, restarting: Boolean) {
        super.onStartInputView(info, restarting)
        begin(info)
    }

    override fun onUpdateSelection(oldSelStart: Int, oldSelEnd: Int, newSelStart: Int,
                                   newSelEnd: Int, candidatesStart: Int, candidatesEnd: Int) {
        super.onUpdateSelection(oldSelStart, oldSelEnd, newSelStart, newSelEnd, candidatesStart, candidatesEnd)
        val ok = newSelStart >= 0 && newSelStart == newSelEnd && candidatesStart < 0 && candidatesEnd < 0
        if (ok != insertionPoint || oldSelStart != newSelStart || oldSelEnd != newSelEnd) {
            insertionPoint = ok
            if (::grid.isInitialized) grid.invalidateStroke()
            clearPending()
        }
    }

    override fun onFinishInputView(finishingInput: Boolean) {
        begin(null)
        super.onFinishInputView(finishingInput)
    }

    override fun onFinishInput() {
        begin(null)
        super.onFinishInput()
    }

    override fun onEvaluateFullscreenMode() = false
}
