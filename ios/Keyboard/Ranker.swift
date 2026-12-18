// SPDX-License-Identifier: Apache-2.0
import Foundation

enum Ranker {
    /// One interleaved (x, y) pair per point, measured in key widths and row heights.
    static func words(for xy: [Float], preceding: String, hidden: Set<String>, personal: String = "") -> [String] {
        guard xy.count >= 4, xy.count <= 2048, xy.count.isMultiple(of: 2),
              personal.utf8.count <= 799 else { return [] }
        let blocked = hidden.sorted().joined(separator: "\n")
        let capacity = 256
        var output = [CChar](repeating: 0, count: capacity)
        let count: Int32 = output.withUnsafeMutableBufferPointer { buffer in
            xy.withUnsafeBufferPointer { points in
                preceding.withCString { context in
                    blocked.withCString { vetoes in
                        #if SWIPELAB_PERSONAL
                        if !personal.isEmpty {
                            return personal.withCString { entries in
                                kb_rank_mobile_personal(points.baseAddress!, Int32(points.count / 2),
                                    context, vetoes, buffer.baseAddress!, Int32(capacity),
                                    entries, Int32(personal.utf8.count))
                            }
                        }
                        #else
                        guard personal.isEmpty else { return Int32(0) }
                        #endif
                        return kb_rank_filtered(points.baseAddress!, Int32(points.count / 2),
                                         context, vetoes, buffer.baseAddress!, Int32(capacity))
                    }
                }
            }
        }
        guard count > 0 else { return [] }
        output[capacity - 1] = 0
        return String(cString: output).split(separator: "\n")
            .prefix(min(3, Int(count))).map { String($0) }
    }
}
