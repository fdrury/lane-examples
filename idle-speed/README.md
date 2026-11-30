# Idle speed control, as tasks

An engine's idle speed controller, written as Lane tasks (LN-500 to
LN-512, the [concurrency proposal](https://github.com/fdrury/lane/blob/main/language/docs/proposals/concurrency-and-timing.md)
in the `lane` repository). It is the first example with tasks: a sensor
task, a control-law task, an actuator task, an event-driven fault
logger, an interrupt handler, and a health step, connected by shared
values and a channel.

## Running it

```
lane check idle_speed.lane idle_speed_test.lane
lane run idle_speed_test.lane
lane run idle_speed_test.lane --main faulted
lane timing idle_speed.lane
```

`lane run` runs the test program: its scenario drives the tasks on the
VM in logical time, and the run prints exactly what
`idle_speed.expected` (or, for the scenario `faulted`,
`idle_speed_faults.expected`) holds. `lane timing` gives each step's
worst-case execution time and each task's worst-case response time
(below). The stage 0 test `the_idle_speed_example_runs_as_expected` (in
`language/stage0/src/tests_tasks.rs`) runs both scenarios and compares,
and checks the timing. `lane build` refuses it for now: tasks run on a
target under Lane's own kernel, which isn't built yet (LN-511).

## The files

| File | What it holds |
|------|---------------|
| `lane.bakery` | the program with tasks (its `clock`, not a `main`), its three shared values and one channel, its four tasks, one interrupt, and health step, every time, the target core `lane timing` uses, and the test program |
| `idle_speed.recipe` | the units (microseconds, milliseconds, the release clock, rpm, percent) and the tasks' state records |
| `idle_speed.lane` | the six steps, and the starting states |
| `idle_speed_test.lane` | the test program: two scenarios, what the test feeds the system and when, and what it watches |
| `idle_speed.expected` | what the scenario `idled` prints |
| `idle_speed_faults.expected` | what the scenario `faulted` prints: a job that overruns its budget and an interrupt that bounces |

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

The bakery says when each step runs and how the steps connect. Each
block names the program it belongs to, since a project may hold several
programs with tasks, two ECUs' for one vehicle (LN-1261):

```
task idle_control {
    program: idle_speed,
    step: controlled__idle_control,
    initial: CONTROL_START__IDLE_CONTROL,
    every: 10__milliseconds_i,
    deadline: 10__milliseconds_i,
    budget: 200__microseconds_i,
}
```

| Task | Release | Reads | Writes |
|------|---------|-------|--------|
| `speed_input` | every 5 ms | `raw_speed__rpm_i_shared` (from outside) | `speed__rpm_i_shared` |
| `idle_control` | every 10 ms | `speed__rpm_i_shared` | `demand__percent_i_shared` |
| `throttle_actuator` | every 10 ms, from 5 ms | `demand__percent_i_shared` | `faults__fault_event_channel`, and standard output |
| `fault_logger` | each fault event, at least 1 ms apart | `faults__fault_event_channel` | standard output |
| `overspeed_switch` (interrupt) | the switch, at least 500 us apart | | `faults__fault_event_channel` |
| `monitor` (health step) | each fault the runtime reports, at least 1 ms apart | its fault channel | standard output |

Priorities come from deadlines, the shorter first, ties in bakery
order, and the interrupt is above every task (LN-506):
`overspeed_switch`, `fault_logger`, `monitor`, `speed_input`,
`idle_control`, `throttle_actuator`.

## How it is tested

A program with tasks has no main: a **test program** drives it (LN-1265).
The bakery declares it with the program it tests and its scenario:

```
program idle_speed_test {
    tests: idle_speed,
    main: idled,
}
```

`idle_speed_test.lane` is compiled with `idle_speed.lane` as one
program, so it sees the controller's constants and types. Its scenarios
are Lane procedures whose parameters are the connections they feed or
watch, named and ranged as the steps' are. A scenario is the world
outside the program: it publishes the raw speed the sensor's hardware
would, raises the overspeed switch, and runs the system until a time, a
reading of the clock named as a constant:

```
procedure idled(raw_speed__rpm_i_shared range 0 .. 8000,
        demand__percent_i_shared range 0 .. 100) {
    watch(demand__percent_i_shared);
    publish(raw_speed__rpm_i_shared, SLOW__RPM_I);
    run_until(SPEED_UP__RELEASE_MICROSECONDS_I);
    publish(raw_speed__rpm_i_shared, FAST__RPM_I);
    run_until(TRIPPED__RELEASE_MICROSECONDS_I);
    raise(OVERSPEED_SWITCH__TASK_PART);
    run_until(SLOW_DOWN__RELEASE_MICROSECONDS_I);
    publish(raw_speed__rpm_i_shared, ON_TARGET__RPM_I);
    run_until(END__RELEASE_MICROSECONDS_I);
    return;
}
```

- `run_until(t)` runs every instant before `t`; the scenario then acts
  at `t`, before anything else happens then.
- `publish` on `raw_speed__rpm_i_shared`, which the bakery marks
  `outside: true`, is seen at once: the scenario is not a job, so there
  is no deadline to wait for. It can't write the demand, which a step
  writes (L0865).
- `watch(demand__percent_i_shared)` writes each value the demand takes
  as it becomes visible (the `:=` lines below); `latest` would read it,
  so a scenario can check a value and give a failing status.
- `raise` and `overrun` name the interrupt or task by its member of
  `task_part`.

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
- **The interrupt** is raised by the scenario at 55.25 ms; its handler
  sends an overspeed event, and the logger reports it in the same
  instant.
- **A full channel drops its oldest item** (LN-504): the channel holds 4
  events, and the logger would report how many were dropped
  (`faults__fault_event_channel.dropped()`); in this run none are.

## With faults

The scenario `faulted` makes the control law's job released at 30 ms
overrun its budget, and raises the overspeed switch three times within
its separation. The VM has no real time, so the scenario says which job
overruns (LN-508, LN-1302):

```
    run_until(OVERRUN__RELEASE_MICROSECONDS_I);
    overrun(IDLE_CONTROL__TASK_PART);
```

```
30000 microseconds: demand__percent_i_shared := 22
30200 microseconds: fault: `idle_control` overran its budget and was stopped (OVERRUN__TASK_FAULT_KIND, IDLE_CONTROL__TASK_PART)
30200 us: health: the control law was stopped at its budget
...
45200 microseconds: fault: `overspeed_switch` was raised again while one was waiting (EARLY__TASK_FAULT_KIND, OVERSPEED_SWITCH__TASK_PART)
45200 us: health: the overspeed switch was raised again too soon
```

- **The stopped job** ran, then was stopped at its budget, 200
  microseconds after its release. Its task keeps its old state, and the
  demand it computed is never seen: no new demand appears at 40 ms. The
  next job, at 40 ms, starts from the old state.
- **The health step** (`health monitor { ... }` in the bakery, LN-1300)
  is released by each fault, on its own fault channel, and takes a
  `task_fault`: what went wrong, its source, and when (LN-1301). The
  source names the task or channel: it is a member of `task_part`, a
  choice the compiler makes from the bakery, one member per task,
  interrupt, and health step (`IDLE_CONTROL__TASK_PART`) and per channel
  (`FAULTS__TASK_PART`), so reordering the bakery changes nothing. The
  procedure `written` names each part in an `on`, which, like any
  choice's, names every member: a task added to the bakery is one it
  must name too. The health step counts the faults; a real controller
  might command its safe state after too many.
- **The bouncing switch**: the second raise waits for the separation,
  and the third finds one already waiting, so the two are handled once,
  and that is a fault (LN-1267). A channel's first drop would be one
  too (LN-1264).

## Its timing

`lane timing` computes each step's worst-case execution time (WCET) on
the target's core, from the bakery's `target ecu` block (100 cycles a
microsecond, division at 40 cycles), and each task's worst-case
response time from the budgets, with every interrupt first (section 4
of the proposal):

```
$ lane timing idle_speed.lane
program idle_speed: target ecu (cycles_per__microseconds: 100, the cost table with 1 opcode changed); times in microseconds

steps (WCET in cycles, and in the clock's unit rounded up)
  step                      task               WCET cycles  WCET  budget  verdict
  tripped                   overspeed_switch   31           1     5       covered
  filtered__speed_filter    speed_input        193          2     40      covered
  controlled__idle_control  idle_control       174          2     200     covered
  moved__throttle_servo     throttle_actuator  222          3     100     covered
  logged__fault_log         fault_logger       148          2     50      covered
  handled__health_log       monitor            150          2     20      covered

tasks, highest priority first
  name               kind       priority  release                                     deadline  budget  blocking  response  verdict
  overspeed_switch   interrupt  1         vector exti3, 500 apart                     200       5       1         6         met
  fault_logger       task       2         on faults__fault_event_channel, 1000 apart  1000      50      1         56        met
  monitor            health     3         each fault, 1000 apart                      1000      20      1         76        met
  speed_input        task       4         every 5000                                  5000      40      1         116       met
  idle_control       task       5         every 10000                                 10000     200     1         316       met
  throttle_actuator  task       6         every 10000, from 5000                      10000     100     0         415       met

the budgets use 0.12 of the processor; a job's own blocking is one `send` on a channel with several senders (1 microseconds)

connections (data coupling)
  connection                   kind     written by                           read by            seen
  raw_speed__rpm_i_shared      shared   outside the program                  speed_input        at the writer's deadline
  speed__rpm_i_shared          shared   speed_input                          idle_control       at the writer's deadline
  demand__percent_i_shared     shared   idle_control                         throttle_actuator  at the writer's deadline
  faults__fault_event_channel  channel  overspeed_switch, throttle_actuator  fault_logger       at once, 4 items
  the fault channel            channel  the runtime                          monitor            at once, 4 items

the clock (LN-509): `release_time()` is the same on every run; `clock_time()` is not
  overspeed_switch (`tripped`) reads `release_time()` at idle_speed.lane:111
  throttle_actuator (`moved__throttle_servo`) reads `release_time()` at idle_speed.lane:92

functions (WCET in cycles)
  function                  WCET  where
  controlled__idle_control  174   idle_speed.lane:70
  filtered__speed_filter    193   idle_speed.lane:54
  handled__health_log       150   idle_speed.lane:145
  logged__fault_log         148   idle_speed.lane:119
  moved__throttle_servo     222   idle_speed.lane:87
  tripped                   31    idle_speed.lane:108
  written                   42    idle_speed.lane:171
```

- **Each WCET** is the longest path through the step's IR, each
  instruction at its opcode's cycles, each call at the callee's WCET:
  `filtered__speed_filter`'s `.sum()` is a loop over the 4 samples. Every
  step fits its budget.
- **Each response time** is the task's budget, plus the budgets of the
  tasks above it released meanwhile, plus its blocking: the fault channel
  has two senders, so a sender holds its lock for one `send`, and a
  higher task may wait for it (section 3.8). Every deadline is met; a
  task that might miss one would be L0873, and a step over its budget
  L0874.
- **The coupling**: which task writes and reads each connection, when a
  reader sees it, and which steps read the clock (section 5.3,
  LN-1311).

## Checked when compiling

`lane check` checks the wiring against the bakery (section 6 of the
proposal): each step's signature against its task (L0859), one writer
per shared value and one receiver per channel (L0856), every connection
written (by a step, or from outside with `outside: true`) and read
(L0857), the same range on every step that takes a connection, and
starting values of the right type (L0858), times that convert exactly to
the clock and deadlines within their periods (L0863), and no
module-level variables (L0864). A connection is never stored, returned,
compared, or given to a function (L0854). It also reports a step whose
WCET has no bound (L0875), which needs no timing model: every loop a
step runs needs a bound from the source (LN-1310). `lane timing` gives
the rest, and `lane build --proven` will refuse a program whose timing
isn't shown sound once tasks can be built.

## Findings

New entries in the findings register, LN-1260 to LN-1273, came from
building tasks and writing this example; the ones a reader of this
example meets:

- LN-1260: a bakery time names its unit in its key
  (`every: 5__milliseconds_i,`), as `memory__mebibytes` does.
- LN-1262: `outside: true` marks a connection the world outside the
  program writes (the raw speed here), which only a test program's
  scenario feeds on the VM.
- LN-1263: a connection's range is written on every step's parameter,
  and must agree.
- LN-1265: the test is a test program, its scenarios Lane procedures.
- LN-1266: on the VM every job takes no logical time.

From the health step and timing, LN-1300 to LN-1315:

- LN-1300: the health step is a `health` block.
- LN-1301: what it is told, a `task_fault`, whose source names a task
  or channel by a member of `task_part`.
- LN-1302: a scenario's `overrun` stops a job at its end.
- LN-1306: the core's speed and costs are in a `target` block, which
  needs no `system`.
- LN-1311: the coupling report is part of `lane timing`.

## License

Copyright 2026 Fred Drury

Licensed under the [Apache License, Version 2.0](../LICENSE).
