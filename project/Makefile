CC = gcc
CFLAGS = -std=c11 -Wall -Wextra
LDLIBS = -lm

OBJS = main.o iom361_r4.o sensor.o scenario.o fsm.o store.o aux.o report.o bits.o sauna_status.o sauna_clock.o

.PHONY: all test clean test-scenarios test-reports test-normal-scenarios

all: sauna

sauna: $(OBJS)
	$(CC) $(CFLAGS) -o sauna $(OBJS) $(LDLIBS)

main.o: main.c iom361_r4.h sensor.h scenario.h fsm.h store.h aux.h report.h sauna_status.h sauna_clock.h

iom361_r4.o: iom361_r4.c iom361_r4.h
sensor.o: sensor.c sensor.h
scenario.o: scenario.c scenario.h
bits.o: bits.c bits.h
sauna_status.o: sauna_status.c sauna_status.h bits.h fsm.h
fsm.o: fsm.c fsm.h
store.o: store.c store.h sensor.h
aux.o: aux.c aux.h
report.o: report.c report.h store.h sensor.h fsm.h sauna_clock.h
sauna_clock.o: sauna_clock.c sauna_clock.h

test_store_week4: test_store_week4.c store.c store.h sensor.h
	$(CC) $(CFLAGS) test_store_week4.c store.c -o test_store_week4


# Build the Week 8 binary search tree tests.
test_store_bst: tests/test_store_bst.c store.c store.h sensor.h
	$(CC) $(CFLAGS) -I. tests/test_store_bst.c store.c -o test_store_bst



test_fsm: tests/test_fsm.c fsm.c fsm.h
	$(CC) $(CFLAGS) tests/test_fsm.c fsm.c -o test_fsm

# Test the sauna status-word packing and unpacking.
test_sauna_status: tests/test_sauna_status.c sauna_status.c bits.c sauna_status.h bits.h fsm.h
	$(CC) $(CFLAGS) -I. tests/test_sauna_status.c sauna_status.c bits.c -o test_sauna_status


# Build the S3 circular buffer unit tests.
tests/test_aux: tests/test_aux.c aux.c aux.h sensor.h
	$(CC) $(CFLAGS) -I. tests/test_aux.c aux.c -o tests/test_aux




# Run the sauna scenario and all current unit tests.
test: sauna test_store_week4 test_store_bst test_fsm test_sauna_status tests/test_aux tests/test_clock tests/test_sensor tests/test_aux_scenario tests/test_report
	sh tests/run_all_tests.sh "$(MAKE)"




# Remove all compiled executables and object files.
clean:
	rm -f sauna $(OBJS) test_store_week4 test_store_bst test_fsm test_sauna_status tests/test_aux tests/test_clock tests/test_sensor tests/test_aux_scenario tests/test_report



# Run and compare the required Week 5 scenario traces.
test-scenarios: sauna
	@status=0; \
	$(MAKE) test-normal-scenarios || status=1; \
	$(MAKE) test-reports || status=1; \
	exit $$status

test-normal-scenarios: sauna
	@set -eu; \
	failed=0; \
	actual=$$(mktemp); \
	trap 'rm -f "$$actual"' EXIT; \
	for scenario in 01_normal 02_wraparound 03_thresholds 04_humidity_rule_corrected 05_unexpected_inputs 07_midnight; do \
	    if ./sauna "scenarios/$$scenario.txt" > "$$actual" && \
	       diff -u "scenarios/$$scenario.expected" "$$actual"; then \
	        echo "Scenario $$scenario: PASS"; \
	    else \
	        echo "Scenario $$scenario: FAIL"; \
	        failed=1; \
	    fi; \
	done; \
	exit $$failed

# Build the clock unit tests.
tests/test_clock: tests/test_clock.c sauna_clock.c sauna_clock.h
	$(CC) $(CFLAGS) -I. tests/test_clock.c sauna_clock.c -o tests/test_clock

# Build the sensor conversion unit tests.
tests/test_sensor: tests/test_sensor.c sensor.c sensor.h iom361_r4.c iom361_r4.h
	$(CC) $(CFLAGS) -I. tests/test_sensor.c sensor.c iom361_r4.c -o tests/test_sensor $(LDLIBS)

# Build the circular buffer scenario integration tests.
tests/test_aux_scenario: tests/test_aux_scenario.c aux.c aux.h scenario.c scenario.h sensor.c sensor.h sauna_clock.c sauna_clock.h iom361_r4.c iom361_r4.h
	$(CC) $(CFLAGS) -I. tests/test_aux_scenario.c aux.c scenario.c sensor.c sauna_clock.c iom361_r4.c -o tests/test_aux_scenario $(LDLIBS)

# Build the Q1 reporting unit tests.
tests/test_report: tests/test_report.c report.c report.h store.c store.h sensor.h fsm.c fsm.h sauna_clock.c sauna_clock.h
	$(CC) $(CFLAGS) -I. tests/test_report.c report.c store.c fsm.c sauna_clock.c -o tests/test_report $(LDLIBS)

# Verify all Scenario 06 report cases.
test-reports: sauna
	sh tests/test_report_scenarios.sh
