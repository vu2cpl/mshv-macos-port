# MSHV macOS — Help & Quick Reference

This is the macOS-specific cheat-sheet. For general MSHV usage (modes,
operating procedure, contest exchange, etc.) see the upstream
documentation at [lz2hv.org](https://lz2hv.org/) — that part is
identical across Linux, Windows, and macOS.

If something here doesn't match what you see, [open an issue](../../issues).

---

## Recommended setup (Apple Silicon)

The path the maintainer uses every day, tested end-to-end:

> **MSHV-Mac** ← *TCI (CAT + audio)* → **AetherSDR**
>     ↓ *WSJT-X UDP broadcast*
> **RUMlogNG** (logging + DXSpots)

- **AetherSDR** runs the radio (FlexRadio 6000-series via TCI bridge,
  or any other rig AetherSDR supports). One TCI WebSocket carries
  both **frequency/mode/PTT control AND the RX/TX audio streams** —
  no separate audio device, no DAX virtual cable, no loopback. This
  is the cleanest option on macOS and the one to start with.
- **RUMlogNG** receives MSHV's WSJT-X-compatible UDP broadcast on
  port 2237 and logs decodes/QSOs to its DXSpots window.
- Microphone permission: not required on the TCI path — audio comes
  over the WebSocket, not through the system mic.

If you don't have AetherSDR, the same TCI flow works against any
software offering a TCI server (FlexRadio's SmartSDR, etc.). If
you're using a USB sound-card rig, see "Audio setup" below.

---

## First launch on macOS

The release bundles are **signed with an Apple Developer ID and
notarised by Apple**. You should see at most the standard *"This
app was downloaded from the internet — are you sure you want to
open it?"* prompt on first open. Click **Open**. Subsequent
launches: normal double-click, no prompts.

If the binary is much older than the macOS version (rare —
notarised builds usually keep working), or you've copied the .app
through a sync agent that stripped the staple:
- **System Settings → Privacy & Security → "Open Anyway"** for
  MSHV after a refused launch, or
- Terminal: `xattr -dr com.apple.quarantine /Applications/MSHV.app`
  to strip the quarantine attribute manually.

---

## Which download?

**Apple Silicon (M-series) Mac:** the latest release. Releases after mac10
carry one Apple Silicon bundle, as a DMG and as a zip:

| File | |
|---|---|
| [`MSHV-macOS-AppleSilicon-Qt6.dmg`](../../releases) | **Recommended.** Double-click, drag **MSHV** onto **Applications**, eject. |
| [`MSHV-macOS-AppleSilicon-Qt6.app.zip`](../../releases) | The same app as a zip. Unpack it by double-clicking it in the Finder. |

**macOS 13 (Ventura) or later** from mac14: it is built with Qt 6, which is
also why the file names end in **-Qt6** (LZ2HV's rule for Qt 6 builds). On
macOS 11 or 12, download **mac13** (`MSHV-macOS-AppleSilicon.dmg`, built
with Qt 5).

**Intel Mac:** download **mac10** (re-issued 2026-09-12) — the last
universal release, Apple Silicon and Intel in one app, files named
`MSHV-macOS-universal.dmg` / `.app.zip`. It stays on the Releases page.
Releases after mac10 are Apple Silicon only and will not open on an Intel
Mac: the build machine can no longer produce Intel binaries since macOS 27
removed Rosetta 2.

If macOS says *"MSHV is damaged and can't be opened"*, the app is not
damaged — the zip was unpacked by a tool that left extra files inside the
bundle, so it no longer matches its code signature. Some third-party
unarchivers do this, and so does a copy that went through a cloud drive's
"download as zip". Use the DMG, or unpack the zip with the Finder.
Releases before 2026-09-08 were more prone to it; the mac9 downloads were
re-issued that day.

(Older releases carried two per-arch zips, `MSHV-Apple-Silicon.app.zip`
and `MSHV-Intel-Mac-x86.app.zip`. Those are gone from mac9 onwards; mac9
and mac10 are universal.)

---

## Where your data lives

User-mutable state lives in `~/Library/Application Support/MSHV/` —
NOT inside the app bundle. This means:

- **Updating** by drag-replacing `MSHV.app` does not wipe your
  callsign, QSO log, or any other state.
- **Switching** between builds (the universal mac10 and a later Apple
  Silicon release, say) shares the same Library state.

```
~/Library/Application Support/MSHV/
├── settings/
│   ├── ms_settings        ← geometry, audio devices, mode, dialogs
│   ├── ms_macros          ← callsign, grid, macros
│   ├── ms_mesages
│   ├── ms_start
│   ├── ms_stinfonet       ← UDP broadcast / per-band antenna /
│   │                        DAX TX buffer
│   ├── azel.dat           ← Moon/Sun Az/El + Doppler for rotator /
│   │                        tracking programs; rewritten every 2 s
│   │                        while the Astronomical Data window is open
│   ├── ms_update.ini      ← update check: automatic on/off, last
│   │                        check, skipped version
│   └── database/          ← cty.dat, msloc_db, msbcn_db, mstn_db
├── log/mshvlog.edim       ← QSO log
├── AllTxtMonthly/         ← ALL_YYYY_MM.TXT — running text log
├── ExportLog/             ← ADIF / Cabrillo exports
├── RxWavs/                ← recorded audio
└── Screenshots/           ← saved waterfall PNGs
```

**Back up** before a major change:
```
DATE=$(date +%Y%m%d-%H%M)
cp -R "$HOME/Library/Application Support/MSHV" \
      ~/Desktop/mshv-backup-$DATE/
```

**Factory defaults** — quit MSHV, then:
```
mv "$HOME/Library/Application Support/MSHV" \
   "$HOME/Library/Application Support/MSHV.bak"
```
Next launch creates a fresh `MSHV/` from the bundle's seed. Your
old state is preserved at `MSHV.bak/` — restore by reversing the
move.

---

## Audio setup

**The TCI path is recommended** — see "Recommended setup" above.
This section covers everything else.

### Device picker

`Options → Settings → Audio` shows two dropdowns: input (RX) and
output (TX). The list comes from CoreAudio and includes:

- Built-in microphone / speakers
- USB sound cards (TI PCM2900, CM108, generic class-compliant)
- Virtual devices: BlackHole, Loopback, Soundflower, Existential
  Audio
- FlexRadio's DAX TX/RX channels (when DAX is running)
- AetherSDR's CommonRadioAudio In / Out (when its virtual audio
  is enabled — note: TCI is preferable to this)

Pick devices that match the bit depth and sample rate your
hardware supports. MSHV handles 16-bit, 24-bit, and 32-bit PCM
input/output; the device picker remembers your choice across
launches.

MSHV opens the input device once its settings are loaded, and
only while **Monitor** is on. On macOS, opening a device sets its
sample rate for every app using it, so earlier builds could make
another program's audio on your default input device crackle for a
moment each time MSHV started. That no longer happens.

### 24-bit audio

Verified end-to-end against AetherSDR's CommonRadioAudio (24-bit)
for both RX and TX. If you switch from 16-bit to 24-bit and the
waterfall pegs red or saturates, restart MSHV — some devices need
the stream re-opened with the new format.

### Microphone permission

If MSHV's audio input is set to **anything that's a real
microphone** (built-in, USB sound card, BlackHole patched from a
real mic), macOS will prompt for microphone access on first audio
capture. The prompt comes from `NSMicrophoneUsageDescription` in
the bundle's `Info.plist` and the `audio-input` entitlement.

If denied accidentally:
- **System Settings → Privacy & Security → Microphone** → enable MSHV.

**If macOS never asks, and the input stays silent:** the first mac10
downloads and the mac9 downloads re-issued on 2026-09-08 were signed
without the `audio-input` entitlement. Without it macOS neither asks nor
grants access. A Mac that had allowed an earlier MSHV kept working.
Download mac10 again; it was re-issued on 2026-09-12 with the
entitlement.

The TCI audio path doesn't trigger this prompt because the audio
comes over the WebSocket, not through the system microphone API.

---

## Rig control on Mac

### TCI (recommended)

`Settings → CAT → TCI` — paste the TCI server URL (typically
`ws://127.0.0.1:50001` for AetherSDR, or whatever your TCI server
exposes). MSHV will:

1. Auto-connect on launch — or click **Connect** manually.
2. Receive frequency, mode, slice info, PTT state from the TCI
   server.
3. Send PTT, frequency, and mode commands back.
4. **Plus** stream the RX audio from the TCI server and the TX
   audio back to it on the same WebSocket — no separate audio
   device required.

If TCI doesn't connect:
- Verify the URL (`ws://` not `http://`, correct port).
- Check the TCI server is running (AetherSDR's TCI feature must
  be enabled in its settings).
- Some TCI servers require the radio to be powered on / SmartLink
  active before they accept connections. MSHV retries up to 20
  times at startup with backoff.

### CAT serial

For non-TCI rigs (USB-CAT cables to Yaesu, Icom, Kenwood, etc.):
`Settings → CAT → Serial` and pick the device. The dropdown lists
`/dev/tty.usbserial-*`, `/dev/tty.SLAB_USBtoUART`,
`/dev/tty.usbmodem*`, etc. Match the rig's CAT baud rate (rig's
menu) to MSHV's setting.

If your USB-CAT cable doesn't show up:
- Some cables (Silicon Labs CP210x, FTDI) need the manufacturer's
  driver. macOS Sequoia and later usually have the driver built in;
  older releases may not.
- `ls /dev/tty.*` in Terminal to confirm the OS sees the device.
- If the cable is shared with a different program (WSJT-X, RUMlog
  controlling the rig), you'll need a CAT splitter or to run
  through `flrig` / `rigctld`.

---

## External logger / spotter integration

### RUMlogNG (recommended)

`Options → Settings → Misc → UDP broadcast` — enable, set:
- IP: `127.0.0.1`
- Port: `2237` (RUMlogNG's default — verify in RUMlogNG's
  preferences)
- Identify as: `WSJT-X MSHV`

RUMlogNG's DXSpots window will start showing decoded text. QSO
Logged messages also flow through (logged contacts auto-populate
RUMlogNG's QSO entry).

The `WSJT-X` prefix in the id is what makes RUMlogNG accept our
decodes and drive its callsign lookup; the ` MSHV` suffix just
distinguishes us from a real WSJT-X in network-status views.

**Callsign → RUMlogNG search:** clicking a decode/spot sends the
DX callsign to RUMlogNG (its search populates), and so does typing
a call into the "TO RADIO:" field in **normal** operation. The one
exception is **Multi-Answer (MA)** mode (FT8/FT4/Q65): there a
*typed* callsign is not broadcast (upstream MSHV suppresses the
single-DX status update in MA), so use a decode/spot click to push
the call to RUMlogNG in that mode.

### Other loggers

The same UDP broadcast feeds **JTAlert** (via a port forwarder),
**MacLoggerDX**, **N1MM+** (over the network), or anything that
speaks WSJT-X's UDP protocol. Check the receiver's expected port.

### PSK Reporter / RBN

`Options → Settings → Misc → PSK Reporter` — enable. Decodes are
uploaded to [pskreporter.info](https://pskreporter.info).

---

## Keyboard shortcuts on macOS

**Help → Keyboard Shortcuts** lists the shortcuts as `Ctrl+…`, the way
MSHV documents them on every platform. On a Mac, from the first release
after mac10, the physical **Control** key fires them exactly as listed —
Control+Q toggles MA Standard, Control+` toggles MA DXpedition, Control+H
opens Help, Control+K opens the shortcut list — and the **Command** key
works for them too wherever macOS does not claim the combination. Cmd+Q
quits and Cmd+H hides MSHV, because macOS owns those two, so use the
Control key for MA Standard and Help. `Ctrl+Click` on the waterfall is
Cmd+Click (a Control-click is a right-click on a Mac).

In releases up to mac10 only the Command key worked, so MA Standard, MA
DXpedition and Help had no working shortcut at all on a Mac.

---

## Common issues

### "MSHV cannot be opened because Apple cannot check it for malicious software"

You're on a notarised build whose staple was stripped (rare — happens
when a sync agent re-wraps the .app). Run:
```
xattr -dr com.apple.quarantine /Applications/MSHV.app
```
Or right-click the .app → **Open** → confirm.

### "App is damaged and can't be opened"

Same root cause. Same fix. Don't redownload — the staple is fine,
the local quarantine attribute is the problem.

### No audio devices in the dropdown

- Ensure MSHV has microphone permission (System Settings → Privacy &
  Security → Microphone).
- Quit and relaunch. Audio devices are enumerated at startup.
- If using BlackHole / Loopback, confirm the virtual device is
  installed and visible in **Audio MIDI Setup**.

### TCI client not connecting

- Verify TCI server URL and port.
- Confirm the TCI server is running and accepting connections.
- AetherSDR-specific: ensure TCI is enabled in AetherSDR's
  preferences and the radio is on.
- Check `~/Library/Application Support/MSHV/log/` and console.app
  filtered to `MSHV` for connection errors.

### Crash on launch

**If it crashes at the splash screen**, look at whether the program MSHV
connects to for rig control was running at the time. That program can be
SDR-Control, a Hamlib `rigctld`, or your TCI server such as ExpertSDR or
AetherSDR. If it was not running, you have met a Qt bug on macOS: a
connection that is refused can crash the app. This is fixed from **mac11**
(2.76.7). On mac10 or earlier, start that program before MSHV, or simply
launch MSHV again.

For any other crash:

Capture the crash report from **Console.app → Crash Reports**
(filter by `MSHV`), then [open an issue](../../issues) attaching:
- The full crash report (text)
- Your macOS version (Apple menu → About This Mac → version)
- Your Mac's chip (Apple Silicon vs Intel) and which release you
  downloaded (mac10 is the last one that runs on Intel)

### The window is light although my Mac is in Dark mode

MSHV has two looks of its own and does not follow the macOS appearance.
The normal style is light. For a dark window choose
**Palette ▸ MSHV Dark Style** and restart MSHV.

Up to mac13 the normal style on a Dark-mode Mac was partly unreadable
(decode text you could not see, empty Speed / Start / BW boxes). That is
fixed in the release after mac13; until you have it, use
*MSHV Dark Style*.

### CPU widget shows wrong / weird values

Per-CPU usage uses `host_processor_info(PROCESSOR_CPU_LOAD_INFO)`
which doesn't label P-cores vs E-cores on M-series. They appear as
N independent cores. Cosmetic only — the underlying scheduler
manages the cores correctly.

### FT8 cursors snap back to narrow when I click the waterfall

Should be fixed in v2.76.6-mac1 onwards — the AP-decode tolerance
window was hardcoded to a narrow 200..3200 Hz in upstream. The Mac
build now scales it to the full 0..4000 Hz spectrum.

---

## Reporting bugs

[Open a GitHub issue](../../issues/new) and include:

- macOS version (Apple menu → About This Mac)
- Mac chip (M-series or Intel)
- MSHV version and which zip you downloaded
- What you were doing when the bug appeared
- Crash report from **Console.app → Crash Reports** if applicable
- Whether you can reproduce it consistently

For audio / TCI issues: a dump of `Settings → Audio` and `Settings
→ CAT → TCI` (sanitised — remove call signs / passwords) helps a
lot.

---

## Updating to a new version

**From mac13, MSHV tells you when a new release is out.** The MSHV
application menu, under *About MSHV*, has **Check for Updates...** and
**Check for Updates Automatically** (ticked by default; untick it to turn
the automatic check off). About 10 s after start, and every hour while
MSHV stays open, it asks GitHub for the latest release of this port —
at most once a day once a check has got an answer. That is one anonymous
request to `api.github.com`; all it sends is the MSHV version. If a newer
release exists, a window shows its notes with **Download** (opens the
release page in your browser — MSHV downloads and installs nothing
itself), **Skip This Version** (no more automatic reminders for that
release) and **Remind Me Later**. No button in that window is the
default, so Return never opens the browser, and Esc is Remind Me Later;
when the automatic check opens it, it does not take the keyboard from
what you are typing in MSHV. A check that fails (offline, GitHub not
answering) stays silent; *Check for Updates...* always says what
happened. The choices are kept in `settings/ms_update.ini`.

A test build given out before a release says so in its title: it names
the release it leads up to and its candidate number, e.g. *2.76.8 mac14
rc4*. The release itself is plain *mac14*, and a candidate is told when
that release is out.

To update:

1. Download the new release from the
   [Releases page](../../releases).
2. Quit MSHV (Cmd-Q).
3. Drag the new `MSHV.app` to `/Applications/`. Confirm "Replace"
   when prompted.
4. Launch.

Your settings, log, and screenshots are in
`~/Library/Application Support/MSHV/` — untouched by the bundle
swap.

If a new version misbehaves, downgrade:

1. Download the prior version from the Releases page.
2. Drag-replace `/Applications/MSHV.app`.
3. Launch.

The settings format is forward-compatible across point releases —
older versions silently ignore newer fields they don't understand.

---

## Building from source

For developers / power users:

```
brew install qt@5 portaudio fftw
git clone https://github.com/vu2cpl/mshv-macos-port.git
cd mshv-macos-port
/opt/homebrew/opt/qt@5/bin/qmake CONFIG+=sdk_no_version_check MSHV_macOS.pro
make -j8
make standalone   # creates the self-contained .app
```

Releases are built with Qt 6 since mac14 (6.10.1); see
[`MACOS_PORT_README.md`](MACOS_PORT_README.md) for the command. Qt 5.15, as
above, still builds. If you give a Qt 6 build to anyone, say **Qt6** in its
file name: that is LZ2HV's rule for MSHV builds made with Qt 6.

For the full build / release / notarise workflow (Apple Silicon only
since mac11; mac10 was the last universal release), see
[`MACOS_PORT_README.md`](MACOS_PORT_README.md) and
[`DEVELOPING.md`](DEVELOPING.md).
