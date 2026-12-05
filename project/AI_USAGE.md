
## Week 8: Binary Search Tree Implementation

### AI Tool Used

ChatGPT (OpenAI)

### How AI Was Used

ChatGPT assisted with replacing the temporary sorted
array in store.c with a binary search tree based on
the concepts practiced in Homework 8.

AI assistance included:

- Updating store.h with the required BST interface.
- Implementing binary search tree operations in store.c.
- Preserving duplicate humidity keys as separate nodes.
- Creating tests for insertion, searching, and traversal.
- Testing tree size and height.
- Updating the project Makefile.
- Documenting the implementation in SPEC.md.
- Providing compilation and sanitizer testing commands.
- Adding brief explanatory comments to the code.

### AI Mistake and Correction

ChatGPT initially provided an incorrect expected tree
height in test_store_week4.c.

The test expected a height of 3 after inserting
humidity keys 45, 30, and 45.

The correct tree height was 2 because the root
has two children, giving a longest path of two nodes.

The expected test result was corrected, and the
updated test passed.

### Testing and Verification

The updated project was compiled using GCC with
the C11 standard and warning flags.

The full test suite passed:

- Week 4 storage: 13 tests
- Week 8 BST: 19 tests
- FSM: 16 tests
- Status word: 8 tests
- Circular buffer: 10 tests

Total: 66 tests passed, 0 failed.

The project was also rebuilt and tested using
AddressSanitizer and UndefinedBehaviorSanitizer.

No sanitizer errors were reported.

### Remaining Integration

The storage BST is implemented and unit-tested.

Inserting complete records during scenario replay
and implementing the reporting functionality are
still future project tasks.

## Week 5 Completion and Regression Testing

### AI Tool Used

ChatGPT (OpenAI)

### How AI Was Used

ChatGPT assisted with auditing the existing project
against the individual project specification and
identifying incomplete scenario-testing requirements.

AI assistance included:

- Reviewing the existing finite state machine.
- Reviewing temperature and humidity threshold behavior.
- Calculating expected scenario traces.
- Checking packed status-word values.
- Creating expected-output files for scenarios 01, 03,
  and 04.
- Updating the Makefile to automate trace comparisons.
- Updating .gitignore to exclude compiled executables.
- Documenting the verification results.

### Testing Improvement

The previous Makefile executed the normal scenario
but discarded its output using /dev/null.

This confirmed successful execution but did not verify
the correctness of the resulting trace.

The revised Makefile compares actual scenario output
against independently reviewed expected-output files.

### Verification

All three scenario comparisons passed, with 47 of 47
trace lines matching their expected values.

The full test suite completed successfully with
69 passing checks and zero failures.

The existing FSM source code was preserved.

## Week 6 Completion: Hardware, Clock, and Sensor Testing

### AI Tool Used

ChatGPT (OpenAI)

### How AI Was Used

ChatGPT assisted with reviewing the remaining Week 6
requirements and developing additional verification
coverage.

AI assistance included:

- Designing the unexpected-input scenario.
- Reviewing coverage of all 15 state-switch combinations.
- Calculating expected scenario traces.
- Designing the midnight rollover scenario.
- Calculating Unix timestamps and UTC date transitions.
- Creating the dedicated clock module.
- Integrating clock functions into main.c.
- Developing four clock unit tests.
- Developing six sensor conversion unit tests.
- Updating the Makefile and .gitignore.
- Providing sanitizer compilation and testing commands.
- Documenting the Year 2038 problem.
- Reviewing terminal test results.

### Design Improvement

The original timestamp calculation and UTC formatting
operations were implemented directly inside main.c.

These operations were moved into a separate clock
module so that the controller and its unit tests use
the same implementation.

Timestamp overflow checks were also introduced.

### Verification

The completed test suite contained 76 unit tests
and five automated scenario comparisons.

All 81 checks passed with zero failures.

All 103 expected scenario trace lines matched.

AddressSanitizer and UndefinedBehaviorSanitizer
reported no errors during the test suite execution.

The existing FSM, sensor, circular buffer, and BST
implementations were preserved.

## Week 7 Completion: Circular Buffer Verification

### AI Tool Used

ChatGPT (OpenAI)

### How AI Was Used

ChatGPT assisted with completing the remaining
Week 7 scenario and verification requirements.

AI assistance included:

- Designing a scenario containing 35 sensor readings.
- Calculating the expected scenario trace.
- Determining the expected retained buffer contents.
- Developing six scenario-driven integration checks.
- Verifying circular buffer capacity and ordering.
- Updating the Makefile and .gitignore.
- Providing compilation and sanitizer testing commands.
- Reviewing terminal verification results.
- Documenting the completed testing.

### Verification

The circular buffer integration test verified all
30 retained sensor readings after processing 35
readings.

The five oldest readings were correctly overwritten.

All 88 project checks passed, including 76 existing
unit tests, six integration checks, and six
automated scenario comparisons.

All 138 expected scenario trace lines matched.

No sanitizer errors were reported.

The existing circular buffer implementation was
preserved without modification.

## Week 9 Completion: Historical Storage and Q1 Reporting

### AI Tool Used

ChatGPT (OpenAI)

### How AI Was Used

ChatGPT assisted with implementing the remaining
Week 9 historical storage and reporting functionality.

AI assistance included:

- Reviewing the existing BST implementation.
- Integrating BST record insertion into main.c.
- Adding record-count verification.
- Updating memory cleanup paths.
- Implementing report.c and report.h.
- Designing the inclusive time-window filter.
- Implementing chronological sorting using qsort().
- Implementing command-line timestamp parsing.
- Implementing the --report command-line mode.
- Developing seven reporting unit tests.
- Designing Scenario 06.
- Calculating six expected reporting outputs.
- Creating an automated reporting test script.
- Updating the Makefile and .gitignore.
- Providing Valgrind and sanitizer testing commands.
- Reviewing terminal verification results.
- Documenting reporting behavior and complexity.

### Design Decisions

The reporting module uses the public BST traversal
interface rather than accessing private tree nodes.

Matching records are copied into a temporary array
and sorted chronologically without modifying the BST.

The reporting function accepts an output stream to
support automated exact-output comparisons.

The existing circular buffer and BST implementations
were preserved.

### Verification

All 101 automated project checks passed.

All seven required scenarios were verified.

The complete historical report returned all 35
expected readings, including readings overwritten
in the circular buffer.

Valgrind reported zero memory leaks and zero
memory errors for the reporting unit tests and
the complete Scenario 06 historical report.

No sanitizer errors were reported during the
full test suite.

## Week 10: Consolidated Testing and Final Audit

### AI Tool Used

ChatGPT (OpenAI)

### How AI Was Used

ChatGPT assisted with:

- Designing the centralized test runner.
- Updating the Makefile and scenario test scripts.
- Implementing consolidated pass/fail accounting.
- Designing a deliberate failure detection experiment.
- Reviewing the professor's assignment requirements.
- Identifying outdated documentation and test counts.

### AI Mistake and Correction

ChatGPT incorrectly assumed that the Week 4 storage
test program contained 12 checks instead of 13.

Consequently, the first consolidated test run reported:

    Tests passed: 101, failed: 0,
    not run: 0, suite errors: 1

Every individual test passed, but the test runner
correctly detected an inconsistent expected count.

The expected count was corrected from 12 to 13.

The corrected full test suite reported:

    Tests passed: 101, failed: 0,
    not run: 0, suite errors: 0

The command returned exit status 0.

Historical test totals were corrected accordingly.

This demonstrates why AI-generated assumptions must
be checked against actual program behavior.

### Deliberate Failure Verification

A temporary copy of the project was created to
verify that the consolidated test runner detects
incorrect scenario output.

An intentional mismatch was added to the expected
output for Scenario 01.

The temporary project reported:

    Tests passed: 100, failed: 1,
    not run: 0, suite errors: 0

The make test command returned an unsuccessful
exit status, as expected.

The original project remained unchanged and
subsequently reported:

    Tests passed: 101, failed: 0,
    not run: 0, suite errors: 0

This verified both successful test execution and
failure detection without modifying the original
scenario files.
