# Sauna Controller — Project Specification

## 1. Project Overview

The Sauna Controller is a climate control system that monitors temperature and humidity. It uses 3 switches and 3 LEDs along with an RGB LED to control and display the current operating status.

The system uses the iom361 r4 simulator to read inputs and control outputs.

## 2. System States

**OFF**
- The sauna is not heating.
- The system waits for the user to turn it on.

**PREHEAT**
- The sauna begins heating toward the target temperature.
- Temperature and humidity are monitored.

**READY**
- The sauna has reached the target temperature.
- The system is ready to begin a session.

**SESSION**
- The sauna is in active use.
- The system continues monitoring temperature and humidity.
- Heating and ventilation are adjusted as needed.

**COOLDOWN**
- Heating is turned off.
- The system allows the sauna to cool before returning to OFF.

### Justification of the Five-State Design

The five-state design is appropriate because each
state represents a distinct operating condition
with different control responsibilities. OFF
prevents heating while the device is inactive.
PREHEAT raises the temperature before use, while
READY indicates that a session may safely begin.
Separating READY from SESSION prevents premature
session activation and allows the 900-second timer
to begin only when the session starts. COOLDOWN
separates session termination from complete
shutdown so that ventilation continues until the
temperature falls below 40 degrees C.

A smaller state machine would require additional
flags to distinguish these operating conditions,
making the transition logic more difficult to
understand and test. A limitation of the assigned
design is the absence of a dedicated FAULT state
for hardware failures. However, the five assigned
states are sufficient for the specified simulator
and operating rules.

## 3. Events

The controller responds to events such as:

- Power being turned on or off.
- Temperature reaching the target value.
- The user starting a session.
- A session ending.
- Temperature becoming unsafe.
- The cooldown process finishing.

## 4. State Transitions

Implemented normal sequence:

OFF → PREHEAT → READY → SESSION → COOLDOWN → OFF

Possible transitions:

- OFF to PREHEAT when the user turns the system on.
- PREHEAT to READY when the target temperature is reached.
- READY to SESSION when the user starts the session.
- SESSION to COOLDOWN when the session ends.
- COOLDOWN to OFF when cooling is complete.

Safety conditions may cause the controller to stop heating and move into a safe state.

## 5. Project Modules

**sensor.c / sensor.h**

Handles temperature and humidity readings.

**fsm.c / fsm.h**

Controls the state machine and transitions between operating states.

**store.c / store.h**

Stores complete sauna records in a binary search tree ordered by quantized humidity. The separate auxiliary circular buffer retains the 30 most recent sensor readings.

**aux.c / aux.h**

Implements the S3 circular buffer, retaining the 30 most recent sensor readings.

**report.c / report.h**

Implements Q1 historical time-window reporting with chronological sorting.


## 6. Current Integration Progress

The project has moved beyond its initial module skeleton.

The sensor module reads temperature and humidity through the
iom361 hardware simulator.

The FSM module implements the five sauna states using a
two-dimensional transition table.

The main program now loads scenario files and replays sensor
and switch inputs one second at a time.

The controller currently supports:
- State transitions and switch-edge detection.
- Heater temperature hysteresis.
- Humidity-based heater lockout during SESSION.
- Heater, vent, and ready lamp outputs.
- RGB LED indications for all five operating states.
- A packed 32-bit status word.
- Timestamped scenario traces.

Storage, circular-buffer, and reporting functionality
are fully integrated into scenario replay.
All three modules have dedicated automated tests.


## 7. Week 5: Finite State Machine (FSM)

### Purpose

The sauna controller has five states: `OFF` (initial), `PREHEAT`, `READY`,
`SESSION`, and `COOLDOWN`. Events are produced from the switch register,
rounded temperature/humidity readings, and elapsed Unix time. The FSM
implements state changes using a two-dimensional table,
`transition_table[state][event]`. Each table cell contains a next state and
an action. `fsm_next_state()` performs the lookup; it is not a chain of
state-dependent `if` statements.

### Events

| Event | Meaning / threshold |
|---|---|
| `NONE` | No relevant change |
| `POWER_ON` | POWER level is on while the state is OFF |
| `POWER_OFF` | POWER level is off while an active state is in progress |
| `TEMP_READY` | Temperature >= 78.0 C |
| `TEMP_LOW` | Temperature < 78.0 C |
| `SESSION_START` | Rising edge of switch bit 1 |
| `SESSION_END` | Rising edge of switch bit 2 |
| `SESSION_TIMEOUT` | 900 elapsed seconds since entry into SESSION |
| `COOL_COMPLETE` | Temperature < 40.0 C |
| `HUMID_HIGH` | In SESSION, humidity > 40.0 %RH |
| `HUMID_SAFE` | In SESSION, humidity < 30.0 %RH after a lockout |

### Transition table

| Current state | Event | Next state | Action |
|---|---|---|---|
| OFF | POWER_ON | PREHEAT | BEGIN_PREHEAT |
| PREHEAT | POWER_OFF | COOLDOWN | BEGIN_COOLDOWN |
| PREHEAT | TEMP_READY | READY | SET_READY |
| READY | POWER_OFF | COOLDOWN | BEGIN_COOLDOWN |
| READY | TEMP_LOW | PREHEAT | BEGIN_PREHEAT |
| READY | SESSION_START | SESSION | BEGIN_SESSION |
| SESSION | POWER_OFF | COOLDOWN | BEGIN_COOLDOWN |
| SESSION | SESSION_END | COOLDOWN | BEGIN_COOLDOWN |
| SESSION | SESSION_TIMEOUT | COOLDOWN | BEGIN_COOLDOWN |
| SESSION | HUMID_HIGH | SESSION | BLOCK_HEATER |
| SESSION | HUMID_SAFE | SESSION | ALLOW_HEATER |
| COOLDOWN | COOL_COMPLETE | OFF | SWITCH_OFF |
| Any state | Any other event | Same state | NONE |

`OFF` with POWER off stays `OFF`; the POWER-off-to-COOLDOWN requirement
applies to active operation. Otherwise a powered-off, cool sauna could
oscillate between `OFF` and `COOLDOWN` every tick. POWER on during
COOLDOWN is ignored until cooling finishes; if it stays on, the sauna
may start PREHEAT on the following tick.

### State diagram (normal sequence)

```text
                  POWER on
    +-----+ --------------------> +---------+
    | OFF |                      | PREHEAT |
    +-----+ <------+             +---------+
       ^             |                  |
       |             |             temp >= 78 C
       |             |                  v
       |             |              +-------+
       |             |              | READY | -- temp < 78 C --> PREHEAT
       |             |              +-------+
       |             |                  |
       |             |             START press
       |             |                  v
       |             |             +---------+
       |             |             | SESSION |
       |             |             +---------+
       |             |                  |
       |             |          END / 900 ticks
       |             |                  v
       |             +--------------+----------+
       +----- temp < 40 C ----------| COOLDOWN |
                                   +----------+

 POWER off from PREHEAT, READY, or SESSION also enters COOLDOWN.
 High humidity in SESSION changes heater permission, not the state.
```

### Actions versus heater/vent control

State-transition actions communicate entry into PREHEAT, READY,
SESSION, COOLDOWN, or OFF, and turn humidity lockout on/off. They do not
by themselves enforce heater temperature hysteresis. The actuator
logic in main.c turns the heater on below 78.0 C,
turn it off at 80.0 C, and retain the previous heater setting between
78.0 and 80.0 C. Entry into READY at 78.0 C must **not** force the
heater off early. COOLDOWN always turns the heater off and opens the
vent. During SESSION, humidity > 40.0 %RH blocks heating until
humidity < 30.0 %RH, independently of temperature. The READY_LAMP
identifies the READY state, and the RGB LED uses a distinct color per
state, with assignments documented in Section 8.

### Decisions where the rules were silent

- `SESSION_START` before READY is ignored; the switch must be released
  and pressed again in READY.
- A drop below 78.0 C while waiting in READY returns to PREHEAT.
  During SESSION, the session continues and temperature is controlled
  through heater hysteresis.
- Power off during PREHEAT, READY, or SESSION starts COOLDOWN.
  POWER off while already OFF does nothing.
- Power on during COOLDOWN does not bypass the cooling requirement.
- Humidity is not an automatic stop condition in PREHEAT; the specified
  humidity heater lockout applies only during SESSION.
- The main replay code generates events, and fsm.c maps
  state/event pairs to next-state/action pairs. This separates input
  interpretation from the table-driven state machine.
- If multiple conditions occur in one tick, the event selector
  must prioritize POWER_OFF while in an active state, then
  SESSION_END or SESSION_TIMEOUT, and then other relevant events.
  During COOLDOWN, COOL_COMPLETE must still be processed even if
  the POWER switch remains off. It must ensure the humidity lockout
  affects heater output immediately when humidity is above 40 %RH,
  including on a tick that starts a session.
- No independent overtemperature emergency threshold was provided in
  the assignment; no arbitrary limit is invented here.


### Justification of Event Generation in main.c

Event generation is performed in main.c because
the replay loop already has access to sensor
readings, switch values, previous switch values,
and elapsed session time. The FSM module is
therefore responsible only for mapping state
and event pairs to next states and actions.

This separation reduces coupling between the
hardware interface and the transition table.
It also allows the FSM to be tested independently
without requiring the hardware simulator or
scenario replay.

### Implementation and testing status

The Week 5 FSM transition table and its 16 dedicated tests
are implemented and passing.

The FSM has now been connected to main.c. The replay loop
generates events from switch positions, temperature,
humidity, and elapsed time.

Scenario replay, heater hysteresis, humidity protection,
standard LED outputs, and RGB LED outputs have been
implemented and manually verified.

The normal scenario, temperature threshold scenario, and
corrected humidity scenario have produced the expected
state transitions and outputs.

The 900-second session timeout is implemented in main.c.
The timeout transition is verified by the FSM unit tests.
A separate end-to-end timeout scenario was not performed.

Automated scenario comparisons and integration of the
storage, auxiliary, and reporting modules were completed
during subsequent project development.



## 8. Week 6: Scenario Replay and Hardware Integration

### Overview

The Sauna Controller now integrates the Homework 6 scenario loader and sensor-reading implementation with the existing table-driven FSM.

The program loads scenario files, advances the simulated clock by one second per tick, reads the hardware registers, determines FSM events, controls the heater and LEDs, and prints a timestamped trace.

### Scenario Replay

The scenario loader accepts files containing a Unix starting timestamp followed by temperature, humidity, and switch values at specified ticks.

Values remain unchanged between scenario entries. The loader supports up to 1,000 data entries.

The current replay implementation requires the first scenario entry to occur at tick 0.

### FSM Integration

The program uses the existing `fsm_next_state()` transition table to determine the next operating state.

The normal operating sequence is:

OFF → PREHEAT → READY → SESSION → COOLDOWN → OFF

The POWER switch is interpreted as a level input. SESSION_START and SESSION_END are detected as rising-edge events.

The program also tracks the elapsed session time to enforce the 900-second session timeout.

### Temperature Hysteresis

The heater follows these rules during active operation:

- Below 78.0°C: heater ON.
- At or above 80.0°C: heater OFF.
- From 78.0°C to below 80.0°C: preserve the previous heater state.
- OFF and COOLDOWN: heater OFF.

This hysteresis prevents rapid heater switching near the temperature thresholds.

### Humidity Protection

During SESSION, humidity above 40.0% activates heater lockout.

The lockout remains active until humidity falls strictly below 30.0%.

When lockout is active, the heater stays OFF regardless of temperature.

### LED Outputs

The three standard LEDs have these assignments:

| Bit | LED | Meaning |
|---|---|---|
| 0 | HEATER | Heater enabled |
| 1 | VENT | Vent open during COOLDOWN |
| 2 | READY_LAMP | Controller in READY |

### RGB LED State Colors

| State | Color | RGB register |
|---|---|---|
| OFF | Disabled | `0x00000000` |
| PREHEAT | Red | `0x80FF0000` |
| READY | Green | `0x8000FF00` |
| SESSION | Blue | `0x800000FF` |
| COOLDOWN | Cyan | `0x8000FFFF` |

The RGB register is written through the `iom361` hardware interface.

### Packed 32-Bit Status Word

The status word is implemented in `sauna_status.c` using the Homework 1 `get_field()` and `set_field()` functions.

| Bit positions | Field |
|---|---|
| 0–2 | FSM state |
| 3 | HEATER |
| 4 | VENT |
| 5 | READY_LAMP |
| 6 | Humidity lockout |
| 7–31 | Unused; zero |

State encodings are OFF = 0, PREHEAT = 1, READY = 2, SESSION = 3, and COOLDOWN = 4.

The functions `sauna_status_pack()` and `sauna_status_unpack()` convert between individual fields and the packed 32-bit representation.

### Testing and Verification

The following functionality has been verified:

- Sensor readings and switch values replay correctly.
- The normal scenario transitions through all five states.
- Heater hysteresis works at 78.0°C and 80.0°C.
- Humidity lockout activates above 40.0% and clears below 30.0%.
- The vent and ready lamp respond to the FSM state.
- The RGB LED register matches the selected state colors.
- Status-word packing and unpacking recover the expected fields.

The current test suite includes 3 passing storage checks, 16 passing FSM tests, and 8 passing status-word tests.

### Final Integration Status

The replay loop now updates the circular buffer, inserts complete BST records, and supports Q1 report generation.

The subsequent sections document the completed data structures and regression tests.

## 9. Week 7: S3 Circular Buffer Implementation

### Overview

The auxiliary module (aux.c and aux.h) implements
the S3 circular buffer required for the Sauna Controller.

The circular buffer stores the 30 most recent sensor
readings. Each reading contains a Unix timestamp,
temperature, and relative humidity.

When the buffer becomes full, new readings overwrite
the oldest readings automatically.

### Data Structure

The circular buffer uses an opaque structure
defined privately in aux.c.

The structure contains:

- readings: A fixed array of 30 reading_t values.
- head: The index where the next reading is inserted.
- count: The number of valid readings currently stored.

The maximum capacity is defined by AUX_CAPACITY in aux.h.

The buffer is dynamically allocated using malloc()
and released using free().

### Adding Readings

The aux_add() function inserts a new sensor reading
at the position indicated by head.

After inserting, head advances using:

    head = (head + 1) % AUX_CAPACITY;

The modulo operation causes the head index to wrap
back to 0 after reaching the end of the array.

The count increases until it reaches 30.

Once full, count remains at 30 and each new reading
replaces the oldest stored reading.

### Tracking the Newest and Oldest Readings

The head index always identifies the next position
where a reading will be written.

The newest reading is located one position before head.

The aux_get_newest() function calculates the position
of the requested reading using:

    position = (head + AUX_CAPACITY - 1 - index)
               % AUX_CAPACITY;

Index 0 retrieves the newest reading.
Index 1 retrieves the second-newest reading.

When the buffer contains N readings, index N - 1
retrieves the oldest reading.

Invalid indexes are rejected without modifying
the output reading.

### Circular Buffer Compared with a Shifting Array

A circular buffer is efficient because inserting a
new reading does not require moving existing values.

Adding a reading takes O(1) time.
Retrieving a reading by index takes O(1) time.
Checking the count or full status takes O(1) time.

A conventional array that stores readings in
newest-first order would require shifting existing
elements whenever a new reading is inserted.

That insertion would take O(N) time, while retrieval
by index would still take O(1) time.

The circular buffer is preferable because the sauna
controller receives sensor readings continuously
and must retain only the 30 most recent readings.

### Integration with main.c

The main program creates the circular buffer
using aux_create() before beginning scenario replay.

Each successfully acquired sensor reading is
inserted into the buffer using aux_add().

When the scenario finishes, main.c releases
the buffer using aux_destroy().

The buffer is also destroyed on error paths
after successful creation.

The existing FSM, hardware outputs, and trace
format remain unchanged.

### Testing and Verification

Ten dedicated tests were implemented in
tests/test_aux.c.

The tests verify:

- Creating an empty buffer.
- Reading from an empty buffer.
- Adding and retrieving a single reading.
- Filling all 30 positions.
- Retrieving readings newest first.
- Overwriting the oldest reading on insertion 31.
- Repeated wraparound after 100 insertions.
- Invalid arguments and indexes.
- Two independent buffers.
- Destroying a nonempty buffer.

All 10 tests passed.

The full Sauna Controller test suite also passed.

The project was rebuilt and tested with
AddressSanitizer and UndefinedBehaviorSanitizer.

No memory errors were reported.



## 10. Week 8: K4 Binary Search Tree Implementation

### Overview

The sauna controller's storage module now uses a
binary search tree instead of the temporary sorted array.

The tree is implemented in store.c, while store.h
provides the public interface.

The store structure is opaque, so other modules
cannot directly access its internal nodes.

### Stored Records

Each tree node stores a complete record_t containing:

- Sensor reading (timestamp, temperature, humidity)
- Current sauna state
- Packed 32-bit status word

Each node also contains pointers to its left and
right children.

### Humidity Keys

The K4 storage structure organizes records by
relative humidity, quantized to whole-percent keys.

The humidity_key() function converts a humidity
measurement to an integer by discarding its
fractional part.

For example:

- 45.2% becomes key 45.
- 45.7% becomes key 45.
- 46.0% becomes key 46.

The record_compare() function compares these keys.

### Duplicate Key Handling

Duplicate humidity keys are retained as separate
tree nodes rather than discarded.

When inserting a record:

- A smaller key goes into the left subtree.
- An equal or larger key goes into the right subtree.

This preserves every sensor record, even when
multiple readings have the same humidity key.

Each record retains its original timestamp,
temperature, state, and status word.

### Justification of Duplicate-Key Handling

Duplicate humidity keys are stored as separate
nodes because each reading represents an
individual historical observation. A simple
occurrence count would lose the original
timestamps, temperatures, states, and status
words needed for Q1 reporting.

Storing a list of records within each node is
another possible solution, but would introduce
additional list-management logic. Separate nodes
allow the existing BST insertion and traversal
operations to remain straightforward.

The disadvantage is that many equal keys can
produce an unbalanced tree, increasing its
height and worst-case search cost. This trade-off
is accepted for the specified scenario-based
application.

### Binary Search Tree Operations

The store module supports:

- store_create(): creates an empty tree.
- store_insert(): inserts a complete record.
- store_find(): finds one record by humidity key.
- store_find_all(): visits every matching record.
- store_inorder(): visits records in key order.
- store_count(): returns the total record count.
- store_height(): returns the height in nodes.
- store_destroy(): frees all allocated tree memory.

The tree uses dynamically allocated nodes.

### In-Order Traversal

The tree visits the left subtree first, then the
current node, and finally the right subtree.

This produces records in ascending humidity-key
order, including duplicate records.

### Tree Height and Performance

Tree height depends on insertion order.

A relatively balanced tree allows searches to
visit fewer nodes, while sorted insertion can
produce a tall, unbalanced tree.

In the worst case, insertion and searching can
require O(n) time.

### Testing and Verification

The Week 8 BST tests verify:

- Creating and destroying an empty tree.
- Comparing humidity keys.
- Handling exact 1% boundaries.
- Retaining duplicate keys and timestamps.
- Finding records by humidity key.
- Finding all matching records.
- Rejecting missing keys.
- In-order traversal.
- Counting records and measuring height.
- Inserting 100 records.

All 19 dedicated BST tests passed.

The full project test suite also passed with
66 tests and zero failures.

### Integration Status

The binary search tree storage module is implemented
and unit-tested.

Record insertion into the main scenario replay and
Q1 reporting were completed during Week 9.

## 11. Week 5 Completion: Automated Scenario Verification

### Objective

Complete the required Week 5 scenario tests and establish
automated regression testing for the sauna controller.

### Verified Scenarios

| Scenario | Description | Trace lines | Result |
|---|---|---:|---|
| 01 | Normal operation | 23 | PASS |
| 03 | Exact operating thresholds | 12 | PASS |
| 04 | Humidity protection | 12 | PASS |

All 47 trace lines matched their independently reviewed
expected outputs exactly.

### Normal Operation

Scenario 01 verifies the complete operating sequence:

OFF -> PREHEAT -> READY -> SESSION -> COOLDOWN -> OFF

The test also verifies heater hysteresis, ventilation,
the ready lamp, and packed status-word values.

### Operating Thresholds

Scenario 03 verifies the temperature thresholds of
78.0 C, 80.0 C, and 40.0 C, along with the humidity
thresholds of 30.0% and 40.0% RH.

The test includes values immediately above or below
these thresholds to verify the specified boundary behavior.

### Humidity Protection

Scenario 04 verifies that excessive humidity disables
the heater during SESSION, even when the temperature
is below the normal heating threshold.

Humidity lockout remains active at exactly 30.0% RH
and clears only when humidity falls below 30.0% RH.

The corrected humidity scenario is used for regression
testing.

### Automated Regression Testing

The Makefile now provides a test-scenarios target.

Each scenario is executed and its actual output is
compared against a committed expected-output file
using diff.

A mismatch or execution failure produces a failed test
and a nonzero exit status.

The make test target automatically executes all three
scenario comparisons alongside the existing unit tests.

### Verification Results

- Existing unit tests: 66 passed, 0 failed.
- Automated scenario tests: 3 passed, 0 failed.
- Total checks: 69 passed, 0 failed.
- Expected trace lines matched: 47 of 47.

No changes to the existing FSM implementation were
required for these corrections.

The remaining scenario tests were completed during
Weeks 6 through 9. The consolidated test summary
was implemented during Week 10.

## 12. Week 6 Completion: Hardware, Clock, and Sensor Verification

### Objective

Complete the remaining hardware integration verification,
unexpected-input testing, UTC clock testing, and sensor
conversion testing required by the project specification.

### Clock Module

The timestamp calculation and UTC formatting operations
were separated from main.c into sauna_clock.c and
sauna_clock.h.

The sauna_clock_at_tick() function calculates each
timestamp from the scenario starting time and elapsed
tick count.

The function checks for arithmetic overflow and verifies
that the resulting timestamp fits in time_t on the
target Ubuntu environment.

The sauna_clock_format() function uses gmtime() and
strftime() to format timestamps consistently in UTC.

Both main.c and the clock unit tests use these same
functions.

### Clock Unit Tests

Four dedicated clock tests were implemented:

- Correct starting timestamp.
- Advancing the clock by 59 seconds.
- Midnight rollover into the following calendar day.
- February 28, 2027 rollover into March 1, 2027.

All four tests passed.

### Sensor Conversion Unit Tests

Six dedicated sensor tests were implemented using
the iom361 hardware simulator and sensor_read().

The tests verify temperature and humidity conversion,
decimal precision, operating thresholds, and timestamp
preservation.

The tested temperatures include:

- 0.0 C
- 100.0 C
- 78.0 C
- 80.0 C
- 40.0 C
- 77.9 C

All six tests passed.

The existing sensor implementation was preserved.

### Scenario 05: Unexpected Inputs

Scenario 05 exercises all three switches in each of
the five operating states.

All 15 state-switch combinations are covered when
evaluated using the state immediately before processing
each switch change.

The scenario verifies premature button presses,
repeated session-start requests, power interruptions,
and attempted restarts during cooldown.

All 30 trace lines matched their expected output.

### Scenario 07: Midnight Rollover

Scenario 07 begins on October 6, 2026, at 23:59:40 UTC.

The controller transitions from READY to SESSION at
midnight on October 7, 2026.

The trace confirms that the calendar date changes
correctly while normal controller operation continues.

All 26 trace lines matched their expected output.

### Year 2038 Problem

A signed 32-bit time_t can represent a maximum Unix
timestamp of 2147483647 seconds.

This corresponds to January 19, 2038, at 03:14:07 UTC.

One second later, the correct timestamp can no longer
be represented by a signed 32-bit time_t.

An unchecked signed overflow could cause undefined
behavior, incorrect dates, invalid elapsed-time
calculations, incorrect session timeout decisions,
and inaccurate time-window reports.

The clock module checks timestamp arithmetic and
rejects results that cannot be represented on the
target platform.

Using a signed 64-bit time_t avoids the practical
Year 2038 limitation.

### Automated Testing and Verification

The Makefile now automatically builds and runs the
clock and sensor unit tests, along with all five
completed scenario comparisons.

Verification results:

- Week 4 storage tests: 13 passed.
- Week 8 BST tests: 19 passed.
- FSM tests: 16 passed.
- Status word tests: 8 passed.
- Circular buffer tests: 10 passed.
- Clock tests: 4 passed.
- Sensor tests: 6 passed.
- Scenario comparisons: 5 passed.

Total: 81 passing checks, 0 failures.

All 103 expected scenario trace lines matched.

The test suite was also executed with AddressSanitizer
and UndefinedBehaviorSanitizer enabled.

No sanitizer errors were reported.

Normal compilation settings were restored following
sanitizer verification.

## 13. Week 7 Completion: Circular Buffer Integration Verification

### Objective

Complete the required circular buffer wrap-around
scenario and verify the retained sensor readings
after the buffer exceeds its fixed capacity.

### Scenario 02: Circular Buffer Wrap-around

Scenario 02 processes 35 consecutive sensor readings
from tick 0 through tick 34.

The circular buffer has a fixed capacity of 30 readings.

After processing all 35 readings:

- The buffer contains exactly 30 readings.
- The buffer is full.
- The next insertion index is expected to be 5.
- The oldest retained reading is from tick 5.
- The newest retained reading is from tick 34.
- The readings from ticks 0 through 4 are overwritten.

All 35 scenario trace lines matched their expected
output exactly.

### Scenario-Driven Integration Tests

A dedicated integration test was implemented in
tests/test_aux_scenario.c.

The test uses the existing scenario loader, simulated
hardware, sensor module, clock module, and circular
buffer through their public interfaces.

Six integration checks verify:

- Correct buffer growth across 35 readings.
- A maximum capacity of exactly 30 readings.
- Correct newest retained reading.
- Correct oldest retained reading.
- Correct timestamps, temperatures, humidity values,
  and ordering of all 30 retained readings.
- Rejection of an invalid buffer index.

All six integration checks passed.

The integration test independently exercises the
same sensor acquisition and buffer insertion
operations used by main.c.

### Automated Testing

The Makefile now automatically executes Scenario 02
and the circular buffer integration tests.

The make clean target removes the integration
test executable.

The executable is also excluded through .gitignore.

### Verification Results

- Existing unit tests: 76 passed.
- Circular buffer integration checks: 6 passed.
- Automated scenario comparisons: 6 passed.
- Total checks: 88 passed, 0 failed.
- Expected scenario trace lines matched: 138 of 138.

No errors were reported during AddressSanitizer
and UndefinedBehaviorSanitizer testing.

The original circular buffer implementation was
preserved without modification.

## 14. Week 9 Completion: BST Integration and Q1 Reporting

### Objective

Integrate the K4 binary search tree into the sauna
controller and implement the assigned Q1 time-window
reporting functionality.

### Historical Record Storage

The main scenario replay now creates a binary search
tree before processing sensor readings.

Every tick produces a complete record containing:

- Sensor timestamp.
- Temperature.
- Relative humidity.
- Current sauna operating state.
- Packed 32-bit status word.

Each complete record is inserted into the BST.

Unlike the circular buffer, which retains only the
30 most recent sensor readings, the BST retains all
historical records throughout scenario replay.

A runtime count check verifies that the number of
stored records equals the number of processed ticks.

Both data structures are released upon successful
completion and on subsequent replay error paths.

### Q1 Time-Window Reporting

The reporting module is implemented in report.c
and report.h.

The report_time_window() function accepts a store,
two Unix timestamps, and an output stream.

The requested time window includes both endpoints:

    t0 <= timestamp <= t1

The reporting module accesses historical records
through the public store interface.

Private BST nodes are not accessed directly.

### Chronological Sorting

The BST organizes records by quantized humidity,
rather than timestamp.

Therefore, an in-order BST traversal does not
necessarily produce chronological order.

Matching records are copied into a temporary
dynamically allocated array and sorted by timestamp
using the C standard library qsort() function.

The original BST remains unchanged.

The temporary array is released after reporting
or upon a reporting error.

### Reporting Complexity

Let n be the number of stored records and k be
the number of records inside the requested window.

The BST traversal requires O(n) time.

Sorting typically requires O(k log k) time with
the qsort implementation used on Ubuntu.

Printing the selected records requires O(k) time.

The temporary array allocation requires O(n)
additional memory in the current implementation.

The recursive BST traversal also requires O(h)
stack space, where h is the tree height.

### Command-Line Interface

Normal scenario replay:

    ./sauna scenario.txt

Q1 reporting mode:

    ./sauna scenario.txt --report t0 t1

Both modes replay the complete scenario and
populate the circular buffer and BST.

Report mode suppresses the normal per-tick trace
and prints only the requested historical readings.

Each report line contains:

- UTC timestamp.
- Sauna state.
- Temperature to one decimal place.
- Relative humidity to one decimal place.

### Special Cases

Identical endpoints select readings at that
specific timestamp.

An empty time window prints:

    No readings in time window.

Reversed timestamps print:

    No readings: invalid time window (t0 > t1).

Malformed or unrepresentable timestamp arguments
are rejected with a nonzero exit status.

### Reporting Unit Tests

Seven reporting unit tests verify:

- Reporting from an empty store.
- Chronological sorting.
- Inclusive endpoints.
- Identical endpoints.
- An empty time window.
- A window before the first reading.
- Reversed timestamps.

All seven tests passed.

### Scenario 06: Time-Window Reporting

Scenario 06 contains 35 sensor readings with
nonmonotonic humidity values and duplicate
humidity keys.

Six automated comparisons verify:

- Complete historical report: 35 readings.
- Inclusive time window: 3 readings.
- Identical endpoints: 1 reading.
- Window before the first reading.
- Window after the last reading.
- Reversed time window.

All six comparisons passed.

The complete historical report demonstrates that
the BST retains readings that have already been
overwritten in the circular buffer.

### Automated Testing

The Makefile automatically builds and executes
the reporting unit tests.

The test-reports target executes all six
Scenario 06 report comparisons.

All reporting tests are included in make test.

### Verification Results

- Week 4 storage tests: 13 passed.
- Week 8 BST tests: 19 passed.
- FSM tests: 16 passed.
- Status word tests: 8 passed.
- Circular buffer tests: 10 passed.
- Clock tests: 4 passed.
- Sensor conversion tests: 6 passed.
- Circular buffer integration checks: 6 passed.
- Reporting unit tests: 7 passed.
- Normal scenario comparisons: 6 passed.
- Reporting scenario comparisons: 6 passed.

Total: 101 passing checks, 0 failures.

All seven required scenarios passed.

All 138 normal scenario trace lines matched.
All 42 expected report output lines matched,
including three explanatory message lines.

### Memory Verification

Valgrind verification of the reporting unit tests:

- Allocations: 34.
- Deallocations: 34.
- Total allocated: 40,104 bytes.
- Memory remaining at exit: 0 bytes.
- Detected memory errors: 0.

Valgrind verification of the complete Scenario 06
historical report:

- Allocations: 50.
- Deallocations: 50.
- Total allocated: 17,864 bytes.
- Memory remaining at exit: 0 bytes.
- Detected memory errors: 0.

AddressSanitizer and UndefinedBehaviorSanitizer
testing also reported no errors.

Normal compilation settings were restored.

## 15. Week 10: Consolidated Testing and Failure Detection

### Consolidated Test Runner

The tests/run_all_tests.sh script executes all
unit, integration, and scenario test groups.

The script counts actual PASS and FAIL results
rather than displaying a predetermined total.

It also detects incomplete execution, unexpected
test counts, and inconsistent exit statuses.

The verified testing breakdown is:

- Unit tests: 83.
- Circular buffer integration checks: 6.
- Normal scenario comparisons: 6.
- Reporting scenario comparisons: 6.

Total: 101 automated checks.

The make test command ends with the consolidated
summary:

    Tests passed: 101, failed: 0, not run: 0, suite errors: 0

A successful test run returns exit status 0.
An unsuccessful test run returns a nonzero status.

### Deliberate Failure Detection

A temporary project copy was used to introduce an
intentional mismatch in Scenario 01 expected output.

The resulting test summary was:

    Tests passed: 100, failed: 1, not run: 0, suite errors: 0

The remaining tests continued to execute, and
make test returned an unsuccessful exit status.

The original project remained unchanged and
subsequently passed all 101 checks.

This verifies both successful execution and
correct failure detection.
