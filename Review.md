# Findings for the post-cleanup review

These are candidates for a separate behavior change. Each entry records the
observed code path, remaining uncertainty and a focused way to test it.
Addresses identify the Win32 game layout.

## Open

### Gameplay and drawing regression checks

* Compare the title, hover and pressed button shadows, panel transitions,
  inventory dragging, travel icons and conversation choices. Test black
  text backgrounds and both 252 and 255 magenta keys over moving imagery.
* Check scaled FLIC delta frames, including unchanged rows. Packed 15/16-bit
  conversion has round-trip coverage. Lower-depth blends and uncommon mask
  modes still need visual comparison with representative art.
* Exercise a legacy profile, room changes, death and resume, the brain and
  domino puzzles, skipping a movie and returning from dialogue. Include
  missing-media handling and a normal exit. The startup smoke test ends
  at the title screen.


### P1. Empty columns in the character grid

MoveDown at 0x004977AC wraps until it finds a nonblank character. A valid
current selection ensures termination even when it is the only choice.
Check whether loading a puzzle or changing its text can leave the cursor
in an entirely blank column. Include translated grids if available.
No hang has been observed with a valid starting cell.

### A1. Animation tracks with no frames

SetFrame at 0x00513DD2 clamps to the model's frame count minus one. A
zero-frame model would store -1 in both objects on a nonnegative request.
Verify whether empty tracks can reach this method before choosing between
rejecting an empty model and treating the request as a no-op.

### U1. Score panel history bounds

The history used by the score panel starts at offset 0x1DD and has eleven
four-byte entries before the position at 0x209. The
back operation at 0x0040FDC6 subtracts two before indexing. Push at
0x0040FE22 increments first. Neither checks the resulting position.
Inspect initialization and the callers' depth checks. Exercise repeated
forward/back navigation at the first and last pages before deciding
whether any guard belongs in the panel or in the history operations.

### M1. Entries reached through computed addresses

Direct call searches missed several live services. For example, the game
publishes the canvas scan routine by RVA and the modern code references
the object-set volume control at 0x004F2B1F. Keep address-based access in
the audit when moving further methods. Resolve uncertain address matches
before retiring more code, especially in the scene controller and input
paths.

### R1. Green channel mapping during palette conversion

The RGB565 helper at 0x004BB270 takes green bits 7 through 3 and bit 0.
The component setter instead takes bits 7 through 2. For example, a green
channel of 4 contributes no bits in the helper but contributes 0x20 in
the setter. Check the source encoding at the conversion call at 0x004BA8BD
and compare output on an actual indexed asset before changing the packing.

### N1. Fixed-point conversion at the positive limit

The 16.16 ceiling and nearest-integer conversions add their bias in a
32-bit word. Values above 32767 and 32767.5 respectively can cross the
sign bit before conversion (nearest also wraps at exactly 32767.5).
The original result for 0x7fffffff is -32768. Check the range of the
clipping and raster callers before deciding whether to widen the addition.

### N2. Negative divisors in raster arithmetic

DivideWithRemainder at 0x004B3EB0 adjusts any negative remainder by adding
the divisor and subtracting one from the quotient. This gives the usual
floor division for a positive divisor. A negative divisor pushes the
remainder farther below zero instead. Check the raster call at 0x004B07A4
for a strictly positive denominator before changing the rule.

### U2. Truncation in list boxes

The bounded ListBox::GetItem (0x004E5439) copies capacity minus two bytes
on truncation and writes a terminator at capacity minus one. The intervening
byte retains old destination data and can affect the reported length. Check
long device labels and translated text at calls 0x00499FEE and 0x004E123A.
Both overloads require a writable destination for a valid row. The bounded
one also assumes a nonnegative index and a capacity of at least two.

### U3. Empty word searches

The original findWord (0x0041F2AC) uses REPNE SCASW. With zero entries
the following branch depends on the caller's zero flag. C++ consistently
returns no match in this case. ChangeItem already skips empty searches.
Check whether the index at 0x004149AC can be queried before population.

### M2. Math unwind callback

The unwind helper at 0x0051B0C1 has no direct incoming reference in the
current player builds. Leave it in place until exception registration
and any computed handler addresses in the old math runtime are accounted
for. Normal gameplay does not exercise exception dispatch reliably.

### U4. Combo box visibility

At 0x004E1686 the original ComboBox::ShowHidden tests bit 1 of a value
that can only be zero or one. It therefore shows the combo box even when
already visible. Its children only have their hidden flags cleared. Check
whether the extra Show call is needed for repainting before suppressing it.

### U5. Text entry destination size

Entry::GetEntry (0x004CF9C1) expects at least one writable byte. For zero
capacity the old routine would terminate before the buffer. Check the
capacities passed by callers before adding an explicit empty-buffer path.

### P2. Marker board record count

State (0x00473E19) packs three selectors. The old implementation read
uninitialized indices when fewer markers were present and wrote past its
three-element array for more. The new method returns zero for counts
other than three. Confirm the shipped puzzle always uses three selectors.

### J1. Still-image input validation

The JPEG reader assumes valid backing storage and precomputed decoding
tables. Frame and scan now reject more than four components. Huffman
segments shorter than their mandatory header also return an error. These
checks cover the known fixed arrays only. Review the archive length at
the decoder boundary before supporting replacement images. Skip still
assumes a valid segment length, and the bit reader expects a complete scan.

### S2. Selector ignored by a script branch

The handler at 0x0044F334 reads a selector and computes a bit mask,
then takes the jump unconditionally. Its C++ version skips the selector
and reads the same destination. Confirm the intended opcode semantics
before introducing a branch condition.

### U6. Caption lines narrower than one glyph

WrapMovieCaption can return the original text pointer and an empty line
when the first glyph exceeds the limit and overflow is retained. Check
callers for forward progress on narrow layouts and long translated words.

### U7. Puzzle state and save fields

The board saves its index from +0x5f9 and restores a signed byte into
+0x601. ThreeDialPanel saves the positions but resets them to 22, 14, 22
on entry. Check resume versus initialization before changing either path.

### S3. Item list capacities and script operands

ChangeItem (0x004467A2) inserts by shifting every existing entry one
position. It trusts the saved count and the identifier from the caller.
Check the largest inventory and secondary-list sizes in authored scripts
and saves before adding bounds rules. Item zero has special ordering.

The stash command at 0x0045281D clears identifiers from 0 through 128
inclusive. The address for scene flag 128 is also the low byte of the
count at player offset 0x10FB. With five locked entries, both versions
clear the count and preserve five in the backup. This may intentionally
empty the list. Check stash and restore with locked items before altering
the loop or changing the record layout.

The random-byte command (0x00452940) takes the remainder after division
by a 16-bit interval. Equal endpoints give a zero divisor. Check the
authored ranges and establish how an empty interval should be handled.

### S4. Argument widths in scene dispatch

The 28 active puzzle launchers use the low words of script arguments.
Four empty entries ignore both arguments. Dispatch now zero-extends
the operands and rejects indices outside the 32-entry table before
reading either the callback or its flags.

### U8. Hit testing in the nine-region panel

The click handler at 0x0048227E uses the right edge of the ninth region
as an input gate even when fewer than nine regions are active. At stage
three or higher it passes a miss (-1) to the selection handler. Verify
the intended behavior with a click outside the active regions before
changing either condition.

### S5. Music group and section indices

At 0x00452FFA a one-based script operand is decremented as a byte. Zero
selects group 255, which can read 2,550 bytes beyond the beginning of
the section table at 0x00563CF4. The two section selectors at 0x004530DD
and 0x00453209 also trust the script operand before applying fallback
rules. Check the table extent and shipped operands, including any intended
sentinels, before changing these paths. No failure observed in play.

### U9. Removing a list row before the selection

ListBox at 0x004E527F decrements the selected index when a preceding row
is removed, then clears the selection if the adjusted index equals the
removed index. With three rows, select the second and remove the first.
Check whether callers expect the same item to stay selected at row zero
or explicitly clear and reselect after removal.

### G1. GIF input and dictionary bounds

The GIF reader at 0x004F0AE0 receives a cursor with no end pointer.
The dictionary walker at 0x004F0D84 assumes well-formed prefix chains.
Before accepting replacement graphics, establish the byte extent at the
resource loader and pass it through all reads. Check truncated palettes,
partial sub-blocks and invalid dictionary indices alongside valid images.
The migration retains the existing behavior for the shipped resources.

### A2. Pause and resume channel limits

The two loops at 004F28C4 and 004F2904 pause channels 0 through 10 but
resume only 0 through 9. The adapter treats slot 10 separately. Check
narration across modal menus and task switches before deciding whether
that channel should resume or be discarded.

### U10. Network capture release

Window::ReleaseNet restores previousNetFocus but then clears the ordinary
previousFocusCapture link at offset 44h. Check for overlapping captures
before changing this. The two links can hold different windows.

### N3. Scene matrix scale

The three stores at 005126FA overwrite the same first diagonal element.
Only the third input survives. Confirm the intended axis behavior with
the pose callers before changing scale. The C++ implementation retains
the observed result.

### G2. Archive member length and end codes

The LZW reader depends on a valid terminator. The caller supplies a
compressed length but no output capacity. Extraction uses a two-byte
lookbehind and can read a third byte when only part of the final code
is present. A short or failed file read does not stop decoding. Check
the buffer contracts at every caller before handling damaged archives
or user translations. Test the final partial byte, refill errors and
premature EOF along with dictionary resets and width changes.

### Scene record selection with an empty mask

The lookup at 0x0045B0D1 uses the one-based position of the first set bit.
A zero mask returns 0x00564CC2, thirty bytes before the first record.
Inspect the masks and subsequent reads at 0x0045AD39 and 0x0045BC5B
before deciding whether this is a valid sentinel. No gameplay failure
has been established.

### Text prompt label capacity

The initializer at 0x0045C266 copies through the terminating byte into
128 bytes before the style field. Check the longest existing prompt and
any localized replacement before enforcing a length limit. The comparison
suite exercises lengths zero through 127.

### Message retrieval

The pumps at 0x0042A94E and 0x0042A9B7 treat any nonzero GetMessageA
result as a message, including the error return of -1. Check shutdown and
window destruction before changing how an error ends the pump. Both paths
currently preserve the original decision, including WM_QUIT handling.

### Missing scene object in a range test

For an unresolved object, 0x0044EF45 skips four bytes after the object
index. Its normal path consumes two bounds and a branch address, six bytes
in total. The wrapping variant at 0x0044F677 skips six. Check whether a
script can supply a missing index here before changing the original skip.

### Buffer growth and entry names

The list box routines at 0x004E3AB2 and 0x004E3B4F increase capacity before
allocating, then copy without checking the result. Palette writers at
0x004B8DFF, 0x004B9A6F and 0x004BB63F also assume allocation succeeds.
Check whether the game allocator can return null here and how callers can
report a failed resize without losing the old contents.

NamedEntry::Init at 0x0044654E copies a terminated string at byte 1 of
a 256-byte record. The type field begins at byte 97. Confirm the producer
limits names to 95 bytes plus the terminator before choosing a truncation
or rejection policy.

### Audio source status

The cue start and pause paths (0x004F23BD and 0x004F26ED) use a time
value even if a source rejects the position request. The mixer writes
all fields for a valid source. The C++ callers zero-initialize the record
so a rejected request produces a deterministic zero time. Review whether
a missing source should instead cancel the operation.

### Timed input and resource failure paths

The tracked pumps at 0x0042AA45 and 0x0042AAD3 also treat a negative
GetMessage result as success. The latter compares unsigned ticks to
an absolute deadline, so a wait spanning rollover can finish immediately.
Timer cancellation at 0x004EDB69 with a null target decrements the count
even across empty slots. Check for sparse timer lists on dialog exit.
ButtonDown at 0x004D4D5A only defined a virtual key for indices zero and
one. Other indices now use the primary button. Check that callers stay
within the two supported indices.

Resource32::GetString at 0x004D986A copies the entire 18-byte fallback
including its terminator, even if the destination capacity is smaller.
The TGA reader at 0x004DA8C5 assumes a successful resource lock and
allocation after loading the resource. Inspect failure handling before
changing the caller contract.

### Archive lifetime on failed reads

Picture::Load at 0x00482C5E returns without closing the archive when
extraction reports -1. The buffer readers at 0x0046B55C and 0x0041461F
report success whenever the archive opened. Frame loaders 0x00494AA9
and 0x0044181E pass the open result through even on failure. Confirm
ownership and expected missing-member behavior before changing these
paths. Frame name formatting also assumes a 20-byte destination is enough.

### Entry width and surface input ranges

The original prefix measurement at 0x004D0031 assumes a writable string
and a nonnegative caret. It temporarily terminates the text at the
requested position before measuring. CanvasProbe::IsClear at 0x004AD86A
expects 1 to 32 bits per pixel. Confirm how callers validate these ranges
before handling malformed controls or unsupported image formats.

### RGB555 font intensity

Both RGB555 stores now clear bit 15. Tests compare the 15 defined color
bits with the original code and require a zero spare bit. Check any
offscreen keyed 555 artwork for unexpected transparency during play.

### Random input test and focus traversal

WinMan::DoMonkey (0x004C834C) computes random coordinates but sends no
input. Its vertical choice reads an uninitialized local and its horizontal
choice divides by the screen width. Only the conditional second RNG draw
affects later gameplay on a valid screen. The C++ implementation keeps
both draws and omits those unused calculations.

Window::PrevFocus assumes a stable, well-formed sibling chain. Unlike
NextFocus it has no second stop if focus changes while a candidate rejects
the request. Check focus changes during callbacks before changing traversal
order. Button::OnSetFocus clears the parent's default twice when visible.
Both notifications are retained pending a check on custom dialogs.

### Puzzle data and path assumptions

The mosaic arrangement uses nine tile IDs. The wall board has room for
55 complete tile records before its cell map. Confirm both counts at the
resource loader before adding bounds checks. The dial assumes a valid
three-digit window into its sequence. An invalid character below '0' can
produce a negative digit index. Verify whether saved data can supply it.

The directory switch at 0051a5f0 uses a fixed drive path buffer. Check
failure and overlength handling before changing the drive environment.
The previous-character routine at 005215b0 can step before the start when
the first byte is a lead byte and the input ends immediately after it.
Check callers with truncated multibyte names.

### History and caption input

Selection history labels occupy 256 bytes after an eight-byte header.
The C++ reader zero-initializes a short read and terminates within those
256 bytes. Check the destination capacities before changing the archive
error policy. Caption normalization still assumes each record has a
terminated string and a valid byte length.

### Runtime compatibility

The old page allocator and environment importer are now reference-only.
The game still passes fixed-size buffers to formatting, path construction
and uppercase conversion. Audit the capacities of individual callers before
enabling longer localized names. The stream adapter preserves the descriptor
at offset 16 for the five resource readers that use it directly.

The game expects signed 32-bit file times. Keep profiles and save headers
compatible when considering dates after January 2038. Exercise date sorting
and display on copies of old profiles before changing the on-disk format.

### Clue dependencies

The shipped open-group list contains the pair 554 and 565. Group 565
writes at 0x568860, well beyond the 81 groups evaluated for completion.
Check whether the original table omitted a separator or intended another
ID. The completion list also passes its table position to the award lookup
instead of the completed group number. Its last position is below 71,
the only group with a listed award. Preserve both behaviors pending review.

### Player files and examination records

The profile writer builds a filename in 40 bytes, then reports success
after changing directory even when the file cannot be opened or written.
The exam reader uses the signed count at header byte one without checking
the read size. Selection history accepts a short header and trusts the
offset count. Verify damaged-file behavior before hardening these paths.

The heap startup routine at `00424414` sets the ready flag even if the
first 512 KiB segment fails to lock. Confirm which callers depend on
the unconditional success return before adding failure propagation.

The only call to the alternate name selector at 0047C203 followed
an unconditional branch past the call. The active path reads the entry
control, asks for the mode and opens or initializes the .plr file.
The unused selector and the dead call were removed.

Puzzle flag update `0046b8d7` ignores
the clear request for the active slot. Confirm how puzzle callers use it
before changing the active and saved slot behavior.

The three-character rule at `0047b109` checks whether each expected
character occurs anywhere in the input. It can reuse one match for
repeated characters. Check whether any authored answers contain repeats
before considering a change to the matching rule.

### Output ownership and obsolete work

An export, table entry or call to a constant-return adapter alone does
not establish a player-visible result. Preserve existing profiles and
saves. First launch imports Tex.ini and Sentry.ini. Keep MCIDISPLAY bit
1 and CaptionDelay even without driver discovery.

* At 00499407 preserve audio controls, mute state and the saved device.
  The old MIDI list population via 00414DB2 is immediately replaced by
  audioValues. Distinguish empty timer and discovery calls from actual
  MIDI startup and shutdown in 00414AC0 and 00414CFD.
* Check return use and state changes around empty movie/display handlers
  at 00437FA0, 00438C40, 00438CDA, 00438D7F, 00438DB8, 00438E9D,
  004E7E6D and 004E7EE4. Keep raster table slot positions stable.
* Check C++ cleanup 00446050 after removal of the view factory, and
  ReacquireMidi at 004152DB together with the old focus handlers at
  00462B06 and 00462C46. Other paths still pause and resume audio.

The CPU canvas scan supplies 2D pixels to the compositor. The cue refill
worker supplies the mixer. HQ playback consumes score control events
while skipping ordinary MIDI notes. Check modern host references as
well as original callers before removing helpers.

The final span table ends at 004BDEAD and the last explicit copy
covers three bytes there. The branches at 004BDF19 and 004BDF27
sit outside those spans in an unused fragment. The build verifies
the boundary, the disabled MMX registration slot and the cleared
ranges. No MMX-specific playtest is outstanding.

### Scene sound prefix

The streaming loader passes a 256-byte prefix to 004F3588 and subtracts
the payload offset from 256. The parser now refuses chunk headers past
that prefix and rejects a four-byte RIFF with trailing tags, including in the shared memory path. Check any replacement
sounds with large metadata chunks. Room and stream preparation now reject zero offsets and invalid sizes
before starting playback. The memory path still relies on the room
loader to supply a complete record because it passes no allocation size.

### Animated textures in R22

The palette reader sign-extended a skip of 228 at stream offset 161175
(frame 21) and 227 at offset 444026 (frames 40, 60 and 80). These writes
landed three or four entries before the palette. The new reader treats
skips as unsigned. Inspect the final palette entries in these two animations
during the next R22 playtest. Frame numbers are zero-based.

### Room and speech audio

R03.008 expands one packet to 8,228 PCM bytes. Each channel now owns
two independent 16 KiB buffers so this packet cannot overwrite the
following queue record. Short reads release the playback lock and
invalid packets end the cue, including looping sounds.

R31.SND has a texture directory inside the second packet of the cue
at 209639. The original DVD has identical bytes.
R04.SND at 202508 declares 48 kHz. Confirm the intended pitch by ear
before changing the legacy 22.05 kHz source assumption.

### Image loading

Header and block checks cover the game formats. The existing entropy
readers still assume trusted game data. JPEG surfaces now use
`takeJpegCanvas` in the C++ picture loader. Check padded edges on odd-sized images.

The original placement routine always treated the second block as the
right neighbor. A vertical sampling pair now writes below the first
block. Inspect any vertically sampled replacement art when available.

Mixed JPEG quantization segments once retained the high byte of a wide
coefficient when reading the next narrow table. The C++ reader starts
each coefficient at zero. The comparison exercises the discrepancy
(36323 versus 227) and checks narrow entries against the standalone
x86 reader. No specific shipped asset has been confirmed affected.

### Horizontal scrollbar range

The exported SetRange method at 004EA678 clamps the upper position to
maximum minus page plus one. Drag tracking uses maximum minus page.
Keep the original behavior until a caller demonstrates an overshoot.
The current call scan found no direct use of this export.

### Chapter selection

00471B2A cycles 25 flags but only ten two-byte records fit before the
counter at 0053FAF4. Records 5 through 9 have negative chapter IDs.
Keep flag updates for all 25 and skip missing records. Check whether
any shipped script expects an action from flags 10 through 24.

### Canvas point results and wrapping

004A4C0E returned an uninitialized word on a successful plot. The point
overload now returns the same sentinel as a clipped point. The pen
overload still samples the previous color. Check external callers if a
tool needs that result. Binding a non-power-of-two height at 004A3FE0
disables horizontal wrapping, leaving the vertical mask unchanged. Keep
that behavior pending visual comparison on a repeating surface.

### Indexed scan table

At 0055C300 the 8-bit destination table lists 004BCA98 then 004BCA78
for blend mode 11. Copying that reversed span would overrun the scan
buffer. The builder rejects it. Confirm whether any shipped menu needs
a substitute blend for this combination. Mode 15 lacks an end pointer
and is also rejected.

### List sorting with nonzero offsets

The old insertion routine starts comparisons at the greater of the
requested offset and text length. That compares empty suffixes or reads
past the end. Insertion now stops at the terminator in both cases. Check
for a caller expecting actual substring sorting before changing that rule.

### Packet-compressed TGA pictures

The retained picture builder at 0x004DB903 previously allocated an empty
pixel block for type 128 and RLE images without decoding any packets.
The replacement declines these formats. Check for examples in other
editions before adding a decoder. Archive compression is independent
and still handled by the archive reader.

### D3D11 overlay follow-up

* Dialog dragging uses a retained dotted outline. Check cancellation and
  focus loss during a drag. Inventory items and their active pointer frames
  are separate keyed textures. Check unusual hotspots and clipping against
  each edge in both aspect settings.
* Sliding panels, notebook pages and animated buttons use cropped draws for
  intermediate frames. The settled frame remains available to CPU controls.
  Check the notebook over a held movie and parent callbacks at frame zero.
* Dock repaint, folded backgrounds and strip buttons still provide pixels to
  later CPU paints. Move these together once the compositor can retain the
  complete panel including children. Check overlaps, pinned panels and text.
* Button tips use separate D3D11 textures for the bevel and glyph coverage.
  Verify hover capture on an authored help button. Standard buttons and
  dialog panels share the control paint scope, theme colors and geometry.
  Check disabled, default and focused buttons and the TGA pressed state.
* AA text shares one clipped row decoder between the compositor and
  readable canvases. The old partial-glyph branch skipped pixels inside
  the clip and could write beyond its right edge. Check scrolling lists,
  entry selection and accelerator underlines in both aspect settings.
* Keep the pressed artwork and panel backing readable while parent paint
  callbacks consume them. Move persistent labels as a group with caret,
  selection and occlusion handling so a later paint can cover earlier ink.
* Keep CPU operations for offscreen images read back by game logic. Test
  the chapter selector's distinct key setup before combining key paths.
* Check formatted help headings and shortcuts in a session with help
  available. The isolated installation reported a missing help file.
  Compare document previews with blank paragraphs and long labels,
  especially the first line after the header in mode 32.
* Verify the two gear overlays, middle gear overlap and seven-frame
  strips with puzzle artwork. Reopening should skip the introduction.
* Check a moving examination through a full loop, including the last
  scanline and the transition back to the room. BRUN now permits the last
  in-bounds row on an exact-height canvas. Check fractional zoom, shadows
  and antialiased edges with a saved background. The palette and run
  reader stop at chunk boundaries. Other FLIC chunk types are separate.
* Watch both directions of the inventory slot animation during an actual
  item change. It uses the keyed backing panel and the original 28 steps.
  The unused file picker was separate from save and load. Its two
  factories had already been retired and its table had no references.

### Graphics modernization candidates

* Move conversation responses (42EA1E and its former helper 42DFEF) to
  a compositor layer. The panel currently tints a saved image, adds
  borders, icons and shadowed type, and captures the scene again. Move
  the backdrop and response lifetime together. Verify skip, highlighting,
  opening a menu and returning to the held movie frame before retiring
  the saved pixels.
* Puzzle movement and rotation now share a background save and redraw
  sequence. A compositor preview must also cover pickup, drop and the
  circuit board (475DAB). Its field callbacks exclude the lifted tile by
  shifting its left coordinate by 1000 during recomputation. Keep that
  game-state change independent of any preview. Check both magenta keys,
  bottom and center anchoring, overlap, edge rotation and power changes
  when lifting a connected tile. Keep the virtual piece painter.
* Inventory slots (4679E3, 46841B) still need a readable backing panel.
  AnimateInventorySlot (468733) could present the 28 intermediate steps
  as an overlay. Compare pickup, return and cancel, including the rim
  and outline. Preserve the distinction between FC00FC artwork and
  FF00FF pointer frames. The header now shares DrawPointerFrame.
* The list callbacks now share item text and rectangles. The framed row
  (471D5C) still updates a backing image, while 49C025 draws on the list.
  The latter reloads a two-state button strip per paint. Check ownership
  and theme lifetime before moving that strip to the artwork cache.
  Check selected borders, alphabet colors and both button states.
* The name-entry caret (4564E5) writes a white or black eight-pixel line.
  It could use a transient compositor layer tied to focus and the text
  baseline. Keep its blink separate from the animation and expiry timers.
  Verify replacement at the character limit and return from a modal menu.
* Keep the puzzle meter on the shared canvas for now. Check a reset,
  depletion to zero, score alignment and the bordered notice in play.
  The meter updates an inclusive span on a persistent board, so replacing
  just the final copy would leave the backing image stale.

### Small routine follow-up

* The jigsaw completion sequence (454FE6) now finishes each paint before
  the timed pause. Check that the first image remains visible for a
  second, then the completion panel appears. A future compositor pass
  can present those images directly if the puzzle no longer needs the
  intermediate board. The wheel and selector still draw into reusable
  images. Keep tile indexing and the 34-position wheel spacing intact.
* MarkGridTarget (49CD89) draws the same label into both puzzle boards
  and the visible frame. Check solved words through a repaint before
  moving the visible label to a separate layer. The boards retain
  solved state between draws.
* Check magnetic snapping, horizontal and vertical domino placement,
  letter-grid editing and rail shots in both directions. The hit sweep
  tests the intersection of the travelled span and each target's bounds
  in list order, including both endpoints.
* Verify overwrite cancellation, long comments and profile removal on
  disposable copies. Removal rejects wildcards and path separators and
  skips multi-extension names to protect profiles sharing a prefix.
  The save header uses local time with the legacy month and year bases.
* Help Search requires the game's TEXHELP.CMD data in the test folder.
  Exercise history navigation and the help topics with embedded media.

## Shared game routines awaiting play coverage

[Linked gameplay tests](steam/tests/script-check.cpp) cover the command
and puzzle dispatch tables, conversation resumption, domino footprints and
support, snap tolerance, queens, the magic square, letter and tile matching,
chess turn records and brain movement. The launcher test intercepts calls
before the modal dialog opens. A passing test cannot confirm artwork, event
routing, replay or persistence across a save.

* In a conversation, choose a topic, return to the notebook and close it.
  Check an ordinary answer and an inventory offer where available.
* On the domino board, drop a horizontal piece on the bottom row and try
  an overlapping placement. An unsupported piece above the floor should
  still trigger the warning. Reopen the puzzle and verify the board.
* In the brain puzzle, test a focus change during motion and a move through
  the goal. Check the stage transition and the result after returning.
* Check chess move selection and replay, domino overlap, wheel direction,
  the slot panel and word tile removal. The word board retains the backing
  artwork used for hit tests and erase. Moving tiles and the actor panel's
  overlapping dots are good candidates for compositor overlays once the
  hit tests no longer depend on copies. Dot restoration runs in reverse.
* Verify the text and active tile states on both caption canvases. Black
  is the lettering key and magenta is the artwork key. Confirm the
  inventory badge background and gallery icons over bright and dark rooms.
* Check the indexed artwork ramp and image palettes on the original data.
  The green ramp at 004b7d0c intentionally preserves byte wrap. The image
  table builder zero-fills missing padding on the last RGB triple.
* Exercise multi-page documents with escaped returns, chapter transitions,
  password reset and the points purchase prompt twice. The prompt now
  locates price fields in each fresh message. The distance opcode at
  004535a4 consumes its arguments and queries the actor, but the retail
  pan and volume calculations had no output. Check any scene that expects
  a cue change there before adding new mixer behavior.
* Test resume with a missing player file on a disposable profile, then
  reopen the save dialog and confirm the name, mode, score and timestamp.
  The saved month remains zero-based and the year relative to 1900.
* Exercise the actor panel through all poses and a full pool. Verify both
  streamed and unpacked animation clips, the paired clips at the digit
  lock, and the restored background after exiting a puzzle.

## Resolved

* Q1. Removed the unused WinMan message queue and its three queue-only
  exports. The Windows pump delivers timer callbacks directly. Cancellation
  now skips empty slots and stops the shared timer after the last removal.
  The filtered Windows message pump retains its export and ordinal.
* S1. Check the scene list terminators and capacities against the unpacked
  room or chapter map before use. Reject negative list indices and ignore
  flags outside the loaded track array. Preserve byte value 254 and the
  word-list missing marker. No normal gameplay trigger was identified.
