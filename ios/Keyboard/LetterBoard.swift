// SPDX-License-Identifier: Apache-2.0
import UIKit

/// Letter tiles keep full tapping areas, even across the visible gutters.
/// The calibrated ten-column geometry is unchanged when shift/delete are present.
final class LetterBoard: UIView, UIGestureRecognizerDelegate {
    private final class Tile: UIButton {
        var hitInset = CGSize.zero
        override func point(inside point: CGPoint, with event: UIEvent?) -> Bool {
            bounds.insetBy(dx: -hitInset.width, dy: -hitInset.height).contains(point)
        }
    }

    var onTap: ((String) -> Void)?
    var onBegin: (() -> Void)?
    var onSwipe: (([Float]) -> Void)?
    var onCancel: (() -> Void)?
    var shifted = false {
        didSet { if oldValue != shifted { updateLabels() } }
    }
    private var rows = ["qwertyuiop", "asdfghjkl", "zxcvbnm"]
    private var keys: [(button: Tile, character: String, center: CGPoint, units: CGFloat)] = []
    private weak var leftKey: UIButton?
    private weak var rightKey: UIButton?
    private var hasLetters = true
    private let trail = CAShapeLayer()
    private var points: [Float] = []
    private var pan: UIPanGestureRecognizer!
    private var previousSize: CGSize = .zero

    override init(frame: CGRect) {
        super.init(frame: frame)
        makeTiles()
        trail.strokeColor = UIColor.systemBlue.withAlphaComponent(0.64).cgColor
        trail.fillColor = nil
        trail.lineCap = .round
        trail.lineJoin = .round
        trail.lineWidth = 5
        layer.addSublayer(trail)
        pan = UIPanGestureRecognizer(target: self, action: #selector(track(_:)))
        pan.maximumNumberOfTouches = 1
        pan.cancelsTouchesInView = true
        pan.delegate = self
        addGestureRecognizer(pan)
    }

    required init?(coder: NSCoder) { fatalError("No storyboard") }

    func installSideKeys(left: UIButton, right: UIButton) {
        addSubview(left)
        addSubview(right)
        leftKey = left
        rightKey = right
        setNeedsLayout()
    }

    // Swipes can cross action keys but must never begin on one of them.
    func gestureRecognizer(_ gestureRecognizer: UIGestureRecognizer, shouldReceive touch: UITouch) -> Bool {
        guard hasLetters, let target = touch.view else { return false }
        if let left = leftKey, target.isDescendant(of: left) { return false }
        if let right = rightKey, target.isDescendant(of: right) { return false }
        return true
    }

    func showSymbols(_ symbols: [String]?) {
        cancelPan()
        hasLetters = symbols == nil
        pan.isEnabled = hasLetters
        rows = symbols ?? ["qwertyuiop", "asdfghjkl", "zxcvbnm"]
        makeTiles()
        layer.addSublayer(trail)
        setNeedsLayout()
    }

    private func makeTiles() {
        for key in keys { key.button.removeFromSuperview() }
        keys.removeAll()
        for (index, row) in rows.enumerated() {
            let units = index == 2 && !hasLetters ? 7 / CGFloat(row.count) : 1
            for (column, character) in row.enumerated() {
                let value = String(character)
                let button = Tile(type: .system)
                button.backgroundColor = .systemBackground
                button.tintColor = .label
                button.titleLabel?.font = .systemFont(ofSize: hasLetters ? 23 : 22)
                button.titleLabel?.adjustsFontSizeToFitWidth = true
                button.layer.cornerRadius = 6
                button.layer.cornerCurve = .continuous
                button.accessibilityTraits.insert(.keyboardKey)
                button.addAction(UIAction { [weak self] _ in self?.onTap?(value) },
                                 for: .touchUpInside)
                addSubview(button)
                let x = (10 - CGFloat(row.count) * units) / 2 + (CGFloat(column) + 0.5) * units
                keys.append((button, value, CGPoint(x: x, y: CGFloat(index) + 0.5), units))
            }
        }
        updateLabels()
    }

    private func updateLabels() {
        for key in keys {
            let value = hasLetters && shifted ? key.character.uppercased() : key.character
            key.button.setTitle(value, for: .normal)
            key.button.accessibilityLabel = value
        }
    }

    override func layoutSubviews() {
        super.layoutSubviews()
        if previousSize != bounds.size {
            previousSize = bounds.size
            cancelPan()
        }
        let width = bounds.width / 10
        let height = bounds.height / 3
        let inset = CGSize(width: min(3, width * 0.07), height: min(4, height * 0.08))
        for key in keys {
            let box = CGRect(x: (key.center.x - key.units / 2) * width,
                             y: (key.center.y - 0.5) * height,
                             width: key.units * width, height: height)
            key.button.frame = box.insetBy(dx: inset.width, dy: inset.height)
            key.button.hitInset = inset
        }
        let side = CGRect(x: inset.width, y: 2 * height + inset.height,
                          width: 1.38 * width - 2 * inset.width, height: height - 2 * inset.height)
        leftKey?.frame = side
        rightKey?.frame = side.offsetBy(dx: 8.62 * width, dy: 0)
        trail.frame = bounds
    }

    func cancelPan() {
        if !points.isEmpty {
            pan.isEnabled = false
            pan.isEnabled = hasLetters
            clearTrail()
        }
    }

    private func clearTrail() {
        points.removeAll(keepingCapacity: false)
        trail.path = nil
    }

    private func append(_ p: CGPoint) {
        let x = Float(max(0, min(10, p.x * 10 / bounds.width)))
        let y = Float(max(0, min(3, p.y * 3 / bounds.height)))
        points.append(contentsOf: [x, y])
    }

    @objc private func track(_ gesture: UIPanGestureRecognizer) {
        guard bounds.width > 0, bounds.height > 0, hasLetters else { return }
        let p = gesture.location(in: self)
        switch gesture.state {
        case .began:
            clearTrail()
            onBegin?()
            let delta = gesture.translation(in: self)
            append(CGPoint(x: p.x - delta.x, y: p.y - delta.y))
            append(p)
        case .changed:
            if points.count < 508 { append(p) }
        case .ended:
            guard !points.isEmpty else { return }
            append(p)
            let trace = points
            clearTrail()
            onSwipe?(trace)
            return
        default:
            clearTrail()
            onCancel?()
            return
        }
        let line = UIBezierPath()
        for i in stride(from: 0, to: points.count, by: 2) {
            let point = CGPoint(x: CGFloat(points[i]) * bounds.width / 10,
                                y: CGFloat(points[i + 1]) * bounds.height / 3)
            if i == 0 { line.move(to: point) } else { line.addLine(to: point) }
        }
        trail.path = line.cgPath
    }
}
