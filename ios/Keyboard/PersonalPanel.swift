// SPDX-License-Identifier: Apache-2.0
#if SWIPELAB_PERSONAL
import UIKit

/// An opt-in, short-lived spelling panel. No document text or clipboard import.
/// The controller routes taps here only during draft entry.
@MainActor
final class PersonalPanel: NSObject {
    let row = UIStackView()
    private let toggle = UIButton(type: .system)
    private let draft = UILabel()
    private let add = UIButton(type: .system)
    private let remove = UIButton(type: .system)
    private let off = UIButton(type: .system)
    private let session: PersonalVocabulary
    private let field: () -> UUID?
    private var visible = false
    private var active = true

    init(field: @escaping () -> UUID?, invalidate: @escaping () -> Void) {
        self.field = field
        session = PersonalVocabulary(invalidate: invalidate)
        super.init()
        row.spacing = 4
        row.heightAnchor.constraint(equalToConstant: 44).isActive = true
        draft.font = .systemFont(ofSize: 15, weight: .medium)
        draft.textAlignment = .center
        draft.lineBreakMode = .byTruncatingHead
        draft.setContentCompressionResistancePriority(.defaultLow, for: .horizontal)
        draft.setContentHuggingPriority(.defaultLow, for: .horizontal)
        row.addArrangedSubview(draft)
        for button in [toggle, add, remove, off] {
            button.backgroundColor = .systemBackground
            button.layer.cornerRadius = 7
            button.titleLabel?.font = .systemFont(ofSize: 14, weight: .medium)
            button.titleLabel?.adjustsFontSizeToFitWidth = true
            button.titleLabel?.minimumScaleFactor = 0.75
            let width = button.widthAnchor.constraint(greaterThanOrEqualToConstant: 44)
            width.priority = .defaultHigh
            width.isActive = true
            row.addArrangedSubview(button)
        }
        toggle.addAction(UIAction { [weak self] _ in self?.togglePanel() }, for: .touchUpInside)
        add.setTitle("Add", for: .normal)
        add.accessibilityLabel = "Add spelled personal word"
        add.addAction(UIAction { [weak self] _ in self?.change(adding: true) }, for: .touchUpInside)
        remove.setTitle("Remove", for: .normal)
        remove.accessibilityLabel = "Remove spelled personal word"
        remove.addAction(UIAction { [weak self] _ in self?.change(adding: false) }, for: .touchUpInside)
        off.setTitle("Off", for: .normal)
        off.accessibilityLabel = "Turn off personal words and clear all"
        off.addAction(UIAction { [weak self] _ in
            self?.revoke()
            UIAccessibility.post(notification: .announcement, argument: "Personal words cleared")
        }, for: .touchUpInside)

        let center = NotificationCenter.default
        center.addObserver(self, selector: #selector(pause(_:)), name: .NSExtensionHostWillResignActive, object: nil)
        center.addObserver(self, selector: #selector(pause(_:)), name: .NSExtensionHostDidEnterBackground, object: nil)
        center.addObserver(self, selector: #selector(resume(_:)), name: .NSExtensionHostDidBecomeActive, object: nil)
        render(allowed: false)
    }

    @objc private func pause(_ notification: Notification) {
        active = false
        revoke()
    }

    @objc private func resume(_ notification: Notification) {
        active = true
        refresh()
    }

    func setVisible(_ value: Bool) {
        visible = value
        revoke()
    }

    func revoke() {
        session.reset()
        refresh()
    }

    private func currentField() -> UUID? {
        guard visible, active else { return nil }
        return field()
    }

    @discardableResult
    func refresh() -> Bool {
        let id = currentField()
        let allowed = session.sync(id)
        render(allowed: id != nil)
        return allowed
    }

    private func render(allowed: Bool) {
        toggle.isEnabled = allowed
        toggle.setTitle(session.editing ? "Done" :
                        (session.enabled ? "Words (\(session.entries.count))" : "Words off"), for: .normal)
        toggle.accessibilityLabel = session.editLabel
        toggle.accessibilityValue = session.editValue
        add.isHidden = !session.editing
        remove.isHidden = !session.editing
        off.isHidden = !session.enabled
        draft.isHidden = !session.editing
        draft.text = session.editing ? (session.draft.isEmpty ? "Spell here" : session.draft) : nil
        draft.accessibilityLabel = session.editing ? "Personal word spelling" : nil
        draft.accessibilityValue = session.editing ? (session.draft.isEmpty ? "Empty" : session.draft) : nil
    }

    private func togglePanel() {
        guard refresh() else { return }
        if session.editing {
            session.close()
        } else {
            guard session.open(currentField()) else { refresh(); return }
        }
        refresh()
        UIAccessibility.post(notification: .announcement,
            argument: session.editing ? "Spell a word on the letter keys, then Add or Remove. For this field only." :
                "Personal word editing finished")
    }

    private func change(adding: Bool) {
        guard refresh(), session.editing else { return }
        let success = adding ? session.add() : session.remove()
        refresh()
        let result = success ? (adding ? "Word added" : "Word removed") :
            (adding ? "Check spelling, duplicates or the 32 word limit" : "Word not found")
        UIAccessibility.post(notification: .announcement, argument: result)
    }

    // A tap begun in draft mode never falls through to the host during revocation.
    func consume(_ key: String) -> Bool {
        guard session.editing else { return false }
        if refresh(), session.editing {
            session.type(key)
            render(allowed: true)
        }
        return true
    }

    func consumeBackspace() -> Bool {
        guard session.editing else { return false }
        if refresh(), session.editing {
            session.backspace()
            render(allowed: true)
        }
        return true
    }

    var canSwipe: Bool { refresh() && !session.editing }
    var payload: String { session.payload }
    func contains(_ word: String) -> Bool { session.contains(word) }

    func removeCandidate(_ word: String) -> Bool {
        guard canSwipe, session.removeCandidate(word) else { return false }
        refresh()
        UIAccessibility.post(notification: .announcement, argument: "Personal word removed")
        return true
    }
}
#endif
