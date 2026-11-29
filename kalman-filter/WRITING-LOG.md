# Writing log: a Kalman filter in Lane, from the reference card

Written by an agent that had only `language/docs/reference-card.md` and the
existing examples (for project layout). The compiler source was not read.
The one exception: the showcase list is in `language/stage0/src/native/differential.rs`,
not `tests/` as the brief said, so that file was opened to find the list.

## Result

- The program runs on `lane run` and on the native build (`lane build`), with
  byte-identical output. It is registered in the showcase test; `cargo test --release showcase` passes.
- Attempts: 8 `lane check` calls, 3 `lane run` calls (one failed with L1010, which
  check did not catch), and 1 `lane build`.

## Check attempts

| # | Command | Result |
|---|---------|--------|
| 1 | `check kalman.lane` | 3 errors: L0410 (record parameter `predicted__estimate` has the same name as function `predicted__estimate`), L0710 (unit `ratio` undeclared), L0889 (no `kalman_filter.lane` for the program) |
| 2 | `check kalman_filter.lane` | about 9 errors: L0713 (unit mismatches, mostly my use of a `ratio` name), L0607 (`guess__metres_f` clashes with `GUESS__METRES_F`, since names ignore case), L0409 and L0506 (entry procedure name) |
| 3 | `check kalman_filter.lane` | 4 errors: L0409 (entry name), L0818 twice (choice name mismatch), L0848 (liner parameter name differs from body) |
| 4 | `check kalman_filter.lane` | 0 errors |
| 5 | `check kalman.lane` | 0 errors |
| 6 | `check kalman_filter.lane` | L0711 (`unit centimetres equals metres / 100;`) |
| 7 | `check kalman_filter.lane` | 4 errors: L0882 (float does not convert between units) |
| 8 | `check kalman_filter.lane` | 0 errors |

Runs: the first `lane run` failed with L1010 at run time (LN-902). After
initializing the two locals it printed the report, and a second run gave identical output.

## Compile errors and their fixes

- **L0410**: a record parameter named `predicted__estimate` collided with the function
  `predicted__estimate`. Renamed to `ahead__estimate`.
- **L0710**: `unit ratio` undeclared. Declared it, and later removed it (see LN-901).
- **L0889**: a program is named by its file. Added `kalman_filter.lane`.
- **L0713**: `metres_squared / metres_squared` is `count`, not a unit I could name.
  `count * metres` is not `metres`. The gain was rewritten as `(P * innovation) / S`, so
  the units cancel and no ratio is needed (LN-901).
- **L0607**: names ignore case, so `guess__metres_f` and `GUESS__METRES_F` clash.
  Renamed the constant `FIRST_GUESS__METRES_F`.
- **L0409 / L0506**: the entry `kalman_filter__kalman_filter(void)` with no result was read as
  a whole-number name. Changed the entry to return a status choice named `Kalman_Filter_Status`,
  with the entry `kalman_filter__kalman_filter_status` (LN-904).
- **L0818**: the entry's name ends in a unit, and that unit must equal the choice's name.
  Renamed the choice (same as above).
- **L0848**: the liner's parameter names must match the body (`predicted__estimate` in
  the liner, `ahead__estimate` in the body). Fixed the liner (LN-909).
- **L0711**: `metres / 100` is not an exact factor. `1/100 * metres` is accepted. (LN-905)
- **L0882**: a float does not convert between units, though the card says a stored value
  converts (LN-900). Fixed by multiplying by a declared `centimetres_per_metre` constant.
- **L1010 (run time)**: `variable measured__metres_f;` with no value passed `check` and failed
  at run time. Fixed with `:= 0.0f` (LN-902).

## Places where the card was missing, unclear or wrong

1. **Section 4, "A value stored into another unit of its kind converts"**: wrong for floats.
   L0882 says "a float doesn't convert between units yet". Only whole numbers convert.
   (LN-900)
2. **Section 4, scaling by a pure number**: the card lists only `0.0f` and `1.0f` as bare
   float literals, and says other numbers must be constants. A constant takes its unit from
   its name, so `2.0f` can only be `count`, and `metres * count` is a compound, not `metres`.
   Without a count-free scale, I could not halve in Newton's method and wrote
   `x + (v - x*x)/(x+x)` instead. The card never says what the quotient of two equal units
   is called; the compiler calls it `count` (LN-901).
3. **Section 3, no-value locals**: L0628 says a local may start with no value if every
   path assigns it first. For a float, `variable x__metres_f;` passed `check` and failed at
   run time with L1010 "cannot store a float where a number is held". (LN-902)
4. **Section 8, float holes**: the card says a hole shows a float, with no format given.
   Holes print the full binary64 expansion (for example `3.55504752956330793978168003377504646778106689453125`).
   To get readable output I rounded to whole centimetres. (LN-903)
5. **Section 1, start procedure**: the card's example `flights__flights_status` works only
   because the choice is named `Flights_Status`. The rule (the entry's suffix must be the
   choice's name, and a void start named `x__x` is read as a number) is not stated. (LN-904)
6. **Section 4, conversions**: the card shows `unit kilometres equals 1000 * metres;`. A
   factor written `1/100 * metres` works, but `metres / 100` gives L0711 and the card does not
   say why. (LN-905)
7. **Section 6, `if` with no `else`**: the card does not say that a block with no `else`
   skips to the context's end when the condition is false. I copied the pattern from
   `state-machine/state_machine.lane`. (LN-907)
8. **Section 2, literal unit**: "A literal takes the unit of where it goes" is vague.
   `(F + F) - 1.0f` worked with `F` in `count`, but the card does not say so. (LN-908)
9. **Section 1, liner signatures**: the card says the body "repeats each signature exactly". I
   renamed a parameter in the body and forgot the liner, which gave L0848. The card is right; I
   did not check it. (LN-909)
10. **Missing library**: the card's built-ins are `minimum`, `maximum`, `absolute_value`,
    `character_code` and `character_from_code`. There is no square root, so Newton's method was
    written by hand. (LN-906)

## Not card issues

- The showcase list is in `src/native/differential.rs`, not `tests/`.
- `lane build` names the output with `-o`, which the card does not mention. The CLI help has it.

## Findings

LN-900 to LN-909 as numbered above. The findings register entries are recorded in the repo before this report.

## Since: named formats

Once holes could name a bakery format (LN-484, LN-660), the report was
rewritten to show each position in metres to the centimetre with the
`metres` format (`places: 2`, `rounding: nearest_even`, `width: 14`) in
`lane.bakery`, and the centimetre units and the rounding by hand were
removed. The values are those of the run above (LN-903).
