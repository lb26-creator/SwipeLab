// SPDX-License-Identifier: Apache-2.0
import UIKit

/// A pan cancels the underlying tap before touch-up. The visual trail and ranking
/// coordinates use the same bounds as the buttons, including after rotation.
final class LetterBoard: UIView {
    var onTap: ((String) -> Void)?
    var onBegin: (() -> Void)?
    var onSwipe: (([Float]) -> Void)?
    var onCancel: (() -> Void)?
    var shifted = false {
        didSet { updateLabels() }
    }
    private let rows = ["qwertyuiop", "asdfghjkl", "zxcvbnm"]
    private var keys: [(button: UIButton, letter: String, center: CGPoint)] = []
    private let trail = CAShapeLayer()
    private var points: [Float] = []
    private var pan: UIPanGestureRecognizer!
    private var previousSize: CGSize = .zero

    override init(frame: CGRect) {
        super.init(frame: frame)
        for (index, row) in rows.enumerated() {
            for (column, character) in row.enumerated() {
                let letter = String(character)
                let button = UIButton(type: .system)
                button.backgroundColor = .systemBackground
                button.tintColor = .label
                button.titleLabel?.font = .systemFont(ofSize: 21)
                button.layer.cornerRadius = 6
                button.addAction(UIAction { [weak self] _ in self?.onTap?(letter) },
                                 for: .touchUpInside)
                addSubview(button)
                let x = (10 - CGFloat(row.count)) / 2 + CGFloat(column) + 0.5
                keys.append((button, letter, CGPoint(x: x, y: CGFloat(index) + 0.5)))
            }
        }
        updateLabels()
        trail.strokeColor = UIColor.systemIndigo.withAlphaComponent(0.62).cgColor
        trail.fillColor = nil
        trail.lineCap = .round
        trail.lineJoin = .round
        trail.lineWidth = 5
        layer.addSublayer(trail)
        pan = UIPanGestureRecognizer(target: self, action: #selector(track(_:)))
        pan.maximumNumberOfTouches = 1
        pan.cancelsTouchesInView = true
        addGestureRecognizer(pan)
    }

    required init?(coder: NSCoder) { fatalError("No storyboard") }

    private func updateLabels() {
        for key in keys {
            key.button.setTitle(shifted ? key.letter.uppercased() : key.letter, for: .normal)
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
        for key in keys {
            let box = CGRect(x: (key.center.x - 0.5) * width, y: (key.center.y - 0.5) * height,
                             width: width, height: height)
            key.button.frame = box.insetBy(dx: 2, dy: 3)
        }
        trail.frame = bounds
    }

    func cancelPan() {
        if !points.isEmpty {
            pan.isEnabled = false
            pan.isEnabled = true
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
        guard bounds.width > 0, bounds.height > 0 else { return }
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
