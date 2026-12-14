// SPDX-License-Identifier: Apache-2.0
package org.example.swipelab

import android.app.Activity
import android.content.Context
import android.content.Intent
import android.graphics.Color
import android.os.Bundle
import android.provider.Settings
import android.text.InputType
import android.view.View
import android.view.ViewGroup.LayoutParams.MATCH_PARENT
import android.view.ViewGroup.LayoutParams.WRAP_CONTENT
import android.view.inputmethod.InputMethodManager
import android.widget.Button
import android.widget.EditText
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.TextView
import kotlin.math.roundToInt

internal fun Context.dp(n: Int): Int = (n * resources.displayMetrics.density).roundToInt()

class PracticeActivity : Activity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        val content = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(dp(22), dp(22), dp(22), dp(22))
        }
        val screen = ScrollView(this).apply {
            addView(content, MATCH_PARENT, WRAP_CONTENT)
            setBackgroundColor(Color.WHITE)
            @Suppress("DEPRECATION")
            setOnApplyWindowInsetsListener { view, insets ->
                view.setPadding(insets.systemWindowInsetLeft, insets.systemWindowInsetTop,
                    insets.systemWindowInsetRight, insets.systemWindowInsetBottom)
                insets
            }
        }
        fun note(copy: String, sp: Float = 17f) {
            content.addView(TextView(this).apply {
                text = copy
                setTextColor(Color.rgb(28, 38, 67))
                textSize = sp
                setPadding(0, dp(12), 0, dp(12))
            })
        }
        fun action(label: String, onTap: () -> Unit) {
            content.addView(Button(this).apply {
                text = label
                isAllCaps = false
                setOnClickListener { onTap() }
            })
        }
        note("SwipeLab", 30f)
        note("Test build for US English. Use sample text. The keyboard ranks words locally and " +
            "reads up to 128 characters before the cursor in supported fields. It saves no history.")
        action("1. Enable SwipeLab in settings") {
            startActivity(Intent(Settings.ACTION_INPUT_METHOD_SETTINGS))
        }
        action("2. Choose a keyboard") {
            getSystemService(InputMethodManager::class.java)?.showInputMethodPicker()
        }
        note("Swipe a word and lift to insert it. Tap Instant to switch to Pick mode, " +
            "then tap a suggested word to insert it. Hold a suggestion to hide it until the service restarts. " +
            "Hold the mode button to restore all suggestions. Use IME to switch keyboards.")
        note("Yep, we talked about the opportunity cost of the money and everything else.", 20f)
        val practice = EditText(this).apply {
            hint = "Practice here"
            minLines = 3
            inputType = InputType.TYPE_CLASS_TEXT or InputType.TYPE_TEXT_FLAG_MULTI_LINE
            isSaveEnabled = false
            importantForAutofill = View.IMPORTANT_FOR_AUTOFILL_NO
        }
        content.addView(practice, MATCH_PARENT, WRAP_CONTENT)
        action("Clear practice text") { practice.text.clear() }
        setContentView(screen)
    }
}
