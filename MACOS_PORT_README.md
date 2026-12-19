# MSHV macOS port

Native macOS port of [LZ2HV/MSHV](https://github.com/LZ2HV/MSHV).
Prebuilt, notarised **Apple Silicon (arm64)** binaries are attached to
each release — see `README.md` and `HELP.md` for which file to pick.
Releases up to mac10 were universal (arm64 + x86_64); **Intel support was
dropped on 2026-09-21**, because the build Mac lost Rosetta 2 with macOS 27
and the x86_64 half can no longer be built. mac10 stays on the Releases
page for Intel Macs. Verified end-to-end against
FlexRadio 6000-series via AetherSDR's TCI bridge for RX/TX with the
WSJT-X UDP broadcast feeding RUMlogNG's DXSpots window.

The port is a stack of `_MACOS_`-conditional patches on top of upstream
`main`. Linux and Windows builds remain untouched.

## Repo layout

- `main` — mirror of `LZ2HV/MSHV` upstream, never edited
- `macos-port` — this branch, default for working

## Building from scratch

Prereqs:

```
xcode-select --install
brew install qt@5 portaudio fftw
```

Build:

```
/opt/homebrew/opt/qt@5/bin/qmake CONFIG+=sdk_no_version_check MSHV_macOS.pro
make -j8
```

Qt 6 (optional, 6.10.1 tested): use that Qt's own `qmake` instead. The official
qt.io Qt for macOS is universal, so name the architecture:

```
<Qt 6 dir>/macos/bin/qmake CONFIG+=sdk_no_version_check QMAKE_APPLE_DEVICE_ARCHS=arm64 MSHV_macOS.pro
make -j8
make standalone
```

`make standalone` embeds the Qt the Makefile was made with (it passes that qmake to
`macos/build-standalone.sh`; run on its own, the script defaults to Homebrew qt@5 and refuses a
Qt 6 executable). A Qt 6.10 bundle needs macOS 13 or later, and its `Info.plist` says so.

Output: `bin/MSHV.app`. Self-contained — bundle is movable anywhere
including `/Applications/`. User state lives in
`~/Library/Application Support/MSHV/` (settings, log, QSO history,
decoded-text logs); the bundle's `Contents/Resources/` is just a
first-launch seed.

Run:

```
open bin/MSHV.app
```

For diagnostic stderr (crash logs, TCI lifecycle, audio open events):

```
open --stderr /tmp/mshv.stderr bin/MSHV.app
```

## What the port does

| Commit | What it adds |
|---|---|
| `00fb1bb` | PortAudio audio backend; complex.h shim (libc++); 8 MB pthread stacks; HvAlsaMixer stub; CPU sensor stub; settings PortAudio device enum; serial _osx.cpp; Info.plist |
| `d736431` | App is self-contained — settings/, RxWavs/, log/, AllTxtMonthly/, ExportLog/, Screenshots/ live in `Contents/Resources/`; `mshv_app_path.h` redirects `App_Path` |
| `5fc0438` | Mono virtual audio device support (FlexRadio CommonRadioAudio, DAX); format/rate fallbacks (paInt24 → Float32 → Int16 → Int32); paFloat32→int32 conversion |
| `a54f93c` | `Options ▸ Settings` device dropdown actually drives the PortAudio open (was silently using OS default); cached TX stream so MSHV's per-message `new Rawplayer` doesn't churn the open/close; 200 ms TX / 1 s RX buffers |
| `4da4433` | Real CPU sensor via `host_processor_info`; QToolButton replacement for Log window's hidden QMenuBar; settings preservation in post-link rsync (read-only data wholesale, user-mutable only `cp -n`) |
| `cbb900e` | App icon (`MSHV.icns`); restore `TCI Client Input/Output` entries to device dropdown (Mac branch was returning early before they got appended) |
| `feae112` | TCI auto-connect with FlexRadio bridges. WebSocket lifecycle race fix (no `moveToThread` on Mac); `deleteLater` instead of `delete` to avoid disconnect crash; recognise AetherSDR's proactive `vfo:0,0,FREQ;` notification at connect; bumped TCI init retry from 5 to 20; deferred initial connect 1.5 s |
| `3046141` | "SDR ON/OFF" indicator refreshes when start/stop state changes (was painted once at init, then stale) |
| `f717734` | UDP broadcast identifies as `WSJT-X MSHV` so RUMlogNG's DXSpots accepts our decode messages |
| `85c1ff6` | Network configuration tabs defer IP/host validation to `editingFinished`; partial input no longer triggers DNS lookup or the red "UDP server lookup failed" flash on every keystroke |
| `v2.76.6-mac4` | Simplified UDP Broadcast gains a Status line (green "sent hh:mm:ss" / red "not connected") and a Reconnect button, mirroring the WSJT-X path — a QSO that fails to send is no longer dropped silently; window title + About box now show the build as `MSHV macOS 2.76.6 mac4`; perf — data-dir resolver caches its bundle-seed scan (was repeated every call) and the audio capture path no longer heap-allocates per 5 ms tick |
| `v2.76.6-mac6` | Settings preservation — `SaveSettings` now carries over any `ms_stinfonet` line it doesn't itself write, so an older or differently-configured MSHV build sharing the same `~/Library/Application Support/MSHV` can no longer wipe keys it doesn't know about; window title + About box read `MSHV macOS 2.76.6 mac6` (mac5 skipped); this README no longer claims "Apple Silicon only" — both arm64 and x86_64 zips ship with every release. UDP broadcast id is unchanged (`WSJT-X MSHV`) until a public RUMlogNG release recognises `MSHV` natively |
| `v2.76.6-mac8` | **Native FlexRadio VITA-49 audio** — `Flex Native Input` / `Flex Native Output` take RX and TX audio straight off a FLEX-6000/8000 over the radio's own protocol, with no SmartSDR, TCI bridge or DAX virtual audio device in the path; `Flex Native Input DAX 2..8` selects the DAX channel; live forward power and SWR in the status row; a `Flex` panel beside it for power, SWR, reflected, ALC, PA temperature, supply volts, RX/TX antenna and mode. First public release carrying the Flex backend. Shipped with a single zip — see mac9 |
| `v2.76.6-mac9` | **Flex PTT ownership** — the native backend is now the only thing that keys the radio while it transmits. Previously both it and the Rig Control session keyed, and the rig-control path's `slice set <n> tx=1` re-designated the transmit slice mid-transmission, so the radio cycled its T/R and band relays twice: an audible **double relay click** on every transmission. The p2 RTS/DTR line (amp / SO2R) and the static-TX / QRG frequency handling are untouched. There was no settings workaround — "PTT OFF" does not stop it for a network rig. Both arm64 and x86_64 zips ship again, as this README promises and mac8 did not |
| `v2.76.6-mac10` | **Crash fix, and a change RUMlogNG users must act on.** `MsCore`'s constructor freed two never-initialised FFT pointers before allocating them; harmless on a zeroed block, a stray free on a recycled one, and macOS 26's allocator reports the damage later as *"BUG IN CLIENT OF LIBMALLOC: memory corruption of free block"* from somewhere unrelated. **The UDP client id is now the plain `MSHV`** — the `WSJT-X MSHV` prefix existed only because RUMlogNG keyed on a WSJT-X-style name, and Tom DL2RUM's native MSHV support shipped in RUMlogNG 6.5.1, so update RUMlogNG if spots stop arriving. **A second transmit request inside one transmission no longer reaches the rig** (LZ2HV's guard in `Main_Ms::SetRigTxRx()`, idempotent for every radio, not just Flex; the Flex-only backstop is gone with it). **Flex: MSHV no longer takes over another client's slice** — `index_letter` is numbered per client, so with SmartSDR connected first MSHV used to tune and key *their* slice while listening to its own, heard as a live waterfall with no decodes; the letter now resolves against slices MSHV owns, and the CAT side follows it. **Flex: MSHV puts the radio on frequency at startup** (last-used, or 14.074 FT8), instead of sitting on the 14.100 USB a fresh client is handed. **Flex panel gains transmit power, tune power, max power and hardware ALC**, and its meter is now driven from `Refresh()` rather than a second timer. **`azel.dat` is written to the Library tree, not into the bundle** — `HvAstroDataW` built its path from `applicationDirPath()`, so the `QFile` open failed silently and the port never wrote the Moon/Sun Az/El file rotator programs read, nor could it from a read-only location. It was the last bundle-relative write in the tree. **User-defined bands** arrive in the public build: Radio And Frequencies Configuration gains Add Band / Remove Band with four reserved slots for bands the standard table lacks, such as QO-100. Also in this release: the notarised zip is built with `--norsrc`, so it no longer carries the AppleDouble sidecars that made some unpackers report the app as damaged. **Re-issued 2026-09-12:** the first mac10 assets were signed without the `audio-input` entitlement, so on a Mac that had never granted MSHV microphone access the soundcard input was refused without a prompt; rebuilt from the same tag with it restored, no source change. |
| *(2026-09-17)* | **Starting MSHV no longer disturbs other apps' audio.** At startup MSHV opened the Mac's default input device at 44.1 kHz, then the saved device at 44.1 kHz and again at 48 kHz, all before its settings were in. Each open sets that CoreAudio device's sample rate, so another program playing through the default device (an SDR client on a USB audio interface, for example) crackled and dropped out whenever MSHV started. `macsound_in.cpp` now opens the capture device once, on the first capture tick, with the final device and rate; nothing is opened for Flex Native or TCI input, and nothing until Monitor is on. Verified with a sample-rate watcher: one open, and no other device changed rate. |
| *(2026-09-09, reworked 2026-09-17)* | **Native Flex backend: start on the last frequency.** MSHV follows the rig, and a Flex hands a fresh GUI client a slice at its own 14.100 USB default, so MSHV used to adopt 20m from the radio and never tune. Now, once the backend is up and the rig is active and read, MSHV pushes the remembered frequency — or 14.074 with nothing remembered — through the from-App band-button path, which also re-syncs the band and sets DIGU. Since LZ2HV's rc31 (merged 2026-09-17) the push lives in the Flex panel and `HvTxW` (`HvTxW::UpdateFlexMeter`, retried each 500 ms panel tick while pending), replacing the first version's `EmitFlexSliceReady` → `Main_Ms::FlexPushStartFreq` chain, which is commented out as in his tree. Remembered in `ms_mesages` (it was `ms_settings`, so an update starts once on 14.074) — as `flex_native_last_freq` then, `flex_native_last_all` since the rc034 merge below — tracked only while the backend is running. Native-backend only; plain Flex CAT still follows the radio. `slice create` also gains `freq=`. Verified on a FLEX-6600: 18.100 / 14.074 / 21.074 DIGU from the saved value. |
| *(2026-09-15)* | **Flex native: fix a start-up race that could leave MSHV never connecting.** For a `FlexRadio SmartSDR Slice` rig, `Network::initAll()` sends `info` and then shows "Connecting … Try". Sending can re-enter `readNet()`; if the reply is read there, the CAT init completes and arms the deferred Flex start, and the "Connecting" status that follows stops CAT polling and calls `VitaStop()`, cancelling that start. The TCP session stays up and the radio answers, but no `client gui` is ever sent: no slice, audio or waterfall. `initAll()` now returns right after the send when the init has already completed. Traced and tested on LZ2HV's rc029 with the same change (8 of 8 starts connected, 7 through the re-entrant case); sent to him. |
| *(2026-09-18)* | **Flex native: the RX and TX antenna come back with the last frequency.** On a transverter band the radio changes the TX antenna itself (XVTA) but leaves the RX antenna on ANT1, so a station that last worked 2m started with no receive until the antenna was set by hand in the Flex panel (reported by Peter MM0CEZ). The panel now remembers both antennas while the backend is running and puts them back about a second after the start-up frequency is sent — after the retune, because the radio's own antenna change arrives with it. Saved on the existing frequency line as `frequency#rxant#txant` (the key was `flex_native_last_freq` then; LZ2HV renamed it in rc034, see below); storage format and the FlexPanel-only placement are LZ2HV's design. Start-up only: a band change later in the session still needs a pair per band, which is with him as a question. Verified on a FLEX-6600 by seeding an antenna the radio was not using: the slice moved to it half a second after the frequency landed, and a saved pair that already matches sends nothing. The transverter case itself needs a transverter to test. |
| *(2026-09-18)* | **Flex native: the antennas now follow the BAND.** The line above remembered one pair for the session, which a station with transverters cannot use: change band and the antennas stay where the last band left them, and the radio only ever does half the job — it moves the TX antenna itself onto a transverter band and leaves the RX antenna on the HF one, and coming back from 432 it moves nothing at all, so TX is left on the transverter port (all three cases reported by Peter MM0CEZ). The panel now keeps one RX/TX pair per band and puts that band's own pair back a second after every band change, on the same settings line: `14074000#ANT2#ANT2#8:ANT2:ANT2#18:XVTA:XVTA#20:RX_B:XVTB`, the first three fields unchanged so an older line still reads. A band nobody has used yet is left exactly as the radio set it up — nothing is guessed — and setting an antenna by hand in the panel cancels a restore that has not fired. Verified on a FLEX-6600 with two HF bands carrying different antennas: the band change moved both antennas 0.9 s after the frequency, and a band with nothing remembered was left alone and learned instead. |
| *(2026-09-18)* | **LZ2HV's rc034 merged: the Flex settings key is `flex_native_last_all`.** His rc034 carries the antenna save/restore, the per-band pairs and the antenna tuner as sent to him, and renames the `ms_mesages` key from `flex_native_last_freq` to `flex_native_last_all`. This tree follows: a `flex_native_last_freq=` line from an earlier build is no longer read and is dropped at the next save, so **every user starts once more on 14.074 and the antenna pairs are relearned** — nothing else is lost. The Flex panel source is his file again with only the port's own additions on top. Verified on a FLEX-6600 in a scratch HOME: the new key is pushed, no line gives 14.074, and a line under the old key is ignored and replaced. |
| *(2026-09-19)* | **Flex native: the per-band antennas are saved under the band's NAME.** The entries on the `flex_native_last_all` line were keyed by MSHV's band index (`8:ANT2:ANT2`); a band added to the table later would move every index after it, and everybody's antennas with them (LZ2HV's point, and his two-line sketch). They are now `14 MHz:ANT2:ANT2`, the same name the band menu shows — a user-defined band included. A line in the old index form is still read, once, and saved back under the names; a name this build does not have is dropped. Verified on the FLEX-6600 on his rc034 tree with the diff: name form restores and round-trips unchanged, the index form restores the same and is re-saved as names, an unknown name is dropped and the band learned. |
| *(2026-09-21)* | **Keyboard shortcuts answer the physical Control key.** Qt on macOS puts the shortcut table's "Ctrl" on the Command key, and the application menu owns Cmd+Q (Quit) and Cmd+H (Hide) while macOS owns Cmd+` (next window) — so MA Standard, MA DXpedition and MSHV Help had no working shortcut on a Mac, and every other Ctrl shortcut worked on Cmd only while the Keyboard Shortcuts window said Ctrl. Now the physical Control key fires every `Ctrl+…` shortcut as the table says (Control+Q, Control+`, Control+H, Control+K, …), and Cmd keeps working wherever macOS leaves it alone. Mac-only, in `main_ms.cpp`: a re-dispatch at the top of `keyPressEvent()` and a Control-key twin on every single-key Ctrl menu shortcut. Tested with real keypresses on a scratch-HOME launch of a public build. |
| *(2026-10-02)* | **A rig or TCI program that is not running no longer crashes MSHV.** Qt 5.15 on macOS crashes when a TCP connection fails: `qcfsocketnotifier.cpp` reads the socket's bookkeeping after its own error handler has freed it. Qt 6 removed that code in `52f1ba17`; 5.15 never got the fix. MSHV hit it at startup whenever the network rig it connects to was not listening, for example Hamlib NET rigctl with SDR-Control closed: 4 of 15 test launches crashed at the splash screen. `Network::connectToHost()` now makes the connection itself with a plain socket and hands Qt one that is already connected. The TCI WebSocket opens only after a plain connect to its port succeeds. 0 crashes in 15 after the change. `network.{h,cpp}`, `_MACOS_`-guarded, upstream lines untouched. |
| `v2.76.7-mac11` | **LZ2HV's final MSHV 2.76.7, and everything in the dated rows above.** From 2.76.7: the Log window remembers its column widths, and on macOS its size as well (it used to reopen at its minimum every time; the fix was taken upstream and is in his final). The Flex panel is translated in his 13 finished languages (French and Brazilian Portuguese still to come). **The Flex antenna tuner is in the public build** — the "Antenna tuner" group in the Flex panel (status, **Tune**, **Bypass**, **Memories**), shown only on a radio with an internal tuner; it was kept out of public releases until LZ2HV's own release carried it. **A tune keys the transmitter: put an amplifier in standby first.** Window title `MSHV macOS 2.76.7 mac11`. Apple Silicon only — Intel Macs stay on mac10. |
| *(2026-10-07)* | **Four fixes since mac11.** (1) **Flex panel: Enter in a power box no longer starts an antenna tune.** In a dialog every push button can be the default, so the tuner's Tune took the Return key, and Enter in RF / Tune / Max power (whose tooltip asks for it) also sent `atu start` — the radio transmitted. Tune and Bypass now act only on a click. (2) **TCI: the IQ/audio stream starts at launch** (Vinod VU3ESV). `audio_start` was latched before the TCI socket existed, so the re-arm at init-complete was swallowed and nothing streamed until Interface Control → Disconnect / Connect; the start is now recorded only when it can actually be sent, and the latch is cleared on any drop. (3) **Interface Control: the transverter-offset preview works for a user-defined band**, from the band's own default frequency (its name carries none, so the preview showed the bare offset). (4) **Settings: Flex Native greys out the soundcard-only controls**, as TCI does (LZ2HV). |
| `v2.76.7-mac12` | **The four fixes in the 2026-10-06 / 10-07 rows above, released**: the Flex panel no longer starts an antenna tune on Enter in a power box, the TCI IQ/audio stream starts at launch (Vinod VU3ESV), the transverter-offset preview works for a user-defined band, and Flex Native greys out the soundcard-only settings (LZ2HV). README credits FT2 to its creators. Window title `MSHV macOS 2.76.7 mac12`. Apple Silicon only — Intel Macs stay on mac10. |
| *(2026-10-08 / 10-09, ships in mac13)* | **MSHV tells you when a new Mac release is out.** The MSHV application menu (under *About MSHV*) has **Check for Updates...** and **Check for Updates Automatically** (on by default). About 10 s after start, and again every hour while MSHV stays open, MSHV asks GitHub for the latest release of this port when a day has passed since the last check that got an answer (`api.github.com/repos/vu2cpl/mshv-macos-port/releases/latest` — one anonymous request; the only thing it sends is the MSHV version in the User-Agent). If it is newer, a window shows the release notes with **Download** (opens the release page in your browser — nothing is downloaded or installed by MSHV), **Skip This Version** (the automatic check stays quiet about that version) and **Remind Me Later**. An automatic check that fails (offline, no answer, GitHub refusing) says nothing and does not count as the day's check: MSHV tries again at the next start, or an hour later if it is still running. Check for Updates... says what happened. **The window never takes the Return key:** no button in it is the default, so Return does not open the browser, and Esc is Remind Me Later; when the check opened it by itself it appears without taking the keyboard, so typing in MSHV carries on (2026-10-09). Check for Updates... brings it to the front as usual. A development build (a version with "dev" in it) never checks by itself; Check for Updates... still works. Its state lives in `settings/ms_update.ini`, not in `ms_settings`. `src/mshv_update_check.{h,cpp}`, `_MACOS_` only. For testing, `MSHV_UPDATE_TEST_VERSION=2.76.6-mac1` makes a build compare as that version. |
| `v2.76.7-mac13` | **The update check in the row above, released** — *Check for Updates...* and *Check for Updates Automatically* in the MSHV application menu; the first release that can tell you about the next one. Window title `MSHV macOS 2.76.7 mac13`. Apple Silicon only — Intel Macs stay on mac10. |
| *(2026-10-14, ships in mac14)* | **A new install starts with *Use Selected Constant TX Audio Frequency* OFF.** The settings seed came from LZ2HV's rc013 package with this Interface Control option ticked (`static_tx_parms=1#1500`), so on a fresh install with CAT the radio's dial moved on every FT8 / FT4 / FT2 / Q65 transmission: MSHV sends the tone at 1500 Hz and moves the dial by the difference. The signal still landed on the TX marker, but an operator sees the dial jump (reported as 28.074.0 on RX, 28.074.9 on TX with the marker high in the passband). LZ2HV's own seed ships it off (2.76.7: `0#1500`); ours now matches. Only a fresh install is affected; an existing `ms_settings` keeps its own choice, and the box is under *Options → Interface Control*. The same seed hid the decode lists' **Time column in FT8 and FT4** (`def_show_lcols`); it is shown again, as in LZ2HV's seed (*Options → Decode Lists Options → Show/Hide Time Column FT*, saved per mode). |
| *(2026-10-19, ships in mac14)* | **A build given out between releases says which candidate it is.** The window title of a test build now names the release it leads up to and its candidate number — e.g. `MSHV macOS 2.76.7 mac14 rc1` — and the release itself is plain `mac14`. Before, every build after mac13 still called itself mac13. *Check for Updates* counts a candidate as older than its release, so someone running mac14 rc1 is told when mac14 is out, and is not offered mac13. |
| *(2026-11-17, ships in mac14)* | **MSHV's normal style is readable on a Mac in Dark mode.** MSHV has two looks: the normal (light) style and *Palette ▸ MSHV Dark Style*. In the normal style on a Mac whose system appearance is Dark, the decode-list text could not be read, the Speed / Start / BW boxes looked empty and several labels were dark on dark: the style drew its light backgrounds under the system's dark-mode text colours. A new install starts in the normal style, so a Dark-mode Mac showed this at first launch. MSHV now takes the light appearance for itself whenever the normal style is selected (title bar, menus and file dialogs included); the system setting is not changed. *MSHV Dark Style* is unchanged and looks the same in both system appearances. For a dark window, tick *Palette ▸ MSHV Dark Style* and restart MSHV. |
| *(2026-12-19, ships in mac14)* | **LZ2HV's final MSHV 2.76.8.** From 2.76.8: a filter that drops likely false FT8 decodes, builds on Qt 5 and Qt 6, the About and Help pages credit the macOS binaries, a new default DX cluster. **Also the part of 2.76.7 that the Mac releases mac11 to mac13 did not have:** the FT2 / FT4 / FT8 a-priori (AP) state is reset on a band change, a UDP *Configure* message from a logging program sets MSHV's mode, IC-7110 in the Icom list, LZ2HV's FT2 / FT4 / FT8 decoder rework and the FT2 display limit; and a new install no longer starts with LZ2HV's callsign and grid as My Call. On 42 recordings the 2.76.8 build decodes the same 465 messages as the mac14 rc2 build before it. The port now also builds on Qt 6 (6.10.1 tested, same decodes); from mac14 the releases are built with Qt 6 and say Qt6 in their file names (LZ2HV's rule). |
| `v2.76.8-mac14` | **LZ2HV's final MSHV 2.76.8 and everything in the dated rows above, released — built with Qt 6.10.** It needs **macOS 13 (Ventura) or later**; on macOS 11 or 12 stay on mac13, the last release built with Qt 5.15. The files are named `MSHV-macOS-AppleSilicon-Qt6.dmg` / `.app.zip`: LZ2HV's rule says a Qt 6 build says so in its file name. Window title `MSHV macOS 2.76.8 mac14`. Apple Silicon only — Intel Macs stay on mac10. |

Plus a number of small fixes during the same sessions: the
band-switcher list (just edit `def_band_bt_sw` in `ms_settings`),
Helvetica Neue + Menlo font defaults, etc.

## Updating from a new LZ2HV release

One-time setup (only if the `upstream` remote isn't already there):

```
git remote add upstream https://github.com/LZ2HV/MSHV.git
git remote set-url --push upstream DISABLED
```

Per release:

```
git fetch upstream main
git checkout macos-port
git rebase upstream/main
```

If the rebase replays cleanly: rebuild, smoke-test, then
`git push origin macos-port --force-with-lease`.

If git stops on a conflict: it'll be in one of the files we touched.
The conflict is almost always **additive** — upstream changed code
near a `#if defined _MACOS_` block we own. Keep both. The pattern is:

```
<<<<<<< HEAD (upstream)
upstream's new code
=======
our existing code, plus our _MACOS_ block
>>>>>>> macos-port
```

→ keep upstream's new code, then re-apply our `#if defined _MACOS_`
block immediately after the upstream `_LINUX_`/`_WIN32_` block.
`git add <file>` + `git rebase --continue`.

Most-likely conflict sites (in rough order of likelihood):

- `src/HvMsCore/mscore.cpp` and `src/HvMsCore/mscore.h` (audio
  dispatch)
- `src/HvMsPlayer/libsound/mpegsound.h` and `rawplayer.cpp`
- `src/HvMsPlayer/msplayerhv.cpp`
- `src/SettingsMs/settings_ms.cpp` (device dropdown emit)
- `src/HvTxW/HvRadioNetW/network.cpp` (TCI client)
- `src/HvTxW/HvRadioNetW/radionetw.cpp` (UDP broadcast id)
- `src/HvRigControl/hvrigcontrol.cpp` (TCI auto-connect deferral)
- `src/HvTxW/HvLogW/hvlogw.cpp` (QToolButton menu)
- `src/HvTxW/hvmultianswermodw.cpp` and `.h` (MA dialog wiring)
- `src/HvTxW/hvtxw.cpp` (decoded-text broadcast gate)
- `src/CpuWidget/cpusensorhv.{cpp,h}` and `cpuwudget.{cpp,h}`
- `src/config.h` (`APP_NAME` for `_MACOS_`)
- `src/main_ms.{cpp,h}` (HvMixerMain include + instantiation)
- `src/HvDecoderMs/{decoderms,decoderpom,decoderq65}.h` (complex shim
  include)
- `MSHV_macOS.pro` if LZ2HV added or removed source files

### New source files in LZ2HV

LZ2HV occasionally adds files (new mode, new dialog, new
translation). They'll appear after the rebase. They have to be
mirrored into `MSHV_macOS.pro` under the right block (HEADERS /
SOURCES / RESOURCES / TRANSLATIONS) or the link will fail.

Quick diff against the Linux-x86_64 .pro:

```
diff <(grep -E '^[ ]*src/.*\.(cpp|h|qrc|ts)' MSHV_macOS.pro | sort -u) \
     <(grep -E '^[ ]*src/.*\.(cpp|h|qrc|ts)' MSHV_x86_64.pro | sort -u)
```

Anything in x86_64.pro but not macOS.pro needs adding to macOS.pro
— **except** the Linux-specific files we deliberately skip:

- `src/HvMsCore/linsound_in.cpp` (replaced by `macsound_in.cpp`)
- `src/HvMsPlayer/libsound/linsound_out.cpp` (replaced by
  `macsound_out.cpp`)
- `src/HvAlsaMixer/hvalsamixer.cpp`, `hvcbox.cpp`,
  `hvmixermain.cpp`, `hvrbutton.cpp`, `hvvtext.cpp` (the ALSA mixer
  widget; we use a header-only stub on Mac)
- `src/HvAlsaMixer/hvalsamixer.qrc` (Linux-only icons)
- `src/HvRigControl/qexsp_1_2rc/qextserialenumerator_linux.cpp`
  (replaced by `qextserialenumerator_osx.cpp`)

### Build + smoke test after rebase

```
/opt/homebrew/opt/qt@5/bin/qmake CONFIG+=sdk_no_version_check MSHV_macOS.pro
make -j8
open --stderr /tmp/mshv.stderr bin/MSHV.app
```

Run a full RX cycle, hit TUNE, check:

- TCI connects within ~3 s of launch (no manual Disconnect/Connect)
- "SDR ON" goes green when MONITOR is on
- Decodes appear on waterfall and in decode list
- RUMlog (or whichever logger) gets QSO logs and DXSpots
- TX audio is clean (no flutter)
- `Options ▸ Macros` saves the callsign
- The window is readable in the style in use (normal style: light, also on a
  Mac in Dark mode; *MSHV Dark Style*: dark), Menlo decode columns

If all of that works, you're done.

```
git push origin macos-port --force-with-lease
git push origin main   # bring along any new commits on upstream main too
```

## Files we own (created by the port)

- `MSHV_macOS.pro` — Qt project file, Mac-specific
- `macos/Info.plist` — bundle metadata, `NSMicrophoneUsageDescription`,
  icon ref
- `macos/MSHV.icns` (+ `MSHV.iconset/`) — app icon
- `MACOS_PORT_README.md` — this file
- `src/mshv_app_path.h` — `~/Library/Application Support/MSHV/` redirect
  for App_Path on macOS, with first-launch seeding from the bundle's
  `Contents/Resources/`
- `src/mac_complex_shim.h` — C99 complex.h surface for libc++
- `src/mshv_thread_helper.h` — 8 MB pthread stacks
- `src/mshv_mac_appearance.h` — the light macOS appearance for the app while MSHV's normal style is
  selected (the normal style was partly unreadable on a Mac in Dark appearance); called once from `main()`
- `src/mshv_update_check.{h,cpp}` — the update check against this port's
  GitHub releases (Check for Updates... in the application menu; state in
  `settings/ms_update.ini`)
- `src/HvMsCore/macsound_in.cpp` — PortAudio capture backend
- `src/HvMsPlayer/libsound/macsound_out.cpp` — PortAudio playback
  backend

## Runtime data layout

User-mutable state at runtime:

```
~/Library/Application Support/MSHV/
├─ settings/
│  ├─ ms_settings    ← geometry, audio devices, mode, all dialog state
│  ├─ ms_macros      ← callsign, grid, macros
│  ├─ ms_mesages
│  ├─ ms_start
│  ├─ ms_stinfonet   ← UDP broadcast / per-band antenna / DAX TX buffer
│  ├─ azel.dat       ← Moon/Sun Az/El + Doppler for rotator / tracking programs, rewritten every 2 s while the Astronomical Data window is open
│  ├─ ms_update.ini  ← update check: automatic on/off, time of the last successful check, skipped version
│  └─ database/      ← cty.dat, msloc_db, msbcn_db, mstn_db, sat.dat
├─ log/              ← mshvlog.edim (QSO log)
├─ AllTxtMonthly/    ← ALL_YYYY_MM.TXT — monthly running text log
├─ ExportLog/        ← exported ADIF/Cabrillo
├─ RxWavs/           ← recorded WAVs
└─ Screenshots/      ← saved waterfall PNGs
```

The bundle's `Contents/Resources/` mirrors this same tree but is
**only a first-launch seed**. `mshv_app_path.h::mshv_app_data_path()`
runs at app startup, mkdir's the Library tree, and copies missing
files from Resources to Library (`cp -n` semantics — never
overwrites). After that, the app reads/writes Library exclusively.

The bundle is read-only at runtime, so it can sit safely in
`/Applications/`. Dragging a new MSHV.app over the old one preserves
all user state because user state isn't in the bundle.

The `MSHV_macOS.pro` `QMAKE_POST_LINK` step still populates the
bundle's Resources/ with seed data after each `make` so the bundle
remains self-installable on a fresh Mac. The `cp -n` vs rsync split
in that step controls which seed files get refreshed on every
rebuild vs preserved across rebuilds. Its paths are shell-quoted, so
the tree can sit under a path with spaces in it.

## Backing up before a major change

```
DATE=$(date +%Y%m%d-%H%M)
cp -R "$HOME/Library/Application Support/MSHV" \
      ~/Desktop/mshv-backup-$DATE/
```

That captures everything mutable.

## Known caveats

- **Icon resolution**: source PNG was 32×32; icns upscales look
  blocky at Dock-zoom sizes. Drop a 512+ px PNG in `src/pic/` and
  rerun `iconutil` if you want crisp.
- **CPU widget**: per-CPU usage via `host_processor_info`. The
  P-core/E-core split on M-series isn't labelled — they just appear
  as N independent cores. Cosmetic only.
- **User state lives in `~/Library/Application Support/MSHV/`** (not in
  the bundle). The bundle's `Contents/Resources/` is a seed that gets
  copied into Library on first launch (`cp -n` semantics — never
  overwrites). After that, settings/log/QSO history/decoded-text logs
  read and write from Library. So dragging a new MSHV.app to
  `/Applications/` is safe — your state stays put. See
  `src/mshv_app_path.h`.
- **No code-signing or notarisation.** Fine for personal use; required
  for distribution.

## Quick references

| Question | Answer |
|---|---|
| Which Qt? | Qt 6.10 (qt.io) for releases since mac14, which therefore need macOS 13 or later; qt@5 (5.15.x) still builds and made mac1 to mac13. A Qt 6 build says Qt6 in its file name |
| Which audio API? | PortAudio over CoreAudio |
| Which complex.h? | clang built-ins (`__builtin_complex` etc.) — see `mac_complex_shim.h` |
| Which CPU API? | `host_processor_info(PROCESSOR_CPU_LOAD_INFO)` |
| Which serial enum? | `qextserialenumerator_osx.cpp` (already in upstream) + IOKit framework |
| Which TCI? | Identical to Linux — bypasses PortAudio |
| Which icon source? | `src/pic/ms_ico.png` upscaled via `iconutil` |
| Where's the build .pro? | `MSHV_macOS.pro` |
| Where's the build script? | None — just `qmake && make`. The `bin/` dir is the destination. |

## Pulling out a single fix as an upstream patch

If you ever want to send a fix to LZ2HV upstream (one of the audio,
complex.h, or PortAudio bits is genuinely broken on macOS, not just
Mac-specific), the relevant `_MACOS_` blocks are isolated enough to
extract individually with `git format-patch`. Most of our patches
are platform-conditional and won't affect Linux/Windows when applied,
so a clean pull request is feasible.

The exception: the QToolButton replacement in `hvlogw.cpp` is also
useful on Linux/Windows when running with `setNativeMenuBar(false)`,
which would make a more general upstream contribution.

## Native FlexRadio VITA-49 backend (mac8)

`src/HvRigControl/HvRigCat/network/flexvita.{h,cpp}` — takes RX and TX
audio straight off a FLEX-6000/8000 over the radio's own protocol, with
no SmartSDR, TCI bridge or DAX virtual audio device in the path. (These
two files sat in their own `HvRigCat/flexvita/` directory up to mac9;
LZ2HV asked for them beside `network.cpp`, so from 2026-09-07 they live
in `HvRigCat/network/`. The control/monitor panel, `flexpanel.{h,cpp}`,
stayed behind in `flexvita/` — it is UI, not protocol.)

It reuses the network-audio seam LZ2HV already built for TCI
(`_SetRxAudioTci_`), so `mscore.cpp` needed one condition widened and the
decoder is untouched. MSHV already spoke the SmartSDR command protocol
for its eight `FlexRadio SmartSDR Slice A..H` rig models; only the audio
half was missing.

Measured protocol facts, since two of them are counter-intuitive:

- DAX **receive** is 24 kHz float32 big-endian, stereo-interleaved with
  L == R — not 48 kHz mono. De-interleaved it is natively one of MSHV's
  input rates, so it reaches the decoder with no resampling at all.
- DAX **transmit** is a different wire format, not the mirror of receive:
  packet type 1, class `0x534C0123`, 284-byte packets carrying 128 mono
  int16 big-endian samples, to UDP 4991. Send the receive form back and
  the radio keys perfectly and emits nothing at all.
- Meter scaling depends on the meter's **unit**: dBm/dBFS/SWR `/128`,
  Volts `/256`, degC `/64`, RPM `/1`.

**Exactly one thing may key the radio.** With the backend running, MSHV
holds **two** TCP sessions to the radio's API port — `flexvita`'s own
`client gui` session and the `FlexRadio SmartSDR Slice A..H TCP`
rig-control session. Two `ESTABLISHED` rows from one MSHV pid in
`lsof -nP -i TCP:4992` is the normal picture; both *keying* is not.

If both key, you get a **double relay click on every transmission**.
The rig-control Flex `set_ptt` does not send a bare `xmit` — it sends
`dax audio set N tx=1`, then `slice set <n> tx=1`, then `xmit 1`, and
that middle command re-designates the transmit slice milliseconds after
`flexvita` has already keyed, so the radio drops and re-engages its T/R
and band relays. `HvRigControl::SetPtt_p()` therefore skips the keying
when `id==0 && _FlexVitaTxActive_()`. The id matters:

| id | Only caller | Suppressed? |
|---|---|---|
| 0 "All" | `Main_Ms::SetRigTxRx()` — the app's TX transition | yes, the Flex hook already keyed |
| 1 | `TestPtt()` — the START PTT TEST button | no; nothing else keys that path |
| 2 | `TestPtt2()` — second PTT line (amp / SO2R) | never touched |

Deliberately narrow: the p2 RTS/DTR line still fires, the static-TX and
QRG frequency handling in the caller is untouched (and preserves the id
through `ss_id`, so the automatic path stays id 0), and `fsdrs_poll` is
re-armed from `set_freq` / `set_mode` / init so polling does not stall.

Note START PTT TEST on a Flex still keys over the *rig-control* session,
so its relay behaviour looks like the pre-fix behaviour — correct, since
during a deliberate test it is the only thing keying.

Note the **"PTT OFF" radio button is not a workaround** — for a network
rig, `SetPtt_p` keys through the `omnirig_active || net_active` branch,
which is tested before and independently of `rb_ptt_off` / `rb_cat`.

**The slice has to agree too.** Removing that keying also removed what
had accidentally been holding the two halves together: `slice set <n>
tx=1` on every key dragged the transmitter onto the rig control's slice.
Nothing else forced the audio backend and the rig control onto the same
slice, and a disagreement means MSHV **displays one frequency and works
another**. `FlexVita::ChooseSlice()` therefore prefers, in order: the
slice selected in Rig Control (`Slice A..H TCP` → 0..7, read through
`_GetFlexNativeSlice_()` beside `_GetFlexNativeHost_()`) if it exists on
the radio; then any slice this session already owns; then a new one.

Adopting the configured slice is allowed even when another client owns
it — the rig control addresses slices by number regardless of owner, so
following it is what keeps the two consistent, and `slice_created_`
stays false so `Stop()` never removes a slice it did not make. The radio
assigns the index when a slice *is* created, so a mismatch there is
fixed by pointing Rig Control at the matching slice letter. Either way
it is now visible instead of silent: red on the Flex panel's top line,
and a `START` record in `flexvita_tx.log` —

    11:57:15.269  START   slice=0 rig_wants=0 adopted

which matters because a Finder-launched bundle has no visible stderr.

The TX format is Dick Hale **W7PP**'s finding, from his GPLv3 WSJT-X
fork; the implementation here is independent.
