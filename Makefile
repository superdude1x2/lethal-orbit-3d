#---------------------------------------------------------------------------------
.SUFFIXES:
#---------------------------------------------------------------------------------

ifeq ($(strip $(DEVKITARM)),)
$(error "Please set DEVKITARM in your environment. export DEVKITARM=<path to>devkitARM")
endif

TOPDIR ?= $(CURDIR)
include $(DEVKITARM)/3ds_rules

#---------------------------------------------------------------------------------
# TARGET is the name of the output
#---------------------------------------------------------------------------------
TARGET      := NeonSurvivor
BUILD       := build
SOURCES     := src
INCLUDES    := src
DATA        :=

APP_TITLE       := Neon Survivor: Lethal Orbit
APP_DESCRIPTION := Native New 3DS neon arena survivor. Left stick move, C-Stick aim.
APP_AUTHOR      := NeonSurvivor3DS
APP_ICON        := $(TOPDIR)/meta/icon.png
APP_BANNER      := $(TOPDIR)/meta/banner.png
APP_AUDIO       := $(TOPDIR)/meta/audio.wav
APP_RSF         := $(TOPDIR)/meta/app.rsf
UNIQUE_ID       := 0xFF420

#---------------------------------------------------------------------------------
# options for code generation
#---------------------------------------------------------------------------------
ARCH    := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft

CFLAGS  := -g -Wall -Wextra -O2 -mword-relocations \
           -ffunction-sections $(ARCH) $(INCLUDE) -D__3DS__
CXXFLAGS := $(CFLAGS) -fno-rtti -fno-exceptions -std=gnu++17
ASFLAGS := -g $(ARCH)
LDFLAGS := -specs=3dsx.specs -g $(ARCH) -Wl,-Map,$(notdir $*.map)

LIBS    := -lcitro2d -lcitro3d -lctru -lm
LIBDIRS := $(CTRULIB)

#---------------------------------------------------------------------------------
ifneq ($(BUILD),$(notdir $(CURDIR)))
#---------------------------------------------------------------------------------

export OUTPUT   := $(CURDIR)/$(TARGET)
export TOPDIR   := $(CURDIR)
export VPATH    := $(foreach dir,$(SOURCES),$(CURDIR)/$(dir))
export DEPSDIR  := $(CURDIR)/$(BUILD)

CFILES      := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
CPPFILES    := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.cpp)))
SFILES      := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.s)))

export OFILES   := $(CPPFILES:.cpp=.o) $(CFILES:.c=.o) $(SFILES:.s=.o)
export LD       := $(CXX)
export INCLUDE  := $(foreach dir,$(INCLUDES),-I$(CURDIR)/$(dir)) \
                   $(foreach dir,$(LIBDIRS),-I$(dir)/include) -I$(CURDIR)/$(BUILD)
export LIBPATHS := $(foreach dir,$(LIBDIRS),-L$(dir)/lib)

export _3DSXFLAGS := --smdh=$(OUTPUT).smdh

.PHONY: all cia 3dsx clean

all: 3dsx cia

3dsx: $(BUILD) $(OUTPUT).3dsx

cia: $(BUILD) $(OUTPUT).cia

$(BUILD):
	@mkdir -p $@

$(OUTPUT).3dsx: $(BUILD)
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile $(OUTPUT).3dsx

$(OUTPUT).smdh: $(APP_ICON)
	@smdhtool --create "$(APP_TITLE)" "$(APP_DESCRIPTION)" "$(APP_AUTHOR)" $(APP_ICON) $@
	@echo "built ... $(notdir $@)"

$(BUILD)/banner.bnr: $(APP_BANNER) $(APP_AUDIO)
	@bannertool makebanner -i $(APP_BANNER) -a $(APP_AUDIO) -o $@
	@echo "built ... banner.bnr"

$(OUTPUT).cia: $(OUTPUT).3dsx $(OUTPUT).smdh $(BUILD)/banner.bnr $(APP_RSF)
	@makerom -f cia \
		-o $@ \
		-DAPP_ENCRYPTED=false \
		-elf $(OUTPUT).elf \
		-rsf $(APP_RSF) \
		-icon $(OUTPUT).smdh \
		-banner $(BUILD)/banner.bnr \
		-exefslogo \
		-target t \
		-major 1 -minor 0 -micro 0
	@echo "built ... $(notdir $@)"

clean:
	@echo clean ...
	@rm -fr $(BUILD) $(TARGET).3dsx $(TARGET).elf $(TARGET).smdh $(TARGET).cia $(TARGET).map

#---------------------------------------------------------------------------------
else

$(OUTPUT).3dsx : $(OUTPUT).elf $(OUTPUT).smdh
$(OUTPUT).elf  : $(OFILES)

-include $(OFILES:.o=.d)

#---------------------------------------------------------------------------------
endif
