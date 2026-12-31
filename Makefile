# Offline by default. Only fetch, fetch-cpu and probe-pull use the network.
SHELL := /bin/sh
LOCAL := $(CURDIR)/build/tools/verilator/5.054
ifneq ($(wildcard $(LOCAL)/bin/verilator),)
export VERILATOR_ROOT := $(LOCAL)/share/verilator
export PATH := $(LOCAL)/bin:$(PATH)
endif

.PHONY: test doctor fetch verify host sim fit-input fpga probe-pull probe

.PHONY: test-m1
test: test-m1 game-host recovery bridge arena-test
test-m1: host sim bench stress game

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

.PHONY: bench
bench: doctor
	@mkdir -p build/bench
	@verilator --cc --exe --build -j 4 --top-module bench --Mdir build/bench \
	    -CFLAGS "-O3 -std=c++17" rtl/vault_raster.sv rtl/vault_audio.sv sim/bench.sv \
	    "$(CURDIR)/tests/bench.cpp" > build/bench/build.log 2>&1 || { cat build/bench/build.log; exit 1; }
	@build/bench/Vbench

.PHONY: stress
stress: doctor
	@mkdir -p build/video
	@verilator --cc --exe --build -j 4 --top-module vault_video --Mdir build/video \
	    -CFLAGS "-O3 -std=c++17" rtl/vault_video.sv "$(CURDIR)/tests/video.cpp" \
	    > build/video/build.log 2>&1 || { cat build/video/build.log; exit 1; }
	@run=$$(mktemp -d build/stress.XXXXXXXX) && cd "$$run" && ../video/Vvault_video

.PHONY: fpga-m1 game art
fpga-m1:
	@sh scripts/upstream.sh vault

art:
	@python3 tools/art.py build/room

game: doctor art
	@mkdir -p build/game
	@verilator --cc --exe --build -j 4 --top-module vault_game --Mdir build/game \
	    -CFLAGS "-O3 -std=c++17" rtl/vault_game.sv "$(CURDIR)/tests/game.cpp" \
	    > build/game/build.log 2>&1 || { cat build/game/build.log; exit 1; }
	@cd build/room && ../game/Vvault_game

.PHONY: quick replay capture models
models: doctor art
	@sh scripts/model.sh fast
	@sh scripts/model.sh rtl

.PHONY: quick-m1 replay-m1 capture-m1
quick-m1 replay-m1 capture-m1: models
	@sh scripts/replay.sh $(subst -m1,,$@)

.PHONY: endurance
quick replay capture endurance: m2-models
	@sh scripts/m2-replay.sh $@

.PHONY: play-m2 play-rtl
play-m2: doctor native-game
	@sh scripts/model.sh m2-play
	@cd build/room && VAULT_TEST_MODE=0 ../model-m2-play/Vmachine

.PHONY: play-test play-test-rtl play-m2-rtl m2-debugger
play-test: doctor collision
	@$(CC) -std=c17 -O2 -ffreestanding -Ibuild/room -DVAULT_VARIANT=1 \
	    -c firmware/game.c -o build/native_test.o
	@sh scripts/model.sh m2-play-test
	@cd build/room && VAULT_TEST_MODE=1 ../model-m2-play-test/Vmachine

m2-debugger: doctor firmware verify-cpu
	@sh scripts/model.sh m2-play-rtl

play-m2-rtl play-test-rtl: m2-debugger
	@run=$$(mktemp -d build/play.XXXXXXXX) && \
	    cp build/room/*.hex "$$run/" && \
	    cp build/firmware/$(if $(filter play-test-rtl,$@),vault-test,ember-vault).evf "$$run/ember-vault.evf" && \
	    cd "$$run" && VAULT_TEST_MODE=$(if $(filter play-test-rtl,$@),1,0) ../model-m2-play-rtl/Vmachine

.PHONY: play-m1
play-m1: doctor art
	@sh scripts/model.sh play
	@cd build/room && VAULT_TEST_MODE=0 ../model-play/Vmachine

.PHONY: fetch-cpu verify-cpu boot-image
fetch-cpu:
	@sh scripts/pico.sh fetch
verify-cpu:
	@sh scripts/pico.sh verify
boot-image:
	@sh scripts/firmware.sh check firmware/check.c

.PHONY: fpga-m2
fpga-m2:
	@sh scripts/upstream.sh cpu

.PHONY: collision firmware game-host native-game
collision: art
	@python3 tools/solid.py

firmware: collision
	@sh scripts/firmware.sh ember-vault firmware/main.c firmware/game.c
	@sh scripts/firmware.sh vault-test -DVAULT_VARIANT=1 firmware/main.c firmware/game.c

native-game: collision
	@$(CC) -std=c17 -Wall -Wextra -Werror -pedantic -O2 -ffreestanding -Ibuild/room \
	    -c firmware/game.c -o build/native_vault.o

game-host: doctor native-game
	@mkdir -p build/game-host
	@verilator --cc --exe --build -j 4 --top-module vault_game --Mdir build/game-host \
	    -CFLAGS "-O3 -std=c++17" rtl/vault_game.sv "$(CURDIR)/tests/game_host.cpp" \
	    "$(CURDIR)/build/native_vault.o" > build/game-host/build.log 2>&1 || \
	    { tail -40 build/game-host/build.log; exit 1; }
	@cd build/room && ../game-host/Vvault_game

.PHONY: m2-models
m2-models: doctor verify-cpu firmware native-game
	@sh scripts/model.sh fast
	@sh scripts/model.sh m2-fast
	@sh scripts/model.sh m2-rtl

.PHONY: soc
soc: verify-cpu doctor boot-image firmware
	@sh scripts/firmware.sh fault tests/fault.c
	@mkdir -p build/soc
	@verilator --timescale 1ns/1ps --cc --exe --build -j 4 --top-module vault_soc \
	    --Mdir build/soc -CFLAGS '-O3 -std=c++17' -LDFLAGS '-lz' rtl/vault_soc.sv \
	    rtl/vault_loader.sv build/pico/picorv32.v "$(CURDIR)/tests/soc.cpp" \
	    > build/soc/build.log 2>&1 || { tail -40 build/soc/build.log; exit 1; }
	@build/soc/Vvault_soc

.PHONY: recovery
recovery: soc
	@sh scripts/model.sh m2-recovery
	@run=$$(mktemp -d build/recovery.XXXXXXXX) && \
	    cp build/room/*.hex build/firmware/ember-vault.evf build/firmware/fault.evf "$$run/" && \
	    cd "$$run" && ../model-m2-recovery/Vmachine

.PHONY: bridge
bridge: doctor verify verify-cpu firmware
	@mkdir -p build/bridge
	@git -C build/upstream cat-file blob HEAD:sys/hps_io.sv | cmp - build/upstream/sys/hps_io.sv
	@git -C build/upstream cat-file blob HEAD:sys/emu_ports.vh | cmp - build/upstream/sys/emu_ports.vh
	@verilator --timescale 1ns/1ps --cc --exe --build -j 4 --top-module bridge \
	    --Mdir build/bridge -CFLAGS '-O3 -std=c++17' -DVAULT_M2 -Ibuild/upstream \
	    tests/bridge.vlt tests/bridge.sv rtl/emu.sv rtl/vault_core.sv rtl/vault_raster.sv \
	    rtl/vault_video.sv rtl/vault_audio.sv rtl/vault_loader.sv rtl/vault_soc.sv \
	    build/pico/picorv32.v build/upstream/sys/hps_io.sv "$(CURDIR)/tests/bridge.cpp" \
	    > build/bridge/build.log 2>&1 || { tail -40 build/bridge/build.log; exit 1; }
	@run=$$(mktemp -d build/transport.XXXXXXXX) && \
	    cp build/room/*.hex build/firmware/ember-vault.evf build/firmware/vault-test.evf "$$run/" && \
	    cd "$$run" && ../bridge/Vbridge

.PHONY: arena-art fpga-m3
arena-art:
	@python3 tools/trial.py build/arena

fpga-m3:
	@sh scripts/upstream.sh arena

.PHONY: arena-rom-test
arena-rom-test: art arena-art
	@python3 tests/arena_art.py

ARENA_CFLAGS = -std=c17 -O2 -Wall -Wextra -Werror -pedantic -Ibuild/room -Ifirmware
.PHONY: arena-native arena-firmware play
arena-native: collision arena-art
	@$(CC) $(ARENA_CFLAGS) -ffreestanding -c firmware/arena.c -o build/arena.o
	@$(CC) $(ARENA_CFLAGS) -ffreestanding -c firmware/arena_draw.c -o build/arena_draw.o

arena-firmware: collision
	@sh scripts/firmware.sh trial firmware/main.c firmware/arena.c firmware/arena_draw.c

play: doctor arena-native
	@sh scripts/model.sh m3-play
	@cd build/arena && VAULT_TEST_MODE=0 ../model-m3-play/Vmachine

play-rtl: doctor verify-cpu arena-art arena-firmware
	@sh scripts/model.sh m3-play-rtl
	@run=$$(mktemp -d build/trial-play.XXXXXXXX) && \
	    cp build/arena/*.hex "$$run/" && cp build/firmware/trial.evf "$$run/ember-vault.evf" && \
	    cd "$$run" && VAULT_TEST_MODE=0 ../model-m3-play-rtl/Vmachine

.PHONY: arena-models arena-fast
arena-fast: doctor arena-native
	@sh scripts/model.sh m3-fast

arena-models: arena-fast verify-cpu arena-firmware
	@sh scripts/model.sh m3-rtl

.PHONY: arena-host
arena-host: collision
	@$(CC) $(ARENA_CFLAGS) tests/arena.c -o build/arena-tests
	@build/arena-tests

.PHONY: arena-frames arena-test arena-quick arena-replay arena-capture
arena-frames: arena-native
	@$(CC) $(ARENA_CFLAGS) tests/arena_frames.c build/arena.o build/arena_draw.o -o build/arena-frames

arena-test: arena-host arena-rom-test arena-frames
	@sh scripts/arena-replay.sh host

arena-quick arena-replay arena-capture: arena-frames arena-models
	@sh scripts/arena-replay.sh $(subst arena-,,$@)

.PHONY: arena-bridge
arena-bridge: bridge arena-art arena-firmware
	@run=$$(mktemp -d build/trial-hps.XXXXXXXX) && \
	    cp build/arena/*.hex build/firmware/ember-vault.evf build/firmware/vault-test.evf \
	        build/firmware/trial.evf "$$run/" && cd "$$run" && ../bridge/Vbridge trial
