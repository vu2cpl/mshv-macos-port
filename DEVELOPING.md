# Developing on this port

Notes for anyone (human or agent) maintaining the macOS port. End-user
documentation is in `README.md`. Detailed rebase + architecture notes
are in `MACOS_PORT_README.md`.

## Rule 1: User state is sacred — never lose it across rebuilds

Users keep callsign, grid, mode/band switcher selections, audio
device choice, filter ranges, QSO log, decoded-text monthly logs,
and dialog state. **A rebuild or new install must never force them
to redo any of it.**

### Where state lives

`~/Library/Application Support/MSHV/`
- `settings/{ms_settings, ms_macros, ms_mesages, ms_start, ms_stinfonet, azel.dat, database/}`
- `log/mshvlog.edim` — QSO log
- `AllTxtMonthly/ALL_YYYY_MM.TXT` — running decoded-text log
- `ExportLog/`, `RxWavs/`, `Screenshots/`

The bundle's `MSHV.app/Contents/Resources/` is a **first-launch seed
only**. `src/mshv_app_path.h::mshv_app_data_path()` runs at startup,
mkpaths the Library tree, and `cp -n`-copies any missing files from
the bundle. After that the app reads/writes Library exclusively.

**Every runtime path goes through `mshv_app_data_path()` — no
`applicationDirPath()` outside it.** The last stray, `azel.dat` in
`hvastrodataw.cpp` (built from `applicationDirPath()`, so its write
failed silently on every Mac and the port never produced the file
rotator programs read), was fixed 2026-09-10 in the same
`#if defined _MACOS_` / `#else` shape as `HvCty::ReadCtyDat`. Check:
`grep -rn applicationDirPath src/` must show only `mshv_app_path.h`
itself, `#else` (upstream) branches and commented-out code. A live hit
anywhere else is a bug, not a style choice — it fails from a DMG and
would break a signed bundle's seal from `/Applications`.

### What this means in practice

- **Never** modify `~/Library/Application Support/MSHV/` from a
  build script, install script, or Makefile target.
- **Never** stage `bin/settings/ms_settings`, `bin/log/*`,
  `bin/AllTxtMonthly/*`, or any other user-mutable file in a commit
  unless the change is a deliberate, reviewed default for fresh
  installs. Run `git diff bin/settings/ bin/log/ bin/AllTxtMonthly/`
  before every commit; if the diff is runtime drift from testing,
  `git checkout` those files first.
- The build seed `bin/settings/ms_settings` should only carry sane
  defaults for new users — not someone's runtime state. When you
  intentionally change a default, document why in the commit message.
- **The seed `bin/settings/ms_stinfonet` must carry no credentials** —
  no QRZ logbook API key, no eQSL user or password, no Club Log email or
  password, no OTP key. Every build copies it into the bundle and every
  first launch copies it into the user's Library, so anything left in it
  ships to every downloader. Until 2026-09-16 it carried a developer's
  own upload logins; it now matches upstream's clean copy. Check it
  before committing: the credential fields in `tcps_qrz_log_all`,
  `tcp_eqsl_log_all`, `tcps_club_log_all` and `tcp_otp_all` must be
  empty.
- Drag-replacing `MSHV.app` into `/Applications/` must remain safe.
  If a change would invalidate that property, stop and flag it
  before shipping.
- If `mshv_app_path.h` ever needs surgery, test the seeding path on
  a clean `~/Library/Application Support/MSHV/` (rename it aside,
  run the bundle, verify state appears) AND the no-op path (Library
  already has data, verify nothing gets clobbered).

## Rule 2: Mac changes go behind `#if defined _MACOS_`

This branch tracks LZ2HV upstream via rebase. To keep merges clean:

- Mac-specific behaviour changes wrap in `#if defined _MACOS_`
  blocks with the upstream code preserved in the `#else`. Don't
  replace upstream lines outright.
- New Mac-only files (e.g., `src/mshv_app_path.h`,
  `src/mac_complex_shim.h`, `src/mshv_thread_helper.h`,
  `src/HvMsCore/macsound_in.cpp`,
  `src/HvMsPlayer/libsound/macsound_out.cpp`) live in their own
  files so upstream rebase doesn't touch them.
- Build glue lives in `MSHV_macOS.pro` (separate from upstream
  `MSHV.pro`) and `macos/build-standalone.sh`.
- Where a Mac fix is also useful upstream (e.g., the `QToolButton`
  log-menu shim, ms_stinfonet preservation), it can be
  unconditional — that's a judgment call, err toward
  `_MACOS_`-guarded.

See `MACOS_PORT_README.md` for the rebase workflow and
conflict-likely file list.

## Rule 3: Commit, document, push after every unit of work

1. **Commit** with a real "why" in the message.
2. **Document** anything a future reader needs to know (this file,
   `MACOS_PORT_README.md`, code comments at non-obvious spots).
3. **Push** to `origin/<branch>` so work isn't stranded locally.

Do not skip 2 or 3 unless explicitly asked to hold.

## Build

```
/opt/homebrew/opt/qt@5/bin/qmake CONFIG+=sdk_no_version_check MSHV_macOS.pro
make -j8           # produces bin/MSHV.app linked to Homebrew Qt
make standalone    # embeds Qt frameworks, ad-hoc signs, ready for /Applications
```

Releases are built with Qt 6 since mac14 (6.10.1, command in
`MACOS_PORT_README.md`); Qt 5.15 still builds. A Qt 6 build that leaves your
Mac must say **Qt6** in its file name (LZ2HV's rule).

`make standalone` is **idempotent** but doesn't refresh the binary —
it operates on whatever's currently in `bin/MSHV.app`. If you
re-`make`, re-run `make standalone` to re-embed the Qt frameworks.

After `make standalone` produces a clean bundle, drag
`bin/MSHV.app` to `/Applications/`. Library state is untouched.

## Verifying nothing leaks

After `make standalone` the script prints `main binary: clean (no
Homebrew paths)` and `embedded libs: all clean`. If it doesn't, the
bundle won't run on a Mac without Homebrew. Investigate before
shipping.

It also prints `bundle refs: all resolve`, and exits 1 when it can't:
every `@executable_path` / `@loader_path` / `@rpath` reference of every
Mach-O in the bundle must name a file that is in it. Having no Homebrew
path is not enough. Homebrew `freetype` 2.15.0 started linking
`libbrotlidec`, which loads `@rpath/libbrotlicommon.1.dylib`, and
`macdeployqt` does not follow `@rpath`. The library was left out, the
cocoa platform plugin failed to load and the app aborted at start
("Could not load the Qt platform plugin cocoa … even though it was
found"), while both older checks said clean. The script now copies such
`@rpath` dylibs from the Homebrew `lib` directory and repeats its sweep,
plugins included, until nothing new arrives. A Homebrew update can
change the bundle with no change in this tree, so launch every new
bundle before shipping it.
