# Builds your program with MLlib. The only thing to install is Docker, or devkitPro with MLlib.
#   make                  build <name of this folder>.dol
#   make MLLIB=<folder>   the same, with the MLlib of this folder instead of the version in Dockerfile
#   make emu              build, then run in Dolphin
#   make run WII=<ip>     build, then send it to the Homebrew Channel
#   make clean            remove what was built
#
# Put your code in source, and your images, sounds and fonts in data. For data/image.png, include "image_png.h", which
# has image_png and image_png_size.

TARGET	?=	$(notdir $(CURDIR))
BUILD	:=	build

.PHONY: all emu run clean
.DEFAULT_GOAL := all

ifeq ($(strip $(DEVKITPPC)),)
#---------------------------------------------------------------------------------
# On your computer: start this Makefile again in Docker
#---------------------------------------------------------------------------------
STAGE	:=	$(if $(MLLIB),toolchain,mllib)
# Changes with Dockerfile, so that editing it builds the image again
IMAGE	:=	mllib-template-$(STAGE):$(firstword $(shell cksum < Dockerfile))
DOCKER	:=	docker run --rm --user $(shell id -u):$(shell id -g) -v "$(CURDIR)":/project \
			$(if $(MLLIB),-v "$(abspath $(MLLIB))":/mllib) $(IMAGE)
INSTALL	:=	$(if $(MLLIB),make --no-print-directory -C /mllib && make -s -C /mllib install &&)

all: image
	@$(DOCKER) sh -c '$(INSTALL) make --no-print-directory TARGET="$(TARGET)" MLLIB="$(abspath $(MLLIB))"'

# Waits, because the connection is lost when the container stops
run: all
	@test -n "$(WII)" || { echo "Usage: make run WII=<ip shown by the Homebrew Channel>"; exit 1; }
	@$(DOCKER) sh -c 'WIILOAD=tcp:$(WII) wiiload "$(TARGET).dol" && sleep 5'

.PHONY: image
image:
	@docker image inspect $(IMAGE) > /dev/null 2>&1 || docker build --target $(STAGE) -t $(IMAGE) - < Dockerfile

else
#---------------------------------------------------------------------------------
# With devkitPro
#---------------------------------------------------------------------------------
MLPATH	?=	$(DEVKITPRO)/MLlib

include $(DEVKITPPC)/wii_rules

SOURCES	:=	$(shell find source -name '*.c' -o -name '*.cpp')
DATA	:=	$(wildcard data/*)
OBJECTS	:=	$(SOURCES:%=$(BUILD)/%.o)
FILES	:=	$(DATA:%=$(BUILD)/%.o)

INCLUDE		:=	-Isource -I$(BUILD)/data -I$(MLPATH)/include $(PORTLIBS:%=-I%/include) \
				-I$(PORTLIBS_PATH)/ppc/include/freetype2 -I$(LIBOGC_INC)
CFLAGS		:=	-g -O2 -Wall $(MACHDEP) $(INCLUDE)
CXXFLAGS	:=	$(CFLAGS)
LDFLAGS		:=	-g $(MACHDEP) -Wl,-Map,$(BUILD)/$(TARGET).map,--no-warn-execstack

# Each library comes before those it needs. Those that your program doesn't use don't make it bigger.
# If you play MP3s, your program has to follow the license of libmad, the GPL
LIBS		:=	-lMLlib -lfreetype -lbz2 -lbrotlidec -lbrotlicommon -lpng -lz -lmad -lmodplay -laesnd -lasnd \
				-lfat -lwiiuse -lbte -logc -lm
# The one of libogc first, because portlibs has another libmad, without the MP3 player
LIBPATHS	:=	-L$(MLPATH)/lib -L$(LIBOGC_LIB) $(PORTLIBS:%=-L%/lib)

all: $(TARGET).dol

$(TARGET).dol: $(BUILD)/$(TARGET).elf
	@elf2dol $< $@
	@echo "Built $@"

$(BUILD)/$(TARGET).elf: $(OBJECTS) $(FILES) $(MLPATH)/lib/libMLlib.a
	@$(CXX) $(OBJECTS) $(FILES) $(LDFLAGS) $(LIBPATHS) $(LIBS) -o $@

# The headers of data must exist before compiling. The stamp builds everything again with another MLlib
$(OBJECTS): Makefile $(BUILD)/mllib | $(FILES)

ifneq ($(shell cat $(BUILD)/mllib 2> /dev/null),$(or $(MLLIB),$(MLPATH)))
.PHONY: $(BUILD)/mllib
endif
$(BUILD)/mllib:
	@mkdir -p $(@D)
	@echo "$(or $(MLLIB),$(MLPATH))" > $@

$(BUILD)/%.c.o: %.c
	@echo $<
	@mkdir -p $(@D)
	@$(CC) -MMD -MP $(CFLAGS) -c $< -o $@

$(BUILD)/%.cpp.o: %.cpp
	@echo $<
	@mkdir -p $(@D)
	@$(CXX) -MMD -MP $(CXXFLAGS) -c $< -o $@

$(BUILD)/data/%.o: data/%
	@echo $<
	@mkdir -p $(@D)
	@bin2s -a 32 -H $(BUILD)/data/$(subst .,_,$*).h $< | $(CC) -x assembler-with-cpp -c - -o $@

run: all
	@test -n "$(WII)$(WIILOAD)" || { echo "Usage: make run WII=<ip shown by the Homebrew Channel>"; exit 1; }
	@$(if $(WII),WIILOAD=tcp:$(WII)) wiiload $(TARGET).dol

-include $(OBJECTS:.o=.d)

endif

DOLPHIN	?=	$(firstword $(wildcard /Applications/Dolphin.app/Contents/MacOS/Dolphin) dolphin-emu)

emu: all
	@"$(DOLPHIN)" -b -e "$(CURDIR)/$(TARGET).dol"

clean:
	@rm -rf $(BUILD) "$(TARGET).dol"
