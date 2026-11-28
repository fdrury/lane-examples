# Writing log 2: PID controller in Lane, from the reference card only

Source of knowledge: `language/docs/reference-card.md` (read in full before writing). No compiler source read. Layout only from `projects/examples/rosetta-code/`.

## Result

The program runs and builds. `lane run cruise.lane` and the native `cruise.exe` print byte-identical output. The speed settles to 19.979 m/s against a 20 m/s setpoint, and the final line reads `settled within 2%: yes`.

## lane check attempts: 3

1. First check: 4 errors (3 distinct codes).
2. Second check, after fixing the errors below: clean.
3. Third check, after widening the integral clamp (a tuning fix, not a compile fix): clean.

## Compile errors

| Attempt | Code | Where | Cause | Fix |
|---|---|---|---|---|
| 1 | L0508 | `controller.lane`, `return false;` at the end of `outside_band__flag` | Both `compare` contexts end in `return`, so the trailing return is unreachable. | Deleted the trailing return. |
| 1 | L0409 | `cruise.lane`, `procedure cruise__report(void)` | I used the `x__x` form from card section 1 for a procedure with no result. The compiler read `report` as a unit, not as a result name. | Renamed the start to `report(void)` and set `start: report` in `lane.bakery`. |
| 1 | L0506 | `cruise.lane`, `return;` | Follow-on from L0409: the procedure was treated as giving a result. | Cleared by the rename. |
| 1 | L0508 | (second instance of the first one) | Same cause. | Same fix. |

## Logic error (not a compile error)

- The integral clamp was ±20 m. With Ki = 0.4 per second, that caps the integral term at 8 m/s, so the loop settled at 15.2 m/s and failed the 2% check. The equilibrium needs Ki × integral = 20 m/s, so the clamp must be about ±50 m. I used ±60 m.

## Card problems

1. **Section 1, start procedure with no result.** The card says a procedure that gives nothing has "its name has no unit: `report`". It does not say whether the name may carry an `__` part (`cruise__report` failed), or that the bakery `start:` must then name the bare procedure. The L0409 message also says `__report_i`, which points at the wrong thing. The section 11 row (L0409, L0506) says "a name with no unit" but gives no example of the bare form.
2. **Sections 6, 7, and 11: trailing return after an all-return context.** Section 6 says every path ends in `leave`, `restart`, or `return`. It never says that a statement after a context whose arms all return is unreachable (L0508), and L0508 is not in the section 11 table. The first draft broke this rule.
3. **Section 3: a float with no value.** The card says a local may start with no value, and that "a float starts at 0.0". It is unclear whether `variable x__metres_f;` is accepted. I wrote `:= 0.0f` everywhere, so this is untested.
4. **Section 4: a unit built from `count`.** I wrote `unit per_second is count / seconds;` for the gain units. The compiler accepted it, but the card shows only unit-name compounds, so the rule for `count` in a unit definition is unclear.
5. **Section 1: scope of `lane check`.** The card says `lane check` takes `.lane` files only, so `controller.liner` was never checked directly. Its signatures are checked only through the `use local` in `cruise.lane`. I did not test a deliberate mismatch, so liner-to-body agreement is unverified.

## What worked from the card without help

- The bakery `format` block with `places`, `rounding`, and `width`, used as `{x:number}` on floats.
- Float `compare` clamps with `above`, `overlap, below`, and `below`, `overlap, above`.
- Unary minus on a float name (`-band__metres_per_second_f`).
- `rem` with a parenthesised comparison, `(step rem EVERY) == 0`.
- Units: `metres_per_second is metres / seconds`, and gains as `per_second`.
- Constants declared at the top of `cruise.lane` with `UPPER__CASE_F` names.
