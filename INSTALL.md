# Install VECTOR dev 4

**M-VAVE FM-1 only** · Package `Vector-dev4.fwsc` · Device ID after installation `FM-1_974400`

Installing replaces the current instrument. Back up anything you care about, including patches and sequences. Have a known working return package for your FM-1. Stop playback, lower monitoring and connect just one FM-1 with a USB data cable. Close other MIDI and firmware tools. Keep USB and power connected throughout both passes and the restart.

[Download the kit](https://github.com/zmichels/fm1-vector/releases/download/dev-4/Vector-dev4-FM1.zip) and extract it. Open a terminal inside the extracted folder. The kit includes the Python installer from fm1-base. If you already use an FM-1 flasher that takes local Felucca packages, select the extracted `.fwsc` and verify the package ID.

The SHA-256 of the tested firmware is `6e2615e8a110555b4e83b0a62f06586a23262d18fc195149fa9c38fa8b0c07ff`. Run `shasum -a 256 Vector-dev4.fwsc` on macOS, `sha256sum Vector-dev4.fwsc` on Linux or `Get-FileHash Vector-dev4.fwsc` in PowerShell. Stop if the digest differs.

## Identify the device

Use Python 3.11 or newer. The dependency install requires internet access.

**macOS or Linux**

```sh
python3 -m venv fm1env
./fm1env/bin/python -m pip install mido python-rtmidi
./fm1env/bin/python tools/fm1_install.py --info
```

**Windows PowerShell**

```powershell
py -3 -m venv fm1env
.\fm1env\Scripts\python.exe -m pip install mido python-rtmidi
.\fm1env\Scripts\python.exe tools/fm1_install.py --info
```

Check for the expected running instrument. Stop for an unexpected identity, unknown flash chip or unfinished update. If running M-VAVE Open, follow its instructions for returning to stock first.

## Write and verify

**macOS or Linux**

```sh
./fm1env/bin/python tools/fm1_install.py Vector-dev4.fwsc --classic --no-resources
```

**Windows PowerShell**

```powershell
.\fm1env\Scripts\python.exe tools/fm1_install.py Vector-dev4.fwsc --classic --no-resources
```

Check the device again and confirm the package is `FM-1_974400` before entering **y**. Wait for completion and run the identification command again. VECTOR starts muted on **08 Hypercube**. Press PLAY with MASTER low. [Controls](README.md)

## If interrupted

Keep power connected. Let the installer finish or report an error. If this exact update stopped in the loader, restore the USB connection and repeat the same write command with the same package. If the identity is unfamiliar or an error repeats, stop and save the message. Use the [FM-1 recovery guide](https://thefirmwarehub.com/kb/) before trying another write. Reinstalling a previous firmware cannot guarantee recovery of projects.

## Tested on one FM-1

Installed over VECTOR dev 3 using FM1Kit. USB MIDI notes and all four CCs worked together. At CC 19 = 50 the two measured USB audio amplitudes were 49.5% and 49.8% of unity. Audio CPU was 13–15% with zero reported underruns. [Measurements](verification/hardware.txt) · [Rotation checks](verification/rotation-check.txt)

The [preflight](verification/preflight.txt) identified support for both FM-1 flash chips. The simulator covered rear TRS and USB MIDI. The [included installer](verification/installer.txt) passed simulated transfers from V15, V16, dev 3 and a pending loader. Rear-jack CCs, direct installation from stock and other hardware revisions remain unverified on physical instruments. Bluetooth is off. The screen reader dictionary is incomplete. This development build has a RAM snapshot only.
