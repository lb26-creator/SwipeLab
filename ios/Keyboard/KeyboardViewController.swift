// SPDX-License-Identifier: Apache-2.0
import UIKit

final class KeyboardViewController: UIInputViewController {
    private let board = LetterBoard(frame: .zero)
    private let suggestions = UIStackView()
    private let status = UILabel()
    private let globe = UIButton(type: .system)
    private let mode = UIButton(type: .system)
    private let shift = UIButton(type: .system)
    private lazy var period = key(".", label: "Period") { $0.insertLiteral($0.board.shifted ? "?" : ".") }
    private lazy var comma = key(",", label: "Comma") { $0.insertLiteral($0.board.shifted ? "'" : ",") }
    private var instant = true
    private var hiddenWords = Set<String>()
    private let editor = SwipeEditor()
    private var keyboardHeight: NSLayoutConstraint?

    override func viewDidLoad() {
        super.viewDidLoad()
        DispatchQueue.global(qos: .userInitiated).async { _ = kb_prepare() }
        view.backgroundColor = .secondarySystemBackground
        let root = UIStackView()
        root.axis = .vertical
        root.spacing = 3
        root.translatesAutoresizingMaskIntoConstraints = false
        view.addSubview(root)
        let guide = view.safeAreaLayoutGuide
        NSLayoutConstraint.activate([
            root.leadingAnchor.constraint(equalTo: guide.leadingAnchor, constant: 4),
            root.trailingAnchor.constraint(equalTo: guide.trailingAnchor, constant: -4),
            root.topAnchor.constraint(equalTo: guide.topAnchor, constant: 3),
            root.bottomAnchor.constraint(equalTo: guide.bottomAnchor, constant: -5)
        ])

        let strip = UIStackView()
        strip.spacing = 6
        configure(mode)
        mode.accessibilityHint = "Switch between Instant and Pick. Hold to restore hidden words."
        enableHold(mode, action: #selector(heldMode(_:)))
        mode.accessibilityCustomActions = [
            UIAccessibilityCustomAction(name: "Restore hidden words") { [weak self] _ in
                guard let self = self else { return false }
                self.restoreWords()
                return true
            }
        ]
        mode.addAction(UIAction { [weak self] _ in
            guard let self = self else { return }
            self.instant.toggle()
            self.reset()
        }, for: .touchUpInside)
        status.font = .systemFont(ofSize: 14)
        status.textAlignment = .center
        status.textColor = .secondaryLabel
        status.adjustsFontSizeToFitWidth = true
        status.minimumScaleFactor = 0.7
        suggestions.distribution = .fillEqually
        suggestions.spacing = 2
        strip.addArrangedSubview(mode)
        strip.addArrangedSubview(status)
        strip.addArrangedSubview(suggestions)
        mode.widthAnchor.constraint(equalToConstant: 70).isActive = true
        root.addArrangedSubview(strip)
        root.addArrangedSubview(board)

        board.onBegin = { [weak self] in self?.beginSwipe() }
        board.onSwipe = { [weak self] xy in self?.endSwipe(xy) }
        board.onCancel = { [weak self] in self?.discard() }
        board.onTap = { [weak self] letter in self?.insertLiteral(letter) }

        let controls = UIStackView()
        controls.spacing = 4
        controls.distribution = .fill
        root.addArrangedSubview(controls)
        let space = key("space", label: "Space") { $0.insertLiteral(" ") }
        space.setContentHuggingPriority(.defaultLow, for: .horizontal)
        space.setContentCompressionResistancePriority(.defaultLow, for: .horizontal)
        configure(globe)
        globe.setImage(UIImage(systemName: "globe"), for: .normal)
        globe.accessibilityLabel = "Next keyboard"
        globe.addTarget(self, action: #selector(handleInputModeList(from:with:)), for: .allTouchEvents)
        configure(shift)
        shift.accessibilityLabel = "Shift"
        shift.addAction(UIAction { [weak self] _ in
            guard let self = self else { return }
            self.discard()
            self.setShift(!self.board.shifted)
        }, for: .touchUpInside)
        let enter = key("↵", label: "Return") { $0.insertLiteral("\n") }
        let delete = key("⌫", label: "Delete") { controller in
            if controller.editor.isPending {
                controller.discard()
            } else {
                controller.textDocumentProxy.deleteBackward()
            }
        }
        for item in [globe, shift, comma, space, period, delete, enter] {
            controls.addArrangedSubview(item)
            if item !== space {
                let width = item.widthAnchor.constraint(equalTo: controls.widthAnchor, multiplier: 0.116)
                width.priority = .defaultHigh
                width.isActive = true
            }
        }
        controls.heightAnchor.constraint(equalTo: root.heightAnchor, multiplier: 0.19).isActive = true
        strip.heightAnchor.constraint(equalTo: root.heightAnchor, multiplier: 0.18).isActive = true
        reset()
    }

    override func viewWillAppear(_ animated: Bool) {
        super.viewWillAppear(animated)
        if keyboardHeight == nil {
            let constraint = view.heightAnchor.constraint(equalToConstant: 254)
            constraint.priority = UILayoutPriority(999)
            constraint.isActive = true
            keyboardHeight = constraint
        }
        reset()
    }

    override func viewWillLayoutSubviews() {
        super.viewWillLayoutSubviews()
        globe.isHidden = !needsInputModeSwitchKey
        keyboardHeight?.constant = traitCollection.verticalSizeClass == .compact ? 190 : 254
    }

    override func viewWillDisappear(_ animated: Bool) {
        hiddenWords.removeAll()
        reset()
        super.viewWillDisappear(animated)
    }

    override func viewWillTransition(to size: CGSize, with coordinator: UIViewControllerTransitionCoordinator) {
        reset()
        super.viewWillTransition(to: size, with: coordinator)
    }

    override func selectionDidChange(_ textInput: UITextInput?) {
        super.selectionDidChange(textInput)
        reset()
    }

    override func textDidChange(_ textInput: UITextInput?) {
        super.textDidChange(textInput)
        reset()
    }

    private func configure(_ button: UIButton) {
        button.backgroundColor = .systemBackground
        button.layer.cornerRadius = 7
        button.tintColor = .label
        button.titleLabel?.font = .systemFont(ofSize: 16, weight: .medium)
        button.titleLabel?.adjustsFontSizeToFitWidth = true
        button.titleLabel?.minimumScaleFactor = 0.65
    }

    private func key(_ title: String, label: String, perform: @escaping (KeyboardViewController) -> Void) -> UIButton {
        let button = UIButton(type: .system)
        configure(button)
        button.setTitle(title, for: .normal)
        button.accessibilityLabel = label
        button.addAction(UIAction { [weak self] _ in
            if let self = self { perform(self) }
        }, for: .touchUpInside)
        return button
    }

    private func setShift(_ enabled: Bool) {
        board.shifted = enabled
        period.setTitle(enabled ? "?" : ".", for: .normal)
        period.accessibilityLabel = enabled ? "Question mark" : "Period"
        comma.setTitle(enabled ? "'" : ",", for: .normal)
        comma.accessibilityLabel = enabled ? "Apostrophe" : "Comma"
        shift.setImage(UIImage(systemName: enabled ? "shift.fill" : "shift"), for: .normal)
        shift.accessibilityValue = enabled ? "On" : "Off"
    }

    private func reset() {
        board.cancelPan()
        discard()
        setShift(false)
    }

    private func discard(_ message: String? = nil) {
        editor.cancel()
        for button in suggestions.arrangedSubviews { button.removeFromSuperview() }
        suggestions.isHidden = true
        status.isHidden = false
        mode.setTitle(instant ? "Instant" : "Pick", for: .normal)
        mode.accessibilityLabel = instant ? "Instant insertion" : "Pick a suggestion"
        mode.accessibilityValue = hiddenWords.isEmpty ? nil : "\(hiddenWords.count) hidden"
        let hint = instant ? "Lift to insert the first match" : "Tap to insert · Hold to hide"
        status.text = message ?? (hiddenWords.isEmpty ? hint : "\(hiddenWords.count) hidden · Hold mode to reset")
    }

    // UIKit cancels the button's normal touch sequence when its hold recognizer
    // succeeds. Only handle the began state, so moving or releasing cannot repeat it.
    private func enableHold(_ button: UIButton, action: Selector) {
        let hold = UILongPressGestureRecognizer(target: self, action: action)
        hold.cancelsTouchesInView = true
        button.addGestureRecognizer(hold)
    }

    @objc private func heldMode(_ recognizer: UILongPressGestureRecognizer) {
        guard recognizer.state == .began else { return }
        mode.cancelTracking(with: nil)
        restoreWords()
    }

    @objc private func heldCandidate(_ recognizer: UILongPressGestureRecognizer) {
        guard recognizer.state == .began, let button = recognizer.view as? UIButton else { return }
        button.cancelTracking(with: nil)
        _ = hideCandidate(button)
    }

    private func hideCandidate(_ button: UIButton) -> Bool {
        guard !instant, button.superview === suggestions,
              let word = button.title(for: .normal),
              editor.isChoosing(at: currentAnchor(textDocumentProxy)) else { return false }
        hiddenWords.insert(word.lowercased())
        announce("Hid \(word). Hold Pick to reset.")
        return true
    }

    private func restoreWords() {
        let message = hiddenWords.isEmpty ? "No words hidden" : "All words restored"
        hiddenWords.removeAll()
        announce(message)
    }

    private func announce(_ message: String) {
        discard(message)
        UIAccessibility.post(notification: .announcement, argument: message)
    }

    // Keep a bounded snapshot only while a gesture or choice is pending.
    private func currentAnchor(_ proxy: UITextDocumentProxy) -> SwipeEditor.Anchor? {
        SwipeEditor.Anchor(document: proxy.documentIdentifier, hasText: proxy.hasText,
                           selection: proxy.selectedText, before: proxy.documentContextBeforeInput,
                           after: proxy.documentContextAfterInput)
    }

    private func beginSwipe() {
        discard()
        editor.begin(at: currentAnchor(textDocumentProxy), instant: instant, shifted: board.shifted)
        if !editor.isPending { discard("Check cursor or tap to spell") }
    }

    private func endSwipe(_ xy: [Float]) {
        guard let request = editor.lift(at: currentAnchor(textDocumentProxy)) else { return }
        let words = Ranker.words(for: xy, preceding: request.preceding, hidden: hiddenWords)
        let proxy = textDocumentProxy
        let result = editor.complete(request.token, words: words, at: currentAnchor(proxy)) {
            proxy.insertText($0)
        }
        handle(result, token: request.token)
    }

    private func choose(_ word: String, token: UUID) {
        let proxy = textDocumentProxy
        let result = editor.choose(token, word: word, at: currentAnchor(proxy)) {
            proxy.insertText($0)
        }
        handle(result, token: token)
    }

    private func handle(_ result: SwipeEditor.Result, token: UUID) {
        switch result {
        case .ignored:
            return
        case .invalidated:
            discard()
        case .noMatch:
            discard("No match. Tap to spell.")
        case .inserted:
            discard()
            setShift(false)
        case .choices(let words):
            status.isHidden = true
            suggestions.isHidden = false
            for word in words {
                let shown = displayWord(word)
                let button = key(shown, label: "Insert " + shown) { $0.choose(word, token: token) }
                enableHold(button, action: #selector(heldCandidate(_:)))
                button.accessibilityHint = "Hold to hide for this keyboard session."
                button.accessibilityCustomActions = [
                    UIAccessibilityCustomAction(name: "Hide " + shown) { [weak self, weak button] _ in
                        guard let self = self, let button = button else { return false }
                        return self.hideCandidate(button)
                    }
                ]
                suggestions.addArrangedSubview(button)
            }
        }
    }

    private func displayWord(_ word: String) -> String {
        board.shifted ? word.prefix(1).uppercased() + String(word.dropFirst()) : word
    }

    private func insertLiteral(_ letter: String) {
        discard()
        let value = board.shifted ? letter.uppercased() : letter
        setShift(false)
        textDocumentProxy.insertText(value)
    }
}
