// SPDX-License-Identifier: Apache-2.0
package org.example.swipelab

import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Assert.assertSame
import org.junit.Test

class SwipeEditsTest {
    private class RecordingEditor {
        var connection = Any()
        var prefix = "I want"
        var cursor = prefix.length
        var eligible = true
        var accept = true
        val calls = mutableListOf<Pair<Any, String>>()
        var duringInsert: () -> Unit = {}

        fun snapshot() = if (eligible) SwipeEdits.Anchor(connection, cursor, prefix) else null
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
        editor.cursor++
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
        editor.cursor = -1
        assertNull(edits.begin(true))
        editor.cursor = 6
        val id = ranker.start(true)
        editor.eligible = false
        assertSame(SwipeEdits.Unavailable, ranker.finish(id, "to"))
        assertNull(edits.begin(false))
        assertEquals(0, editor.calls.size)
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
        editor.cursor = 0
        val id = ranker.start(true)
        assertSame(SwipeEdits.NoMatch, ranker.finish(id, " "))
        assertSame(SwipeEdits.Ignored, ranker.finish(id, "to"))
        ranker.finish(ranker.start(true), "Hello")
        assertEquals(listOf(editor.connection to "Hello"), editor.calls)
    }
}
