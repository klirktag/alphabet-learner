# Alphabet Learner (ABC app)

A full-screen alphabet keyboard for young children. The keys are arranged
**alphabetically, not QWERTY** — that is deliberate for early learners. Tap a
key (or press the matching key on a physical keyboard) and the app plays a
recording of the letter's name. With **Visa ord** enabled it then shows a
random word and picture for that letter.

The same app is available three ways:

- **Web** — plain HTML, CSS and JavaScript, no build step.
- **Android** — a self-contained, offline APK.
- **Linux desktop** — a small Flatpak bundle.

Touch on a tablet is the primary interaction; mouse and physical-keyboard
input are supported as a bonus.

## Features

- Alphabetical keyboard that fills the viewport and scales from phones to
  tablets and desktops (sizing uses `vmin`).
- Bright, child-friendly keys with a press animation.
- Six bundled audio sources (five Swedish, one English), switchable at
  runtime from the Settings popup.
- **Visa ord**: after each letter, a random word image + spoken word. 100
  Swedish toddler nouns, with 2–8 options per letter.
- Choices persist across reloads via `localStorage`.
- Fully offline: every sound and image ships with the app.

## Quick start (web)

No build step and no dependencies to install — just serve the directory:

```bash
python3 -m http.server 8000
# then open http://localhost:8000
```

Browser support: Firefox, Chrome/Chromium, Brave, and Android WebView all play
the bundled Opus-in-WebM audio. Safari is not a target (it does not play
Opus-in-WebM).

## Using the app

- Tap a key, or press its letter on a physical keyboard.
- **Settings** (cog wheel, bottom right) lets you pick the audio source and
  toggle **Visa ord**. On desktop, `Esc` closes the popup.
- Tapping the word card dismisses it early; it also auto-hides after a few
  seconds.

## Configuration

Everything is configured in [script.js](script.js):

| What | Where | Notes |
| --- | --- | --- |
| Language | `LANG` | `"sv"` (default) or `"en"`. |
| Alphabet + row layout | `ALPHABETS[LANG]` | Swedish rows are 7/8/7/7, English 6/7/7/6. |
| Audio sources | `SOURCES[LANG]` | Ordered list of `{ id, label }`. |
| Words | `WORDS[LANG]` | `{ letter: [{ folder, label }, ...] }`. |

Each source resolves to `sound/<LANG>-<id>/<slug>.webm`, where the slug maps
`å→aa`, `ä→ae`, `ö→oe`. Adding a source means dropping a folder under
`sound/` and appending one line to `SOURCES[LANG]`.

## Bundled audio sources

| Source | Engine | Voice / data | Redistribute |
| --- | --- | --- | --- |
| `en-espeak` | espeak-ng (GPL-3) | Synthetic | Yes |
| `sv-espeak` | espeak-ng (GPL-3) | Synthetic | Yes |
| `sv-piper-nst` | Piper (MIT) | NST corpus, CC0 | Yes |
| `sv-piper-alma` | Piper (MIT) | Model CC BY 4.0 | Yes, attribution required |
| `sv-piper-lisa` | Piper (MIT) | License not stated upstream | Verify before distributing |
| `sv-recorded` | — | Placeholder = `sv-espeak` | Owner's call |

Each folder holds the served `*.webm` files plus `originals/*.wav` so the
WebMs can be re-encoded later.

## Regenerating audio

### espeak

```bash
LETTERS=(A B C D E F G H I J K L M N O P Q R S T U V W X Y Z Å Ä Ö)
SLUGS=(a b c d e f g h i j k l m n o p q r s t u v w x y z aa ae oe)
for i in "${!LETTERS[@]}"; do
    espeak -v sv+f3 -s 130 -p 60 \
        -w "sound/sv-espeak/originals/${SLUGS[$i]}.wav" "${LETTERS[$i]}"
done
```

For English, use `-v en-us+f3` and iterate `A–Z` into
`sound/en-espeak/originals/`.

### Piper

Piper is expected at `~/.local/piper/piper/piper` with the three
`sv_SE-{nst,alma,lisa}-medium.onnx` voices. See [CLAUDE.md](CLAUDE.md) for the
full install commands. To synthesise one voice:

```bash
PIPER=~/.local/piper/piper/piper
for i in "${!LETTERS[@]}"; do
    echo "${LETTERS[$i]}" | $PIPER \
        --model ~/.local/piper/sv_SE-nst-medium.onnx \
        --output_file "sound/sv-piper-nst/originals/${SLUGS[$i]}.wav"
done
```

### Encode to the served format

```bash
for f in sound/<source>/originals/*.wav; do
    out="sound/<source>/$(basename "${f%.wav}").webm"
    ffmpeg -y -i "$f" -c:a libopus -b:a 32k -vbr on -application voip "$out"
done
```

Do not switch the container to MP4: Firefox refuses Opus-in-MP4.

## Word assets

Word audio and images live at
`sound/<lang>-<source>/words/<folder>/{audio.webm, image.svg}`. The generator
is idempotent and fills in anything missing:

```bash
python3 tools/generate_words.py
```

It downloads the Twemoji SVG for each word (cached in
`/tmp/alphabet-emoji-cache/`), runs Piper and espeak for the audio, encodes it
to Opus-in-WebM, and mirrors espeak output into `sv-recorded` as a placeholder.

To add a word, append a tuple to `WORDS` in the generator, run it, then add a
matching entry to `WORDS[LANG][letter]` in [script.js](script.js). Folder slugs
follow the same ASCII convention (`å→aa`, `ä→ae`, `ö→oe`).

## Android app

[android/](android/) wraps the web app in a single full-screen WebView and
bundles every asset, so it runs offline. The APK is built directly with the
Android SDK tools — no Gradle.

```bash
./android/build.sh run        # build → adb install → launch
./android/build.sh install    # build → adb install
./android/build.sh            # build only (android/build/alphabet-learner.apk)
```

Defaults assume `ANDROID_HOME=/home/ekirprivat/android-sdk`, build-tools
36.0.0 and platform android-36. Package: `com.example.alphabetlearner`.

## Linux desktop (Flatpak)

[flatpak/](flatpak/) packages the same web app as a GTK4 + WebKitGTK desktop
app on the `org.gnome.Platform` runtime.

```bash
./flatpak/build-flatpak.sh            # build + export flatpak/build/abc-app.flatpak
./flatpak/build-flatpak.sh install    # build + export + install for the current user
./flatpak/build-flatpak.sh run        # build + export + install + launch
```

The manifest is [flatpak/se.ekirprivat.abcapp.json](flatpak/se.ekirprivat.abcapp.json).
The page is loaded from `file://` because WebKitGTK's media player cannot fetch
`<audio>` from custom URI schemes.

CI ([.github/workflows/flatpak.yml](.github/workflows/flatpak.yml)) builds the
bundle on every push to `master` and publishes it as a GitHub Release
(`v1.0.<run-number>`). Install a release with:

```bash
flatpak install abc-app.flatpak
```

## Project layout

```
index.html            page shell
style.css             keyboard layout, colors, settings/word-card styling
script.js             alphabet, sources, words, audio, input handling
vendor/               vendored jQuery (no CDN — needed for offline WebView)
sound/                bundled audio + word images, one folder per source
tools/generate_words.py   regenerates word audio and images
android/              APK build script, manifest, resources, Java activity
flatpak/              Flatpak manifest, launcher, desktop metadata
.github/workflows/    CI: build and publish the Flatpak
CLAUDE.md             deeper implementation notes and workflows
```

## Credits and licenses

- **Twemoji** images are CC-BY 4.0.
- Swedish voices: Piper TTS (MIT). Voice "nst" was trained by KBLab at the
  National Library of Sweden on the NST Swedish speech corpus (CC0). Voice
  "alma" is by yeagersthlm (CC BY 4.0).
- jQuery is vendored under its own MIT license.
