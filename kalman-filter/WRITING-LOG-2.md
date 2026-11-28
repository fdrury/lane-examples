# Writing log 2: a Kalman filter in Lane, from the reference card alone

Rerun of the writing experiment. Only `language/docs/reference-card.md` was used
for Lane. The program was built in `scratch/kalman-rerun/` (since deleted).

## Result

- `lane run kalman.lane` and the native build (`lane build`, then run) print identical output.
- The program is a 1D constant-velocity Kalman filter (position and velocity), with a 2x2
  covariance written out as explicit row arithmetic. It uses a linear congruential
  generator (modulus 2^31) for measurement noise, runs 40 steps, prints every fifth step
  with the `position` bakery format, and ends with an RMS error from `square_root`.
  Final output: `rms error 0.554 metres over 40 steps`, then `converged`.

## lane check attempts: 4

Attempts 1 to 3 failed, attempt 4 passed.

## Compile errors

1. **Attempt 1, L0851** `42` in an expression: `variable seed__count_i range ... := 42;`.
   Fix: `constant SEED__COUNT_I := 42;` and use the name. (My mistake: the card lists the
   places a number may appear, and a variable's initial value is not one of them.)
2. **Attempt 1, L0301** `a * b + c` mixed without parentheses, in the LCG step.
   Fix: `((LCG_MULTIPLIER__COUNT_I * lcg) + LCG_INCREMENT__COUNT_I) rem LCG_MODULUS__COUNT_I`.
   (My mistake: section 4 states this directly.)
3. **Attempt 2, L0604** `seed__count_i` already declared, and **L0606** `seed__count_i` is
   read-only. I had moved the generator state to a file-level `variable` and a constant
   `SEED__COUNT_I` was still in the file. Names ignore case, so these are one name.
   Fix: moved the state into the procedure as a local. L0606 was probably a knock-on of
   the same clash; I did not isolate it.
4. **Attempt 3, L0607** `seed__count_i` shadows a name from an enclosing scope. Still the
   same case clash with `SEED__COUNT_I`. Fix: renamed the constant to
   `LCG_START__COUNT_I` and the variable to `lcg__count_i`. Attempt 4 passed.

## Where the card was missing, unclear or wrong

1. **Section 2 (Names), and section 11 (Common mistakes).** The card says "names ignore
   case", but never shows that a constant and a variable with the same description clash
   (`SEED__COUNT_I` and `seed__count_i`). Both errors (L0604, L0607) were correct but did
   not point at the constant. Suggest one row in the section 11 table.
2. **Section 1 and section 3 (file-level variables).** Section 3 says file-level variables
   need a real range and a value, but no example shows one, and no section says whether a
   procedure may write one. My first try hit the case clash above, so it is untested.
   I then kept the state local. Suggest a short example.
3. **Section 1 (start procedure).** The card says a start that gives nothing "has no unit:
   `report`", but does not show the exact name. I avoided the question by returning a
   status choice (`kalman__kalman_status`, as in the flights example). Suggest a
   `procedure report__...(void)` example, or say that the name must be `report`.
4. **Section 1 (`use local`).** The examples import only functions. I imported two
   constants (`DT__SECONDS_F`, `ONE__COUNT_F`) from `filter.liner`, and that compiled. The
   card should say that constants can be imported too, and whether `constant` lines in a
   liner are visible to the other `.lane` files.
5. **Section 3 and section 1 (records and ranges).** The text reads "Parameters, results,
   fields, payloads, and file-level variables need a real range", which sits right after
   the whole-number rule. I used float fields (`position__metres_f;`) with no range, and
   that compiled. The card should say the range rule applies to whole numbers only.
6. **Section 2 (compound units).** The card gives `unit metres_per_second is metres /
   seconds;` and says units cancel in `*` and `/`. It does not say how a compound unit
   is matched with a declared one. I declared `square_metres is metres * metres` and
   used `seconds * metres_per_second`, and the compiler accepted the reduction, but the
   card should state that units match by their reduced form.
7. **Section 4 (floats).** Literal floats in expressions are limited to `0.0f` and `1.0f`,
   and I needed `2.0f` and `3.0f`. I named them as constants, as the card directs. This was
   clear, so no change is needed. Noting it as the most common friction in this program.

Top three for the card: (a) the case-clash example for constants and variables (item 1);
(b) float fields and file-level variables under the range rule (items 2 and 5); (c) the
exact name for a start procedure with no result, and whether liner constants can be
imported (items 3 and 4).
