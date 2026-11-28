# Writing log: a PID controller, written from the reference card

The program was written using only `language/docs/reference-card.md`, plus the
layout of the other examples in `projects/examples/`. The compiler source was not
read. The card's findings are in `language/docs/findings.md` as LN-891 to LN-895.

## Result

- `lane check`: 4 attempts. Attempts 1 to 3 failed; attempt 4 passed.
- `lane run`: prints the table and exits 0.
- `lane build` then running `pid_controller.exe`: same bytes as `lane run`.
- `cargo test --release showcase`: passes, with the program in the showcase list.

## Check attempts

**Attempt 1: 23 errors.** The first draft of all six files. Counts by code: L0851
x5, L0410 x6, L0713 x4, L0502 x1, L0627 x4, L0301 x3.

**Attempt 2: 5 errors.** After renaming functions and fixing the literals. Left:
L0834 on `absolute_value` of a float, and L0881 on `minimum` and `maximum` of
floats (four calls, in `pid.lane`).

**Attempt 3: 1 error.** After the float clamps were rewritten with `compare`, and
the settle check with a band. Left: L0201 on an `on` written outside
`start context_x ... end context_x`.

**Attempt 4: 0 errors.** Passes.

Every error in attempts 1 to 3 was a rule the card states. Each one was a
mistake of mine, after I had read the card once and not checked the rules
against my draft. The errors are listed below with their fixes.

## Compile errors, with fixes

| Attempt | Code | What I wrote | Fix |
|---|---|---|---|
| 1 | L0851 | `< 10`, `* 100.0f` in expressions | Named constants (`TENTHS__COUNT_I`, `CENTIS__COUNT_F`). Card section 2 and section 11 say this. |
| 1 | L0410 | constant `SETPOINT__METRES_PER_SECOND_F` next to function `setpoint__metres_per_second_f`; parameter `error__...` next to function `error__...` | Renamed the functions (`setpoint_at__...`, `tracking_error__...`). Card section 2 says a value can't take a function's name. |
| 1 | L0713 | `write_centis((TIME * 100.0f).round_nearest_even())`: the result is seconds, parameter is count | `to_count(...)` on the rounded value, with a count-unit constant as the scale. Card section 4 says `to_count` strips a unit. The rounding detail is LN-893. |
| 1 | L0502 | a context's `if` branch with no `leave` | `leave context_row;` at the end of the branch. Card section 6 says each path ends in `leave`, `restart` or `return`. |
| 1 | L0627 | `constant` and `variable` after the loop | Moved to the top of the procedure, with `variable miss__...;` (no value, assigned later). Card section 3 says declarations come first. |
| 1 | L0301 | `newtons * seconds / metres_per_second` in a unit line | `(newtons * seconds) / metres_per_second`. Card section 4 says no precedence. |
| 2 | L0834 | `absolute_value(FINAL - speed)` on floats | Replaced by two bands (`LOW`, `HIGH`) and nested `compare`. LN-891. |
| 2 | L0881 | `minimum(maximum(x, lo), hi)` on floats (four calls) | Clamps written with `start context_x on compare(...) { above {...} overlap, below {...} } end context_x`. Card section 4 says floats compare only with `compare`; LN-891 says the card should name `minimum` and `maximum` as comparisons for floats. |
| 3 | L0201 | `on value { ... }` with no `start context_x` | Wrapped in `start context_report on value { ... } end context_report`. Card section 6 says `on` is a context. |

## Where the reference card was missing, unclear or wrong

Each item names its section and its findings entry.

1. **Section 4: `minimum`, `maximum`, `absolute_value` on floats.** Listed as built-ins
   with no types. The compiler treats float `minimum` and `maximum` as comparisons
   (L0881), and rejects `absolute_value` of a float (L0834). LN-891.
2. **Section 8: the text a float hole shows.** The card says holes show floats, but
   not the format. I did not use a float hole; I printed hundredths as two whole
   numbers, so the output would not depend on an undocumented format. LN-892.
3. **Section 4: `to_count` and rounding on floats.** The card says `to_count(x)`
   strips a unit, and that a float meets a whole number through a rounding method.
   It does not say rounding keeps the unit (L0713), nor how to scale a float by a
   plain number. LN-893.
4. **Section 4: which rounding methods work on floats.** The card shows
   `.round_toward_zero()` on a float. `.round_nearest_even()` on a float also
   worked, but the card does not say so. LN-893.
5. **Section 1: `lane build`.** Not mentioned. `lane build f.lane --start proc`
   writes `f.exe` beside the source. LN-894.
6. **Section 4: units cancelling.** The card says `*` and `/` combine units, not that
   they cancel. `(m/s * s) / s` checks as m/s with no further help. LN-895.
7. **Section 7: a function returning a record that holds another record.** The
   card shows a record returned by a function (`moved__point`), but not a record
   field of record type. It worked (`Pid_Step` holds `Pid_State`), so this is only
   a note, not a finding.

## Where the card was right

- Section 11 (the ten most common errors) covered L0301, L0851, L0502, L0627, L0410.
  Each error message named the rule and the explain code, and the code was in the card.
- Section 1: the bakery, recipe, liner and `.lane` layout worked as written.
- Section 3: `variable x;` with no value (L0628) and `variable total range ? := 0;`
  were both right.
- Section 6: `start context_x if cond { ... }` with a fall-through end was accepted.

## Layout note

The brief said the expected-output list is in `language/stage0/tests/`. It is not:
`showcase_programs_print_their_expected_output` is in
`language/stage0/src/native/differential.rs`. The program was added there.

## Since: named formats

Once holes could name a bakery format (LN-484, LN-660), `write_centis`
was removed: each value of the table is shown with the `column` format
(`places: 2`, `rounding: nearest_even`, `width: 10`) in `lane.bakery`,
rounded exactly from the float's own digits (LN-892). The values are
those of the run above, now in aligned columns.
