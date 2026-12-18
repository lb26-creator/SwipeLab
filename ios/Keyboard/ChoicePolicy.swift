// SPDX-License-Identifier: Apache-2.0

/// A small, reviewable set of exact English collision risks for internal testing.
/// This only requests confirmation of the first candidate. Never rewrite or
/// remove a suggestion, inspect host text, or interfere with literal entry.
enum ChoicePolicy {
    private static let confirm: Set<String> = [
        "cunt", "dick", "fuck", "fucked", "fucking", "fucks", "shit", "shits"
    ]

    static func requiresPick(_ word: String) -> Bool {
        confirm.contains(word.lowercased())
    }
}
