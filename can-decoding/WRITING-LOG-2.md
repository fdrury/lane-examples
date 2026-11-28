# Writing log 2: CAN frame decoding from the reference card alone

Task: write a CAN frame decoder in Lane, learning only from `language/docs/reference-card.md`.
The layout came from `projects/examples/number-formats` and `rosetta-code`. The compiler was
`language/stage0/target/release/lane.exe`, built in this worktree with `cargo build --release`.
The earlier `can-decoding`, `pid-controller*` and `kalman-filter` examples and the compiler
source were not opened.

## Result

It works. `lane run` and the native build (`lane build`, then the executable) print the same
output, and `lane check` passes on the final version with no errors or warnings.

The program decodes five example frames, prints each value with its unit, and re-encodes it
to check the bytes come back the same. Two engine frames use big-endian speed with signed
coolant and a 2-bit gear, one engine frame has gear raw 3 (not a `Gear_State` member), and
two wheel-speed frames use four little-endian 12-bit speeds. The final output:

```
engine speed 1500 revolutions_per_minute (6000 quarter_revolutions_per_minute)
coolant 90 degrees_celsius
gear: drive
round trip: re-encoded bytes are the same
engine speed 0 revolutions_per_minute (0 quarter_revolutions_per_minute)
coolant -10 degrees_celsius
gear: reverse
round trip: re-encoded bytes are the same
engine speed 1200 revolutions_per_minute (4800 quarter_revolutions_per_minute)
coolant 20 degrees_celsius
gear: raw 3 is not a Gear_State member, so it is null
round trip: re-encoded bytes are the same
wheel front left 834 front right 836 rear left 832 rear right 840 tenths_kilometres_per_hour
round trip: re-encoded bytes are the same
wheel front left 0 front right 0 rear left 0 rear right 4095 tenths_kilometres_per_hour
round trip: re-encoded bytes are the same
```

The invalid gear is handled by a `null` arm of `start context_gear on ... gear__gear_state_n`:
it prints a note and does not stop the run. Its frame still re-encodes to the same bytes,
because the encoding writes `null` as raw 3.

## Attempt count

`lane check` ran 10 times in all: 5 on the final program and 5 on small probe programs I
wrote to find out why the native build failed. The first program check failed (L0107); the
second passed. Later checks on the program passed each time.

## Compile errors and fixes

| # | Code | Where | Error | Fix |
|---|------|-------|-------|-----|
| 1 | L0107 | `can.recipe`, four ranges | I wrote `4_095`. Card section 2: four or fewer digits are never grouped. | Wrote `4095`. |
| 2 | L0701 | `can_rerun.lane`, `constant GEAR__GEAR_STATE := FRAME.gear__gear_state_n;` in the `not null` arm. Found by `lane build`, not `lane check`. | "Not supported by the native back end yet". `lane run` accepts it. | Changed to a `variable gear__gear_state := PARK__GEAR_STATE;` and assigned the value inside the `not null` arm. Native build then passed. |
| 3 | L0811 (probe) | Nested `on` over the nullable field inside the `not null` arm. | "`...gear__gear_state_n` is nullable, so its cases are `null` and `not null`". | Dispatch on a plain choice variable (fix 2). |
| 4 | L0710 (probe) | Probe recipe missing its `unit` lines. My mistake. | Undeclared unit. | Added the units. |
| 5 | L0891 (probe) | Probe encoding left bits 16 to 23 with no field. My mistake. | Unmatched bits. | Added an `unused := bits[first + 16 for 8],` line. |
| 6 | L0902 (warning, probe) | `variable GEAR__GEAR_STATE`. My mistake: a variable is lowercase. | Warning: write `gear__gear_state`. | Renamed. |
| 7 | (not a code) | Probe bakery named `probe.bakery`. My mistake. | `lane build` said "give the program a block in the bakery"; the real problem was the file name. | Renamed to `lane.bakery`. |

Caught before any check, so not counted above: I first wrote `write_output` of a flag. The card
says flags have no form (L0860, L0341), so I removed it. I also wrote `coolant -10` with raw 30
(my arithmetic); the card's `value = raw + N` is what I then used.

## Where the card was missing, unclear or wrong

1. **Section 6 (nullable choices): no way to read the present value of a nullable choice.**
   The card says a nullable is used "in the `not null` branch of `on`", but never shows how to
   dispatch on its choice members. The `on` form fails (L0811, whose help says to "nest a second
   `on` in the `not null` branch", which is what I did and it still fails). The constant form
   builds in the VM but fails natively (L0701). Only the `variable` assignment form worked on
   both. The card should show that pattern with a `_n` choice field.

2. **Section 1 (`lane build`): no mention of the native subset.** The card says `lane build`
   "writes a native executable ... with the same output", with no caveat. The L0701 text lists
   what native lacks: fixed point, floats, nullable text and bit patterns. It does not mention
   nullable choices, which broke for me. The card should list the unsupported features next to
   `lane build`.

3. **Section 9 (encodings): unused bits.** The card says every bit is a field or an
   `unused := bits[...]` line, but not what encoding writes to `unused` bits. My round trips only
   prove the same bytes because my unused bits are zero. I did not test a non-zero unused bit.
   The card should say whether encoding writes zero or keeps something.

4. **Section 9 (encodings): offset wording.** "`offset N` after that is what a raw 0 stands
   for" is correct, but I read the sign backwards at first and chose raw 30 for -10. The
   parenthetical `value = raw + N` is what fixed it. Put the formula first.

5. **Section 1 (`lane.bakery`): the compiler message is wrong, not the card.** The card says
   `lane.bakery` marks the root, and it does. A file named `probe.bakery` gave "give the program a
   block in the bakery", not "the file must be named `lane.bakery`". Noted for the compiler, not the card.

6. **Section 4 (`_q`): no fixed-point wheel speed.** The card says no encoding takes a `_q`
   value (L0310), so wheel speeds are whole tenths of km/h, with the scale in the unit name. This
   is accurate, but it is a real design limit for CAN work and it might help to say so in
   section 9.

Everything else I needed was in the card: the encodings (`bits[first for n]`, `TWOS_COMPLEMENT`,
`offset`, `null := 3,`), the `decoded` and `encoded` calls, procedures with `frame__byte[]`
parameters, `_flag` results, `start context_x if ... end context_x`, and holes with record
fields. Section 9's example (`byte[4]`) and section 10 were enough once the frame was widened
to `byte[8]`.
