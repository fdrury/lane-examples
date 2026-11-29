# Idle speed control, as tasks

An engine's idle speed controller, written as Lane tasks (LN-500 to
LN-512, the [concurrency proposal](https://github.com/fdrury/lane/blob/main/language/docs/proposals/concurrency-and-timing.md)
in the `lane` repository). It is the first example with tasks: a sensor
task, a control-law task, an actuator task, an event-driven fault
logger, and an interrupt handler, connected by shared values and a
channel.

## Running it

```
lane check idle_speed.lane
lane run idle_speed.lane --script idle_speed.script
```

`lane run` runs the tasks on the VM in logical time and prints exactly
what `idle_speed.expected` holds. The stage 0 test
`the_idle_speed_example_runs_as_expected` (in
`language/stage0/src/tests_tasks.rs`) runs it and compares. `lane build`
refuses it for now: tasks run on a target under Lane's own kernel, which
isn't built yet (LN-511).

## The files

| File | What it holds |
|------|---------------|
| `lane.bakery` | the program with tasks (its `clock`, not a `main`), its three shared values and one channel, its four tasks and one interrupt, and every time |
| `idle_speed.recipe` | the units (microseconds, milliseconds, the release clock, rpm, percent) and the tasks' state records |
| `idle_speed.lane` | the five steps, and the starting states |
| `idle_speed.script` | what the test feeds the system and when, and what it watches |
| `idle_speed.expected` | what the run prints |

## How it is written

Each task is a **step**: one procedure that takes the task's old state
and gives the new one, called once per release. A step's other
parameters are its **connections**, named as the bakery names them:

```
procedure controlled__idle_control(old__idle_control,
        speed__rpm_i_shared range 0 .. 8000,
        demand__percent_i_shared range 0 .. 100) {
    constant ERROR__RPM_I := TARGET__RPM_I - latest(speed__rpm_i_shared);
    ...
    publish(demand__percent_i_shared, maximum(0, minimum(FULL__PERCENT_I, wanted__percent_i)));
    return new__idle_control;
}
```

The bakery says when each step runs and how the steps connect:

```
task idle_control {
    step: controlled__idle_control,
    initial: CONTROL_START__IDLE_CONTROL,
    every__milliseconds: 10,
    deadline__milliseconds: 10,
    budget__microseconds: 200,
}
```

| Task | Release | Reads | Writes |
|------|---------|-------|--------|
| `speed_input` | every 5 ms | `raw_speed__rpm_i_shared` (from outside) | `speed__rpm_i_shared` |
| `idle_control` | every 10 ms | `speed__rpm_i_shared` | `demand__percent_i_shared` |
| `throttle_actuator` | every 10 ms, from 5 ms | `demand__percent_i_shared` | `faults__fault_event_channel`, and standard output |
| `fault_logger` | each fault event, at least 1 ms apart | `faults__fault_event_channel` | standard output |
| `overspeed_switch` (interrupt) | the switch, at least 500 us apart | | `faults__fault_event_channel` |

Priorities come from deadlines, the shorter first, and the interrupt is
above every task (LN-506): `overspeed_switch`, `fault_logger`,
`speed_input`, `idle_control`, `throttle_actuator`.

## What the run shows

```
5000 us: throttle 0%, demand 0%
10000 microseconds: demand__percent_i_shared := 54
15000 us: throttle 5%, demand 54%
...
55250 us: overspeed reported
```

- **Logical execution time (LN-503).** The control law's first job, at
  0 ms, reads the speed as it was then (0, the starting value), and its
  demand of 54% is seen at its deadline, 10 ms. So the actuator's job at
  5 ms still sees 0%, and its job at 15 ms sees 54%. What each job reads
  depends only on the release times, never on how long a job took, so
  the run gives the same result on the VM, on a host, and on the target
  whenever every deadline is met.
- **The throttle moves at most 5% a release**, so it lags the demand,
  and each time it falls short it sends a fault event on the channel,
  which releases the fault logger at once (channels deliver at once).
- **The interrupt** is raised by the script at 55.25 ms; its handler
  sends an overspeed event, and the logger reports it in the same
  instant.
- **A full channel drops its oldest item** (LN-504): the channel holds 4
  events, and the logger would report how many were dropped
  (`faults__fault_event_channel.dropped()`); in this run none are.

## Checked when compiling

`lane check` checks the wiring against the bakery (section 6 of the
proposal): each step's signature against its task (L0859), one writer
per shared value and one receiver per channel (L0856), every connection
written (by a step, or from outside with `outside: true`) and read
(L0857), the same range on every step that takes a connection, and
starting values of the right type (L0858), times that convert exactly to
the clock and deadlines within their periods (L0863), and no
module-level variables (L0864). A connection is never stored, returned,
compared, or given to a function (L0854).

## Findings

New entries in the findings register, LN-1260 to LN-1273, came from
building tasks and writing this example; the ones a reader of this
example meets:

- LN-1260: a bakery time names its unit in its key
  (`every__milliseconds: 5,`), as `memory__mebibytes` does.
- LN-1262: `outside: true` marks a connection the world outside the
  program writes (the raw speed here), which only a script feeds on the
  VM.
- LN-1263: a connection's range is written on every step's parameter,
  and must agree.
- LN-1265: the script's form.
- LN-1266: on the VM every job takes no logical time.

## License

Copyright 2026 Fred Drury

Licensed under the [Apache License, Version 2.0](../LICENSE).
