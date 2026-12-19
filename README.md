# MSHV — macOS port

Native macOS build of [MSHV](https://lz2hv.com/) by Hrisimir Hristov,
**LZ2HV**. All credit for MSHV itself goes to LZ2HV — this repository
is a Mac-only port that tracks his upstream releases.

Decodes and operates **FT8, FT4, FT2, MSK144, JT65 A/B/C, JT6M,
PI4, FSK441/315, ISCAT, Q65 A/B/C/D**, and MA (Multi-Answer) modes
on macOS 13 (Ventura) or later. A prebuilt, notarised **Apple Silicon**
(arm64) bundle is attached to each release, as a DMG and as a zip. On
macOS 11 or 12, use **mac13**, the last release built with Qt 5.

FT2 was created by Martino Merola IU8LMC (ARI Caserta), with Salvatore
Raccampo 9H1SR as lead C++ developer; it first went on air in Decodium
on 2026-02-16 ([ft2.it](https://ft2.it)), and MSHV added it in 2.76.5
on 2026-03-24.

**Intel Macs:** releases up to and including **mac10** are universal
(Apple Silicon and Intel in one app) and stay on the Releases page.
Releases after mac10 are Apple Silicon only — the build machine can no
longer produce the Intel half since macOS 27 removed Rosetta 2 — so on an
Intel Mac, download mac10.

## Download

Pre-built bundles are attached to each release on the
[Releases page](../../releases) — no build tools required.

One download per release. Releases after mac10 carry an Apple Silicon
bundle:

- **`MSHV-macOS-AppleSilicon-Qt6.dmg`** — recommended. Double-click, drag
  **MSHV** onto **Applications**, eject. A disk image is mounted rather
  than unpacked, so it opens correctly whatever tools you have.
- `MSHV-macOS-AppleSilicon-Qt6.app.zip` — the same app as a zip. Unpack it
  by double-clicking it in the Finder.

From mac14 the app is built with Qt 6, so it needs **macOS 13 (Ventura)
or later**, and the file names end in **-Qt6**: LZ2HV's rule says a Qt 6
build of MSHV says so in its file name. On macOS 11 or 12, download
**mac13** (`MSHV-macOS-AppleSilicon.dmg`, built with Qt 5).

Releases up to mac10 carry the same two files as a **universal** bundle
(`MSHV-macOS-universal.dmg` / `.app.zip`, Apple Silicon and Intel in the
same app). **On an Intel Mac, download mac10** (re-issued 2026-09-12); a
later release will not open there.

If macOS ever says *"MSHV is damaged and can't be opened"*, the app is
not damaged: the zip was unpacked by a tool that left extra files inside
the bundle (some third-party unarchivers do this, and so does a copy that
went through a cloud drive's "download as zip"). Use the DMG, or unpack
the zip with the Finder. Releases before 2026-09-08 were more prone to
this; the mac9 downloads were re-issued that day, and from mac10 the zip
is built so that no unpacker can cause it.

**The mac10 downloads were re-issued on 2026-09-12.** The first mac10
files, and the mac9 files re-issued on 2026-09-08, were signed without
the entitlement macOS requires before it will ask for microphone access.
On a Mac that had never used MSHV, the soundcard input was silent and
nothing asked for permission. FlexRadio Native and TCI users were not
affected. If that was you, download mac10 again. It is the same source,
signed correctly.

First launch on macOS:
- The bundle is signed with an Apple Developer ID and notarised by
  Apple, so Gatekeeper accepts it without complaint.
- On first open after download, macOS may show the standard *"This
  app was downloaded from the internet — are you sure you want to
  open it?"* prompt. Click **Open**. (This is normal for any app
  downloaded outside the App Store and isn't specific to MSHV.)
- Subsequent launches: normal double-click, no prompts.

User state (settings, callsign, QSO log, monthly text logs, recorded
WAVs, screenshots) lives in
`~/Library/Application Support/MSHV/`. Replacing the bundle with a
new release does **not** wipe your data.

**Updates:** from mac13 MSHV checks this port's Releases page itself and
offers a newer release when there is one — *Check for Updates...* and
*Check for Updates Automatically* in the MSHV application menu (see
[HELP.md](HELP.md#updating-to-a-new-version)). It only opens the release
page in your browser; nothing is downloaded or installed by MSHV.

**Run MSHV from Applications.** macOS runs a downloaded app from a
randomised read-only location until you move it out of the disk image or
Downloads folder, which stops MSHV writing some of its files.

## If you use RUMlogNG (changed in mac10)

MSHV identifies itself on the WSJT-X UDP protocol as **`MSHV`**. Older
macOS builds said `WSJT-X MSHV`, because RUMlogNG's DXSpots window and
callsign lookup only accepted a WSJT-X-style client name.

Tom DL2RUM added native MSHV support and it is in **RUMlogNG 6.5.1**. If
DX spots or lookups stop arriving after you update MSHV, update RUMlogNG
to 6.5.1 or later. No other logging program is affected.

## Native FlexRadio support

If you run a **FLEX-6000/8000**, MSHV can now talk to the radio directly
over its own SmartSDR/VITA-49 protocol — **no SmartSDR running, no TCI
bridge, no DAX virtual audio device, no third-party library**. Receive
and transmit both go straight between MSHV and the radio.

Set Rig Control to `FlexRadio SmartSDR Slice A TCP` with the radio's IP,
then pick **`Flex Native Input`** and **`Flex Native Output`** in
Settings. The radio address is read back from the rig entry, so it is
entered once. `Flex Native Input DAX 2..8` selects a different DAX
channel if you are sharing the radio with another DAX application.

A **`Flex`** button then appears in the top row, next to a live
forward-power / SWR readout. It opens a small panel with forward power,
SWR, reflected power, ALC, PA temperature and supply voltage, plus RX
antenna, TX antenna and mode — all read from, and written to, the radio.

At start-up MSHV takes its slice to the frequency it last used (14.074 MHz
FT8 the first time), because a fresh Flex slice always begins at 14.100
USB, and puts back the RX and TX antennas it last used on that band. The
antennas follow every band change the same way, one pair per band, learned
from whatever you set in the panel — a band you have not used yet is left
exactly as the radio sets it up. This is for the native backend only;
plain Flex CAT with SmartSDR as the GUI still follows the radio. (The
settings key for this changed once, in September 2026; after that update
the first start is on 14.074 again and the antennas are relearned.)

TCI with AetherSDR remains fully supported and is still the right choice
for non-Flex SDRs; see `HELP.md`.

## Help & setup guide

[`HELP.md`](HELP.md) covers macOS-specific setup: recommended TCI
flow with AetherSDR + RUMlogNG, audio device picker, microphone
permission, rig control, common Gatekeeper / launch issues, and
how to file bug reports. For general MSHV usage (modes, contests,
operating procedure) see the upstream docs at
[lz2hv.org](https://lz2hv.org/).

## Build from source

Prerequisites (Apple Silicon — Homebrew at `/opt/homebrew`):

```
brew install qt@5 portaudio fftw
```

Build:

```
/opt/homebrew/opt/qt@5/bin/qmake CONFIG+=sdk_no_version_check MSHV_macOS.pro
make -j8
make standalone   # embeds Qt frameworks, signs the bundle
```

Output: `bin/MSHV.app`. Movable to `/Applications/`.

Releases are built with Qt 6 since mac14 (6.10.1); see
[`MACOS_PORT_README.md`](MACOS_PORT_README.md) for the command. Qt 5.15, as
above, still builds. If you give a Qt 6 build to anyone, say **Qt6** in its
file name: that is LZ2HV's rule for MSHV builds made with Qt 6.

For the rebase workflow, conflict-likely files when LZ2HV releases a
new version, and architecture notes (PortAudio backend, Library state
migration, complex.h shim, 8 MB pthread stacks, etc.), see
[`MACOS_PORT_README.md`](MACOS_PORT_README.md).

For day-to-day development conventions (commit hygiene, where state
lives, the `_MACOS_` guard pattern), see
[`DEVELOPING.md`](DEVELOPING.md).

## License

GPL v3, inherited from [MSHV upstream](https://lz2hv.com/). See
[`COPYING.txt`](COPYING.txt).

## Credit

- **MSHV** itself — Hrisimir Hristov, **LZ2HV**, with permission to
  publish this Mac port.
- **WSJT-X authors** — Joe Taylor K1JT, Steven Franke K9AN, and
  contributors — for the original mode implementations MSHV builds
  on.
- **macOS port** — VU2CPL, with contributions from VU3ESV.

## Contributing

Mac-specific fixes welcome — bug reports, build issues on different
Mac configurations, audio device quirks. Feature work for the modes
themselves goes to LZ2HV upstream.

Issues and pull requests on this repo. Keep changes Mac-only or
guarded behind `#if defined _MACOS_` — see [`DEVELOPING.md`](DEVELOPING.md).
