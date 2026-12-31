# Offline by default. Only fetch and probe-pull use the network.
SHELL := /bin/sh
LOCAL := $(CURDIR)/build/tools/verilator/5.054
ifneq ($(wildcard $(LOCAL)/bin/verilator),)
export VERILATOR_ROOT := $(LOCAL)/share/verilator
export PATH := $(LOCAL)/bin:$(PATH)
endif

.PHONY: test doctor fetch verify host sim fit-input fpga probe-pull probe

test: host sim

doctor:
	@set -e; for tool in git make $(CXX) python3 verilator; do command -v "$$tool"; done
	@$(CXX) --version
	@version=$$(verilator --version) && echo "$$version" && \
		echo "$$version" | grep -q '^Verilator 5\.054 ' || { echo 'Expected Verilator 5.054' >&2; exit 1; }

fetch:
	@sh scripts/upstream.sh fetch

verify:
	@sh scripts/upstream.sh verify

host:
	@mkdir -p build
	$(CXX) -std=c++17 -Wall -Wextra -Werror -pedantic tests/timing.cpp -o build/host-tests
	@build/host-tests

sim: doctor verify
	@sh scripts/sim.sh

fit-input:
	@sh scripts/upstream.sh export

fpga:
	@sh scripts/upstream.sh fit

probe-pull:
	@sh scripts/amd64-probe.sh pull

probe:
	@sh scripts/amd64-probe.sh
