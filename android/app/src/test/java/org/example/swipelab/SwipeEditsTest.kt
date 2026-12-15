// SPDX-License-Identifier: Apache-2.0
package org.example.swipelab

import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Assert.assertSame
import org.junit.Test

class SwipeEditsTest {
    private class RecordingEditor {
        var connection = Any()
        var connected = true
        var prefix = "I want"
        var selection = SwipeSelection(prefix.length, prefix.length).apply { viewEligible = true }
        var accept = true
        val calls = mutableListOf<Pair<Any, String>>()
        var duringInsert: () -> Unit = {}

        fun snapshot(): SwipeEdits.Anchor<Any>? {
            val cursor = selection.cursor
            return if (connected && cursor >= 0) SwipeEdits.Anchor(connection, cursor, prefix) else null
        }
        fun insert(target: Any, text: String): Boolean {
            calls += target to text
            duringInsert()
            return accept
        }
    }

    // The test owns the ranker's clock. An already-delivered result may fire
    // again, including during an insertion or after a different field opens.
    private class DelayedRanker(private val edits: SwipeEdits<Any>) {
        private val requests = mutableListOf<SwipeEdits.Request<Any>>()
        fun start(instant: Boolean): Int {
            requests += checkNotNull(edits.begin(instant))
            return requests.lastIndex
        }
        fun finish(id: Int, vararg words: String) = edits.complete(requests[id], words.toList())
    }

    private val editor = RecordingEditor()
    private val edits = SwipeEdits(editor::snapshot, editor::insert)
    private val ranker = DelayedRanker(edits)

    @Test fun e01InstantInsertsExactlyOnce() {
        val id = ranker.start(true)
        editor.duringInsert = { assertSame(SwipeEdits.Ignored, ranker.finish(id, "else")) }
        assertSame(SwipeEdits.Inserted, ranker.finish(id, "to", "too"))
        assertEquals(listOf(editor.connection to " to"), editor.calls)
    }

    @Test fun e02PickNeedsAnExplicitCurrentChoice() {
        val id = ranker.start(false)
        val shown = ranker.finish(id, "to", "too", "two", "other") as SwipeEdits.Choices
        assertEquals(listOf("to", "too", "two"), shown.words)
        assertSame(SwipeEdits.Ignored, edits.pick(shown, 3))
        assertSame(SwipeEdits.Ignored, ranker.finish(id, "two"))
        assertSame(shown, edits.choices)
        assertEquals(0, editor.calls.size)
        assertSame(SwipeEdits.Inserted, edits.pick(shown, 1))
        assertSame(SwipeEdits.Ignored, edits.pick(shown, 0))
        assertEquals(listOf(editor.connection to " too"), editor.calls)
    }

    @Test fun e03CursorMoveWithIdenticalPrefixInvalidatesPick() {
        val shown = ranker.finish(ranker.start(false), "to") as SwipeEdits.Choices
        editor.selection.update(7, 7, -1, -1)
        assertSame(SwipeEdits.Unavailable, edits.pick(shown, 0))
        assertNull(edits.choices)
        assertEquals(0, editor.calls.size)
    }

    @Test fun e04ChangedFieldWithSameTextCannotReceiveAnEditOrChoices() {
        for (instant in listOf(true, false)) {
            val id = ranker.start(instant)
            editor.connection = Any()
            assertSame(SwipeEdits.Unavailable, ranker.finish(id, "to"))
            assertNull(edits.choices)
        }
        val shown = ranker.finish(ranker.start(false), "to") as SwipeEdits.Choices
        editor.connection = Any()
        assertSame(SwipeEdits.Unavailable, edits.pick(shown, 0))
        assertEquals(0, editor.calls.size)
    }

    @Test fun e05CancellationInvalidatesRequestsAndVisibleChoices() {
        val id = ranker.start(true)
        edits.cancel()
        assertSame(SwipeEdits.Ignored, ranker.finish(id, "to"))
        val shown = ranker.finish(ranker.start(false), "to") as SwipeEdits.Choices
        edits.cancel()
        assertSame(SwipeEdits.Ignored, edits.pick(shown, 0))
        assertEquals(0, editor.calls.size)
    }

    @Test fun e06DelayedDuplicateCannotInsertAgain() {
        val id = ranker.start(true)
        ranker.finish(id, "to")
        assertSame(SwipeEdits.Ignored, ranker.finish(id, "too"))
        assertEquals(listOf(editor.connection to " to"), editor.calls)
    }

    @Test fun e07OutOfOrderResultsCannotDisplaceNewerChoices() {
        val old = ranker.start(false)
        val current = ranker.start(false)
        val shown = ranker.finish(current, "two") as SwipeEdits.Choices
        assertSame(SwipeEdits.Ignored, ranker.finish(old, "to"))
        assertSame(shown, edits.choices)
        edits.pick(shown, 0)
        assertEquals(listOf(editor.connection to " two"), editor.calls)
    }

    @Test fun changedPrefixBlocksBothModes() {
        val instant = ranker.start(true)
        editor.prefix = "I need"
        assertSame(SwipeEdits.Unavailable, ranker.finish(instant, "to"))
        val shown = ranker.finish(ranker.start(false), "to") as SwipeEdits.Choices
        editor.prefix = "I want"
        assertSame(SwipeEdits.Unavailable, edits.pick(shown, 0))
        assertEquals(0, editor.calls.size)
    }

    @Test fun unknownOrIneligibleStateFailsClosed() {
        editor.selection.update(-1, -1, -1, -1)
        assertNull(edits.begin(true))
        editor.selection.update(6, 6, -1, -1)
        val id = ranker.start(true)
        editor.selection.viewEligible = false
        assertSame(SwipeEdits.Unavailable, ranker.finish(id, "to"))
        assertNull(edits.begin(false))
        assertEquals(0, editor.calls.size)
    }

    @Test fun showingViewDoesNotRestoreAnOldCursorOverSelectedText() {
        val selection = editor.selection
        selection.viewEligible = false
        selection.update(6, 10, -1, -1)
        selection.viewEligible = true
        assertNull(edits.begin(true))
        assertNull(edits.begin(false))
        selection.update(6, 6, -1, -1)
        val id = ranker.start(true)
        selection.update(10, 6, -1, -1)
        assertSame(SwipeEdits.Unavailable, ranker.finish(id, "to"))
        assertEquals(0, editor.calls.size)
    }

    @Test fun compositionBlocksPickEvenWithAnUnchangedCursorAndReopenedView() {
        val shown = ranker.finish(ranker.start(false), "to") as SwipeEdits.Choices
        val selection = editor.selection
        selection.update(6, 6, 2, 6)
        assertSame(SwipeEdits.Unavailable, edits.pick(shown, 0))
        selection.viewEligible = false
        selection.viewEligible = true
        assertNull(edits.begin(false))
        selection.update(6, 6, -1, -1)
        assertSame(SwipeEdits.Ignored, edits.pick(shown, 0))
        assertEquals(0, editor.calls.size)
        assertSame(SwipeEdits.Inserted, ranker.finish(ranker.start(true), "to"))
    }

    @Test fun restartedInputOnSameConnectionNeedsANewGesture() {
        val id = ranker.start(true)
        edits.cancel()
        editor.selection = SwipeSelection(6, 6)
        assertEquals(-1, editor.selection.cursor)
        editor.selection.viewEligible = true
        assertSame(SwipeEdits.Ignored, ranker.finish(id, "to"))
        assertEquals(0, editor.calls.size)
        assertSame(SwipeEdits.Inserted, ranker.finish(ranker.start(true), "to"))
    }

    @Test fun connectionLossInvalidatesPendingResultsEvenIfTheSameConnectionReturns() {
        val id = ranker.start(true)
        editor.connected = false
        assertSame(SwipeEdits.Unavailable, ranker.finish(id, "to"))
        editor.connected = true
        assertSame(SwipeEdits.Ignored, ranker.finish(id, "to"))
        val shown = ranker.finish(ranker.start(false), "to") as SwipeEdits.Choices
        editor.connected = false
        assertSame(SwipeEdits.Unavailable, edits.pick(shown, 0))
        editor.connected = true
        assertSame(SwipeEdits.Ignored, edits.pick(shown, 0))
        assertEquals(0, editor.calls.size)
    }

    @Test fun rejectedPickCannotRetry() {
        editor.accept = false
        val shown = ranker.finish(ranker.start(false), "to", "too") as SwipeEdits.Choices
        assertSame(SwipeEdits.Rejected, edits.pick(shown, 1))
        assertNull(edits.choices)
        assertSame(SwipeEdits.Ignored, edits.pick(shown, 0))
        assertEquals(listOf(editor.connection to " too"), editor.calls)
    }

    @Test fun rejectedCommitConsumesTheRequestWithoutRetry() {
        editor.accept = false
        val id = ranker.start(true)
        assertSame(SwipeEdits.Rejected, ranker.finish(id, "to"))
        assertSame(SwipeEdits.Ignored, ranker.finish(id, "to"))
        assertEquals(listOf(editor.connection to " to"), editor.calls)
    }

    @Test fun noMatchNeverEditsAndEmptyFieldAddsNoSpace() {
        editor.prefix = ""
        editor.selection.update(0, 0, -1, -1)
        val id = ranker.start(true)
        assertSame(SwipeEdits.NoMatch, ranker.finish(id, " "))
        assertSame(SwipeEdits.Ignored, ranker.finish(id, "to"))
        ranker.finish(ranker.start(true), "Hello")
        assertEquals(listOf(editor.connection to "Hello"), editor.calls)
    }
}
