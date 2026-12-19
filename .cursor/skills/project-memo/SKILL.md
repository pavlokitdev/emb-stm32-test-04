---
name: project-memo
description: >-
  Writes a personal project memo as README.md plus scheme.md with Mermaid
  diagrams of connections, the main loop, and the hardest mechanism. Use when
  the user asks for a README, project notes, a memory memo, diagrams, scheme.md,
  or documentation of interfaces, pins, buses, and runtime behavior for later
  reference.
---

# Project memo

Write two files the author will reread later: a README with the real details of this project, and a short diagram file. Match the pair already used in learning firmware projects: `README.md` and `scheme.md` at the repository root, cross-linked.

Write both files in the language of the user's request.

## Read the project first

Facts come from this repository. Do not fill gaps from memory of a chip, a library, or a typical board.

1. Find the entry point and the modules it calls. Skip vendor and generated trees (`Drivers/`, `CMSIS/`, `node_modules/`, `third_party/`) except the lines where this project configures them.
2. Record only interfaces the project actually uses: buses, GPIO, timers, network, files, IPC. For each one, take from the code the name, pins or endpoints, mode, speed, addresses, timeouts, and formulas.
3. When a comment and the code disagree, document the code and mention the comment only if the mismatch would mislead later.
4. Skip install badges, contributing guides, license sections, and a restatement of what a protocol is in general. Explain the protocol only as far as this project uses it.

If `README.md` already exists and is a different document (install steps, an upstream library, a license), leave it. Write the memo as `PROJECT.md` and point `scheme.md` at that file. If `README.md` is already this kind of memo, refresh it and `scheme.md` from the current code.

## README.md

Personal memo, not a product page. Open with what the program does. Name the board, MCU, or runtime only when the code or project file establishes it.

Use this order, and drop a section that the project does not have:

1. **What it does.** One or two paragraphs: the behavior, what chooses a mode, what the inactive path does. Then one line that links to `scheme.md`.
2. **What you see at runtime.** A table when there are modes (input → each output). State the failure text or error path, and any init that can fail independently.
3. **Connections.** A table of signals, pins or ports, board aliases, and electrical mode. After the table, the quirks that matter on the bench: shared pins, voltage, pull-ups, which devices share a bus.
4. **Interfaces.** One subsection per interface. Include the concrete settings: clock, address and how the HAL or driver shifts it, framing bytes, bit map of an expander, capture mode, prescaler and what one tick means, valid range, formula with units. Say why a shared bus runs at the slower device's limit.
5. **Where it lives in the code.** A table of the project files that implement the behavior, not the vendor tree.

Numbers keep their units. A formula is the expression in the code, plus the physical reason in one sentence when the code's comment or the arithmetic shows it.

## scheme.md

Title it as diagrams. First line after the title links back to the memo.

Three diagrams, fewer when the project has nothing for that slot:

1. **Who talks to whom.** Flowchart. Devices that share a bus sit in one subgraph named with the bus, speed, and pins. Other links are separate edges labeled with the interface. One edge per direction that actually exists.
2. **One pass of the main loop.** Flowchart of a single iteration, back to the start. Each decision has one outgoing path per outcome. A label may say `value or ---` when that is one update of one screen. Do not draw both outcomes as arrows that both fire.
3. **The hard mechanism.** A `sequenceDiagram` of the one path that is easy to forget (a measurement, a handshake, a transaction). The caption states the condition, including the range or the error path this diagram does not show. Omit this diagram when the loop chart already shows the whole behavior.

Mermaid constraints:

- Quote every node label. Break lines with `<br/>`.
- Node ids are ASCII words with no spaces.
- Edge labels name the signal and the interface.
- No styles, colors, or click links.
- Prose under a diagram is one or two sentences. It states the assumption, not a second copy of the README.

## Before finishing

Check every address, pin, frequency, timeout, and formula in both files against the source you read. The two files must use the same names for the same signal.
