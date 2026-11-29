# Showcase programs in Lane

The first pack of the showcase queue (findings register, LN-472). Each
folder is a project of its own, with its own `lane.bakery`, a recipe for
its types, one or two packages (a `.liner` spec and a `.lane` body), and
the program. Every program checks its results against published values
where there are any, runs the same on the VM and natively, and prints
exactly what the `.expected` file beside it holds. The stage 0 test
`showcase_programs_print_their_expected_output` (in
`language/stage0/src/native/differential.rs` of the
[`lane`](https://github.com/fdrury/lane) repository, when these folders
sit in `projects/examples/` beside it) runs each one on the VM, natively,
and on Linux when WSL is present, and compares.

## Getting the compiler

Lane's compiler is in the [`lane`](https://github.com/fdrury/lane)
repository. Build it with Rust (no other dependencies):

```
git clone https://github.com/fdrury/lane.git
cd lane/language/stage0
cargo build --release
```

Put `language/stage0/target/release` on your `PATH`. Then run a program
from its folder, for example:

```
lane run ring_buffer_crc.lane --main ring_buffer_crc__ring_buffer_crc_status
lane build ring_buffer_crc.lane --main ring_buffer_crc__ring_buffer_crc_status
```

## Programs

| Folder | Program | Checked against | Lines | Contexts |
|--------|---------|-----------------|------:|---------:|
| `ring-buffer-crc` | A message passes through a 4-byte ring buffer; the reader keeps CRC-32 and CRC-16/CCITT-FALSE, bit by bit | `123456789` gives CBF43926 and 29B1; two more messages against values computed elsewhere | 166 | 13 |
| `state-machine` | A pedestrian crossing controller: 6 states, 4 events, every pair handled with `on`; a script takes all 24 transitions | the run fails if any transition is never taken | 368 | 20 |
| `project-euler` | Problems 1 to 10, answers only | the known answers, in `project_euler.expected` | 269 | 45 |
| `rosetta-code` | FizzBuzz, the sieve, Towers of Hanoi, Ackermann, 100 doors, Luhn, Roman numerals both ways, bubble sort, binary search, GCD and LCM | Rosetta Code's sample results | 434 | 55 |
| `benchmarks-game` | fannkuch-redux for 7 elements | the published output, 228 and `Pfannkuchen(7) = 16` | 82 | 17 |
| `number-formats` | Named formats from the bakery: a receipt in dollars from cents, feet from metres, Fahrenheit from Celsius, a register in hex, binary and octal, and floats rounded by each of the five methods | the receipt's total; the rest checked by hand (0.125 is a true half, 2.675 a float just below one) | 64 | 2 |
| `idle-speed` | An engine's idle speed controller as tasks: a sensor, a control law, a throttle actuator, a fault logger on a channel, and an overspeed interrupt, run on the VM in logical time from a script (its own [README](idle-speed/README.md)) | the run's output, in `idle_speed.expected`; it doesn't build natively until Lane's kernel exists (LN-511) | 96 | 3 |

Lines are non-blank, non-comment lines of the `.lane` and `.liner`
files; contexts are `start context_` lines.

`lane taste` on the state machine shows `crossing.lane` at 100%
statements, decisions and MC/DC from the one script. Hanoi and
Ackermann recurse, as the other languages' entries do, each with its
depth stated and a measure each call makes smaller (R5, LN-065); the
ranges prove Hanoi's both, and that each Ackermann call makes its pair
smaller in order. They kept their pending work on an explicit stack
before bounded recursion was built, which took 44 and 26 lines against
16 and 9 now; design notes 6.1b keeps the explicit-stack technique for
problems with no small depth. Ackermann's measure is the pair
`m__count_i, n__count_i`, compared in order (LN-773), as SPARK's
`Subprogram_Variant` allows; its stated depth, 4,003, the number of
pairs below the largest it can start at, is far above the 126 calls it
reaches (LN-774), and what depth a pair proves is LN-989.
fannkuch-redux for 10 elements takes 0.45 s natively (0.83 s before the
native optimisation rules of design notes 13.1a) and 34 s on the VM
(LN-708).

## Findings

New entries in the findings register, LN-700 to LN-709:

- LN-700: a choice's members can't be walked through or counted, so the
  crossing's coverage check lists them by hand.
- LN-701: conversions between bit widths, characters and bytes go
  through a number (`to_bits32(to_count(crc__bits16))`).
- LN-702: a count-down loop's counter must hold one past its last value.
- LN-703: a division known to be exact still names a rounding.
- LN-704: a range can't be bounded by a parameter's length.
- LN-705: a table of short texts needs a named text type per width.
- LN-706: R108 makes constants that only restate a number
  (`THREE__COUNT_I := 3`).
- LN-707: a program that can't fail still declares a status choice.
- LN-708: native fannkuch-redux is 16 times faster than the VM, but slow.
- LN-709: reacting to a pair of choices needs nested `on`s.

Met again, with existing entries: record literals one field per line
(LN-054), `compare` not built (LN-008), a user function's result
copying a whole record (LN-400), a constant clashing with a function in
another case (LN-402), and formats for bit patterns and choices (LN-237, LN-459). A guard
still can't stand among declarations, so the Roman numeral reader opens
a context to declare after one (R112 was the chosen fix for LN-013).

Every program compiled and ran correctly once the checker's complaints
were fixed; the checker caught one real mistake, a script step of 13
ticks stored in a field whose range was 1 to 10.

## License

Copyright 2026 Fred Drury

Licensed under the [Apache License, Version 2.0](LICENSE).
