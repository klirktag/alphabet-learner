# Flatpak

Packages the alphabet-learner web app as a native desktop app for Linux.

The wrapper is a small GTK4 + WebKitGTK 6 program ([src/main.c](src/main.c))
that runs on the `org.gnome.Platform` runtime, so the bundle stays small
(~2 MB). The page is loaded from `file://` so WebKitGTK's media player can
play the bundled `<audio>` files; `localStorage` (selected audio source,
"Visa ord" toggle) still persists for the file origin.

## Build

```bash
./build-flatpak.sh            # build + export build/abc-app.flatpak
./build-flatpak.sh install    # build + export + install for current user
./build-flatpak.sh run        # build + export + install + launch
```

Requires `flatpak-builder` and the `org.gnome.Sdk`/`org.gnome.Platform`
version 50 runtimes (flatpak will offer to install them).

The build script produces a standalone bundle at `build/abc-app.flatpak`.
Install it on another machine with:

```bash
flatpak install abc-app.flatpak
```

## CI / releases

[.github/workflows/flatpak.yml](../.github/workflows/flatpak.yml) builds the
bundle on every push to `master` and publishes it as a GitHub Release
(`v1.0.<run-number>`). Manual runs via `workflow_dispatch` publish too.

## Files

- `se.ekirprivat.abcapp.json` — the Flatpak manifest.
- `se.ekirprivat.abcapp.desktop` / `.metainfo.xml` / `.png` — desktop
  integration and AppStream metadata.
- `src/main.c` — the GTK4/WebKitGTK launcher.
