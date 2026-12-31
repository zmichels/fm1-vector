# VECTOR • FM-1

Play a drawing. VECTOR sends X to the left audio channel and Y to the right. Play a different note and the beam traces the same shape at a new speed. Start with a slowly turning hypercube, or choose from 48 drawings and move them by hand or MIDI.

**[Play VECTOR in your browser](https://zmichels.github.io/fm1-vector/)** · No FM-1 required. Lower your volume and press **Play** or **Space**. Try **A S D F G** with Hypercube turning. Click the trace to enlarge it. The optional MIDI button accepts notes and CC 16–19 in browsers that support Web MIDI. Scenes and loops live until you reload.

[Download dev 4](https://github.com/zmichels/fm1-vector/releases/download/dev-4/Vector-dev4-FM1.zip) · [Install and recover](INSTALL.md) · [Eight-bar MIDI clip](VECTOR-Return.mid) · [Build and credits](COMPONENTS.md)

![VECTOR on the FM-1 simulator showing a rotating hypercube](screen.png)

**First minute** — Start with MASTER low. Press **PLAY** and try the right eight white keys. Turn K1 and K2 in opposite directions. Tap **HOME** and sweep K4 to turn the hypercube through its fourth dimension. Watch the built-in display, or feed equal-level stereo to an X/Y scope.

## Four knobs

Tap **HOME** to switch between XYZ and shape controls. Wire drawings open on XYZ. Hold **SEL** for fine changes.

| Page | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| XYZ | X rate | Y rate | Z rate | Size |
| HOME | Yaw, phase or order | Tilt or teeth | Z drift | Morph |
| EDIT | Solid, ratio A or grid | Roll, ratio B, winding or angle | Spin | Morph |
| GLO | Root | Fine tune | Sweep time | Scale |

On the Hypercube, **EDIT K2** rotates Z–W and **Morph** rotates X–W. In the Notes layout, GLO K1 and K4 set pitch and pressure depth.

## Play and move

| Control | Action |
| --- | --- |
| PRESETS / SELECT | Recall a drawing / change drawing mode. Recall resets movement and clears the loop. |
| Split keyboard | Left eight whites morph. Right eight play notes. Black keys set Spin, with zero in the middle. |
| ARP / OCT± / ENV | Cycle Split, Notes and Morph layouts / shift octave / toggle spring return for Morph. |
| ALGORITHM | Lock Spin to drawing speed. This clears free Z drift. |
| FX / SEL on XYZ | Reverse all three rates and Spin / park the axes and snap Spin to a half-turn multiple. |
| LFO | Toggle a smooth sweep or hold the current evolution, depending on mode. |
| REC / SEQ | Tap REC twice to record a Morph loop up to 8 seconds. SEQ pauses or resumes it. |
| GLO + PLAY | Toggle last-note sustain and note gating. PLAY remains the output switch. |
| SAVE | Store the current scene in slot 49 in RAM. The loop stays separate. Power-off clears both. |

## Sequence the rotations

Send absolute CCs on any channel via rear MIDI IN or USB **Vector FM-1**. Play notes at the same time. The four CCs keep their assignments on every page.

| CC | Target | Values |
| --- | --- | --- |
| 16 / 17 / 18 | X / Y / Z rate | 64 parks the axis. 48 and 80 give −0.05 and +0.05 Hz. The ends reach ±2 Hz. |
| 19 | Size and stereo amplitude | 0 = silent, 50 = half, 100 = unity, 120–127 = 120%. |

Try [Return](VECTOR-Return.mid) at 120 BPM. It sends only these four CCs and leaves the notes to you. Stopping a sequencer mid-clip leaves the last rates active. Send 64 to all three axes to park them.

**Unofficial development firmware for the M-VAVE FM-1.** Installing replaces the current firmware and can erase saved work. Back up first. Tested on one FM-1. [Test notes](INSTALL.md#tested-on-one-fm-1) · [MPL 2.0](LICENSE)
