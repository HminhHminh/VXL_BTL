"""SVG diagram generators for the Automatic, Manual, and Tuning FSMs.

Used by build.py inside report body templates via D["auto_svg"](),
D["manual_svg"](), and D["tuning_svg"](). Plain Python standard library only.
"""

from html import escape

FONT_FAMILY = "Cambria, 'Times New Roman', serif"
STATE_FILL = "#eaf1fb"
STATE_STROKE = "#1f4e8c"
TEXT_COLOR = "#111111"
MUTED_STROKE = "#7a98bf"
NOTE_FILL = "#fff7e8"
NOTE_STROKE = "#c77d00"

COLOR_MAP = {
    "R": "#b71c1c",
    "G": "#1b5e20",
    "A": "#b26a00",
}


def _svg_wrap(width, height, marker_id, inner):
    return (
        f'<svg viewBox="0 0 {width} {height}" width="{width}" '
        f'style="height:auto" xmlns="http://www.w3.org/2000/svg" '
        f'font-family="{FONT_FAMILY}" font-size="11" fill="{TEXT_COLOR}">'
        f'<defs>'
        f'<marker id="{marker_id}" viewBox="0 0 10 10" refX="10" refY="5" '
        f'markerWidth="6.5" markerHeight="6.5" orient="auto-start-reverse">'
        f'<path d="M 0 1 L 10 5 L 0 9 z" fill="{STATE_STROKE}"/>'
        f'</marker>'
        f'</defs>'
        f'{inner}'
        f'</svg>'
    )


def _state_box(x, y, w, h, title, pair=None, subtitle=None):
    cx = x + w / 2
    out = [
        f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="8" ry="8" '
        f'fill="{STATE_FILL}" stroke="{STATE_STROKE}" stroke-width="1.4"/>',
        f'<text x="{cx:g}" y="{y + 19}" text-anchor="middle" '
        f'font-weight="bold">{escape(title)}</text>',
    ]
    if pair is not None:
        p1, p2 = pair
        c1 = COLOR_MAP.get(p1[0], TEXT_COLOR)
        c2 = COLOR_MAP.get(p2[0], TEXT_COLOR)
        out.append(
            f'<text x="{cx:g}" y="{y + 36}" text-anchor="middle" font-weight="bold">'
            f'<tspan fill="{c1}">{escape(p1)}</tspan>'
            f'<tspan fill="#555555">  |  </tspan>'
            f'<tspan fill="{c2}">{escape(p2)}</tspan>'
            f'</text>'
        )
    elif subtitle is not None:
        out.append(
            f'<text x="{cx:g}" y="{y + 36}" text-anchor="middle" '
            f'fill="#333333">{escape(subtitle)}</text>'
        )
    return "".join(out)


def _arrow(d, marker_id):
    return (
        f'<path d="{d}" fill="none" stroke="{STATE_STROKE}" '
        f'stroke-width="1.35" marker-end="url(#{marker_id})"/>'
    )


def _four_state_cycle_svg(marker_id, states, labels, exit_label):
    """Build a 4-state clockwise square FSM diagram with an initial dot and mode exit."""
    w, h = 640, 264
    bw, bh = 156, 48

    # Top-left, top-right, bottom-right, bottom-left box origins
    coords = [
        (48, 28),
        (328, 28),
        (328, 184),
        (48, 184),
    ]

    parts = []

    # Dashed group frame indicating BTN_1 exits from any state in this mode
    parts.append(
        f'<rect x="38" y="14" width="458" height="234" rx="10" ry="10" '
        f'fill="none" stroke="{MUTED_STROKE}" stroke-width="1.1" '
        f'stroke-dasharray="5,4"/>'
    )

    # Initial-state dot + arrow to first state (top-left)
    parts.append(f'<circle cx="16" cy="52" r="5" fill="{STATE_STROKE}"/>')
    parts.append(_arrow("M 21 52 L 48 52", marker_id))

    # State boxes
    for (x, y), (name, pair) in zip(coords, states):
        parts.append(_state_box(x, y, bw, bh, name, pair=pair))

    # Cycle arrows: TL -> TR, TR -> BR, BR -> BL, BL -> TL
    parts.append(_arrow("M 204 52 L 328 52", marker_id))
    parts.append(_arrow("M 406 76 L 406 184", marker_id))
    parts.append(_arrow("M 328 208 L 204 208", marker_id))
    parts.append(_arrow("M 126 184 L 126 76", marker_id))

    # Transition labels positioned with generous clearance
    parts.append(
        f'<text x="266" y="44" text-anchor="middle">{escape(labels[0])}</text>'
    )
    parts.append(
        f'<text x="396" y="134" text-anchor="end">{escape(labels[1])}</text>'
    )
    parts.append(
        f'<text x="266" y="200" text-anchor="middle">{escape(labels[2])}</text>'
    )
    parts.append(
        f'<text x="136" y="134" text-anchor="start">{escape(labels[3])}</text>'
    )

    # Mode-exit arrow on the right edge of the frame
    parts.append(_arrow("M 496 130 L 628 130", marker_id))
    parts.append(
        f'<text x="562" y="121" text-anchor="middle" font-weight="bold">'
        f'{escape(exit_label)}</text>'
    )

    return _svg_wrap(w, h, marker_id, "".join(parts))


def auto_svg():
    """Return SVG diagram for the Automatic mode FSM."""
    states = [
        ("AUTO_RED1_GREEN2", ("R1", "G2")),
        ("AUTO_RED1_AMBER2", ("R1", "A2")),
        ("AUTO_GREEN1_RED2", ("G1", "R2")),
        ("AUTO_AMBER1_RED2", ("A1", "R2")),
    ]
    labels = [
        "after T_GREEN",
        "after T_AMBER",
        "after T_GREEN",
        "after T_AMBER",
    ]
    return _four_state_cycle_svg("arr-auto", states, labels, "BTN_1 \u2192 MANUAL")


def manual_svg():
    """Return SVG diagram for the Manual mode FSM."""
    states = [
        ("MAN_RED1_GREEN2", ("R1", "G2")),
        ("MAN_RED1_AMBER2", ("R1", "A2")),
        ("MAN_GREEN1_RED2", ("G1", "R2")),
        ("MAN_AMBER1_RED2", ("A1", "R2")),
    ]
    labels = [
        "BTN_2",
        "after 2 s",
        "BTN_2",
        "after 2 s",
    ]
    return _four_state_cycle_svg("arr-manual", states, labels, "BTN_1 \u2192 TUNING")


def tuning_svg():
    """Return SVG diagram for the Tuning mode FSM."""
    w, h = 640, 232
    marker_id = "arr-tuning"
    bw, bh = 112, 48

    parts = []

    # Dashed group frame around all three tuning states
    parts.append(
        f'<rect x="40" y="46" width="468" height="118" rx="10" ry="10" '
        f'fill="none" stroke="{MUTED_STROKE}" stroke-width="1.1" '
        f'stroke-dasharray="5,4"/>'
    )

    # Self-loop on top of the mode frame (applies to any tuning state)
    parts.append(_arrow("M 250 46 C 250 22, 298 22, 298 46", marker_id))
    parts.append(
        f'<text x="274" y="16" text-anchor="middle">'
        f'{escape("BTN_3 +1 s / BTN_4 tap \u22121 s")}</text>'
    )

    # Initial-state dot + arrow to TUNE_RED
    parts.append(f'<circle cx="16" cy="90" r="5" fill="{STATE_STROKE}"/>')
    parts.append(_arrow("M 21 90 L 50 90", marker_id))

    # Three tuning states
    parts.append(_state_box(50, 66, bw, bh, "TUNE_RED", subtitle="Edit Red"))
    parts.append(_state_box(218, 66, bw, bh, "TUNE_GREEN", subtitle="Edit Green"))
    parts.append(_state_box(386, 66, bw, bh, "TUNE_AMBER", subtitle="Edit Amber"))

    # Cycle arrows with BTN_2
    parts.append(_arrow("M 162 90 L 218 90", marker_id))
    parts.append(_arrow("M 330 90 L 386 90", marker_id))
    parts.append(_arrow("M 442 114 L 442 148 L 106 148 L 106 114", marker_id))

    parts.append('<text x="190" y="82" text-anchor="middle">BTN_2</text>')
    parts.append('<text x="358" y="82" text-anchor="middle">BTN_2</text>')
    parts.append('<text x="274" y="141" text-anchor="middle">BTN_2</text>')

    # Mode-exit arrow on the right edge of the frame
    parts.append(_arrow("M 508 105 L 628 105", marker_id))
    parts.append(
        f'<text x="568" y="96" text-anchor="middle" font-weight="bold">'
        f'{escape("BTN_1 \u2192 AUTO")}</text>'
    )

    # Bottom note box for save/validation rule and 2 Hz amber blink
    parts.append(
        f'<rect x="40" y="176" width="468" height="44" rx="6" ry="6" '
        f'fill="{NOTE_FILL}" stroke="{NOTE_STROKE}" stroke-width="1.1"/>'
    )
    parts.append(
        f'<text x="274" y="194" text-anchor="middle" font-weight="bold">'
        f'{escape("BTN_4 hold 1 s: save if R = G + A, else ERR")}</text>'
    )
    parts.append(
        f'<text x="274" y="211" text-anchor="middle" fill="#444444">'
        f'{escape("Both roads blink AMBER at 2 Hz (250 ms); BTN_1 discards unsaved edits")}</text>'
    )

    return _svg_wrap(w, h, marker_id, "".join(parts))


def mode_svg():
    """Return SVG diagram for the top-level mode-switching FSM (BTN_1 cycles modes)."""
    w, h = 640, 190
    m = "arr-mode"
    bw, bh = 132, 52
    p = []
    p.append(f'<circle cx="16" cy="70" r="5" fill="{STATE_STROKE}"/>')
    p.append(_arrow("M 21 70 L 44 70", m))
    p.append(f'<text x="18" y="50" font-size="10" fill="#555555">reset</text>')
    p.append(_state_box(44, 44, bw, bh, "MODE_AUTO", subtitle="4-phase timed cycle"))
    p.append(_state_box(254, 44, bw, bh, "MODE_MANUAL", subtitle="BTN_2 + 2 s amber"))
    p.append(_state_box(464, 44, bw, bh, "MODE_TUNING", subtitle="edit R / G / A"))
    p.append(_arrow("M 176 70 L 254 70", m))
    p.append(_arrow("M 386 70 L 464 70", m))
    p.append(_arrow("M 530 96 L 530 140 L 110 140 L 110 96", m))
    p.append('<text x="215" y="62" text-anchor="middle" font-weight="bold">BTN_1</text>')
    p.append('<text x="425" y="62" text-anchor="middle" font-weight="bold">BTN_1</text>')
    p.append('<text x="320" y="133" text-anchor="middle" font-weight="bold">BTN_1 (unsaved edits discarded)</text>')
    p.append(f'<text x="320" y="172" text-anchor="middle" fill="#444444">'
             f'{escape("On every entry: button_clear_events(); lights continue from a safe pair")}</text>')
    return _svg_wrap(w, h, m, "".join(p))
