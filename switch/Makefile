#---------------------------------------------------------------------------------
# Quagmire 3 for the Nintendo Switch (homebrew .nro): devkitPro / devkitA64 / libnx + SDL2
#   make     -> Quagmire3.nro   (copy it to sdmc:/switch/Quagmire3/ and start it from the Homebrew Menu)
# The game is the same code as the Mac version (../src).
# (My Levels, sdmc:/switch/Quagmire3/Levels, is for level files copied from the Mac). The game's own 100 levels are
# inside the program (src/campaign_levels.inc).
#---------------------------------------------------------------------------------
.SUFFIXES:
ifeq ($(strip $(DEVKITPRO)),)
$(error "Please set DEVKITPRO in your environment. export DEVKITPRO=<path to>devkitpro")
endif
TOPDIR ?= $(CURDIR)
include $(DEVKITPRO)/libnx/switch_rules

TARGET      := Quagmire3
BUILD       := build
SOURCES     := ../src
INCLUDES    := ../src
ROMFS       := romfs
APP_TITLE   := Quagmire 3
APP_AUTHOR  := Quagmire 3
# (the version: the one the game shows, kBuild in src/app.cpp, so the Homebrew Menu always agrees with it)
APP_VERSION := $(shell sed -n 's/.*kBuild = "v\([0-9.]*\)".*/\1/p' $(TOPDIR)/../src/app.cpp)
ifeq ($(strip $(APP_VERSION)),)
APP_VERSION := 0.0.0
endif

ARCH   := -march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE
CFLAGS := -g -Wall -O2 -ffunction-sections $(ARCH) `$(PORTLIBS)/bin/sdl2-config --cflags` -D__SWITCH__ $(INCLUDE)
CXXFLAGS := $(CFLAGS) -fexceptions -std=gnu++17
ASFLAGS := -g $(ARCH)
LDFLAGS = -specs=$(DEVKITPRO)/libnx/switch.specs -g $(ARCH) -Wl,-Map,$(notdir $*.map)
LIBS := `$(PORTLIBS)/bin/sdl2-config --libs` -lnx
LIBDIRS := $(PORTLIBS) $(LIBNX)

ifneq ($(BUILD),$(notdir $(CURDIR)))
export OUTPUT  := $(CURDIR)/$(TARGET)
export TOPDIR  := $(CURDIR)
export VPATH   := $(foreach dir,$(SOURCES),$(CURDIR)/$(dir))
export DEPSDIR := $(CURDIR)/$(BUILD)
CPPFILES := app.cpp gfx.cpp look.cpp world.cpp sammy.cpp enemies.cpp selftest.cpp sound.cpp original.cpp
export OFILES  := $(CPPFILES:.cpp=.o)
export LD      := $(CXX)
export INCLUDE := $(foreach dir,$(INCLUDES),-I$(CURDIR)/$(dir)) $(foreach dir,$(LIBDIRS),-I$(dir)/include) -I$(CURDIR)/$(BUILD)
export LIBPATHS := $(foreach dir,$(LIBDIRS),-L$(dir)/lib)
export APP_ICON := $(CURDIR)/icon.jpg
export NROFLAGS += --icon=$(APP_ICON) --nacp=$(CURDIR)/$(TARGET).nacp --romfsdir=$(CURDIR)/$(ROMFS)
.PHONY: $(BUILD) clean all levels
all: levels $(BUILD)
levels:
	@mkdir -p $(ROMFS)
$(BUILD): levels
	@[ -d $@ ] || mkdir -p $@
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile
clean:
	@rm -fr $(BUILD) $(ROMFS) $(TARGET).nro $(TARGET).nacp $(TARGET).elf
else
.PHONY: all
DEPENDS := $(OFILES:.o=.d)
all: $(OUTPUT).nro
$(OUTPUT).nro: $(OUTPUT).elf $(OUTPUT).nacp
$(OUTPUT).elf: $(OFILES)
-include $(DEPENDS)
endif
