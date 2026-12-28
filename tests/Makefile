#   make -C tests unit      test on this computer what doesn't need the Wii, in a second
#   make -C tests wii       build the tests of the Wii, in Docker
#   make -C tests dolphin   build them, then run them in Dolphin. DUMP=1 saves the frames
#   make -C tests manual WII=<ip>   send the manual tests to the Wii, see manual/README.md. Without WII, only build them

ROOT	:=	$(abspath $(dir $(lastword $(MAKEFILE_LIST)))/..)
BUILD	:=	$(ROOT)/tests/build

TESTED	:=	ML_sprites.c ML_images.c ML_math.c ML_time.c ML_input.c ML_draw.c globals.c
SOURCES	:=	$(wildcard $(ROOT)/tests/unit/*.c) $(TESTED:%=$(ROOT)/source/%)

.PHONY: unit wii dolphin manual clean

unit:
	@mkdir -p $(BUILD)
	@$(CC) -std=gnu11 -g -Wall -Wno-unused-parameter -fsanitize=address,undefined -I$(ROOT)/tests/unit/stubs -I$(ROOT)/include $(SOURCES) -lm -o $(BUILD)/unit
	@$(BUILD)/unit

wii:
	@$(MAKE) --no-print-directory -C $(ROOT) docker-tests

dolphin: wii
	@$(ROOT)/tests/dolphin.sh $(ROOT)/tests/wii/wii.dol $(BUILD)/dolphin

manual:
	@$(MAKE) --no-print-directory -C $(ROOT) docker-manual WII=$(WII)

clean:
	@rm -rf $(BUILD) $(ROOT)/tests/wii/build $(ROOT)/tests/wii/wii.dol $(ROOT)/tests/manual/build $(ROOT)/tests/manual/manual.dol
