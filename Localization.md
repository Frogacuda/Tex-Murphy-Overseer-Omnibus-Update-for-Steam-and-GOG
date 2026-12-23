# Language pack development

The public player starts directly in English. No language packs or setup dialog are included. For testing, place a pack under DATA\LANG beside the executable and pass a language switch for one session. Keep the pack zipped.

* `-f` selects French and `DATA\LANG\fr.zip`.
* `-g` selects German and `DATA\LANG\de.zip`.
* `-i` selects Italian and `DATA\LANG\it.zip`.
* `-s` selects Spanish and `DATA\LANG\es.zip`.

For example, run `Overseer-Omnibus-Fix.exe -s` from the installation folder. The last standalone language switch wins. These switches do not change the profile, save format, spoken audio or subtitle visibility. Enable subtitles in the game to see them. Restart after changing files.

## Patch UI translations

The **Patch UI** sheet supplements older workbooks. Translate column C, leave blank entries for English, or enter `Hold` in column D. Keep the ID and English source unchanged. Column F is a storage limit. Short labels still need to fit their buttons.

Copy the sheet into the main workbook or supply it separately. The exporter recognizes legacy preference IDs and maps them to current labels, including the longer help messages. Keep the exporter beside `patch_ui.py` in the source tree.

```text
python tools/Export-Language.py my-copy.xlsx --language es --supplement patch-ui.xlsx --output staging
```

For a previously reviewed **text-only** pack, add `--ui-base previous/DATA/LANG/es.zip` to rebuild the two UI sheets while preserving other approved translations. This mode requires the full Omnibus UI sheet. It intentionally ignores edits on other sheets. Use a separate output directory.

To check for missed labels after changing the interface, run `python tools/patch_ui.py --missing-from my-copy.xlsx`. The catalog counts all dialog controls before stripping layout fields. Keep the order stable to preserve existing IDs. Runtime labels use named keys. The displayed music label is independent of the saved device name.

## Fax text

Reports STR-9001 through STR-9031 (except unused STR-9013) use one tilde between subject and information. Keep the report number and separator. Both field names can be translated. The first colon after the tilde ends the heading. Additional colons are part of the body. STR-9032 is a separate note with line breaks.

The report header uses BED16.MFA from FONTS.LS and the body uses BED12W.MFA.

## Translating

Make one copy of the translation workbook per language. Keep sheet names, row IDs and English source text. Enter the translation in column C. Leave missing text empty. Column D set to Hold excludes a row. All other statuses, including drafts, are exported when filled. Review these before distribution. Keep numbers as text and preserve separators, including every `~` in fax text.

The workbook utility requires Python 3 and openpyxl on the translator's machine only. The exporter builds a complete ZIP in the staging folder. It includes all supported text from the workbook and the BMPs in `DATA\LANG\es\art` beside the workbook for Spanish. Substitute the selected language code or pass `--art folder` to choose another artwork directory. Missing artwork is allowed. Distribute only the resulting ZIP. Keep the workbook and source art for your next update.

```text
python tools/Export-Language.py my-copy.xlsx --language es --output staging
```

Alternatively, pass a UTF-8 `text.tsv` file (up to 8 MiB) in place of the workbook. In this mode the exporter looks for an `art` folder beside the TSV and requires only Python. The game reads only the selected ZIP. Loose authoring files are ignored.

The exporter uses standard stored ZIP entries with a version and language in the archive comment. Rebuild through the exporter instead of recompressing the ZIP. The game rejects a wrong language or format and checks each entry as it loads. The pack limit is 512 MiB, with up to 8,191 images. If the pack is absent, the selected built-in caption track remains available and other text uses English.

The TSV format uses one line per translation. Separate the ID from its translation with a single tab. Lines starting with # are comments. The first valid nonempty entry for each case-sensitive ID wins. Escape line breaks with `\r` or `\n`, tabs with `\t` and literal backslashes with `\\`. The original fonts address single bytes. Text must convert to Windows-1252 without substitutions. Check accented letters in the actual screens.

## What the IDs control

* `C01.000-EN-001` identifies the first English cue in that file. Keep EN in the ID for every language. Movie, room and inspection cues use the same rule. The player uses an override first, then available French or German text from the selected built-in track, then English. An empty external cell contributes no override. Italian and Spanish have no built-in track. Blank English timing markers are reserved. The player matches tracks by common start times and pairs intervening lines in order. Split or retimed lines merit a playback check. A clip with no English record cannot supply an English fallback.
* `C01-0042` identifies a string by its byte offset in a character script. Only the displayed label or caption changes. Leave ^1 and ^2 actions alone. Choices allow 80 characters and captions allow 480. Longer choices fall back to English. The script can also contain text that these two display paths never read.
* `STR-4000` is an example string resource. These include inventory names, topics, hints, locations, documents, puzzle prompts and faxes. Use the Faxes sheet for fax text. Text must fit the receiving control. Formats with percent signs or carets are protected. Long documents and notes revert to English if their combined entries exceed the shared text buffer.
* `DLG-1-title` and `DLG-1-0` select a dialog title and its first control. Updated preferences use keys such as `OV-1024-4`. These labels are applied after reading layout and animation metadata. Controls drawn from images or relabeled by code may need separate work. Check clipping at the intended resolution.

* The optional Help sheet uses paired IDs such as `HELP-10-title` and `HELP-10-body`. Titles also appear in search and history. Keep the original control codes and hyperlink targets. Enter real line breaks on this sheet. The exporter escapes the text for the game.

## Puzzle answers

Use plain A through Z for letter input. The original answer still works. The workbook initially holds puzzle data back. Update linked clues and artwork together, then remove Hold for the entries you intend to test.

* STR-500 through 507 accept up to nine letters on the word board.
* STR-510 requires five letters. STR-540 accepts up to fifteen.
* STR-620 through 623 accept up to eighteen letters.
* STR-630 through 634 are grid labels, limited to twenty plain letters, digits or spaces.
* STR-640 through 644 accept up to twenty-five letters, digits or spaces. STR-645 is another answer for the fifth row.

Numeric locks, chess moves and other game operands remain unchanged. Test both English and localized solutions, including the clues leading to each.

## Art and remaining coverage

Place replacements in the selected language's `art` subfolder. Use a single-frame GIF at the original dimensions with a 256-color global palette. Preserve the indices used for transparency and shared colors. The loader reads the original first and keeps it if the replacement fails to decode or has different dimensions.

For the GIF loader, EXAM.158 maps to art\ITEM-158.GIF and ATM.GIF in JIGSAW.LS maps to art\JIGSAW-ATM.GIF. Older packs can still use uncompressed indexed Windows BMP files with a 40-byte information header and 256 colors (ITEM-158.bmp or JIGSAW-ATM.GIF.bmp). Supply just one format per image. The art inventory is a review list. It includes assets loaded by other routes. Animated inspections, TGA resources, video frames and lettering baked into other formats do not use this override. Use authorized artwork only.

Puzzle links, Inventory art, Other art, Fax files, Computer copy, Literal review and Missing English are reference sheets. They do not create runtime entries. The workbook is an inventory, not a guarantee that every string is visible or replaceable. Check conversation branches, notebook actions, held frames, long faxes, puzzle input and save reloads before shipping a pack.
