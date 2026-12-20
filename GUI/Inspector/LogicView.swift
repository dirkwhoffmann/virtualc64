// -----------------------------------------------------------------------------
// This file is part of VirtualC64
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the GNU General Public License v3
//
// See https://www.gnu.org for license information
// -----------------------------------------------------------------------------

/* Displays the most recent CPU cycles recorded by the logic analyzer. Each
 * cycle is drawn as two columns: one for each clock phase. In the first phase
 * (phi1), VICII accesses the bus. In the second one (phi2), the bus belongs to
 * the CPU, unless VICII has taken it over.
 *
 * The top row shows the cycle numbers and the bus accesses. It is followed by
 * the address bus, the data bus, and the four probes.
 */
@MainActor
class LogicView: NSView {

    // Number of displayed CPU cycles (a bit more than four lines)
    static let cycles = 256

    // Number of columns (two per cycle)
    static let columns = 2 * cycles

    // Number of signal rows
    static let rows = 2 + 4

    // Reference to the panel this view is embedded in
    @IBOutlet weak var inspector: LogicAnalyzerInspector!

    // The displayed samples (oldest first). If there are too few of them, the
    // first columns stay empty.
    var samples: [LogicAnalyzerSample] = []

    // Bit width of the signal in each row (0 = unconnected)
    var bits = [ 16, 8, 0, 0, 0, 0 ]

    // Colors of the VICII accesses (same as in the X-Ray panel)
    var xrayColors: [NSColor] = []

    // Number formatter
    let formatter = LogicViewFormatter()

    // Fonts
    let mono = NSFont.monospacedSystemFont(ofSize: 10, weight: .regular)
    let system = NSFont.systemFont(ofSize: 11)

    // The rows are counted from the top
    override var isFlipped: Bool { return true }

    var dx: CGFloat { return bounds.width / CGFloat(LogicView.columns) }
    var dy: CGFloat { return bounds.height / CGFloat(LogicView.rows + 1) }

    func update() {

        needsDisplay = true
    }

    //
    // Managing the data source
    //

    func cacheData() {

        guard let emu = inspector?.emu else { return }

        let la = emu.logicAnalyzer!
        la.cacheTrace()

        let count = min(la.traceCount, LogicView.cycles)
        samples = (0..<count).reversed().map { la.traceSample($0) }

        for i in 0..<4 {

            switch Probe(rawValue: emu.get(Opt(rawValue: Opt.LA_PROBE0.rawValue + i)!)) {
            case .NONE?, nil:   bits[2 + i] = 0
            case .MEMORY?:      bits[2 + i] = 8
            default:            bits[2 + i] = 1
            }
        }

        xrayColors = (0..<6).map { nr in
            let bgr = emu.get(Opt(rawValue: Opt.XRAY_COLOR0.rawValue + nr)!)
            return NSColor(r: bgr & 0xFF, g: (bgr >> 8) & 0xFF, b: (bgr >> 16) & 0xFF)
        }
    }

    // The column and row below the mouse pointer (nil if outside)
    var hovered: (column: Int, row: Int?)?
    private var trackingArea: NSTrackingArea?

    func isPhi1(_ column: Int) -> Bool { return column % 2 == 0 }

    func sample(_ column: Int) -> LogicAnalyzerSample? {

        let index = column / 2 - (LogicView.cycles - samples.count)
        return column >= 0 && index >= 0 && index < samples.count ? samples[index] : nil
    }

    func owner(_ column: Int) -> BusOwner {

        guard let s = sample(column) else { return .NONE }
        return isPhi1(column) ? s.ownerPhi1 : s.owner
    }

    func value(_ row: Int, _ column: Int) -> Int? {

        guard let s = sample(column) else { return nil }

        // A floating bus has no value
        if row < 2 && owner(column) == .NONE { return nil }

        switch row {
        case 0:  return Int(isPhi1(column) ? s.addrPhi1 : s.addrPhi2)
        case 1:  return Int(isPhi1(column) ? s.dataPhi1 : s.dataPhi2)
        default:
            let values = [ s.values.0, s.values.1, s.values.2, s.values.3 ]
            return values[row - 2] >= 0 ? Int(values[row - 2]) : nil
        }
    }

    func sameCycle(_ column1: Int, _ column2: Int) -> Bool {

        return column1 / 2 == column2 / 2 && sample(column1) != nil && sample(column2) != nil
    }

    func accessLabel(_ column: Int) -> String {

        let vicii = [ "REF", "IDLE", "C", "G", "P", "S" ]
        guard let s = sample(column) else { return "" }

        switch owner(column) {

        case .VICII:

            let access = (isPhi1(column) ? s.accessPhi1 : s.accessPhi2).rawValue
            return access < vicii.count ? vicii[access] : ""

        case .CPU:

            return s.read ? "READ" : "WRITE"

        default:

            // The CPU stops in phi2 while BA is low (bit 3 of the control lines)
            return !isPhi1(column) && s.lines & (1 << 3) == 0 ? "WAIT" : ""
        }
    }

    // Returns the first column after 'column' that does not belong to the same group
    func endOf(_ column: Int, _ belongs: (Int) -> Bool) -> Int {

        var result = column + 1
        while result < LogicView.columns && belongs(result) { result += 1 }
        return result
    }

    func label(_ row: Int, _ column: Int) -> String {

        guard let v = value(row, column) else { return "" }

        if row == 0 && inspector.busSymbolic.state == .on, let s = sample(column) {
            return LogicAnalyzerProxy.symbolize(v, type: isPhi1(column) ? s.typePhi1 : s.typePhi2)
        }
        return formatter.string(from: v, bitWidth: bits[row])
    }

    //
    // Tracking the mouse
    //

    override func updateTrackingAreas() {

        super.updateTrackingAreas()

        if let area = trackingArea { removeTrackingArea(area) }
        trackingArea = NSTrackingArea(rect: .zero,
                                      options: [.mouseMoved, .mouseEnteredAndExited,
                                                .activeAlways, .inVisibleRect],
                                      owner: self, userInfo: nil)
        addTrackingArea(trackingArea!)
    }

    override func mouseMoved(with event: NSEvent) {

        let p = convert(event.locationInWindow, from: nil)

        if bounds.contains(p) {

            // The view is flipped: the header occupies the topmost row
            let column = min(Int(p.x / dx), LogicView.columns - 1)
            let row = Int(p.y / dy) - 1
            hovered = (column, (0..<LogicView.rows).contains(row) ? row : nil)

        } else {

            hovered = nil
        }
        inspector.updateInfo()
    }

    override func mouseExited(with event: NSEvent) {

        hovered = nil
        inspector.updateInfo()
    }

    // Describes the sample below the mouse pointer (empty if there is none)
    func hoverText() -> String {

        guard let (column, row) = hovered, let s = sample(column) else { return "" }

        var fmt = ""
        if inspector.hex {
            fmt = inspector.padding ? "%X:%03X:%03X" : "%X:%X:%X"
        } else {
            fmt = inspector.padding ? "%d:%03d:%03d" : "%d:%d:%d"
        }
        var result = String(format: fmt, s.frame, s.vpos, s.hpos)
        result += isPhi1(column) ? " (\u{03C6}1)" : " (\u{03C6}2)"

        if let row = row, value(row, column) != nil {
            result += "   Value: " + label(row, column)
        }
        return result
    }

    //
    // Drawing
    //

    override func draw(_ dirtyRect: NSRect) {

        super.draw(dirtyRect)

        guard inspector != nil, dx > 0, dy > 0 else { return }

        formatter.hex = inspector.hex
        formatter.padding = inspector.padding

        // Determine the visible columns. Don't start inside a CPU cycle.
        var first = min(max(Int(dirtyRect.minX / dx), 0), LogicView.columns - 1)
        let last = min(max(Int(dirtyRect.maxX / dx), 0), LogicView.columns - 1)
        if !isPhi1(first) { first -= 1 }

        drawGrid(first, last)
        drawHeader(first, last)

        for row in 0..<LogicView.rows {

            if bits[row] == 1 { drawSignal(row, first, last) }
            if bits[row] > 1 { drawBus(row, first, last) }
        }
    }

    func drawGrid(_ first: Int, _ last: Int) {

        for i in max(first, 1)...max(last, 1) {

            let path = NSBezierPath()
            path.lineWidth = 0.5

            if !isPhi1(i) {

                // Only separate the clock phases if there is enough space
                if dx < 8 { continue }
                path.setLineDash([2, 2], count: 2, phase: 0)
            }
            path.move(to: NSPoint(x: CGFloat(i) * dx, y: 0))
            path.line(to: NSPoint(x: CGFloat(i) * dx, y: bounds.height))
            NSColor.tertiaryLabelColor.setStroke()
            path.stroke()
        }
    }

    func drawHeader(_ first: Int, _ last: Int) {

        // Number the CPU cycles
        var i = first
        while i <= last {

            let start = i
            let next = endOf(i) { self.sameCycle(start, $0) }
            if let s = sample(i) {
                drawText(formatter.string(from: s.hpos, bitWidth: 8),
                         in: NSRect(x: CGFloat(i) * dx, y: 0, width: CGFloat(next - i) * dx, height: 0.5 * dy),
                         font: system)
            }
            i = next
        }

        // Show who accesses the bus. VICII accesses appear in the X-Ray colors.
        for i in first...last {

            guard let s = sample(i) else { continue }

            if owner(i) == .VICII {

                let access = (isPhi1(i) ? s.accessPhi1 : s.accessPhi2).rawValue
                if access < xrayColors.count {
                    xrayColors[access].setFill()
                    NSRect(x: CGFloat(i) * dx, y: 0.5 * dy - 2, width: dx, height: 4).fill()
                }
            }
            drawText(accessLabel(i), in: NSRect(x: CGFloat(i) * dx, y: 0.5 * dy, width: dx, height: 0.5 * dy), font: system)
        }
    }

    func drawBus(_ row: Int, _ first: Int, _ last: Int) {

        let margin = max(0, (dy - 24) / 2)

        NSColor.labelColor.setStroke()

        var i = first
        while i <= last {

            let start = i
            let curr = value(row, i)

            // Draw equal values once per CPU cycle
            let next = endOf(i) { self.sameCycle(start, $0) && self.value(row, $0) == curr }
            defer { i = next }

            let r = NSRect(x: CGFloat(i) * dx, y: CGFloat(row + 1) * dy + margin,
                           width: CGFloat(next - i) * dx, height: dy - 2 * margin)

            let path = NSBezierPath()
            path.lineWidth = 1.5

            guard let curr = curr else {

                path.move(to: NSPoint(x: r.minX, y: r.midY))
                path.line(to: NSPoint(x: r.maxX, y: r.midY))
                path.stroke()
                continue
            }

            // Draw an open hexagon. Cells with the same value are joined.
            let joinL = i > 0 && value(row, i - 1) == curr
            let joinR = next < LogicView.columns && value(row, next) == curr
            let notch = min(4, 0.2 * r.width)

            for edge in [r.minY, r.maxY] {

                path.move(to: NSPoint(x: r.minX, y: joinL ? edge : r.midY))
                path.line(to: NSPoint(x: r.minX + notch, y: edge))
                path.line(to: NSPoint(x: r.maxX - notch, y: edge))
                path.line(to: NSPoint(x: r.maxX, y: joinR ? edge : r.midY))
            }
            path.stroke()

            drawText(label(row, i), in: r, font: mono)
        }
    }

    func drawSignal(_ row: Int, _ first: Int, _ last: Int) {

        let margin = max(2, (dy - 16) / 2)
        let top = CGFloat(row + 1) * dy + margin
        let bottom = CGFloat(row + 2) * dy - margin

        func level(_ v: Int?) -> CGFloat { return v == nil ? 0.5 * (top + bottom) : v != 0 ? top : bottom }

        NSColor.labelColor.setStroke()

        var i = first
        while i <= last {

            let curr = value(row, i)
            let next = endOf(i) { self.value(row, $0) == curr }

            let path = NSBezierPath()
            path.lineWidth = 1.5
            path.move(to: NSPoint(x: CGFloat(i) * dx, y: level(curr)))
            path.line(to: NSPoint(x: CGFloat(next) * dx, y: level(curr)))
            if next < LogicView.columns { path.line(to: NSPoint(x: CGFloat(next) * dx, y: level(value(row, next)))) }
            path.stroke()

            i = next
        }
    }

    func drawText(_ text: String, in rect: NSRect, font: NSFont) {

        if text.isEmpty { return }

        let attributes: [NSAttributedString.Key: Any] = [ .font: font, .foregroundColor: NSColor.labelColor ]
        let string = NSAttributedString(string: text, attributes: attributes)
        let size = string.size()

        // Text that does not fit is skipped
        if size.width > rect.width - 2 || size.height > rect.height { return }

        string.draw(at: NSPoint(x: rect.midX - size.width / 2, y: rect.midY - size.height / 2))
    }
}
