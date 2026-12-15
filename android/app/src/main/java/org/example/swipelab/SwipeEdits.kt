// SPDX-License-Identifier: Apache-2.0
package org.example.swipelab

/** EditorInfo describes the start of input. A view can be shown again in the
 * same session after a more recent selection or composition update. */
internal class SwipeSelection(start: Int = -1, end: Int = -1) {
    private var position = -1
    var viewEligible = false
    val cursor: Int get() = if (viewEligible) position else -1

    init { update(start, end, -1, -1) }

    fun update(start: Int, end: Int, composingStart: Int, composingEnd: Int): Boolean {
        val previous = position
        position = if (start >= 0 && start == end && composingStart < 0 && composingEnd < 0) start else -1
        return position != previous
    }
}

/** UI-thread adapter. The ranker can supply words, never a range or edit.
 * A null snapshot means the host cannot currently authorize a swipe. */
internal class SwipeEdits<C : Any>(
    private val snapshot: () -> Anchor<C>?,
    private val insert: (C, String) -> Boolean
) {
    class Anchor<C : Any>(val connection: C, val cursor: Int, val prefix: String)
    class Request<C : Any>(val anchor: Anchor<C>, val instant: Boolean)

    sealed interface Result
    object Ignored : Result
    object NoMatch : Result
    object Unavailable : Result
    object Inserted : Result
    object Rejected : Result
    class Choices(val words: List<String>) : Result

    private var generation = 0L
    private var active: Request<C>? = null
    var choices: Choices? = null
        private set

    fun cancel() {
        generation++
        active = null
        choices = null
    }

    fun begin(instant: Boolean): Request<C>? {
        cancel()
        val epoch = generation
        val anchor = snapshot() ?: return null
        if (generation != epoch || anchor.cursor < 0) return null
        return Request(anchor, instant).also { active = it }
    }

    fun complete(request: Request<C>, words: List<String>): Result {
        if (active !== request || choices != null) return Ignored
        val candidates = words.filter { it.isNotBlank() }.take(3)
        if (candidates.isEmpty()) {
            cancel()
            return NoMatch
        }
        return validate(request) {
            if (request.instant) commit(request.anchor, candidates.first())
            else Choices(candidates).also { choices = it }
        }
    }

    fun pick(displayed: Choices, index: Int): Result {
        val request = active ?: return Ignored
        if (displayed !== choices) return Ignored
        val word = displayed.words.getOrNull(index) ?: return Ignored
        return validate(request) { commit(request.anchor, word) }
    }

    private inline fun validate(request: Request<C>, action: () -> Result): Result {
        // Read the host again before exposing candidates and before either kind
        // of insertion. InputConnection calls can invalidate our session.
        val now = snapshot()
        if (request !== active) return Ignored
        val old = request.anchor
        if (now == null || now.connection !== old.connection ||
            now.cursor != old.cursor || now.prefix != old.prefix) {
            cancel()
            return Unavailable
        }
        return action()
    }

    private fun commit(anchor: Anchor<C>, word: String): Result {
        // Consume first, even if the host rejects the call or reenters us.
        cancel()
        val epoch = generation
        val space = anchor.prefix.lastOrNull()?.let { it.isLetterOrDigit() || it in ".,;:!?)]" } == true
        val accepted = insert(anchor.connection, if (space) " $word" else word)
        if (generation != epoch) return Ignored
        return if (accepted) Inserted else Rejected
    }
}
