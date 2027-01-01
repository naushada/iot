# TDD: regional languages in the web UIs

Status: **proposed, nothing built** (2026-12-31).

## Goal

The device UI (`iot-ui`) and the cloud UI (`apps/cloud/ui`) can be used in
English, Hindi, Marathi and Urdu, chosen by the person using them.

| Code | Shown in the chooser as | Script | Direction |
|---|---|---|---|
| `en` | English | Latin | left to right |
| `hi` | हिन्दी | Devanagari | left to right |
| `mr` | मराठी | Devanagari | left to right |
| `ur` | اردو | Perso-Arabic | **right to left** |

## What there is today

- Two Angular 14 apps with Clarity 13. No translation library; all text is
  written into templates and TypeScript, much of it in inline templates.
- A rough pattern search finds about 570 pieces of text in the device UI and
  390 in the cloud UI. The real number is higher: it misses text set in code.
- About 20 style rules in each app name `left` or `right`.
- The device UI also runs on the ESP32-S3, from a 2 MB partition with about
  630 KB used, where files are stored gzip-compressed.

## Design

### Translation at run time

One TypeScript file per language in `src/common/i18n/`. English is built in;
each other language is a separate chunk, fetched when chosen. A small service
and the `t` pipe look the text up.

| Option | Verdict |
|---|---|
| Own service, typed dictionaries | **chosen**: the compiler rejects a missing or extra key, chunk names carry a hash so no stale copy is served, and there is no new dependency |
| `@ngx-translate/core` with JSON files | not chosen: needs its own check of the keys and its own cache busting |
| `@angular/localize` | not chosen: one full build of the UI per language, which does not fit the board's flash |

- Keys name the place and meaning (`nav.signOut`), not the English text.
- `en.ts` defines the keys. Every other file is typed against it.
- A language that cannot be fetched leaves the UI as it was.
- The chooser offers English, Hindi, Marathi and Urdu. The three translations
  were offered before a speaker reviewed them (decided 2027-01-01). A language listed in
  `languages.ts` with `released: false` is only previewed with `?lang=<code>`.

### Choosing

- A chooser in the header and on the login page, listing each language in its
  own script.
- Kept in the browser (`localStorage`, key `iot.lang`). With nothing stored, English;
  the browser's language is not used. No new
  data-store key.
- A device opened from the cloud is on another host name, so it does not see the
  console's choice. **Launch UI** adds `?lang=<code>`; the device UI applies and
  stores it.

### Urdu and right to left

- `<html lang="ur" dir="rtl">`; other languages set `dir="ltr"`.
- Replace `left` / `right` rules with logical ones (`margin-inline-start`, and
  so on).
- **Risk:** we have not found official right-to-left support in Clarity 13.
  Navigation, datagrids, forms, dropdowns and modals are to be tried first; this
  decides how much work Urdu is.
- IP addresses, serial numbers, versions, URLs, keys and code stay left to
  right inside Urdu text (`dir="ltr"` or `<bdi>`).

### Fonts and formats

- In Urdu the device UI offers a text size (100, 115, 130, 150%) beside the
  language list, kept in the browser (`iot.textSize`). It zooms the whole page.
- System fonts only. No web font is added: a Nastaliq font for Urdu would take a
  large part of the board's UI partition. Urdu therefore shows in whatever
  Arabic-script font the computer has.
- Digits stay `0-9` in all languages. Dates and times follow the language.

### Not translated

Log and console output, protocol and setting names (LwM2M, CoAP, DTLS, data
store keys), and error text sent by the server, which stays English in this
version.

## Requirements

| # | Requirement |
|---|---|
| FR-1 | Device UI: translation loading, chooser, stored choice; login page and shell translated |
| FR-2 | Try Clarity 13 right to left, then make both UIs' layout direction-independent |
| FR-3 | Device UI: move all text into `en.json` |
| FR-4 | Cloud UI: the same loading and chooser, and move all text into `en.json` |
| FR-5 | Hindi and Marathi translations, reviewed by a speaker of each |
| FR-6 | Urdu translation, reviewed by a speaker, with right to left on |
| FR-7 | Launch UI passes the chosen language to the device |

Released in two phases (decided 2026-12-31). A language is offered in the chooser
only when its file is complete. The device UI got Urdu on 2027-01-01, also
before review; the cloud UI has no languages yet.

| Phase | Ships | Requirements |
|---|---|---|
| 1 | English, Hindi, Marathi | FR-1, FR-3, FR-4, FR-5, FR-7 |
| 2 | Urdu | FR-2, then FR-6 |

In phase 1, new style rules use logical directions (`margin-inline-start`), so
that phase 2 has less to change.

## Testing

- The build, which fails when a language file differs in keys.
- Screenshots of every page in each language, from a headless browser in
  Podman, looked over for clipped or overlapping text and, in Urdu, mirroring.
- ESP32-S3: the UI partition size after the change, and switching language on a
  real board, directly and through the cloud.

## Open questions

- Who reviews the Hindi, Marathi and Urdu text? Drafts can be machine-made, but
  wrong wording on a button such as *Factory reset* is a real hazard.
