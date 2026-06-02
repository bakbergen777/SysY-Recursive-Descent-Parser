# SysY Recursive-Descent Parser
# Build:  make
# Test:   make test     (runs the 3 sample programs, diffs against tests/expected/)
# Clean:  make clean

CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra
BIN       = parser

.PHONY: all test clean

all: $(BIN)

$(BIN): src/parser.cpp
	$(CXX) $(CXXFLAGS) -o $@ $<

# Run every tests/testN.sy and compare stdout/stderr to tests/expected/.
# Exit codes: 0 = accepted, 2 = rejected (syntax errors).
test: $(BIN)
	@pass=0; fail=0; \
	for n in 1 2 3; do \
	  ./$(BIN) tests/test$$n.sy > /tmp/sysy_out$$n.txt 2> /tmp/sysy_err$$n.txt; \
	  if diff -q tests/expected/out$$n.txt /tmp/sysy_out$$n.txt >/dev/null \
	  && diff -q tests/expected/err$$n.txt /tmp/sysy_err$$n.txt >/dev/null; then \
	    echo "  [PASS] test$$n.sy"; pass=$$((pass+1)); \
	  else \
	    echo "  [FAIL] test$$n.sy"; fail=$$((fail+1)); \
	  fi; \
	done; \
	echo "-------------------------"; \
	echo "  $$pass passed, $$fail failed"; \
	[ $$fail -eq 0 ]

clean:
	rm -f $(BIN)
