// SPDX-License-Identifier: Apache-2.0
import UIKit

final class KeyboardViewController: UIInputViewController {
    private let board = LetterBoard(frame: .zero)
    private let suggestions = UIStackView()
    private let status = UILabel()
    private let globe = UIButton(type: .system)
    private let mode = UIButton(type: .system)
    private let shift = UIButton(type: .system)
    private let once = UIButton(type: .system)
    private let pageKey = UIButton(type: .system)
    private lazy var period = key(".", label: "Period") { $0.insertLiteral(".") }
    private lazy var comma = key(",", label: "Comma") { $0.insertLiteral(",") }
    private var page = KeyboardPage.letters
    private var manualShift = false
    private var currentDocument: UUID?
    private var instant = true
    private var hiddenWords = Set<String>()
    private let editor = SwipeEditor()
    private var keyboardHeight: NSLayoutConstraint?
    #if SWIPELAB_PERSONAL
    private lazy var personal = PersonalPanel(
        field: { [weak self] in self?.ordinaryField() },
        invalidate: { [weak self] in self?.setPage(.letters) }
    )

    // Re-read the document identity after evaluating traits and the editor
    // anchor. A missing trait must not grant access to private additions.
    private func ordinaryField() -> UUID? {
        let proxy = textDocumentProxy
        let id = proxy.documentIdentifier
        let content: UITextContentType? = proxy.textContentType ?? nil
        guard PersonalVocabulary.allows(
            secure: proxy.isSecureTextEntry,
            standardKeyboard: proxy.keyboardType == UIKeyboardType.default,
            correctionAllowed: proxy.autocorrectionType == UITextAutocorrectionType.default ||
                proxy.autocorrectionType == UITextAutocorrectionType.yes,
            spellingAllowed: proxy.spellCheckingType == UITextSpellCheckingType.default ||
                proxy.spellCheckingType == UITextSpellCheckingType.yes,
            markedContentType: content?.rawValue.isEmpty == false
        ), currentAnchor(proxy)?.document == id, textDocumentProxy.documentIdentifier == id
        else { return nil }
        return id
    }
    #endif

    override func viewDidLoad() {
        super.viewDidLoad()
        DispatchQueue.global(qos: .userInitiated).async { _ = kb_prepare() }
        view.backgroundColor = .secondarySystemBackground
        let root = UIStackView()
        root.axis = .vertical
        root.spacing = 4
        root.translatesAutoresizingMaskIntoConstraints = false
        view.addSubview(root)
        let guide = view.safeAreaLayoutGuide
        NSLayoutConstraint.activate([
            root.leadingAnchor.constraint(equalTo: guide.leadingAnchor, constant: 1),
            root.trailingAnchor.constraint(equalTo: guide.trailingAnchor, constant: -1),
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
        configure(once)
        once.accessibilityHint = "Choose the next swipe before inserting it. Then return to Instant."
        once.addAction(UIAction { [weak self] _ in
            guard let self = self else { return }
            self.board.cancelPan()
            if self.editor.pickOnce {
                self.discard()
            } else {
                self.editor.armPickOnce()
                self.showIdle()
            }
        }, for: .touchUpInside)
        strip.addArrangedSubview(once)
        strip.addArrangedSubview(suggestions)
        let onceWidth = once.widthAnchor.constraint(equalToConstant: 84)
        onceWidth.priority = .defaultHigh
        onceWidth.isActive = true
        mode.widthAnchor.constraint(equalToConstant: 70).isActive = true
        root.addArrangedSubview(strip)
        #if SWIPELAB_PERSONAL
        root.addArrangedSubview(personal.row)
        #endif
        root.addArrangedSubview(board)

        board.onBegin = { [weak self] in self?.beginSwipe() }
        board.onSwipe = { [weak self] xy in self?.endSwipe(xy) }
        board.onCancel = { [weak self] in self?.discard() }
        board.onTap = { [weak self] letter in self?.insertLiteral(letter) }

        let controls = UIStackView()
        controls.spacing = 5
        controls.distribution = .fill
        root.addArrangedSubview(controls)
        let space = key("space", label: "Space") { $0.insertLiteral(" ") }
        space.setContentHuggingPriority(.defaultLow, for: .horizontal)
        space.setContentCompressionResistancePriority(.defaultLow, for: .horizontal)
        configure(globe)
        globe.setImage(UIImage(systemName: "globe"), for: .normal)
        globe.accessibilityLabel = "Next keyboard"
        globe.addTarget(self, action: #selector(handleInputModeList(from:with:)), for: .allTouchEvents)
        configure(pageKey)
        pageKey.addAction(UIAction { [weak self] _ in
            guard let self = self else { return }
            self.setPage(self.page == .letters ? .numbers : .letters)
        }, for: .touchUpInside)
        configure(shift)
        shift.addAction(UIAction { [weak self] _ in
            guard let self = self else { return }
            if self.page != .letters {
                self.setPage(self.page == .numbers ? .symbols : .numbers)
                return
            }
            self.board.cancelPan()
            self.discard()
            self.manualShift = true
            self.setShift(!self.board.shifted)
        }, for: .touchUpInside)
        let enter = key("return", label: "Return") { $0.insertLiteral("\n") }
        let delete = key("", label: "Delete") { controller in
            #if SWIPELAB_PERSONAL
            if controller.personal.consumeBackspace() { return }
            #endif
            // A pending gesture or candidate strip consumes this explicit tap.
            let pending = controller.editor.isPending || controller.editor.pickOnce
            controller.board.cancelPan()
            controller.discard()
            if !pending { controller.textDocumentProxy.deleteBackward() }
            controller.refreshCase()
        }
        delete.setImage(UIImage(systemName: "delete.left"), for: .normal)
        for control in [globe, shift, pageKey, delete, enter] {
            control.backgroundColor = .systemGray4
        }
        board.installSideKeys(left: shift, right: delete)
        for item in [pageKey, globe, comma, space, period, enter] {
            controls.addArrangedSubview(item)
            if item !== space {
                let fraction: CGFloat = item === enter ? 0.20 : (item === pageKey ? 0.14 : 0.11)
                let width = item.widthAnchor.constraint(equalTo: controls.widthAnchor, multiplier: fraction)
                width.priority = .defaultHigh
                width.isActive = true
            }
        }
        controls.heightAnchor.constraint(equalTo: root.heightAnchor, multiplier: 0.18).isActive = true
        strip.heightAnchor.constraint(equalTo: root.heightAnchor, multiplier: 0.17).isActive = true
        reset()
    }

    override func viewWillAppear(_ animated: Bool) {
        super.viewWillAppear(animated)
        #if SWIPELAB_PERSONAL
        personal.setVisible(true)
        #endif
        if keyboardHeight == nil {
            let constraint = view.heightAnchor.constraint(equalToConstant: 274)
            constraint.priority = UILayoutPriority(999)
            constraint.isActive = true
            keyboardHeight = constraint
        }
        reset()
    }

    override func viewWillLayoutSubviews() {
        super.viewWillLayoutSubviews()
        globe.isHidden = !needsInputModeSwitchKey
        let base: CGFloat = traitCollection.verticalSizeClass == .compact ? 202 : 274
        #if SWIPELAB_PERSONAL
        keyboardHeight?.constant = base + 48
        #else
        keyboardHeight?.constant = base
        #endif
    }

    override func viewWillDisappear(_ animated: Bool) {
        #if SWIPELAB_PERSONAL
        personal.setVisible(false)
        #endif
        hiddenWords.removeAll()
        board.cancelPan()
        discard()
        currentDocument = nil
        super.viewWillDisappear(animated)
    }

    override func viewWillTransition(to size: CGSize, with coordinator: UIViewControllerTransitionCoordinator) {
        reset()
        #if SWIPELAB_PERSONAL
        personal.revoke()
        #endif
        super.viewWillTransition(to: size, with: coordinator)
    }

    override func selectionDidChange(_ textInput: UITextInput?) {
        super.selectionDidChange(textInput)
        reset()
        #if SWIPELAB_PERSONAL
        personal.refresh()
        #endif
    }

    override func textDidChange(_ textInput: UITextInput?) {
        super.textDidChange(textInput)
        reset()
        #if SWIPELAB_PERSONAL
        personal.refresh()
        #endif
    }

    private func configure(_ button: UIButton) {
        button.backgroundColor = .systemBackground
        button.layer.cornerRadius = 7
        button.layer.cornerCurve = .continuous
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

    private var capitalization: KeyboardCase {
        let proxy = textDocumentProxy
        switch proxy.keyboardType ?? .default {
        case .default, .asciiCapable, .namePhonePad: break
        default: return .literal
        }
        switch proxy.autocapitalizationType ?? .sentences {
        case .none: return .literal
        case .words: return .words
        case .allCharacters: return .uppercase
        default: return .sentences
        }
    }

    private func setPage(_ next: KeyboardPage) {
        board.cancelPan()
        discard()
        if next != page {
            page = next
            board.showSymbols(page.rows)
        }
        pageKey.setTitle(page == .letters ? "123" : "ABC", for: .normal)
        pageKey.accessibilityLabel = page == .letters ? "Numbers and punctuation" : "Letters"
        comma.isHidden = page != .letters
        period.isHidden = page != .letters
        refreshCase()
        showIdle()
    }

    private func refreshCase(swipe: Bool = false) {
        manualShift = false
        let proxy = textDocumentProxy
        setShift(page == .letters && capitalization.needsShift(
            before: proxy.documentContextBeforeInput, hasText: proxy.hasText, swipe: swipe))
    }

    private func setShift(_ enabled: Bool) {
        board.shifted = enabled
        shift.backgroundColor = enabled ? .systemBackground : .systemGray4
        if page == .letters {
            shift.setTitle(nil, for: .normal)
            shift.setImage(UIImage(systemName: enabled ? "shift.fill" : "shift"), for: .normal)
            shift.accessibilityLabel = "Shift"
            shift.accessibilityValue = enabled ? "On" : "Off"
        } else {
            shift.setImage(nil, for: .normal)
            shift.setTitle(page == .numbers ? "#+=" : "123", for: .normal)
            shift.accessibilityLabel = page == .numbers ? "More symbols" : "Numbers and punctuation"
            shift.accessibilityValue = nil
        }
    }

    private func reset() {
        let document = textDocumentProxy.documentIdentifier
        if currentDocument != document {
            hiddenWords.removeAll()
            currentDocument = document
            setPage(.letters)
        } else {
            board.cancelPan()
            discard()
            refreshCase()
        }
    }

    private func discard(_ message: String? = nil) {
        editor.cancel()
        showIdle(message)
    }

    private func showIdle(_ message: String? = nil) {
        for button in suggestions.arrangedSubviews { button.removeFromSuperview() }
        suggestions.isHidden = true
        status.isHidden = false
        mode.setTitle(instant ? "Instant" : "Pick", for: .normal)
        mode.accessibilityLabel = instant ? "Instant insertion" : "Pick a suggestion"
        mode.accessibilityValue = hiddenWords.isEmpty ? nil : "\(hiddenWords.count) hidden"
        once.isHidden = !instant || page != .letters
        once.setTitle(editor.pickOnce ? "Cancel" : "Pick once", for: .normal)
        once.accessibilityLabel = editor.pickOnce ? "Cancel Pick once" : "Pick once"
        let hint = page != .letters ? "Tap a character" :
            (editor.pickOnce ? "Swipe to choose" : instant ? "Swipe to insert" : "Tap to insert · Hold to hide")
        status.text = message ?? (hiddenWords.isEmpty || editor.pickOnce ? hint : "\(hiddenWords.count) hidden · Hold mode to reset")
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
        guard button.superview === suggestions,
              let word = button.title(for: .normal),
              editor.isChoosing(at: currentAnchor(textDocumentProxy)) else { return false }
        #if SWIPELAB_PERSONAL
        guard personal.canSwipe else { discard(); return false }
        if personal.contains(word) { return personal.removeCandidate(word) }
        #endif
        hiddenWords.insert(word.lowercased())
        announce("Hid \(word). Hold the mode button to reset.")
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
        #if SWIPELAB_PERSONAL
        guard personal.canSwipe else { discard(); return }
        #endif
        if !manualShift { refreshCase(swipe: true) }
        editor.begin(at: currentAnchor(textDocumentProxy), instant: instant, shifted: board.shifted,
                     uppercaseAll: board.shifted && capitalization == .uppercase)
        showIdle()
        if !editor.isPending { discard("Check cursor or tap to spell") }
    }

    private func endSwipe(_ xy: [Float]) {
        #if SWIPELAB_PERSONAL
        guard personal.canSwipe else { discard(); return }
        #endif
        guard let request = editor.lift(at: currentAnchor(textDocumentProxy)) else { return }
        #if SWIPELAB_PERSONAL
        let words = Ranker.words(for: xy, preceding: request.preceding, hidden: hiddenWords,
                                 personal: personal.payload)
        guard personal.canSwipe else { discard(); return }
        #else
        let words = Ranker.words(for: xy, preceding: request.preceding, hidden: hiddenWords)
        #endif
        let proxy = textDocumentProxy
        let result = editor.complete(request.token, words: words, at: currentAnchor(proxy)) {
            proxy.insertText($0)
        }
        handle(result, token: request.token)
    }

    private func choose(_ word: String, token: UUID) {
        #if SWIPELAB_PERSONAL
        guard personal.canSwipe else { discard(); return }
        #endif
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
            refreshCase()
        case .choices(let words):
            once.isHidden = true
            status.isHidden = true
            suggestions.isHidden = false
            for word in words {
                let shown = displayWord(word)
                let button = key(shown, label: "Insert " + shown) { $0.choose(word, token: token) }
                enableHold(button, action: #selector(heldCandidate(_:)))
                #if SWIPELAB_PERSONAL
                let custom = personal.contains(word)
                #else
                let custom = false
                #endif
                button.accessibilityHint = custom ? "Hold to remove this personal word." :
                    "Hold to hide for this keyboard session."
                let action = (custom ? "Remove personal word " : "Hide ") + shown
                button.accessibilityCustomActions = [
                    UIAccessibilityCustomAction(name: action) { [weak self, weak button] _ in
                        guard let self = self, let button = button else { return false }
                        return self.hideCandidate(button)
                    }
                ]
                suggestions.addArrangedSubview(button)
            }
        }
    }

    private func displayWord(_ word: String) -> String {
        SwipeEditor.display(word, shifted: board.shifted, uppercaseAll: board.shifted && capitalization == .uppercase)
    }

    private func insertLiteral(_ letter: String) {
        board.cancelPan()
        discard()
        let value = board.shifted ? letter.uppercased() : letter
        #if SWIPELAB_PERSONAL
        if personal.consume(value) {
            setShift(false)
            return
        }
        #endif
        let next = page.afterInserting(letter)
        textDocumentProxy.insertText(value)
        if page != next { setPage(next) } else { refreshCase() }
    }
}
